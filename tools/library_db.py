import os
import sqlite3
import sys

SCHEMA = """
CREATE TABLE IF NOT EXISTS items (
    call_number  TEXT PRIMARY KEY,
    item_type    TEXT NOT NULL,
    title        TEXT NOT NULL,
    author       TEXT,
    director     TEXT,
    isbn         TEXT,
    genre        TEXT,
    runtime_min  INTEGER,
    status       TEXT NOT NULL
);
CREATE TABLE IF NOT EXISTS patrons (
    patron_id     INTEGER PRIMARY KEY,
    name          TEXT NOT NULL,
    email         TEXT,
    patron_type   TEXT NOT NULL,
    borrow_limit  INTEGER NOT NULL,
    fines_owed    REAL NOT NULL DEFAULT 0
);
CREATE TABLE IF NOT EXISTS transactions (
    transaction_id INTEGER PRIMARY KEY,
    item_call_number TEXT NOT NULL REFERENCES items(call_number),
    patron_id      INTEGER NOT NULL REFERENCES patrons(patron_id),
    checkout_date  TEXT NOT NULL,
    due_date       TEXT NOT NULL,
    return_date    TEXT
);
"""

PROJECT_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_DB = os.path.join(PROJECT_ROOT, "cmake-build-debug", "library.db")

GENRES = ("Nonfiction", "Fiction", "Fantasy", "Mystery", "Romance")
STUDENT_BORROW_LIMIT = 5


def open_database(path, create):
    if not os.path.exists(path) and not create:
        sys.exit(
            "Database not found: {}\n"
            "Pass --db with the path to the app's library.db, or add --create to make a new one.".format(path)
        )
    connection = sqlite3.connect(path, timeout=10)
    connection.executescript(SCHEMA)
    return connection


def add_db_arguments(parser):
    parser.add_argument(
        "--db",
        default=DEFAULT_DB,
        help="path to the app's SQLite database (default: cmake-build-debug/library.db, "
             "where the app reads it when run from CLion)",
    )
    parser.add_argument(
        "--create",
        action="store_true",
        help="create the database if it does not exist yet",
    )
