#include <cstdio>
#include <ctime>
#include <iostream>

#include "Library.h"
#include "database.h"

Library::Library() : database("library.db") {
    if (database.open()) {
        database.initSchema();
    }
}

// TODO : Fill in methods
void Library::addItem(std::shared_ptr<LibraryItem> item) {
    std::shared_ptr<Book> book = std::dynamic_pointer_cast<Book>(item);

    // Insert book if not nullptr
    if (book) {
        database.insertOrUpdateBook(*book);
    }

    std::cout << "book added successfully!\n";
}

bool Library::removeItem(const std::string& callNumber) {
    return database.removeBook(callNumber);
}
        
std::shared_ptr<Book> Library::findBook(const std::string& callNumber) {
    std::shared_ptr<Book> book;

    if (!database.getBook(callNumber, book)) {
        std::cout << "Book not found." << "\n";
        return nullptr;
    }  

    std::cout << "Book found!" << "\n";
    return book;
}
        
std::vector<std::shared_ptr<Book>> Library::getBooks() {
    std::vector<std::shared_ptr<Book>> items;

    // Query database for all books
    std::vector<Book> books = database.getAllBooks();

    // Add to items list
    for (const Book& book : books) {
        items.push_back(std::make_shared<Book>(book));
    }
    
    return items;
}

bool Library::addPatron(const Patron& patron) {
    return database.insertOrUpdatePatron(patron);
}

std::vector<Patron> Library::getPatrons() {
    return database.getAllPatrons();
}

bool Library::updatePatron(const Patron& patron) {
    return database.insertOrUpdatePatron(patron);
}

std::optional<Patron> Library::getPatronWithMostFines() {
    Patron patron(0, "", "", PatronType::Student);
    if (!database.getPatronWithMostFines(patron)) {
        return std::nullopt;
    }
    return patron;
}

std::string Library::today() {
    const std::time_t now = std::time(nullptr);
    const std::tm *local = std::localtime(&now);
    char text[11];
    std::strftime(text, sizeof(text), "%Y-%m-%d", local);
    return text;
}

int Library::loanDays(PatronType type) {
    switch (type) {
        case PatronType::Student: return 21;
        case PatronType::Faculty: return 112;
        case PatronType::Staff:   return 28;
    }
    return 21;
}

std::string Library::dueDateFor(PatronType type, const std::string& checkoutDate) {
    std::tm date = {};
    if (std::sscanf(checkoutDate.c_str(), "%d-%d-%d", &date.tm_year, &date.tm_mon, &date.tm_mday) != 3) {
        return checkoutDate;
    }
    date.tm_year -= 1900;
    date.tm_mon -= 1;
    date.tm_mday += loanDays(type);
    date.tm_hour = 12;
    date.tm_isdst = -1;
    std::mktime(&date);

    char text[11];
    std::strftime(text, sizeof(text), "%Y-%m-%d", &date);
    return text;
}

bool Library::checkOut(const std::string& callNumber, int patronID, std::string& error) {
    std::shared_ptr<Book> book;
    if (!database.getBook(callNumber, book) || !book) {
        error = "This book no longer exists.";
        return false;
    }
    if (!book->getAvailability()) {
        error = "This book is already checked out.";
        return false;
    }

    Patron patron(0, "", "", PatronType::Student);
    if (!database.getPatronByID(patronID, patron)) {
        error = "This patron no longer exists.";
        return false;
    }
    if (patron.isBlockedForFines()) {
        error = patron.getName() + " owes fines and is blocked from borrowing.";
        return false;
    }
    if (patron.isAtBorrowLimit()) {
        error = patron.getName() + " has reached their limit of " + std::to_string(patron.getBorrowLimit()) + " items.";
        return false;
    }

    const std::string checkoutDate = today();
    if (!database.insertTransaction(callNumber, patronID, checkoutDate, dueDateFor(patron.getType(), checkoutDate))) {
        error = "The checkout could not be saved.";
        return false;
    }

    book->setAvailability(false);
    if (!database.insertOrUpdateBook(*book)) {
        database.markReturned(callNumber, checkoutDate);
        error = "The checkout could not be saved.";
        return false;
    }
    return true;
}

bool Library::returnItem(const std::string& callNumber) {
    std::shared_ptr<Book> book;
    if (!database.getBook(callNumber, book) || !book) {
        return false;
    }
    database.markReturned(callNumber, today());
    book->setAvailability(true);
    return database.insertOrUpdateBook(*book);
}

std::vector<LoanRecord> Library::getOpenLoans() {
    return database.getOpenLoans();
}
