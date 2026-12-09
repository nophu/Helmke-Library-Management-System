#ifndef DATABASE_H
#define DATABASE_H

#include <sqlite3.h>
#include <string>
#include <vector> // for resizable arrays
#include <memory>
#include "Patron.h"
#include "Book.h"

// one row from the overdue report: an item that is past its due date and not returned yet
struct OverdueRecord {
    std::string callNumber; // which item is overdue
    int patronID;           // who has it
    std::string dueDate;    // when it was due (YYYY-MM-DD)
};

struct LoanRecord {
    std::string callNumber;
    int patronID;
    std::string checkoutDate;
    std::string dueDate;
};

class Database {
private:
    sqlite3* db;
    std::string dbPath;

    // fills in a patron's borrowed list using their open (not returned) transactions
    void loadBorrowedItems(Patron& p);

public:
    explicit Database(const std::string& path);
    ~Database();

    bool open();
    void close();
    bool initSchema();
    bool execSQL(const std::string& sql);

    bool insertOrUpdatePatron(const Patron& p);
    bool getPatronByID(int patronID, Patron& outPatron);
    std::vector<Patron> getAllPatrons();
    bool getPatronWithMostFines(Patron& outPatron);

    bool insertOrUpdateBook(const Book& b);
    bool removeBook(const std::string& callNumber);
    std::vector<Book> getAllBooks();
    bool getBook(const std::string& callNumber, std::shared_ptr<Book>& outBook);

    // transactions (checkouts and returns)
    // ALL dates are text in YYYY-MM-DD format, e.g. "2026-12-08" (sorts correctly in SQL)
    bool insertTransaction(const std::string& callNumber, int patronID,
                           const std::string& checkoutDate, const std::string& dueDate);
    bool markReturned(const std::string& callNumber, const std::string& returnDate);
    std::vector<std::string> getOpenItemsForPatron(int patronID);
    std::vector<OverdueRecord> getOverdueRecords(const std::string& today);
    std::vector<LoanRecord> getOpenLoans();
};

#endif