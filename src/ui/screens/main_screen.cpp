#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string>

#include "ui/screens/main_screen.h"
#include "ui/theme.h"

#include "imgui.h"

#include "Library.h"
#include "LibraryItem.h"

namespace {
    const char *const kGenreNames[] = {"Nonfiction", "Fiction", "Fantasy", "Mystery", "Romance"};
    const char *const kPatronFilterNames[] = {"All", "Has Fines", "No Fines"};
    const char *const kMonthNames[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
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

    std::string displayDate(const std::string &isoDate) {
        int year = 0;
        int month = 0;
        int day = 0;
        if (std::sscanf(isoDate.c_str(), "%d-%d-%d", &year, &month, &day) != 3 || month < 1 || month > 12) {
            return isoDate;
        }
        char text[32];
        std::snprintf(text, sizeof(text), "%s %d, %d", kMonthNames[month - 1], day, year);
        return text;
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
        ImFont *bold = theme::boldFont();
        ImFont *body = theme::bodyFont();
        const float lineHeight = ImGui::GetTextLineHeight();
        const float padX = style.FramePadding.x;
        const float padY = style.FramePadding.y + 1.0f;
        const float entryHeight = lineHeight * 2.0f + padY * 2.0f;

        ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0, 0, 0, 0));
        const bool clicked = ImGui::Selectable("##entry", selected, ImGuiSelectableFlags_None, ImVec2(0, entryHeight));
        const bool hovered = ImGui::IsItemHovered();
        const bool held = ImGui::IsItemActive();
        ImGui::PopStyleColor(3);

        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        ImDrawList *drawList = ImGui::GetWindowDrawList();

        if (selected) {
            drawList->AddRectFilled(min, max, ImGui::GetColorU32(theme::selection()), style.FrameRounding);
        } else if (held) {
            drawList->AddRectFilled(min, max, ImGui::GetColorU32(ImVec4(1, 1, 1, 0.10f)), style.FrameRounding);
        } else if (hovered) {
            drawList->AddRectFilled(min, max, ImGui::GetColorU32(ImVec4(1, 1, 1, 0.05f)), style.FrameRounding);
        }

        const ImU32 titleColor = selected ? IM_COL32_WHITE : ImGui::GetColorU32(ImGuiCol_Text);
        const ImU32 subtitleColor = selected ? ImGui::GetColorU32(ImVec4(1, 1, 1, 0.75f))
                                             : ImGui::GetColorU32(ImGuiCol_TextDisabled);
        const ImVec4 clip(min.x, min.y, max.x - padX, max.y);
        const float textX = min.x + padX;
        const float textY = min.y + padY;

        const float fontSize = ImGui::GetFontSize();
        drawList->AddText(bold, fontSize, ImVec2(textX, textY), titleColor,
                          title.c_str(), nullptr, 0.0f, &clip);
        drawList->AddText(body, fontSize, ImVec2(textX, textY + lineHeight), subtitleColor,
                          subtitle.c_str(), nullptr, 0.0f, &clip);

