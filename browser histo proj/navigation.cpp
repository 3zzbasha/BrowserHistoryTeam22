#include "BrowserHistory.h"

bool HistoryList::canGoBack() const {
    return current != nullptr && current->prev != nullptr;
}

bool HistoryList::canGoForward() const {
    return current != nullptr && current->next != nullptr;
}

bool HistoryList::back() {
    if (!canGoBack()) {
        return false;
    }
    current = current->prev;
    return true;
}

bool HistoryList::forward() {
    if (!canGoForward()) {
        return false;
    }
    current = current->next;
    return true;
}

int HistoryList::goBack(int steps) {
    int moved = 0;
    while (moved < steps && back()) {
        moved++;
    }
    return moved;
}

int HistoryList::goForward(int steps) {
    int moved = 0;
    while (moved < steps && forward()) {
        moved++;
    }
    return moved;
}

bool HistoryList::goToFirst() {
    if (head == nullptr) {
        return false;
    }
    current = head;
    return true;
}

bool HistoryList::goToLast() {
    if (tail == nullptr) {
        return false;
    }
    current = tail;
    return true;
}

bool HistoryList::goToPosition(int position) {
    Node* target = getNodeAt(position);
    if (target == nullptr) {
        return false;
    }
    current = target;
    return true;
}

static string preview(const Node* page, int steps, bool backwards) {
    string result;
    for (int i = 1; i <= steps && page != nullptr; i++) {
        result += to_string(i) + ". " + page->title + " | " + page->url + "\n";
        if (backwards) {
            page = page->prev;
        }
        else {
            page = page->next;
        }
    }
    if (result.empty()) {
        return "No pages in that direction.";
    }
    return result;
}

string HistoryList::previewBack(int steps) const {
    const Node* startPage = nullptr;
    if (current != nullptr) {
        startPage = current->prev;
    }
    return preview(startPage, steps, true);
}

string HistoryList::previewForward(int steps) const {
    const Node* startPage = nullptr;
    if (current != nullptr) {
        startPage = current->next;
    }
    return preview(startPage, steps, false);
}

string siteName(const string& url) {
    size_t start = url.find("://");
    if (start != string::npos) {
        start += 3;
    }
    else {
        if (url.compare(0, 2, "//") == 0) {
            start = 2;
        }
        else {
            start = 0;
        }
    }

    size_t end = url.find_first_of("/?#", start);
    string host = url.substr(start, end - start);

    size_t at = host.rfind('@');
    if (at != string::npos) {
        host.erase(0, at + 1);
    }

    if (!host.empty() && host[0] == '[') {
        size_t bracket = host.find(']');
        if (bracket == string::npos) {
            return "";
        }
        host.resize(bracket + 1);
    }
    else {
        size_t port = host.find(':');
        if (port != string::npos) {
            host.resize(port);
        }
    }

    for (char& ch : host) {
        if (ch >= 'A' && ch <= 'Z') {
            ch = char(ch - 'A' + 'a');
        }
    }

    if (host.compare(0, 4, "www.") == 0) {
        host.erase(0, 4);
    }
    if (!host.empty() && host.back() == '.') {
        host.pop_back();
    }

    return host;
}

bool HistoryList::backToDifferentSite() {
    if (current == nullptr) {
        return false;
    }
    string site = siteName(current->url);
    Node* page = current->prev;
    while (page != nullptr && siteName(page->url) == site) {
        page = page->prev;
    }
    if (page == nullptr) {
        return false;
    }
    current = page;
    return true;
}

bool HistoryList::forwardToDifferentSite() {
    if (current == nullptr) {
        return false;
    }
    string site = siteName(current->url);
    Node* page = current->next;
    while (page != nullptr && siteName(page->url) == site) {
        page = page->next;
    }
    if (page == nullptr) {
        return false;
    }
    current = page;
    return true;
}