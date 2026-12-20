// Owner: Member 4 (Ibrahim) - Capacity and cleanup
#include "BrowserHistory.h"

void HistoryList::enforceCapacity() {
    while (maxCapacity > 0 && size > maxCapacity) {
        Node* oldest = head;
        head = oldest->next;
        head->prev = nullptr;
        if (current == oldest) current = head;
        delete oldest;
        --size;
    }
}

void HistoryList::clearHistory() {
    clearUndoStack();
    while (head != nullptr) {
        removeNode(head);
    }
}

bool HistoryList::deleteCurrentPage() {
    if (current == nullptr) return false;
    removeNode(current);
    return true;
}

int HistoryList::getCapacity() const {
    return maxCapacity;
}

bool HistoryList::setCapacity(int limit) {
    if (limit < 1 || limit > MaximumCapacity) return false;
    if (limit == maxCapacity) return true;

    
    clearUndoStack();
    maxCapacity = limit;
    enforceCapacity();
    return true;
}

bool HistoryList::deleteOldest() {
    if (!head) return false;
    removeNode(head);
    return true;
}

bool HistoryList::deleteNewest() {
    if (!tail) return false;
    removeNode(tail);
    return true;
}

int HistoryList::deleteLastN(int count) {
    int removed = 0;
    while (removed < count && deleteNewest())
        ++removed;
    return removed;
}


int HistoryList::deleteByUrl(string url) {
    if (url.empty()) return 0;
    int removed = 0;
    Node* page = head;
    while (page) {
        Node* following = page->next;
        if (page->url == url) {
            removeNode(page);
            ++removed;
        }
        page = following;
    }
    return removed;
}

int HistoryList::deleteByDomain(const string& domain) {
    string host = siteName(domain);
    if (host.empty()) return 0;

    int removed = 0;
    Node* page = head;
    while (page) {
        Node* following = page->next;
        if (siteName(page->url) == host) {
            removeNode(page);
            ++removed;
        }
        page = following;
    }
    return removed;
}

int HistoryList::removeDuplicates() {

    int removed = 0;
    for (Node* newest = tail; newest; newest = newest->prev) {
        Node* older = newest->prev;
        while (older) {
            Node* previous = older->prev;
            if (older->url == newest->url) {
                if (older == current) current = newest;
                removeNode(older);
                ++removed;
            }
            older = previous;
        }
    }
    return removed;
}