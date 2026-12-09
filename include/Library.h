#ifndef LIBRARY_H
#define LIBRARY_H

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "LibraryItem.h"
#include "database.h"
#include "Patron.h"

class Library {
    private:
        Database database;

    public:
        Library();

        void addItem(std::shared_ptr<LibraryItem> item);
        bool removeItem(const std::string& callNumber);
        
        std::shared_ptr<Book> findBook(const std::string& callNumber);
        
        std::vector<std::shared_ptr<Book>> getBooks();

        bool addPatron(const Patron& patron);
        bool updatePatron(const Patron& patron);
        std::vector<Patron> getPatrons();
        std::optional<Patron> getPatronWithMostFines();

        bool checkOut(const std::string& callNumber, int patronID, std::string& error);
        bool returnItem(const std::string& callNumber);
        std::vector<LoanRecord> getOpenLoans();

        static std::string today();
        static int loanDays(PatronType type);
        static std::string dueDateFor(PatronType type, const std::string& checkoutDate);
};

#endif
