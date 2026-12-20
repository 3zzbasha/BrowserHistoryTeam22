// Owner: Member 2 (Ezz) - Shared console menu
#include "BrowserHistory.h"
#include <iostream>

static bool readLine(const string& prompt, string& value) {
    cout << prompt;
    return static_cast<bool>(getline(cin, value));
}

static bool readChoice(const char* prompt, string& value) {
    if (!readLine(prompt, value)) return false;
    const char* spaces = " \t\r\n\f\v";
    value.erase(0, value.find_first_not_of(spaces));
    if (!value.empty()) value.erase(value.find_last_not_of(spaces) + 1);
    return true;
}

static void visitPage(HistoryList& history) {
    string url, title;
    if (!readLine("URL: ", url)) return;
    if (url.find_first_not_of(" \t\r\n\f\v") == string::npos) {
        cout << "Visit canceled. A URL is required.\n";
        return;
    }
    if (!readLine("Title (Enter to use URL): ", title)) return;
    if (title.find_first_not_of(" \t\r\n\f\v") == string::npos) title = url;
    if (history.isRepeatedVisit(url)) cout << "Repeated URL saved as a new visit.\n";
    history.visit(url, title);
}

static void findPage(HistoryList& history) {
    string mode, query;
    if (!readChoice("1 = exact URL, 2 = title keyword: ", mode)) return;
    if (mode != "1" && mode != "2") {
        cout << "Unknown search type.\n";
        return;
    }
    if (!readLine("Search for: ", query)) return;
    Node* match = mode == "1" ? history.searchByUrl(query) : history.searchByTitle(query);
    if (history.jumpTo(match)) cout << "Selected the first matching page.\n";
    else cout << "No matching page.\n";
}

const Tool tools[] = {
    { Action::Undo, "Undo last visit", "" },
    { Action::PreviewUndo, "Preview undo stack", "" },
    { Action::First, "Go to oldest page", "" },
    { Action::Last, "Go to newest page", "" },
    { Action::Position, "Go to position", "Position (1 = oldest)" },
    { Action::PreviousSite, "Previous different site", "" },
    { Action::NextSite, "Next different site", "" },
    { Action::PreviewBack, "Preview back", "Number of pages" },
    { Action::PreviewForward, "Preview forward", "Number of pages" },
    { Action::Recent, "Recent visits", "Number of pages" },
    { Action::FindTitle, "Find all by title", "Title keyword (case-sensitive)" },
    { Action::FindSite, "Find all by site", "Site, e.g. example.com" },
    { Action::CountUrl, "Count visits to URL", "Exact URL" },
    { Action::Statistics, "Statistics and top sites", "" },
    { Action::CheckList, "Check list links", "" },
    { Action::Oldest, "Delete oldest page", "", true },
    { Action::Newest, "Delete newest page", "", true },
    { Action::DeleteLast, "Delete last N visits", "Number of newest visits to delete", true },
    { Action::DeleteUrl, "Delete by URL", "Exact URL", true },
    { Action::DeleteSite, "Delete by site", "Site, e.g. example.com", true },
    { Action::Deduplicate, "Remove duplicates", "", true },
    { Action::Capacity, "Set history limit", "Maximum visits (1 to 500)", true }
};
const int toolCount = sizeof(tools) / sizeof(tools[0]);

static int positiveNumber(const string& input) {
    int number = 0;
    for (char digit : input) {
        if (digit < '0' || digit > '9') return 0;
        number = number * 10 + digit - '0';
        if (number > MaximumCapacity) return 0;
    }
    return number;
}