        return clicked;
    }

    bool beginCenteredModal(const char *name) {
        const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        return ImGui::BeginPopupModal(name, nullptr, ImGuiWindowFlags_AlwaysAutoResize);
    }

    void detailHeader(const std::string &title, const std::string &subtitle) {
        ImGui::PushFont(theme::titleFont());
        ImGui::TextWrapped("%s", title.c_str());
        ImGui::PopFont();
        if (!subtitle.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, theme::secondaryText());
            ImGui::TextWrapped("%s", subtitle.c_str());
            ImGui::PopStyleColor();
        }
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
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

    void detailRowColored(const char *label, const std::string &value, const ImVec4 &color) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextDisabled("%s", label);
        ImGui::TableNextColumn();
        ImGui::TextColored(color, "%s", value.c_str());
    }

    void formError(const std::string &message) {
        if (message.empty()) return;
        ImGui::TextColored(theme::danger(), "%s", message.c_str());
    }

    enum class DialogAction { None, Primary, Cancel };
    enum class DialogStyle { Default, Destructive };

    DialogAction dialogButtons(const char *primary, const char *cancel = "Cancel",
                               const DialogStyle style = DialogStyle::Default, const bool primaryEnabled = true) {
        const ImGuiStyle &imguiStyle = ImGui::GetStyle();
        const float width = ImGui::CalcTextSize("Cancel").x + imguiStyle.FramePadding.x * 6.0f;
        const float primaryWidth = std::max(width, ImGui::CalcTextSize(primary).x + imguiStyle.FramePadding.x * 4.0f);
        const float cancelWidth = cancel ? std::max(width, ImGui::CalcTextSize(cancel).x + imguiStyle.FramePadding.x * 4.0f) : 0.0f;
        const float total = primaryWidth + (cancel ? cancelWidth + imguiStyle.ItemSpacing.x : 0.0f);

        ImGui::Spacing();
        const float available = ImGui::GetContentRegionAvail().x;
        if (available > total) {
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + available - total);
        }

        const bool focused = ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows);
        DialogAction action = DialogAction::None;

        if (cancel) {
            if (ImGui::Button(cancel, ImVec2(cancelWidth, 0))) action = DialogAction::Cancel;
            ImGui::SameLine();
        }

        ImGui::BeginDisabled(!primaryEnabled);
        const bool pressed = style == DialogStyle::Destructive
                                 ? theme::dangerButton(primary, ImVec2(primaryWidth, 0))
                                 : theme::primaryButton(primary, ImVec2(primaryWidth, 0));
        ImGui::EndDisabled();
        if (pressed) action = DialogAction::Primary;

        if (focused && action == DialogAction::None) {
            if (primaryEnabled && (ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false))) {
                action = DialogAction::Primary;
            } else if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
                action = cancel ? DialogAction::Cancel : DialogAction::Primary;
            }
        }

        return action;
    }
}

MainScreen::MainScreen(Library& library, std::function<void()> onExit) 
    : m_library(library), m_onExit(std::move(onExit)) {}

void MainScreen::onShow() {
    refreshBooks();
    refreshPatrons();
    refreshLoans();
}

void MainScreen::refreshBooks() {
    m_books = m_library.getBooks();
    m_bookIndex.clear();
    for (int i = 0; i < static_cast<int>(m_books.size()); ++i) {
        if (m_books[i]) m_bookIndex[m_books[i]->getCallNumber()] = i;
    }
    m_selectedBook = -1;
}

void MainScreen::refreshPatrons() {
    m_patrons = m_library.getPatrons();
    m_selectedPatron = -1;
}

void MainScreen::refreshLoans() {
    m_loans = m_library.getOpenLoans();
    m_loanIndex.clear();
    m_loanCounts.clear();
    for (int i = 0; i < static_cast<int>(m_loans.size()); ++i) {
        m_loanIndex[m_loans[i].callNumber] = i;
        ++m_loanCounts[m_loans[i].patronID];
    }
}

const LoanRecord *MainScreen::loanFor(const std::string &callNumber) const {
    const auto found = m_loanIndex.find(callNumber);
    return found == m_loanIndex.end() ? nullptr : &m_loans[found->second];
}

int MainScreen::loanCount(const int patronId) const {
    const auto found = m_loanCounts.find(patronId);
    return found == m_loanCounts.end() ? 0 : found->second;
}

const Patron *MainScreen::patronById(const int patronId) const {
    for (const Patron &patron : m_patrons) {
        if (patron.getID() == patronId) return &patron;
    }
    return nullptr;
}

bool MainScreen::patronMatchesFilter(const Patron &patron) const {
    const bool owes = patron.getFinesOwed() >= kMoneyEpsilon;
    switch (static_cast<PatronFilter>(m_patronFilter)) {
        case PatronFilter::HasFines: return owes;
        case PatronFilter::NoFines:  return !owes;
        case PatronFilter::All:      break;
    }
    return true;
}

