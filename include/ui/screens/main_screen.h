#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>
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
    enum class Popup { None, AddBook, EditBook, RemoveBook, FindBook, NewPatron, EditPatron, PayFine, AddFine, MostFines, About };
    enum class SearchField { All, Title, Author, Genre, CallNumber };

    void renderMenuBar();
    void renderLeftPane(float width);
    void renderBookSearch();
    void renderBookList();
    void renderPatronList();
    void renderRightPane();
    void renderBookDetails(const Book &book);
    void renderPatronDetails(const Patron &patron);

    void renderPopups();
    void renderBookFormPopup();
    void renderRemoveBookPopup();
    void renderFindBookPopup();
    void renderPatronFormPopup();
    void renderFinePopup();
    void renderMostFinesPopup();
    void renderAboutPopup();

    void refreshBooks();
    void refreshPatrons();
    void selectBook(const std::string &callNumber);
    void selectPatron(int patronId);
    bool bookMatchesSearch(const Book &book) const;

    const Book *selectedBook() const;
    const Patron *selectedPatron() const;

    void openAddBook();
    void openEditBook();
    void openRemoveBook();
    void openFindBook();
    void openNewPatron();
    void openEditPatron();
    void openFine(bool paying);
    void openMostFines();

    std::function<void()> m_onExit;
    std::vector<std::shared_ptr<Book>> m_books;
    std::vector<Patron> m_patrons;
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