bool runTool(HistoryList& history, const Tool& tool, const string& input, string& result) {
    if (*tool.prompt && input.find_first_not_of(" \t\r\n") == string::npos) {
        result = "Enter a value first.";
        return false;
    }
    Action action = tool.action;
    int number = positiveNumber(input);
    if (action == Action::Position || action == Action::PreviewBack ||
        action == Action::PreviewForward || action == Action::Recent ||
        action == Action::DeleteLast || action == Action::Capacity) {
        if (!number) {
            result = "Enter a whole number from 1 to 500.";
            return false;
        }
    }

    bool moved = false;
    int removed = -1;
    switch (action) {
    case Action::Undo:
        if (!history.undoVisit()) {
            result = "No visits to undo in this session.";
            return false;
        }
        result = "Visit undone. Undo steps left: " + to_string(history.getUndoCount());
        return true;
    case Action::PreviewUndo:
        result = history.undoPreview();
        return false;
    case Action::First: moved = history.goToFirst(); break;
    case Action::Last: moved = history.goToLast(); break;
    case Action::Position: moved = history.goToPosition(number); break;
    case Action::PreviousSite: moved = history.backToDifferentSite(); break;
    case Action::NextSite: moved = history.forwardToDifferentSite(); break;
    case Action::PreviewBack:
        result = history.previewBack(number);
        return false;
    case Action::PreviewForward:
        result = history.previewForward(number);
        return false;
    case Action::Recent:
        result = history.displayRecentPages(number);
        return false;
    case Action::FindTitle:
        result = history.searchAllByTitle(input);
        return false;
    case Action::FindSite:
        result = history.searchByDomain(input);
        return false;
    case Action::CountUrl:
        result = "Visits to this URL: " + to_string(history.countVisits(input));
        return false;
    case Action::Statistics:
        result = history.statistics();
        return false;
    case Action::CheckList:
        result = history.validateLinks() ? "All links and counts are valid." : "Invalid list links.";
        return false;
    case Action::Oldest: removed = history.deleteOldest(); break;
    case Action::Newest: removed = history.deleteNewest(); break;
    case Action::DeleteLast:
        if (number > history.getSize()) {
            result = "The requested count exceeds the number of visits.";
            return false;
        }
        removed = history.deleteLastN(number);
        break;
    case Action::DeleteUrl: removed = history.deleteByUrl(input); break;
    case Action::DeleteSite: removed = history.deleteByDomain(input); break;
    case Action::Deduplicate: removed = history.removeDuplicates(); break;
    case Action::Capacity: {
        int before = history.getSize();
        history.setCapacity(number);
        result = "History limit: " + to_string(number);
        result += "\nOldest visits removed: " + to_string(before - history.getSize());
        return true;
    }
    }

    if (removed >= 0) {
        result = "Visits removed: " + to_string(removed);
        return removed > 0;
    }
    if (!moved) {
        result = "No page available for this move.";
        return false;
    }
    Node* page = history.getCurrent();
    result = "Selected " + to_string(history.getNodeIndex(page)) + ". " + page->title + " | " + page->url;
    return true;
}

static bool consoleTools(HistoryList& history) {
    cout << "\nTools (" << history.getSize() << "/" << history.getCapacity()
         << " visits, " << history.getUndoCount() << " undo steps)\n";
    for (int i = 0; i < toolCount; ++i)
        cout << i + 1 << "  " << tools[i].label << '\n';
    string input;
    if (!readChoice("Tool (0 to cancel): ", input) || input == "0") return false;
    int choice = positiveNumber(input);
    if (choice < 1 || choice > toolCount) {
        cout << "Invalid tool.\n";
        return false;
    }
    const Tool& tool = tools[choice - 1];
    string argument, result;
    if (*tool.prompt && !readLine(string(tool.prompt) + ": ", argument)) return false;
    if (tool.confirm) {
        if (!readChoice("Changes clear undo and may remove visits. Continue (y/N)? ", input)
            || (input != "y" && input != "Y")) return false;
    }
    bool changed = runTool(history, tool, argument, result);
    cout << result << '\n';
    return changed;
}

int main(int argc, char* argv[]) {
    bool consoleMode = argc == 2 && string(argv[1]) == "--console";
    if (argc > 1 && !consoleMode) {
        cerr << "Usage: BrowserHistory.exe [--console]\n";
        return 2;
    }
    HistoryList history(DefaultCapacity);
    HistoryFile file;
    string error;
    if (!file.open(history, error)) {
        if (consoleMode) cerr << error << '\n';
        else MessageBoxA(nullptr, error.c_str(), "Browser History", MB_ICONERROR);
        return 1;
    }
    if (!consoleMode) {
        FreeConsole();
        return runBrowserWindow(history, file);
    }
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
    bool saveFailed = false;
    string choice;
    while (cin) {
        const Node* page = history.getCurrent();
        cout << "\nCurrent: ";
        if (page) cout << page->title << " | " << page->url;
        else cout << "(none)";
        cout << "\n\n"
            "1  Visit a page\n"
            "2  Go back\n"
            "3  Go forward\n\n"
            "4  Show history (oldest first)\n"
            "5  Find and select a page\n"
            "6  Clear all history\n"
            "7  Show history (newest first)\n"
            "8  Delete the current page\n\n"
            "9  Tools\n"
            "0  Exit\n";
        if (!readChoice("Choice: ", choice) || choice == "0") break;
        bool toolChanged = false;
        if (choice == "1") visitPage(history);
        else if (choice == "2") {
            if (!history.back()) cout << "No previous page.\n";
        }
        else if (choice == "3") {
            if (!history.forward()) cout << "No next page.\n";
        }
        else if (choice == "4") history.printForward();
        else if (choice == "5") findPage(history);
        else if (choice == "6") {
            history.clearHistory();
            cout << "History cleared.\n";
        }
        else if (choice == "7") history.printBackward();
        else if (choice == "8") {
            if (history.deleteCurrentPage()) cout << "Page deleted.\n";
            else cout << "History is empty.\n";
        }
        else if (choice == "9") toolChanged = consoleTools(history);
        else cout << "Unknown choice. Enter a number from 0 to 9.\n";
        if (toolChanged || choice == "1" || choice == "2" || choice == "3" || choice == "5" ||
            choice == "6" || choice == "8") {
            saveFailed = !file.save(history);
            if (saveFailed) cerr << "Saving history failed. Check disk space and permissions.\n";
        }
    }
    return saveFailed && !file.save(history) ? 1 : 0;
}
