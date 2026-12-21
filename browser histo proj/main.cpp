//(Ezz)
#include "BrowserHistory.h"
#include <iostream>
#include <cstdlib>

static const char* spaces = " \t\r\n\f\v";
static bool readLine(const string& prompt, string& text, bool trim = false) {
    cout << prompt;
    if (!getline(cin, text)) return false;
    if (!trim) return true;
    text.erase(0, text.find_first_not_of(spaces));
    if (!text.empty()) text.erase(text.find_last_not_of(spaces) + 1);
    return true;
}
static void visitPage(HistoryList& history) {
    string url, title;
    if (!readLine("URL: ", url)) return;
    if (url.find_first_not_of(spaces) == string::npos) {
        cout << "Visit canceled. A URL is required.\n";
        return;
    }
    if (!readLine("Title (Enter to use URL): ", title)) return;
    if (title.find_first_not_of(spaces) == string::npos) title = url;
    if (history.isRepeatedVisit(url)) cout << "Repeated URL saved as a new visit.\n";
    history.visit(url, title);
}
static void findPage(HistoryList& history) {
    string mode, query;
    if (!readLine("1 = exact URL, 2 = title keyword: ", mode, true)) return;
    if (mode != "1" && mode != "2") cout << "Unknown search type.\n";
    else if (readLine("Search for: ", query)) {
        Node* match = mode == "1" ? history.searchByUrl(query) : history.searchByTitle(query);
        cout << (history.jumpTo(match) ? "Selected the first matching page.\n" : "No matching page.\n");
    }
}

const Tool tools[] = {
    { Action::Undo, "Undo last visit", "" }, { Action::PreviewUndo, "Preview undo stack", "" },
    { Action::First, "Go to oldest page", "" }, { Action::Last, "Go to newest page", "" },
    { Action::Position, "Go to position", "Position (1 = oldest)" },
    { Action::PreviousSite, "Previous different site", "" }, { Action::NextSite, "Next different site", "" },
    { Action::PreviewBack, "Preview back", "Number of pages" }, { Action::PreviewForward, "Preview forward", "Number of pages" },
    { Action::Recent, "Recent visits", "Number of pages" }, { Action::FindTitle, "Find all by title", "Title keyword (case-sensitive)" },
    { Action::FindSite, "Find all by site", "Site, e.g. example.com" }, { Action::CountUrl, "Count visits to URL", "Exact URL" },
    { Action::Statistics, "Statistics and top sites", "" }, { Action::CheckList, "Check list links", "" },
    { Action::Oldest, "Delete oldest page", "", true }, { Action::Newest, "Delete newest page", "", true },
    { Action::DeleteLast, "Delete last N visits", "Number of newest visits to delete", true },
    { Action::DeleteUrl, "Delete by URL", "Exact URL", true }, { Action::DeleteSite, "Delete by site", "Site, e.g. example.com", true },
    { Action::Deduplicate, "Remove duplicates", "", true }, { Action::Capacity, "Set history limit", "Maximum visits (1 to 500)", true }
};
const int toolCount = sizeof(tools) / sizeof(tools[0]);
static int positiveNumber(const string& text) {
    if (text.empty() || text.find_first_not_of("0123456789") != string::npos) return 0;
    unsigned long value = strtoul(text.c_str(), nullptr, 10);
    return value <= MaximumCapacity ? int(value) : 0;
}

