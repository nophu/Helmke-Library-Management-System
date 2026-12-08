import argparse
import json
import re
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

from content_filter import block_reason
from library_db import add_db_arguments, open_database

DEFAULT_BASE_URL = "https://openlibrary.org"
DEFAULT_QUERY = "language:eng AND lcc:* AND author_key:*"
FIELDS = "key,title,author_name,isbn,lcc,subject"
USER_AGENT = "HelmkeLibraryManagementSystem/1.0 (student project)"

GENRE_RULES = (
    ("Fantasy", ("fantasy", "fantastic fiction", "dragons")),
    ("Mystery", ("mystery", "detective", "crime fiction", "thriller", "suspense")),
    ("Romance", ("romance fiction", "fiction, romance", "love stories", "romantic")),
    ("Fiction", ("fiction", "novel", "short stories")),
)
ROMANCE_SUBJECTS = ("romance", "romances")
NOT_GENRE_SUBJECTS = ("romance language", "romance philology", "romance literature")

LCC_PATTERN = re.compile(r"^([A-Z]{1,3})-*0*(\d+)(?:\.(\d+))?(.*)$")


def format_call_number(raw):
    match = LCC_PATTERN.match(raw.strip())
    if not match:
        return raw.strip()
    letters, number, decimal, rest = match.groups()
    call_number = letters + number
    decimal = (decimal or "").rstrip("0")
    if decimal:
        call_number += "." + decimal
    rest = rest.strip()
    if rest:
        call_number += rest if rest.startswith(".") else " " + rest
    return call_number


def pick_genre(subjects):
    lowered = [subject.strip().lower() for subject in subjects]
    lowered = [subject for subject in lowered if not any(skip in subject for skip in NOT_GENRE_SUBJECTS)]
    text = " | ".join(lowered)
    for genre, keywords in GENRE_RULES:
        if any(keyword in text for keyword in keywords):
            return genre
        if genre == "Romance" and any(subject in ROMANCE_SUBJECTS for subject in lowered):
            return genre
    return "Nonfiction"


def pick_isbn(isbns):
    cleaned = [re.sub(r"[^0-9Xx]", "", value).upper() for value in isbns]
    cleaned = [value for value in cleaned if len(value) in (10, 13)]
    for value in cleaned:
        if len(value) == 13 and value.startswith(("978", "979")):
            return value
    return cleaned[0] if cleaned else ""


def work_id(key):
    return key.rsplit("/", 1)[-1] if key else ""


def fetch_page(base_url, query, sort, page, page_size, user_agent, retries):
    params = {"q": query, "fields": FIELDS, "limit": page_size, "page": page}
    if sort:
        params["sort"] = sort
    url = "{}/search.json?{}".format(base_url.rstrip("/"), urllib.parse.urlencode(params))
    request = urllib.request.Request(url, headers={"User-Agent": user_agent, "Accept": "application/json"})

    for attempt in range(1, retries + 1):
        try:
            with urllib.request.urlopen(request, timeout=60) as response:
                return json.loads(response.read().decode("utf-8"))
        except urllib.error.HTTPError as error:
            if error.code < 500 and error.code != 429:
                raise
            wait = int(error.headers.get("Retry-After", 0) or 0) or 5 * attempt
            reason = "HTTP {}".format(error.code)
        except (urllib.error.URLError, TimeoutError, ConnectionError, json.JSONDecodeError) as error:
            wait = 5 * attempt
            reason = str(error)
        if attempt == retries:
            raise RuntimeError("Page {} failed after {} attempts: {}".format(page, retries, reason))
        print("  page {} failed ({}), retrying in {}s".format(page, reason, wait), file=sys.stderr)
        time.sleep(wait)


