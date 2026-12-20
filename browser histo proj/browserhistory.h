#pragma once

// Owner: Shared team - Window controls
#define ID_HISTORY_WINDOW 100
#define ID_URL 101
#define ID_TITLE 102
#define ID_VISIT 103
#define ID_BACK 104
#define ID_FORWARD 105
#define ID_PAGES 106
#define ID_HISTORY_LABEL 110
#define ID_TITLE_COLUMN 111
#define ID_URL_COLUMN 112
#define ID_APP_ICON 113
#define ID_DELETE 108
#define ID_CLEAR 109

#define ID_TOOLS 114
#define ID_TOOLS_WINDOW 115
#define ID_ACTION 116
#define ID_ARGUMENT 117
#define ID_HINT 118
#define ID_RESULT 119
#define ID_RUN 120

#ifndef RC_INVOKED

// Owner: Member 1 (Mostafa) - Node and list foundation
#include <string>

using namespace std;

struct Node {
    string url;
    string title;
    Node* prev = nullptr;  
    Node* next = nullptr;  
};

// Owner: Member 1 (Mostafa) - Node and list foundation

constexpr int DefaultCapacity = 50;
constexpr int MaximumCapacity = 500;
string siteName(const string& url);

class HistoryList {
private:
    Node* head = nullptr;    
    Node* tail = nullptr;    
    Node* current = nullptr;  
    int size = 0;
    int maxCapacity;
    struct UndoEntry;
    UndoEntry* undoTop = nullptr;
    int undoCount = 0;
    void saveHistoryState();
    void dropOldestState();
    void swapPages(HistoryList& other);
    friend class HistoryFile;

public:
    explicit HistoryList(int maxCapacity = 0);
    ~HistoryList();
    HistoryList(const HistoryList&) = delete;
    HistoryList& operator=(const HistoryList&) = delete;

    bool isEmpty() const;
    int getSize() const;
    Node* getCurrent() const;

    void insertAfter(Node* ref, Node* newNode);
    void removeNode(Node* n);

    Node* getNodeAt(int position) const;
    int getNodeIndex(const Node* target) const;
    void insertBefore(Node* ref, Node* newNode);
    void copyHistory(HistoryList& destination) const;
    bool validateLinks() const;

    // Owner: Member 2 (Ezz) - Navigation
    bool back();
    bool forward();
    bool canGoBack() const;
    bool canGoForward() const;
    int goBack(int steps);
    int goForward(int steps);
    bool goToFirst();
    bool goToLast();
    bool goToPosition(int position);
    string previewBack(int steps) const;
    string previewForward(int steps) const;
    bool backToDifferentSite();
    bool forwardToDifferentSite();

    // Owner: Member 3 (Omar Ayman) - Visit and forward-chain cutting
    void visit(const string& url, const string& title);
    int cutForwardChain();
    bool undoVisit();
    bool canUndo() const;
    int getUndoCount() const;
    void clearUndoStack();
    bool isRepeatedVisit(const string& url) const;
    string undoPreview() const;

    // Owner: Member 4 (Ibrahim) - Capacity and cleanup
private:
    void enforceCapacity();

public:
    void clearHistory();
    bool deleteCurrentPage();
    int deleteByUrl(string url);
    int deleteByDomain(const string& domain);
    bool deleteOldest();
    bool deleteNewest();
    int deleteLastN(int count);
    int removeDuplicates();
    bool setCapacity(int limit);
    int getCapacity() const;

    // Owner: Member 5 (Youssef Rami) - Traversal, search, and display
    void printForward() const;
    void printBackward() const;
    Node* searchByUrl(const string& url) const;
    Node* searchByTitle(const string& keyword) const;
    bool jumpTo(Node* target);
    int getBackCount() const;
    int getForwardCount() const;
    int countVisits(const string& url) const;
    const Node* mostVisitedPage() const;
    string searchByDomain(const string& domain) const;
    string searchAllByTitle(const string& keyword) const;
    int countUniquePages() const;
    string displayTopSites() const;
    string displayRecentPages(int count) const;
    string statistics() const;

};

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

class HistoryFile {
    wstring path;
    HANDLE lock = INVALID_HANDLE_VALUE;
public:
    HistoryFile() = default;
    HistoryFile(const HistoryFile&) = delete;
    HistoryFile& operator=(const HistoryFile&) = delete;
    ~HistoryFile();
    bool open(HistoryList& history, string& error);
    bool save(const HistoryList& history) const;
};

enum class Action {
    Undo, PreviewUndo, First, Last, Position, PreviousSite, NextSite,
    PreviewBack, PreviewForward, Recent, FindTitle, FindSite, CountUrl,
    Statistics, CheckList, Oldest, Newest, DeleteLast, DeleteUrl,
    DeleteSite, Deduplicate, Capacity
};

struct Tool {
    Action action;
    const char* label;
    const char* prompt;
    bool confirm = false;
};

extern const Tool tools[];
extern const int toolCount;
bool runTool(HistoryList& history, const Tool& tool, const string& input, string& result);

int runBrowserWindow(HistoryList& history, HistoryFile& file);

#endif