bool runTool(HistoryList& history, const Tool& tool, const string& input, string& result) {
    auto report = [&result](const string& message, bool changed = false) {
        result = message;
        return changed;
        };
    Action action = tool.action;
    int number = positiveNumber(input);
    bool needsNumber = action == Action::Position || action == Action::PreviewBack ||
        action == Action::PreviewForward || action == Action::Recent ||
        action == Action::DeleteLast || action == Action::Capacity;
    if (*tool.prompt && input.find_first_not_of(" \t\r\n") == string::npos) return report("Enter a value first.");
    if (needsNumber && !number) return report("Enter a whole number from 1 to 500.");
    if (action == Action::DeleteLast && number > history.getSize())
        return report("The requested count exceeds the number of visits.");
    int removed = -1; 
    bool moved = false;
    switch (action) {
    case Action::Undo:
        if (!history.undoVisit()) return report("No visits to undo in this session.");
        return report("Visit undone. Undo steps left: " + to_string(history.getUndoCount()), true);
    case Action::Capacity: {
        int before = history.getSize();
        history.setCapacity(number);
        return report("History limit: " + to_string(number) +
            "\nOldest visits removed: " + to_string(before - history.getSize()), true);
    }
    case Action::PreviewUndo: return report(history.undoPreview());
    case Action::PreviewBack: return report(history.previewBack(number));
    case Action::PreviewForward: return report(history.previewForward(number));
    case Action::Recent: return report(history.displayRecentPages(number));
    case Action::FindTitle: return report(history.searchAllByTitle(input));
    case Action::FindSite: return report(history.searchByDomain(input));
    case Action::Statistics: return report(history.statistics());
    case Action::CountUrl: return report("Visits to this URL: " + to_string(history.countVisits(input)));
    case Action::CheckList: return report(history.validateLinks() ? "All links and counts are valid." : "Invalid list links.");
    case Action::First: moved = history.goToFirst(); break;
    case Action::Last: moved = history.goToLast(); break;
    case Action::Position: moved = history.goToPosition(number); break;
    case Action::PreviousSite: moved = history.backToDifferentSite(); break;
    case Action::NextSite: moved = history.forwardToDifferentSite(); break;
    case Action::Oldest: removed = history.deleteOldest(); break;
    case Action::Newest: removed = history.deleteNewest(); break;
    case Action::DeleteUrl: removed = history.deleteByUrl(input); break;
    case Action::DeleteSite: removed = history.deleteByDomain(input); break;
    case Action::Deduplicate: removed = history.removeDuplicates(); break;
    case Action::DeleteLast: removed = history.deleteLastN(number); break;
    }
    if (removed >= 0) return report("Visits removed: " + to_string(removed), removed > 0);
    if (!moved) return report("No page available for this move.");
    Node* page = history.getCurrent();
    return report("Selected " + to_string(history.getNodeIndex(page)) + ". " + page->title + " | " + page->url, true);
}

static bool consoleTools(HistoryList& history) {
    cout << "\nTools (" << history.getSize() << "/" << history.getCapacity()
        << " visits, " << history.getUndoCount() << " undo steps)\n";
    for (int i = 0; i < toolCount; ++i) cout << i + 1 << "  " << tools[i].label << '\n';
    string input, argument, result;
    if (!readLine("Tool (0 to cancel): ", input, true) || input == "0") return false;
    int choice = positiveNumber(input);
    if (choice < 1 || choice > toolCount) {
        cout << "Invalid tool.\n";
        return false;
    }
    const Tool& tool = tools[choice - 1];
    if (*tool.prompt && !readLine(string(tool.prompt) + ": ", argument)) return false;
    if (tool.confirm && (!readLine("Changes clear undo and may remove visits. Continue (y/N)? ", input, true)
        || (input != "y" && input != "Y"))) return false;
    bool changed = runTool(history, tool, argument, result);
    cout << result << '\n';
    return changed;
}

static int runConsole(HistoryList& history, HistoryFile& file) {
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
    bool saveFailed = false;
    while (cin) {
        const Node* page = history.getCurrent();
        cout << "\nCurrent: " << (page ? page->title + " | " + page->url : "(none)");
        cout << "\n\n1  Visit a page\n2  Go back\n3  Go forward\n\n"
            "4  Show history (oldest first)\n5  Find and select a page\n"
            "6  Clear all history\n7  Show history (newest first)\n"
            "8  Delete the current page\n\n9  Tools\n0  Exit\n";
        string choice;
        if (!readLine("Choice: ", choice, true) || choice == "0") break;
        switch (choice.size() == 1 ? choice[0] : '?') {
        case '1': visitPage(history); break;
        case '2': if (!history.back()) cout << "No previous page.\n"; break;
        case '3': if (!history.forward()) cout << "No next page.\n"; break;
        case '4': history.printForward(); continue;
        case '5': findPage(history); break;
        case '6': history.clearHistory(); cout << "History cleared.\n"; break;
        case '7': history.printBackward(); continue;
        case '8': cout << (history.deleteCurrentPage() ? "Page deleted.\n" : "History is empty.\n"); break;
        case '9':
            if (!consoleTools(history)) continue;
            break;
        default: cout << "Unknown choice. Enter a number from 0 to 9.\n"; continue;
        }
        saveFailed = !file.save(history);
        if (saveFailed) cerr << "Saving history failed. Check disk space and permissions.\n";
    }
    return saveFailed && !file.save(history) ? 1 : 0;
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
    if (consoleMode) return runConsole(history, file);
    FreeConsole();
    return runBrowserWindow(history, file);
}
