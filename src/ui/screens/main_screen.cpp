#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string>

#include "ui/screens/main_screen.h"

#include "imgui.h"

#include "Library.h"
#include "LibraryItem.h"

namespace {
    const char *const kGenreNames[] = {"Nonfiction", "Fiction", "Fantasy", "Mystery", "Romance"};
    const char *const kStatusNames[] = {"Available", "Checked out"};
    const char *const kSearchFieldNames[] = {"All fields", "Title", "Author", "Genre", "Call number"};
    const char *const kPatronTypeNames[] = {"Student", "Faculty", "Staff"};
    const PatronType kPatronTypes[] = {PatronType::Student, PatronType::Faculty, PatronType::Staff};
    constexpr double kMoneyEpsilon = 0.005;

    std::string trimmed(const char *text) {
        std::string value(text);
        const auto first = value.find_first_not_of(" \t");
        if (first == std::string::npos) return {};
        const auto last = value.find_last_not_of(" \t");
        return value.substr(first, last - first + 1);
    }

    template <size_t N>
    void copyTo(char (&buffer)[N], const std::string &value) {
        std::snprintf(buffer, N, "%s", value.c_str());
    }

    std::string lowercase(std::string value) {
        std::transform(value.begin(), value.end(), value.begin(),
                       [](const unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return value;
    }

    bool containsIgnoreCase(const std::string &haystack, const std::string &needle) {
        return lowercase(haystack).find(needle) != std::string::npos;
    }

    std::string money(const double amount) {
        char text[32];
        std::snprintf(text, sizeof(text), "$%.2f", amount);
        return text;
    }

    const char *genreName(const GenreType genre) {
        const int index = static_cast<int>(genre);
        return index >= 0 && index < IM_ARRAYSIZE(kGenreNames) ? kGenreNames[index] : "";
    }

    int patronTypeIndex(const PatronType type) {
        for (int i = 0; i < IM_ARRAYSIZE(kPatronTypes); ++i) {
            if (kPatronTypes[i] == type) return i;
        }
        return 0;
    }

    bool listEntry(const std::string &title, const std::string &subtitle, const bool selected) {
        const ImGuiStyle &style = ImGui::GetStyle();
        const float lineHeight = ImGui::GetTextLineHeight();
        const float entryHeight = lineHeight * 2.0f + style.FramePadding.y * 2.0f;

        const ImVec2 pos = ImGui::GetCursorScreenPos();
        const bool clicked = ImGui::Selectable("##entry", selected, ImGuiSelectableFlags_None, ImVec2(0, entryHeight));

        const float textX = pos.x + style.FramePadding.x;
        const float textY = pos.y + style.FramePadding.y;

        ImDrawList *drawList = ImGui::GetWindowDrawList();
        drawList->AddText(ImVec2(textX, textY), ImGui::GetColorU32(ImGuiCol_Text), title.c_str());
        drawList->AddText(ImVec2(textX, textY + lineHeight), ImGui::GetColorU32(ImGuiCol_TextDisabled), subtitle.c_str());

        return clicked;
    }

    bool beginCenteredModal(const char *name) {
        const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        return ImGui::BeginPopupModal(name, nullptr, ImGuiWindowFlags_AlwaysAutoResize);
    }

    void detailHeader(const std::string &title, const std::string &subtitle) {
        ImGui::TextWrapped("%s", title.c_str());
        if (!subtitle.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            ImGui::TextWrapped("%s", subtitle.c_str());
            ImGui::PopStyleColor();
        }
        ImGui::Separator();
    }

    bool beginDetailTable(const char *id) {
        if (!ImGui::BeginTable(id, 2, ImGuiTableFlags_SizingFixedFit)) return false;
        ImGui::TableSetupColumn("Field", ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
        return true;
    }

    void detailRow(const char *label, const std::string &value) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextDisabled("%s", label);
        ImGui::TableNextColumn();
        ImGui::TextWrapped("%s", value.empty() ? "-" : value.c_str());
    }

    void formError(const std::string &message) {
        if (message.empty()) return;
        ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "%s", message.c_str());
    }
}

MainScreen::MainScreen(Library& library, std::function<void()> onExit) 
    : m_library(library), m_onExit(std::move(onExit)) {}

void MainScreen::onShow() {
    refreshBooks();
    refreshPatrons();
}

void MainScreen::refreshBooks() {
    m_books = m_library.getBooks();
    m_selectedBook = -1;
}

void MainScreen::refreshPatrons() {
    m_patrons = m_library.getPatrons();
    m_selectedPatron = -1;
}

void MainScreen::selectBook(const std::string &callNumber) {
    for (int i = 0; i < static_cast<int>(m_books.size()); ++i) {
        if (m_books[i] && m_books[i]->getCallNumber() == callNumber) {
            m_selectedBook = i;
            return;
        }
    }
    m_selectedBook = -1;
}

void MainScreen::selectPatron(const int patronId) {
    for (int i = 0; i < static_cast<int>(m_patrons.size()); ++i) {
        if (m_patrons[i].getID() == patronId) {
            m_selectedPatron = i;
            return;
        }
    }
    m_selectedPatron = -1;
}

const Book *MainScreen::selectedBook() const {
    if (m_selectedBook < 0 || m_selectedBook >= static_cast<int>(m_books.size())) return nullptr;
    return m_books[m_selectedBook].get();
}

const Patron *MainScreen::selectedPatron() const {
    if (m_selectedPatron < 0 || m_selectedPatron >= static_cast<int>(m_patrons.size())) return nullptr;
    return &m_patrons[m_selectedPatron];
}

bool MainScreen::bookMatchesSearch(const Book &book) const {
    if (m_availableOnly && !book.getAvailability()) return false;

    const std::string query = lowercase(trimmed(m_search));
    if (query.empty()) return true;

    switch (static_cast<SearchField>(m_searchField)) {
        case SearchField::Title:      return containsIgnoreCase(book.getTitle(), query);
        case SearchField::Author:     return containsIgnoreCase(book.getAuthor(), query);
        case SearchField::Genre:      return containsIgnoreCase(genreName(book.getGenre()), query);
        case SearchField::CallNumber: return containsIgnoreCase(book.getCallNumber(), query);
        case SearchField::All:        break;
    }

    return containsIgnoreCase(book.getTitle(), query) ||
           containsIgnoreCase(book.getAuthor(), query) ||
           containsIgnoreCase(genreName(book.getGenre()), query) ||
           containsIgnoreCase(book.getCallNumber(), query);
}

void MainScreen::openAddBook() {
    m_editingBook = false;
    m_bookTitle[0] = '\0';
    m_bookAuthor[0] = '\0';
    m_bookIsbn[0] = '\0';
    m_bookCallNumber[0] = '\0';
    m_bookGenre = 0;
    m_bookStatus = 0;
    m_formError.clear();
    m_pendingPopup = Popup::AddBook;
}

void MainScreen::openEditBook() {
    const Book *book = selectedBook();
    if (!book) return;

    m_editingBook = true;
    copyTo(m_bookTitle, book->getTitle());
    copyTo(m_bookAuthor, book->getAuthor());
    copyTo(m_bookIsbn, book->getIsbn());
    copyTo(m_bookCallNumber, book->getCallNumber());
    m_bookGenre = static_cast<int>(book->getGenre());
    m_bookStatus = book->getAvailability() ? 0 : 1;
    m_formError.clear();
    m_pendingPopup = Popup::EditBook;
}

void MainScreen::openRemoveBook() {
    const Book *book = selectedBook();
    if (!book) return;

    m_removeCallNumber = book->getCallNumber();
    m_removeTitle = book->getTitle();
    m_formError.clear();
    m_pendingPopup = Popup::RemoveBook;
}

void MainScreen::openFindBook() {
    m_findCallNumber[0] = '\0';
    m_formError.clear();
    m_pendingPopup = Popup::FindBook;
}

void MainScreen::openNewPatron() {
    m_editingPatron = false;
    m_patronName[0] = '\0';
    m_patronEmail[0] = '\0';
    m_patronType = 0;
    m_formError.clear();
    m_pendingPopup = Popup::NewPatron;
}

void MainScreen::openEditPatron() {
    const Patron *patron = selectedPatron();
    if (!patron) return;

    m_editingPatron = true;
    m_editPatronId = patron->getID();
    copyTo(m_patronName, patron->getName());
    copyTo(m_patronEmail, patron->getEmail());
    m_patronType = patronTypeIndex(patron->getType());
    m_formError.clear();
    m_pendingPopup = Popup::EditPatron;
}

void MainScreen::openFine(const bool paying) {
    const Patron *patron = selectedPatron();
    if (!patron) return;
    if (paying && patron->getFinesOwed() < kMoneyEpsilon) return;

    m_editPatronId = patron->getID();
    m_payingFine = paying;
    m_fineAmount = paying ? patron->getFinesOwed() : 0.0;
    m_formError.clear();
    m_pendingPopup = paying ? Popup::PayFine : Popup::AddFine;
}

void MainScreen::openMostFines() {
    m_mostFines = m_library.getPatronWithMostFines();
    m_pendingPopup = Popup::MostFines;
}

void MainScreen::render() {
    const ImGuiViewport *viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);