void MainScreen::returnBook(const std::string &callNumber) {
    const Patron *patron = m_view == View::Patrons ? selectedPatron() : nullptr;
    const int patronId = patron ? patron->getID() : -1;

    m_library.returnItem(callNumber);
    refreshBooks();
    refreshPatrons();
    refreshLoans();

    if (m_view == View::Patrons) {
        selectPatron(patronId);
    } else {
        selectBook(callNumber);
    }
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
    if (!book || !book->getAvailability()) return;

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

void MainScreen::openCheckOut() {
    const Book *book = selectedBook();
    if (!book || !book->getAvailability()) return;

    m_checkoutCallNumber = book->getCallNumber();
    m_checkoutTitle = book->getTitle();
    m_checkoutSearch[0] = '\0';
    m_checkoutPatronId = -1;
    m_formError.clear();
    refreshPatrons();
    refreshLoans();
    m_pendingPopup = Popup::CheckOut;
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
    m_today = Library::today();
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

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("MainScreen", nullptr, flags);
    ImGui::PopStyleVar(2);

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
    const bool bookAvailable = bookSelected && selectedBook()->getAvailability();

    if (theme::beginMenu("File")) {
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

    if (theme::beginMenu("Book")) {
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
        ImGui::Separator();
        if (ImGui::MenuItem("Check Out\xE2\x80\xA6", nullptr, false, bookAvailable)) {
            openCheckOut();
        }
        if (ImGui::MenuItem("Return", nullptr, false, bookSelected && !bookAvailable)) {
            const std::string callNumber = selectedBook()->getCallNumber();
            returnBook(callNumber);
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Edit", nullptr, false, bookSelected)) {
            openEditBook();
        }
        if (ImGui::MenuItem("Remove", nullptr, false, bookAvailable)) {
            openRemoveBook();
        }
        ImGui::EndMenu();
    }

    if (theme::beginMenu("View")) {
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

    if (theme::beginMenu("Reports")) {
        if (ImGui::MenuItem("Most Outstanding Fines")) {
            openMostFines();
        }
        ImGui::EndMenu();
    }

    if (theme::beginMenu("Help")) {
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
        case Popup::CheckOut:   ImGui::OpenPopup("Check Out Book"); break;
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
    renderCheckOutPopup();
    renderPatronFormPopup();
    renderFinePopup();
    renderMostFinesPopup();
    renderAboutPopup();
}

void MainScreen::renderBookFormPopup() {
    if (!beginCenteredModal(m_editingBook ? "Edit Book" : "Add Book")) return;

    ImGui::PushItemWidth(theme::scaled(280.0f));
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    theme::formLabel("Title");
    ImGui::InputText("##Title", m_bookTitle, sizeof(m_bookTitle));
    theme::formLabel("Author");
    ImGui::InputText("##Author", m_bookAuthor, sizeof(m_bookAuthor));
    theme::formLabel("ISBN");
    ImGui::InputText("##ISBN", m_bookIsbn, sizeof(m_bookIsbn));
    theme::formLabel("Call number");
    ImGui::InputText("##Call number", m_bookCallNumber, sizeof(m_bookCallNumber),
                     m_editingBook ? ImGuiInputTextFlags_ReadOnly : ImGuiInputTextFlags_None);
    theme::formLabel("Genre");
    theme::combo("##Genre", &m_bookGenre, kGenreNames, IM_ARRAYSIZE(kGenreNames));
    ImGui::PopItemWidth();

    if (m_editingBook) {
        ImGui::TextDisabled("The call number identifies the book and can't be changed.");
    }

    formError(m_formError);
    ImGui::Spacing();

    const DialogAction action = dialogButtons(m_editingBook ? "Save" : "Add");
    if (action == DialogAction::Primary) {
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
    } else if (action == DialogAction::Cancel) {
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

    const DialogAction action = dialogButtons("Remove", "Cancel", DialogStyle::Destructive);
    if (action == DialogAction::Primary) {
        if (m_library.removeItem(m_removeCallNumber)) {
            refreshBooks();
            ImGui::CloseCurrentPopup();
        } else {
            m_formError = "The book could not be removed.";
        }
    } else if (action == DialogAction::Cancel) {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void MainScreen::renderFindBookPopup() {
    if (!beginCenteredModal("Find Book")) return;

    ImGui::PushItemWidth(theme::scaled(280.0f));
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    theme::formLabel("Call number");
    const bool submitted = ImGui::InputText("##Call number", m_findCallNumber, sizeof(m_findCallNumber),
                                            ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::PopItemWidth();

    formError(m_formError);
    ImGui::Spacing();

    const DialogAction action = dialogButtons("Find");
    if (action == DialogAction::Primary || submitted) {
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
    } else if (action == DialogAction::Cancel) {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void MainScreen::renderCheckOutPopup() {
    if (!beginCenteredModal("Check Out Book")) return;

    const float width = theme::scaled(440.0f);

    ImGui::PushFont(theme::boldFont());
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
    ImGui::TextWrapped("%s", m_checkoutTitle.c_str());
    ImGui::PopTextWrapPos();
    ImGui::PopFont();
    ImGui::TextDisabled("Call number %s", m_checkoutCallNumber.c_str());
    ImGui::Spacing();

    ImGui::SetNextItemWidth(width);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, ImGui::GetFrameHeight() * 0.5f);
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    ImGui::InputTextWithHint("##patronSearch", "Search patrons by name or email", m_checkoutSearch, sizeof(m_checkoutSearch));
    ImGui::PopStyleVar();

    const std::string query = lowercase(trimmed(m_checkoutSearch));
    bool confirmed = false;

    theme::beginListPanel("CheckOutPatrons", ImVec2(width, theme::scaled(280.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ImGui::GetStyle().ItemSpacing.x, ImGui::GetStyle().ItemSpacing.y * 0.25f));
    int shown = 0;
    for (int i = 0; i < static_cast<int>(m_patrons.size()); ++i) {
        const Patron &patron = m_patrons[i];
        if (!query.empty() && !containsIgnoreCase(patron.getName(), query) && !containsIgnoreCase(patron.getEmail(), query)) {
            continue;
        }
        ++shown;

        const int borrowed = loanCount(patron.getID());
        const std::string type = kPatronTypeNames[patronTypeIndex(patron.getType())];
        std::string subtitle;
        bool eligible = true;
        if (patron.isBlockedForFines()) {
            subtitle = type + " \xC2\xB7 Blocked, owes " + money(patron.getFinesOwed());
            eligible = false;
        } else if (borrowed >= patron.getBorrowLimit()) {
            subtitle = type + " \xC2\xB7 At limit, " + std::to_string(borrowed) + " of " + std::to_string(patron.getBorrowLimit());
            eligible = false;
        } else {
            subtitle = type + " \xC2\xB7 " + std::to_string(borrowed) + " of " + std::to_string(patron.getBorrowLimit()) + " borrowed";
        }
        if (!eligible && m_checkoutPatronId == patron.getID()) m_checkoutPatronId = -1;

        ImGui::PushID(i);
        ImGui::BeginDisabled(!eligible);
        if (listEntry(patron.getName(), subtitle, m_checkoutPatronId == patron.getID())) {
            m_checkoutPatronId = patron.getID();
            m_formError.clear();
        }
        if (eligible && ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
            confirmed = true;
        }
        ImGui::EndDisabled();
        ImGui::PopID();
    }
    ImGui::PopStyleVar();
    if (shown == 0) {
        theme::centeredHint(m_patrons.empty() ? "No patrons yet" : "No patrons match your search");
    }
    theme::endListPanel();

    const Patron *borrower = m_checkoutPatronId >= 0 ? patronById(m_checkoutPatronId) : nullptr;
    ImGui::Spacing();
    if (borrower) {
        const std::string due = Library::dueDateFor(borrower->getType(), m_today);
        ImGui::Text("Due %s", displayDate(due).c_str());
        ImGui::SameLine();
        ImGui::TextDisabled("%d-day loan for %s", Library::loanDays(borrower->getType()),
                            lowercase(kPatronTypeNames[patronTypeIndex(borrower->getType())]).c_str());
    } else {
        ImGui::TextDisabled("Choose who is borrowing this book.");
    }

    formError(m_formError);

    const DialogAction action = dialogButtons("Check Out", "Cancel", DialogStyle::Default, borrower != nullptr);
    if (borrower && (action == DialogAction::Primary || confirmed)) {
        const std::string callNumber = m_checkoutCallNumber;
        std::string error;
        if (m_library.checkOut(callNumber, m_checkoutPatronId, error)) {
            refreshBooks();
            refreshPatrons();
            refreshLoans();
            m_view = View::Books;
            selectBook(callNumber);
            ImGui::CloseCurrentPopup();
        } else {
            m_formError = error;
            refreshPatrons();
            refreshLoans();
        }
    } else if (action == DialogAction::Cancel) {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void MainScreen::renderPatronFormPopup() {
    if (!beginCenteredModal(m_editingPatron ? "Edit Patron" : "New Patron")) return;

    ImGui::PushItemWidth(theme::scaled(280.0f));
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    theme::formLabel("Name");
    ImGui::InputText("##Name", m_patronName, sizeof(m_patronName));
    theme::formLabel("Email");
    ImGui::InputText("##Email", m_patronEmail, sizeof(m_patronEmail));
    theme::formLabel("Type");
    theme::combo("##Type", &m_patronType, kPatronTypeNames, IM_ARRAYSIZE(kPatronTypeNames));
    ImGui::PopItemWidth();

    formError(m_formError);
    ImGui::Spacing();

    const DialogAction action = dialogButtons(m_editingPatron ? "Save" : "Create");
    if (action == DialogAction::Primary) {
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
    } else if (action == DialogAction::Cancel) {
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

    ImGui::PushItemWidth(theme::scaled(200.0f));
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    theme::formLabel("Amount ($)");
    ImGui::InputDouble("##Amount ($)", &m_fineAmount, 1.0, 5.0, "%.2f");
    ImGui::PopItemWidth();

    if (m_payingFine && ImGui::SmallButton("Pay full balance")) {
        m_fineAmount = owed;
    }

    formError(m_formError);
    ImGui::Spacing();

    const DialogAction action = dialogButtons(m_payingFine ? "Pay" : "Add");
    if (action == DialogAction::Primary) {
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
    } else if (action == DialogAction::Cancel) {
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

    const DialogAction action = owesFines ? dialogButtons("Show Patron", "Close") : dialogButtons("Close", nullptr);
    if (owesFines && action == DialogAction::Primary) {
        refreshPatrons();
        selectPatron(m_mostFines->getID());
        m_view = View::Patrons;
        ImGui::CloseCurrentPopup();
    } else if (action != DialogAction::None) {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void MainScreen::renderAboutPopup() {
    if (!beginCenteredModal("About")) return;

    ImGui::TextUnformatted("Helmke Library Management System");
    ImGui::TextDisabled("Built with Dear ImGui %s, GLFW and SQLite", IMGUI_VERSION);
    ImGui::Spacing();

    if (dialogButtons("Close", nullptr) != DialogAction::None) {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void MainScreen::renderLeftPane(const float width) {
    ImGui::BeginChild("LeftPane", ImVec2(width, 0), ImGuiChildFlags_Borders);

    if (m_view == View::Books) {
        renderBookSearch();
        theme::beginListPanel("BookList");
        renderBookList();
        theme::endListPanel();
    } else {
        renderPatronFilter();
        theme::beginListPanel("PatronList");
        renderPatronList();
        theme::endListPanel();
    }

    ImGui::EndChild();
}

void MainScreen::renderBookSearch() {
    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    const float fieldWidth = std::max(theme::scaled(130.0f),
                                      ImGui::CalcTextSize("Call number").x + ImGui::GetFrameHeight() +
                                          ImGui::GetStyle().FramePadding.x * 3.0f);

    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - fieldWidth - spacing);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, ImGui::GetFrameHeight() * 0.5f);
    ImGui::InputTextWithHint("##search", "Search books", m_search, sizeof(m_search));
    ImGui::PopStyleVar();
    ImGui::SameLine();
    ImGui::SetNextItemWidth(fieldWidth);
    theme::combo("##searchField", &m_searchField, kSearchFieldNames, IM_ARRAYSIZE(kSearchFieldNames));
    theme::checkbox("Available only", &m_availableOnly);
    ImGui::Separator();
}

void MainScreen::renderBookList() {
    if (m_books.empty()) {
        theme::centeredHint("No books yet");
        return;
    }

    const Book *selected = selectedBook();
    if (selected && !bookMatchesSearch(*selected)) {
        m_selectedBook = -1;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ImGui::GetStyle().ItemSpacing.x, ImGui::GetStyle().ItemSpacing.y * 0.25f));
    int shown = 0;
    for (int i = 0; i < static_cast<int>(m_books.size()); ++i) {
        const auto &book = m_books[i];
        if (!book || !bookMatchesSearch(*book)) continue;
        ++shown;

        std::string subtitle = book->getAuthor();
        if (!book->getAvailability()) {
            subtitle += subtitle.empty() ? "Checked out" : " \xC2\xB7 Checked out";
        }

        ImGui::PushID(i);
        if (listEntry(book->getTitle(), subtitle, m_selectedBook == i)) {
            m_selectedBook = i;
        }
        ImGui::PopID();
    }
    ImGui::PopStyleVar();

    if (shown == 0) {
        theme::centeredHint("No books match your search");
    }
}

void MainScreen::renderPatronFilter() {
    theme::segmented("##patronFilter", &m_patronFilter, kPatronFilterNames, IM_ARRAYSIZE(kPatronFilterNames));

    int count = 0;
    for (const Patron &patron : m_patrons) {
        if (patronMatchesFilter(patron)) ++count;
    }
    const std::string label = std::to_string(count) + (count == 1 ? " patron" : " patrons");
    const float labelWidth = ImGui::CalcTextSize(label.c_str()).x;
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    const float available = ImGui::GetContentRegionAvail().x;
    if (available > labelWidth) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + available - labelWidth);
    ImGui::TextDisabled("%s", label.c_str());
    ImGui::Separator();
}

void MainScreen::renderPatronList() {
    if (m_patrons.empty()) {
        theme::centeredHint("No patrons yet");
        return;
    }

    const Patron *selected = selectedPatron();
    if (selected && !patronMatchesFilter(*selected)) {
        m_selectedPatron = -1;
    }

    std::vector<int> order;
    order.reserve(m_patrons.size());
    for (int i = 0; i < static_cast<int>(m_patrons.size()); ++i) {
        if (patronMatchesFilter(m_patrons[i])) order.push_back(i);
    }
    if (static_cast<PatronFilter>(m_patronFilter) == PatronFilter::HasFines) {
        std::stable_sort(order.begin(), order.end(), [this](const int a, const int b) {
            return m_patrons[a].getFinesOwed() > m_patrons[b].getFinesOwed();
        });
    }

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ImGui::GetStyle().ItemSpacing.x, ImGui::GetStyle().ItemSpacing.y * 0.25f));
    for (const int i : order) {
        const Patron &patron = m_patrons[i];
        const std::string type = kPatronTypeNames[patronTypeIndex(patron.getType())];
        std::string subtitle = patron.getEmail().empty() ? type : patron.getEmail() + " \xC2\xB7 " + type;
        if (patron.getFinesOwed() >= kMoneyEpsilon) {
            subtitle += " \xC2\xB7 owes " + money(patron.getFinesOwed());
        }

        ImGui::PushID(i);
        if (listEntry(patron.getName(), subtitle, m_selectedPatron == i)) {
            m_selectedPatron = i;
        }
        ImGui::PopID();
    }
    ImGui::PopStyleVar();

    if (order.empty()) {
        theme::centeredHint(static_cast<PatronFilter>(m_patronFilter) == PatronFilter::HasFines
                                ? "No patrons owe fines"
                                : "Every patron owes fines");
    }
}

void MainScreen::renderRightPane() {
    ImGui::BeginChild("RightPane", ImVec2(0, 0), ImGuiChildFlags_Borders);

    if (m_view == View::Books) {
        if (const Book *book = selectedBook()) {
            renderBookDetails(*book);
        } else {
            theme::centeredHint("Select a book to see its details");
        }
    } else {
        if (const Patron *patron = selectedPatron()) {
            renderPatronDetails(*patron);
        } else {
            theme::centeredHint("Select a patron to see their details");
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
        detailRowColored("Status", book.getAvailability() ? "Available" : "Checked out",
                         book.getAvailability() ? theme::success() : theme::warning());

        if (const LoanRecord *loan = loanFor(book.getCallNumber())) {
            const Patron *borrower = patronById(loan->patronID);
            const bool overdue = loan->dueDate < m_today;
            detailRow("Borrower", borrower ? borrower->getName() : "Patron #" + std::to_string(loan->patronID));
            detailRow("Checked out", displayDate(loan->checkoutDate));
            detailRowColored("Due", displayDate(loan->dueDate) + (overdue ? " (overdue)" : ""),
                             overdue ? theme::danger() : ImGui::GetStyleColorVec4(ImGuiCol_Text));
        }
        ImGui::EndTable();
    }

    ImGui::Spacing();
    if (book.getAvailability()) {
        if (theme::primaryButton("Check Out\xE2\x80\xA6")) {
            openCheckOut();
        }
    } else if (ImGui::Button("Return Book")) {
        const std::string callNumber = book.getCallNumber();
        returnBook(callNumber);
        return;
    }
    ImGui::SameLine();
    if (ImGui::Button("Edit Book")) {
        openEditBook();
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(!book.getAvailability());
    if (theme::dangerButton("Remove Book")) {
        openRemoveBook();
    }
    ImGui::EndDisabled();
    if (!book.getAvailability() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
        ImGui::SetTooltip("Return the book before removing it.");
    }
}

void MainScreen::renderPatronDetails(const Patron &patron) {
    detailHeader(patron.getName(), patron.getEmail());

    const bool blocked = patron.isBlockedForFines();
    const bool owes = patron.getFinesOwed() >= kMoneyEpsilon;

    if (beginDetailTable("PatronDetails")) {
        detailRow("Patron ID", std::to_string(patron.getID()));
        detailRow("Type", kPatronTypeNames[patronTypeIndex(patron.getType())]);
        const int borrowed = loanCount(patron.getID());
        detailRowColored("Borrowed", std::to_string(borrowed) + " of " + std::to_string(patron.getBorrowLimit()) + " items",
                         borrowed >= patron.getBorrowLimit() ? theme::warning() : ImGui::GetStyleColorVec4(ImGuiCol_Text));
        detailRow("Fines owed", money(patron.getFinesOwed()));

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextDisabled("Standing");
        ImGui::TableNextColumn();
        if (blocked) {
            ImGui::TextColored(theme::danger(), "Blocked from borrowing (fines)");
        } else {
            ImGui::TextColored(theme::success(), "Good standing");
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

    renderPatronLoans(patron);
}

void MainScreen::renderPatronLoans(const Patron &patron) {
    ImGui::Spacing();
    ImGui::Spacing();
    ImGui::PushFont(theme::boldFont());
    ImGui::TextUnformatted("Checked Out");
    ImGui::PopFont();
    ImGui::Separator();
    ImGui::Spacing();

    if (loanCount(patron.getID()) == 0) {
        ImGui::TextDisabled("No books checked out.");
        return;
    }

    std::string returning;
    if (ImGui::BeginTable("PatronLoans", 3, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_PadOuterX)) {
        ImGui::TableSetupColumn("Book", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Due", ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed);

        for (int i = 0; i < static_cast<int>(m_loans.size()); ++i) {
            const LoanRecord &loan = m_loans[i];
            if (loan.patronID != patron.getID()) continue;

            const auto found = m_bookIndex.find(loan.callNumber);
            const Book *book = found == m_bookIndex.end() ? nullptr : m_books[found->second].get();
            const bool overdue = loan.dueDate < m_today;

            ImGui::PushID(i);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::PushFont(theme::boldFont());
            ImGui::TextUnformatted(book ? book->getTitle().c_str() : loan.callNumber.c_str());
            ImGui::PopFont();
            ImGui::TextDisabled("%s", book ? book->getAuthor().c_str() : "Removed from the catalog");

            ImGui::TableNextColumn();
            if (overdue) {
                ImGui::TextColored(theme::danger(), "Overdue");
            } else {
                ImGui::TextUnformatted("Due");
            }
            ImGui::TextDisabled("%s", displayDate(loan.dueDate).c_str());

            ImGui::TableNextColumn();
            if (ImGui::Button("Return")) {
                returning = loan.callNumber;
            }
            ImGui::PopID();
        }
        ImGui::EndTable();
    }

    if (!returning.empty()) {
        returnBook(returning);
    }
}
