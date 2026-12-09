# Helmke Library Management System

A desktop C++ program for CS 33100 (Purdue Fort Wayne) that helps library staff keep track of their books, their patrons, and who has borrowed what. It replaces manual tracking on spreadsheets or paper.

## Team

| Name | Part |
|---|---|
| Bennet Ripplinger | Catalog: `LibraryItem`, `Book`, and the `Library` class |
| Nolan Phuong | Patrons, fines, and the SQLite database (`Patron`, `Database`) |
| Alexander Yauchler | Circulation (checkout, return, due dates), the screens, and the demo |

## Features

**Catalog**
- Add, remove, and find books (title, author, ISBN, genre, call number)
- Search the catalog by title, author, genre, or call number
- Each book shows whether it is available or checked out

**Patrons**
- Add and edit patrons (name, email, type: student, faculty, or staff)
- Borrow limit set by type: student 5, faculty 15, staff 10
- Filter patrons by whether they owe fines

**Fines**
- Fines can be added or paid for a patron
- A patron's fines never go above $25
- A patron who owes $10 or more is blocked from borrowing

**Checkout and return**
- Check a book out to a patron and return it
- A checkout is refused if the book is already out, the patron is blocked for fines, or the patron is at their borrow limit
- Due dates depend on patron type: student 21 days, staff 28 days, faculty 112 days
- Loans past their due date are marked overdue

**Saving**
- Everything is saved in a single SQLite file, `library.db`, so nothing is lost when the program closes. No database server is needed.

## Tech stack

- C++17
- CMake (3.20 or newer)
- [SQLite](https://www.sqlite.org/) 3.46 for saving data
- [Dear ImGui](https://github.com/ocornut/imgui) 1.91.5 and [GLFW](https://www.glfw.org/) 3.4 for the window and screens
- Standard library containers (`vector`, `shared_ptr`, and so on)

SQLite, GLFW, and ImGui are downloaded automatically by CMake the first time you build, so nothing has to be installed by hand. **The first build needs an internet connection.**

## How to build and run

This project was built and run in CLion on Windows (MinGW).

**CLion (easiest)**
1. Open the project folder in CLion (`File > Open`, choose the folder that contains `CMakeLists.txt`).
2. Wait for CMake to finish loading. It downloads the libraries the first time, which can take a minute.
3. Select the `Helmke_Library_Management_System` target and click Run.

**Command line**
```bash
cmake -S . -B build
cmake --build build
./build/Helmke_Library_Management_System      # on Windows: build\Helmke_Library_Management_System.exe
```

Run the program from the folder that holds the built executable (CLion does this for you). The `assets` folder (fonts and icons) is copied next to the executable automatically during the build.

On Linux you also need OpenGL and window-system development packages so GLFW can build, for example `sudo apt install build-essential cmake xorg-dev libgl1-mesa-dev`.

## Data file

The program opens `library.db` in its working directory and creates the tables if they do not exist yet. The data stays in that file between runs. To start fresh, close the program and delete `library.db`.

The repository also contains a small sample `library.db` in the project root. To use it, copy it next to the built executable before the first run.

The Python scripts in `tools/` are optional helpers for filling a database with sample books and patrons. They are not needed to run the program.

## Project structure

```
include/              Header files
  LibraryItem.h         base class for catalog items
  Book.h                Book, derived from LibraryItem
  Patron.h              Patron class and PatronType enum
  Library.h             Library class: checkout, return, and links the screens to the database
  database.h            Database class: all SQLite code
  ui/                   screens and theme (ImGui)
  messaging/            small message bus the screens use

src/                  Implementation files (same names as the headers)
  main.cpp              starts the window and the main screen
  ui/                   screen code

assets/               fonts and icons
tools/                optional Python helper scripts
CMakeLists.txt        build file
```

How the parts connect: the screen talks only to `Library`, `Library` uses `Database` to save and load, and `Database` reads and writes `library.db`.

## C++ concepts used

- **Classes and objects:** `LibraryItem`, `Book`, `Patron`, `Library`, `Database`
- **Inheritance and a virtual destructor:** `Book` derives from `LibraryItem`
- **Smart pointers:** `std::shared_ptr` and `std::dynamic_pointer_cast` in `Library`
- **Pointers:** the SQLite handles (`sqlite3*`, `sqlite3_stmt*`)
- **Enums:** `enum class PatronType` and `GenreType`
- **STL containers:** `std::vector` for lists of books, patrons, and loans
- **File storage:** SQLite, using prepared statements with bound values
- **Const correctness:** const references and const member functions

## Known limitations

- Overdue fines are not charged automatically. Overdue loans are shown as overdue, and fines are added by hand.
- There is only one item type (`Book`). There is no DVD class.
- A negative fine amount is not rejected yet.
- A patron cannot be deleted.
- Foreign keys are declared in the tables, but SQLite does not enforce them unless turned on.

## Possible future improvements

- Charge overdue fines automatically
- Add DVDs and other item types as new classes derived from `LibraryItem`
- Reject negative fine amounts and add a delete-patron function
- Renewals and a hold queue