    constexpr ImGuiWindowFlags flags =
            ImGuiWindowFlags_MenuBar |
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoBringToFrontOnFocus |
            ImGuiWindowFlags_NoScrollbar;

    ImGui::Begin("MainScreen", nullptr, flags);

    renderMenuBar();
    renderPopups();

    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    const float totalWidth = ImGui::GetContentRegionAvail().x - spacing;
    const float leftWidth = totalWidth * m_splitRatio;

    renderLeftPane(leftWidth);
    ImGui::SameLine();
    renderRightPane();

    ImGui::End();
}

void MainScreen::renderMenuBar() {
    const bool popupOpen = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
    if (!popupOpen && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_N)) {
        openNewPatron();
    }

    if (!ImGui::BeginMenuBar()) return;

    const bool patronSelected = m_view == View::Patrons && selectedPatron() != nullptr;
    const bool bookSelected = m_view == View::Books && selectedBook() != nullptr;

    if (ImGui::BeginMenu("File")) {
        if (ImGui::MenuItem("New Patron", "Ctrl+N")) {
            openNewPatron();
        }
        if (ImGui::MenuItem("Edit Patron", nullptr, false, patronSelected)) {
            openEditPatron();
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Exit", "Alt+F4")) {
            if (m_onExit) m_onExit();
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Book")) {
        if (ImGui::MenuItem("Get")) {
            refreshBooks();
            m_view = View::Books;
        }
        if (ImGui::MenuItem("Add")) {
            openAddBook();
        }
        if (ImGui::MenuItem("Find")) {
            openFindBook();
        }
        if (ImGui::MenuItem("Edit", nullptr, false, bookSelected)) {
            openEditBook();
        }
        if (ImGui::MenuItem("Remove", nullptr, false, bookSelected)) {
            openRemoveBook();
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("View")) {
        if (ImGui::MenuItem("Patrons", nullptr, m_view == View::Patrons)) {
            refreshPatrons();
            m_view = View::Patrons;
        }
        if (ImGui::MenuItem("Books", nullptr, m_view == View::Books)) {
            refreshBooks();
            m_view = View::Books;
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Reports")) {
        if (ImGui::MenuItem("Most Outstanding Fines")) {
            openMostFines();
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Help")) {
        if (ImGui::MenuItem("About")) {
            m_pendingPopup = Popup::About;
        }
        ImGui::EndMenu();
    }

    ImGui::EndMenuBar();
}

void MainScreen::renderPopups() {
    switch (m_pendingPopup) {
        case Popup::AddBook:    ImGui::OpenPopup("Add Book"); break;
        case Popup::EditBook:   ImGui::OpenPopup("Edit Book"); break;
        case Popup::RemoveBook: ImGui::OpenPopup("Remove Book"); break;
        case Popup::FindBook:   ImGui::OpenPopup("Find Book"); break;
        case Popup::NewPatron:  ImGui::OpenPopup("New Patron"); break;
        case Popup::EditPatron: ImGui::OpenPopup("Edit Patron"); break;
        case Popup::PayFine:    ImGui::OpenPopup("Pay Fine"); break;
        case Popup::AddFine:    ImGui::OpenPopup("Add Fine"); break;
        case Popup::MostFines:  ImGui::OpenPopup("Most Outstanding Fines"); break;
        case Popup::About:      ImGui::OpenPopup("About"); break;
        case Popup::None:       break;
    }
    m_pendingPopup = Popup::None;

    renderBookFormPopup();
    renderRemoveBookPopup();
    renderFindBookPopup();
    renderPatronFormPopup();
    renderFinePopup();
    renderMostFinesPopup();
    renderAboutPopup();
}

void MainScreen::renderBookFormPopup() {
    if (!beginCenteredModal(m_editingBook ? "Edit Book" : "Add Book")) return;

    ImGui::PushItemWidth(280.0f);
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    ImGui::InputText("Title", m_bookTitle, sizeof(m_bookTitle));
    ImGui::InputText("Author", m_bookAuthor, sizeof(m_bookAuthor));
    ImGui::InputText("ISBN", m_bookIsbn, sizeof(m_bookIsbn));
    ImGui::InputText("Call number", m_bookCallNumber, sizeof(m_bookCallNumber),
                     m_editingBook ? ImGuiInputTextFlags_ReadOnly : ImGuiInputTextFlags_None);
    ImGui::Combo("Genre", &m_bookGenre, kGenreNames, IM_ARRAYSIZE(kGenreNames));
    if (m_editingBook) {
        ImGui::Combo("Status", &m_bookStatus, kStatusNames, IM_ARRAYSIZE(kStatusNames));
    }
    ImGui::PopItemWidth();

    if (m_editingBook) {
        ImGui::TextDisabled("The call number identifies the book and can't be changed.");
    }

    formError(m_formError);
    ImGui::Spacing();

    if (ImGui::Button(m_editingBook ? "Save" : "Add", ImVec2(120, 0))) {
        const std::string title = trimmed(m_bookTitle);
        const std::string author = trimmed(m_bookAuthor);
        const std::string isbn = trimmed(m_bookIsbn);
        const std::string callNumber = trimmed(m_bookCallNumber);

        const auto sameCallNumber = [&callNumber](const std::shared_ptr<Book> &book) {
            return book && book->getCallNumber() == callNumber;
        };

        refreshBooks();
        const bool exists = std::any_of(m_books.begin(), m_books.end(), sameCallNumber);

        if (title.empty()) {
            m_formError = "Title is required.";
        } else if (callNumber.empty()) {
            m_formError = "Call number is required.";
        } else if (!m_editingBook && exists) {
            m_formError = "A book with that call number already exists.";
        } else if (m_editingBook && !exists) {
            m_formError = "This book no longer exists.";
        } else {
            auto book = std::make_shared<Book>(title, author, isbn, static_cast<GenreType>(m_bookGenre), callNumber, true);
            book->setAvailability(!m_editingBook || m_bookStatus == 0);
            m_library.addItem(book);
            refreshBooks();
            selectBook(callNumber);

            const Book *saved = selectedBook();
            if (saved && saved->getTitle() == title) {
                m_view = View::Books;
                ImGui::CloseCurrentPopup();
            } else {
                m_formError = "The book could not be saved.";
            }
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(120, 0))) {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void MainScreen::renderRemoveBookPopup() {
    if (!beginCenteredModal("Remove Book")) return;

    ImGui::Text("Remove \"%s\"?", m_removeTitle.c_str());
    ImGui::TextDisabled("Call number: %s", m_removeCallNumber.c_str());

    formError(m_formError);
    ImGui::Spacing();

    if (ImGui::Button("Remove", ImVec2(120, 0))) {
        if (m_library.removeItem(m_removeCallNumber)) {
            refreshBooks();
            ImGui::CloseCurrentPopup();
        } else {
            m_formError = "The book could not be removed.";
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(120, 0))) {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void MainScreen::renderFindBookPopup() {
    if (!beginCenteredModal("Find Book")) return;

    ImGui::PushItemWidth(280.0f);
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    const bool submitted = ImGui::InputText("Call number", m_findCallNumber, sizeof(m_findCallNumber),
                                            ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::PopItemWidth();

    formError(m_formError);
    ImGui::Spacing();

    if (ImGui::Button("Find", ImVec2(120, 0)) || submitted) {
        const std::string callNumber = trimmed(m_findCallNumber);
        if (callNumber.empty()) {
            m_formError = "Call number is required.";
        } else if (m_library.findBook(callNumber)) {
            m_search[0] = '\0';
            m_availableOnly = false;
            refreshBooks();
            selectBook(callNumber);
            m_view = View::Books;
            ImGui::CloseCurrentPopup();
        } else {
            m_formError = "No book found with that call number.";
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(120, 0))) {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void MainScreen::renderPatronFormPopup() {
    if (!beginCenteredModal(m_editingPatron ? "Edit Patron" : "New Patron")) return;

    ImGui::PushItemWidth(280.0f);
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    ImGui::InputText("Name", m_patronName, sizeof(m_patronName));
    ImGui::InputText("Email", m_patronEmail, sizeof(m_patronEmail));
    ImGui::Combo("Type", &m_patronType, kPatronTypeNames, IM_ARRAYSIZE(kPatronTypeNames));
    ImGui::PopItemWidth();

    formError(m_formError);
    ImGui::Spacing();

    if (ImGui::Button(m_editingPatron ? "Save" : "Create", ImVec2(120, 0))) {
        const std::string name = trimmed(m_patronName);
        const std::string email = trimmed(m_patronEmail);
        const PatronType type = kPatronTypes[m_patronType];

        if (name.empty()) {
            m_formError = "Name is required.";
        } else if (!email.empty() && email.find('@') == std::string::npos) {
            m_formError = "Email must contain @.";
        } else {
            refreshPatrons();

            bool saved = false;
            int patronId = 0;

            if (m_editingPatron) {
                patronId = m_editPatronId;
                selectPatron(patronId);
                const Patron *existing = selectedPatron();
                if (!existing) {
                    m_formError = "This patron no longer exists.";
                } else {
                    const int borrowLimit = existing->getType() == type
                                                ? existing->getBorrowLimit()
                                                : Patron::defaultBorrowLimit(type);
                    saved = m_library.updatePatron(Patron(patronId, name, email, type, borrowLimit, existing->getFinesOwed()));
                    if (!saved) m_formError = "The patron could not be saved.";
                }
            } else {
                patronId = 1;
                for (const Patron &patron : m_patrons) {
                    patronId = std::max(patronId, patron.getID() + 1);
                }
                saved = m_library.addPatron(Patron(patronId, name, email, type));
                if (!saved) m_formError = "The patron could not be saved.";
            }

            if (saved) {
                refreshPatrons();
                selectPatron(patronId);
                m_view = View::Patrons;
                ImGui::CloseCurrentPopup();
            }
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(120, 0))) {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void MainScreen::renderFinePopup() {
    if (!beginCenteredModal(m_payingFine ? "Pay Fine" : "Add Fine")) return;

    const Patron *patron = selectedPatron();
    const double owed = patron ? patron->getFinesOwed() : 0.0;

    if (patron) {
        ImGui::Text("%s", patron->getName().c_str());
        ImGui::TextDisabled("Currently owes %s", money(owed).c_str());
    }

    ImGui::PushItemWidth(200.0f);
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    ImGui::InputDouble("Amount ($)", &m_fineAmount, 1.0, 5.0, "%.2f");
    ImGui::PopItemWidth();

    if (m_payingFine && ImGui::SmallButton("Pay full balance")) {
        m_fineAmount = owed;
    }

    formError(m_formError);
    ImGui::Spacing();

    if (ImGui::Button(m_payingFine ? "Pay" : "Add", ImVec2(120, 0))) {
        if (!patron || patron->getID() != m_editPatronId) {
            m_formError = "This patron is no longer selected.";
        } else if (m_fineAmount < kMoneyEpsilon) {
            m_formError = "Enter an amount greater than $0.00.";
        } else if (m_payingFine && m_fineAmount > owed + kMoneyEpsilon) {
            m_formError = "That is more than the patron owes.";
        } else {
            Patron updated = *patron;
            if (m_payingFine) {
                updated.payFine(m_fineAmount);
            } else {
                updated.addFine(m_fineAmount);
            }

            if (m_library.updatePatron(updated)) {
                const int patronId = updated.getID();
                refreshPatrons();
                selectPatron(patronId);
                ImGui::CloseCurrentPopup();
            } else {
                m_formError = "The fine could not be saved.";
            }
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(120, 0))) {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void MainScreen::renderMostFinesPopup() {
    if (!beginCenteredModal("Most Outstanding Fines")) return;

    const bool owesFines = m_mostFines && m_mostFines->getFinesOwed() >= kMoneyEpsilon;

    if (owesFines) {
        if (beginDetailTable("MostFinesTable")) {
            detailRow("Patron", m_mostFines->getName());
            detailRow("Email", m_mostFines->getEmail());
            detailRow("Type", kPatronTypeNames[patronTypeIndex(m_mostFines->getType())]);
            detailRow("Fines owed", money(m_mostFines->getFinesOwed()));
            ImGui::EndTable();
        }
    } else {
        ImGui::TextUnformatted("No patron currently owes fines.");
    }

    ImGui::Spacing();

    if (owesFines && ImGui::Button("Show Patron", ImVec2(120, 0))) {
        refreshPatrons();
        selectPatron(m_mostFines->getID());
        m_view = View::Patrons;
        ImGui::CloseCurrentPopup();
    }
    if (owesFines) ImGui::SameLine();
    if (ImGui::Button("Close", ImVec2(120, 0))) {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void MainScreen::renderAboutPopup() {
    if (!beginCenteredModal("About")) return;

    ImGui::TextUnformatted("Helmke Library Management System");
    ImGui::TextDisabled("Built with Dear ImGui %s, GLFW and SQLite", IMGUI_VERSION);
    ImGui::Spacing();

    if (ImGui::Button("Close", ImVec2(120, 0))) {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void MainScreen::renderLeftPane(const float width) {
    ImGui::BeginChild("LeftPane", ImVec2(width, 0), ImGuiChildFlags_Borders);

    if (m_view == View::Books) {
        renderBookSearch();
        ImGui::BeginChild("BookList");
        renderBookList();
        ImGui::EndChild();
    } else {
        renderPatronList();
    }

    ImGui::EndChild();
}

void MainScreen::renderBookSearch() {
    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    const float fieldWidth = 130.0f;

    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - fieldWidth - spacing);
    ImGui::InputTextWithHint("##search", "Search books", m_search, sizeof(m_search));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(fieldWidth);
    ImGui::Combo("##searchField", &m_searchField, kSearchFieldNames, IM_ARRAYSIZE(kSearchFieldNames));
    ImGui::Checkbox("Available only", &m_availableOnly);
    ImGui::Separator();
}

void MainScreen::renderBookList() {
    if (m_books.empty()) {
        ImGui::TextDisabled("No books yet");
        return;
    }

    const Book *selected = selectedBook();
    if (selected && !bookMatchesSearch(*selected)) {
        m_selectedBook = -1;
    }

    int shown = 0;
    for (int i = 0; i < static_cast<int>(m_books.size()); ++i) {
        const auto &book = m_books[i];
        if (!book || !bookMatchesSearch(*book)) continue;
        ++shown;

        std::string subtitle = book->getAuthor();
        if (!book->getAvailability()) {
            subtitle += subtitle.empty() ? "Checked out" : " - Checked out";
        }

        ImGui::PushID(i);
        if (listEntry(book->getTitle(), subtitle, m_selectedBook == i)) {
            m_selectedBook = i;
        }
        ImGui::PopID();
    }

    if (shown == 0) {
        ImGui::TextDisabled("No books match your search");
    }
}

void MainScreen::renderPatronList() {
    if (m_patrons.empty()) {
        ImGui::TextDisabled("No patrons yet");
    }

    for (int i = 0; i < static_cast<int>(m_patrons.size()); ++i) {
        const Patron &patron = m_patrons[i];
        const std::string type = Patron::typeToString(patron.getType());
        const std::string subtitle = patron.getEmail().empty() ? type : patron.getEmail() + " - " + type;

        ImGui::PushID(i);
        if (listEntry(patron.getName(), subtitle, m_selectedPatron == i)) {
            m_selectedPatron = i;
        }
        ImGui::PopID();
    }
}

void MainScreen::renderRightPane() {
    ImGui::BeginChild("RightPane", ImVec2(0, 0), ImGuiChildFlags_Borders);

    if (m_view == View::Books) {
        if (const Book *book = selectedBook()) {
            renderBookDetails(*book);
        } else {
            ImGui::TextDisabled("Select a book to see its details");
        }
    } else {
        if (const Patron *patron = selectedPatron()) {
            renderPatronDetails(*patron);
        } else {
            ImGui::TextDisabled("Select a patron to see their details");
        }
    }

    ImGui::EndChild();
}

void MainScreen::renderBookDetails(const Book &book) {
    detailHeader(book.getTitle(), book.getAuthor());

    if (beginDetailTable("BookDetails")) {
        detailRow("Call number", book.getCallNumber());
        detailRow("ISBN", book.getIsbn());
        detailRow("Genre", genreName(book.getGenre()));
        detailRow("Status", book.getAvailability() ? "Available" : "Checked out");
        ImGui::EndTable();
    }

    ImGui::Spacing();
    if (ImGui::Button("Edit Book")) {
        openEditBook();
    }
    ImGui::SameLine();
    if (ImGui::Button("Remove Book")) {
        openRemoveBook();
    }
}

void MainScreen::renderPatronDetails(const Patron &patron) {
    detailHeader(patron.getName(), patron.getEmail());

    const bool blocked = patron.isBlockedForFines();
    const bool owes = patron.getFinesOwed() >= kMoneyEpsilon;

    if (beginDetailTable("PatronDetails")) {
        detailRow("Patron ID", std::to_string(patron.getID()));
        detailRow("Type", kPatronTypeNames[patronTypeIndex(patron.getType())]);
        detailRow("Borrow limit", std::to_string(patron.getBorrowLimit()) + " items");
        detailRow("Fines owed", money(patron.getFinesOwed()));

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextDisabled("Standing");
        ImGui::TableNextColumn();
        if (blocked) {
            ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "Blocked from borrowing (fines)");
        } else {
            ImGui::TextUnformatted("Good standing");
        }

        ImGui::EndTable();
    }

    ImGui::Spacing();
    if (ImGui::Button("Edit Patron")) {
        openEditPatron();
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(!owes);
    if (ImGui::Button("Pay Fine")) {
        openFine(true);
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Add Fine")) {
        openFine(false);
    }
}
