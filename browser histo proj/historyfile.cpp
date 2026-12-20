// Owner: Shared team - History file handling
#include "BrowserHistory.h"
#include <fstream>

HistoryFile::~HistoryFile() {
    if (lock != INVALID_HANDLE_VALUE) CloseHandle(lock);
}

static bool numberLine(istream& input, int& value) {
    string line;
    if (!getline(input, line) || line.empty() || line.size() > 3) return false;
    value = 0;
    for (char digit : line) {
        if (digit < '0' || digit > '9') return false;
        value = value * 10 + digit - '0';
    }
    return true;
}

bool HistoryFile::open(HistoryList& history, string& error) {
    wchar_t base[32768];
    DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", base, 32768);
    error = "Cannot access the local history folder.";
    if (length == 0 || length >= 32768) return false;
    wstring folder = wstring(base) + L"\\BrowserHistorySimulator";
    if (!CreateDirectoryW(folder.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
        return false;
    path = folder + L"\\history.txt";
    lock = CreateFileW((folder + L"\\history.lock").c_str(), GENERIC_WRITE, 0, nullptr,
        OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (lock == INVALID_HANDLE_VALUE) {
        error = "Cannot open history for writing. Close any other simulator window and try again.";
        return false;
    }
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES && GetLastError() == ERROR_FILE_NOT_FOUND)
        return true; 
    ifstream input(path.c_str());
    string header;
    int count, selected;
    error = "Cannot read history.txt. Check the saved file before restarting.";
    if (!getline(input, header)) return false;
    int limit = DefaultCapacity;
    if (header == "BrowserHistory 2") {
        if (!numberLine(input, limit) || limit < 1 || limit > MaximumCapacity) return false;
    } else if (header != "BrowserHistory 1") {
        return false;
    }

    if (!numberLine(input, count) || count > limit) return false;
    if (!numberLine(input, selected)) return false;
    if (count == 0 && selected != 0) return false;
    if (count > 0 && selected >= count) return false;

    HistoryList loaded(limit);
    for (int i = 0; i < count; ++i) {
        string url, title;
        if (!getline(input, url) || url.empty() || !getline(input, title)) return false;
        loaded.insertAfter(nullptr, new Node{ url, title });
    }
    if (input.peek() != EOF || input.bad()) return false;
    if (count > 0) loaded.goToPosition(selected + 1);
    if (!loaded.validateLinks()) return false;
    history.clearUndoStack();
    history.swapPages(loaded);
    return true;
}

bool HistoryFile::save(const HistoryList& history) const {
    wstring temporary = path + L".tmp";
    ofstream output(temporary.c_str(), ios::trunc);
    if (!output) return false;
    if (history.getCapacity() == DefaultCapacity)
        output << "BrowserHistory 1\n";
    else
        output << "BrowserHistory 2\n" << history.getCapacity() << '\n';
    output << history.getSize() << '\n' << history.getBackCount() << '\n';
    const Node* page = history.getCurrent();
    while (page && page->prev) page = page->prev; 
    while (page) {
        output << page->url << '\n' << page->title << '\n';
        page = page->next;
    }
    output.close();
    if (output && MoveFileExW(temporary.c_str(), path.c_str(),
        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
    DeleteFileW(temporary.c_str());
    return false;
}
