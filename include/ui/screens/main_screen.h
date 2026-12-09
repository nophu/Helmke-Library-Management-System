#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "ui/screens/screen.h"
#include "Library.h"

class MainScreen : public Screen {
public:
    Library& m_library;
    explicit MainScreen(Library& library, std::function<void()> onExit);

    void onShow() override;
    void render() override;

private:
    enum class View { Books, Patrons };
    enum class Popup { None, AddBook, EditBook, RemoveBook, FindBook, CheckOut, NewPatron, EditPatron, PayFine, AddFine, MostFines, About };
    enum class PatronFilter { All, HasFines, NoFines };
    enum class SearchField { All, Title, Author, Genre, CallNumber };

    void renderMenuBar();
    void renderLeftPane(float width);
    void renderBookSearch();
    void renderBookList();
    void renderPatronFilter();
    void renderPatronList();
    void renderPatronLoans(const Patron &patron);
    void renderRightPane();
    void renderBookDetails(const Book &book);
    void renderPatronDetails(const Patron &patron);

    void renderPopups();
    void renderBookFormPopup();
    void renderRemoveBookPopup();
    void renderFindBookPopup();
    void renderCheckOutPopup();
    void renderPatronFormPopup();
    void renderFinePopup();
    void renderMostFinesPopup();
    void renderAboutPopup();

    void refreshBooks();
    void refreshPatrons();
    void refreshLoans();
    void returnBook(const std::string &callNumber);
    const LoanRecord *loanFor(const std::string &callNumber) const;
    const Patron *patronById(int patronId) const;
    int loanCount(int patronId) const;
    bool patronMatchesFilter(const Patron &patron) const;
    void selectBook(const std::string &callNumber);
    void selectPatron(int patronId);
    bool bookMatchesSearch(const Book &book) const;

    const Book *selectedBook() const;
    const Patron *selectedPatron() const;

    void openAddBook();
    void openEditBook();
    void openRemoveBook();
    void openFindBook();
    void openCheckOut();
    void openNewPatron();
    void openEditPatron();
    void openFine(bool paying);
    void openMostFines();

    std::function<void()> m_onExit;
    std::vector<std::shared_ptr<Book>> m_books;
    std::vector<Patron> m_patrons;
    std::vector<LoanRecord> m_loans;
    std::unordered_map<std::string, int> m_bookIndex;
    std::unordered_map<std::string, int> m_loanIndex;
    std::unordered_map<int, int> m_loanCounts;
    std::string m_today;
    int m_selectedBook = -1;
    int m_selectedPatron = -1;
    View m_view = View::Books;
    Popup m_pendingPopup = Popup::None;
    std::string m_formError;

    char m_search[128] = {};
    int m_searchField = 0;
    bool m_availableOnly = false;

    bool m_editingBook = false;
    char m_bookTitle[128] = {};
    char m_bookAuthor[128] = {};
    char m_bookIsbn[32] = {};
    char m_bookCallNumber[64] = {};
    int m_bookGenre = 0;
    int m_bookStatus = 0;

    char m_findCallNumber[64] = {};

    int m_patronFilter = 0;

    std::string m_checkoutCallNumber;
    std::string m_checkoutTitle;
    char m_checkoutSearch[128] = {};
    int m_checkoutPatronId = -1;

    std::string m_removeCallNumber;
    std::string m_removeTitle;

    bool m_editingPatron = false;
    int m_editPatronId = 0;
    char m_patronName[128] = {};
    char m_patronEmail[128] = {};
    int m_patronType = 0;

    bool m_payingFine = true;
    double m_fineAmount = 0.0;

    std::optional<Patron> m_mostFines;

    float m_splitRatio = 0.60f; // 60% pane split
};
