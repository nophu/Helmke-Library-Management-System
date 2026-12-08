import argparse

from content_filter import block_reason, masked
from library_db import add_db_arguments, open_database


def main():
    parser = argparse.ArgumentParser(
        description="Find books whose titles fail the content filter and optionally remove them. "
                    "Lists them by default; nothing is deleted without --delete.",
    )
    add_db_arguments(parser)
    parser.add_argument("--delete", action="store_true", help="remove the flagged books from the database")
    args = parser.parse_args()

    connection = open_database(args.db, create=False)
    flagged = [
        (call_number, title)
        for call_number, title in connection.execute(
            "SELECT call_number, title FROM items WHERE item_type = 'book' ORDER BY title"
        )
        if block_reason(title)
    ]
    borrowed = {
        row[0] for row in connection.execute("SELECT DISTINCT item_call_number FROM transactions")
    }

    if not flagged:
        print("No flagged books in {}.".format(args.db))
        return

    for call_number, title in flagged:
        note = "  (has checkout history, kept)" if call_number in borrowed else ""
        print("  [{}] {}{}".format(call_number, masked(title), note))

    removable = [call_number for call_number, _ in flagged if call_number not in borrowed]
    if not args.delete:
        print("{} flagged book(s). Run again with --delete to remove {} of them.".format(len(flagged), len(removable)))
        return

    with connection:
        connection.executemany("DELETE FROM items WHERE call_number = ?", [(c,) for c in removable])
    remaining = connection.execute("SELECT COUNT(*) FROM items WHERE item_type = 'book'").fetchone()[0]
    connection.close()
    print("Removed {} book(s); {} now has {:,} books.".format(len(removable), args.db, remaining))


if __name__ == "__main__":
    main()