class Importer:
    def __init__(self, connection):
        self.connection = connection
        self.blocked = 0
        self.call_numbers = set()
        self.isbns = set()
        self.titles = set()
        for call_number, title, author, isbn in connection.execute(
            "SELECT call_number, title, author, isbn FROM items"
        ):
            self.call_numbers.add(call_number)
            if isbn:
                self.isbns.add(isbn)
            self.titles.add(self.title_key(title, author))

    @staticmethod
    def title_key(title, author):
        return ((title or "").strip().lower(), (author or "").strip().lower())

    def to_row(self, doc):
        title = (doc.get("title") or "").strip()
        if not title:
            return None
        subjects = doc.get("subject") or []
        if block_reason(title, subjects):
            self.blocked += 1
            return None
        authors = doc.get("author_name") or []
        author = authors[0].strip() if authors else ""
        isbn = pick_isbn(doc.get("isbn") or [])

        if (isbn and isbn in self.isbns) or self.title_key(title, author) in self.titles:
            return None

        lcc = doc.get("lcc") or []
        call_number = format_call_number(lcc[0]) if lcc else ""
        if not call_number or call_number in self.call_numbers:
            call_number = work_id(doc.get("key"))
        if not call_number or call_number in self.call_numbers:
            return None

        self.call_numbers.add(call_number)
        if isbn:
            self.isbns.add(isbn)
        self.titles.add(self.title_key(title, author))
        genre = pick_genre(subjects)
        return (call_number, "book", title, author, isbn, genre, "available")

    def insert(self, rows):
        with self.connection:
            self.connection.executemany(
                "INSERT OR IGNORE INTO items (call_number, item_type, title, author, isbn, genre, status) "
                "VALUES (?, ?, ?, ?, ?, ?, ?)",
                rows,
            )


def positive_int(text):
    value = int(text)
    if value < 1:
        raise argparse.ArgumentTypeError("must be at least 1")
    return value


def main():
    parser = argparse.ArgumentParser(
        description="Import books from the Open Library search API into the library database.",
    )
    parser.add_argument(
        "count", type=positive_int, nargs="?", default=10000,
        help="number of new books to add (default: 10000)",
    )
    add_db_arguments(parser)
    parser.add_argument(
        "--query", default=DEFAULT_QUERY,
        help='Open Library search query (default: "{}")'.format(DEFAULT_QUERY),
    )
    parser.add_argument(
        "--sort", default="editions",
        help='result order: editions (most editions first), new, old, random, key, or "" for relevance '
             "(default: editions)",
    )
    parser.add_argument("--page-size", type=positive_int, default=100, help="results per request (default: 100)")
    parser.add_argument("--delay", type=float, default=1.0, help="seconds to wait between requests (default: 1.0)")
    parser.add_argument("--retries", type=positive_int, default=4, help="attempts per request (default: 4)")
    parser.add_argument("--contact", help="email added to the User-Agent, as Open Library asks of bulk users")
    parser.add_argument("--base-url", default=DEFAULT_BASE_URL, help=argparse.SUPPRESS)
    args = parser.parse_args()

    user_agent = USER_AGENT if not args.contact else "{} ({})".format(USER_AGENT, args.contact)
    connection = open_database(args.db, args.create)
    importer = Importer(connection)
    sort = args.sort

    added = skipped = 0
    page = 1
    found = None
    started = time.time()

    try:
        while added < args.count:
            try:
                data = fetch_page(args.base_url, args.query, sort, page, args.page_size, user_agent, args.retries)
            except urllib.error.HTTPError as error:
                if page == 1 and sort:
                    print('Open Library rejected sort "{}" (HTTP {}); using relevance order instead.'.format(
                        sort, error.code), file=sys.stderr)
                    sort = ""
                    continue
                raise

            if found is None:
                found = data.get("numFound", 0)
                print("Open Library has {:,} matching works; adding up to {:,}.".format(found, args.count))

            docs = data.get("docs") or []
            if not docs:
                break

            rows = []
            for doc in docs:
                if added + len(rows) >= args.count:
                    break
                row = importer.to_row(doc)
                if row:
                    rows.append(row)
                else:
                    skipped += 1
            importer.insert(rows)
            added += len(rows)

            print("Page {}: added {}, total {:,}/{:,}".format(page, len(rows), added, args.count))
            if page * args.page_size >= found:
                break
            page += 1
            time.sleep(args.delay)
    except KeyboardInterrupt:
        print("\nStopped. Books added before stopping were kept.", file=sys.stderr)
    except (RuntimeError, urllib.error.URLError) as error:
        print("Stopped: {}. Books added before this were kept.".format(error), file=sys.stderr)

    total = connection.execute("SELECT COUNT(*) FROM items WHERE item_type = 'book'").fetchone()[0]
    genres = connection.execute(
        "SELECT genre, COUNT(*) FROM items WHERE item_type = 'book' GROUP BY genre ORDER BY COUNT(*) DESC"
    ).fetchall()
    connection.close()

    print("Added {:,} books in {:.0f}s ({:,} skipped: {:,} by the content filter, {:,} duplicates or incomplete).".format(
        added, time.time() - started, skipped, importer.blocked, skipped - importer.blocked))
    print("{} now has {:,} books: {}.".format(
        args.db, total, ", ".join("{} {:,}".format(genre, n) for genre, n in genres)))
    if added < args.count:
        sys.exit(1)


if __name__ == "__main__":
    main()
