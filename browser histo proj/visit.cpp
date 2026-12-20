// Owner: Member 3 (Omar Ayman) - Visits, forward history and undo
#include "browserhistory.h"
#include <memory>

struct HistoryList::UndoEntry {
    HistoryList snapshot;
    UndoEntry* next = nullptr;
};


void HistoryList::visit(const string& url, const string& title) {
    // Copy both strings before cutting any pages that might own them.
    unique_ptr<Node> page(new Node{ url, title });
    saveHistoryState();
    cutForwardChain();
    insertAfter(current, page.release());
    current = tail;
}

int HistoryList::cutForwardChain() {
    if (current == nullptr) return 0;
    Node* page = current->next;
    current->next = nullptr;
    tail = current;

    int removed = 0;
    while (page != nullptr) {
        Node* following = page->next;
        delete page;
        page = following;
        ++removed;
    }
    size -= removed;
    return removed;
}

bool HistoryList::isRepeatedVisit(const string& url) const {
    return current && current->url == url;
}

bool HistoryList::canUndo() const {
    return undoTop != nullptr;
}

int HistoryList::getUndoCount() const {
    return undoCount;
}

void HistoryList::saveHistoryState() {
    const int undoLimit = 10;
    unique_ptr<UndoEntry> entry(new UndoEntry);
    copyHistory(entry->snapshot);

    // Push the complete list, including the selected page and forward branch.
    entry->next = undoTop;
    undoTop = entry.release();
    ++undoCount;
    if (undoCount > undoLimit) dropOldestState();
}

void HistoryList::dropOldestState() {
    // The last link points to the oldest snapshot.
    UndoEntry* previous = undoTop;
    while (previous->next->next)
        previous = previous->next;

    delete previous->next;
    previous->next = nullptr;
    --undoCount;
}

bool HistoryList::undoVisit() {
    if (!canUndo()) return false;

    UndoEntry* entry = undoTop;
    undoTop = entry->next;
    --undoCount;

    // The discarded list moves into the popped entry and is freed with it.
    swapPages(entry->snapshot);
    delete entry;
    return true;
}

void HistoryList::clearUndoStack() {
    while (undoTop) {
        UndoEntry* entry = undoTop;
        undoTop = entry->next;
        delete entry;
    }
    undoCount = 0;
}

string HistoryList::undoPreview() const {
    if (!canUndo()) return "No visits to undo in this session.";

    string result = "Visits available to undo: " + to_string(getUndoCount());
    int step = 1;
    for (UndoEntry* entry = undoTop; entry; entry = entry->next) {
        result += "\nAfter " + to_string(step) + " undo";
        if (step > 1) result += "s";
        const Node* page = entry->snapshot.getCurrent();
        if (page)
            result += ": " + page->title + " | " + page->url;
        else
            result += ": empty history";
        ++step;
    }
    return result;
}
