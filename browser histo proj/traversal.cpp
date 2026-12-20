#include "BrowserHistory.h"
#include <iostream>
#include <vector>
#include <utility>

static void printPage(const Node* page, const Node* selected) {
    cout << (page == selected ? "-> " : "   ")
        << page->title << " | " << page->url << endl;
}

void HistoryList::printForward() const {
    if (isEmpty()) {
        cout << "(empty history)" << endl;
    }

    for (Node* page = head; page != nullptr; page = page->next) {
        printPage(page, current);
    }
}

void HistoryList::printBackward() const {
    if (isEmpty()) {
        cout << "(empty history)" << endl;
    }

    for (Node* page = tail; page != nullptr; page = page->prev) {
        printPage(page, current);
    }
}

Node* HistoryList::searchByUrl(const string& url) const {
    for (Node* page = head; page != nullptr; page = page->next) {
        if (page->url == url) {
            return page;
        }
    }
    return nullptr;
}

Node* HistoryList::searchByTitle(const string& keyword) const {
    if (keyword.empty()) {
        return nullptr;
    }

    for (Node* page = head; page != nullptr; page = page->next) {
        if (page->title.find(keyword) != string::npos) {
            return page;
        }
    }
    return nullptr;
}

bool HistoryList::jumpTo(Node* target) {
    for (Node* page = head; page != nullptr; page = page->next) {
        if (page == target) {
            current = page;
            return true;
        }
    }
    return false;
}

int HistoryList::getBackCount() const {
    int count = 0;

    for (Node* page = current;
        page != nullptr && page->prev != nullptr;
        page = page->prev) {
        ++count;
    }
    return count;
}

int HistoryList::getForwardCount() const {
    int count = 0;

    for (Node* page = current;
        page != nullptr && page->next != nullptr;
        page = page->next) {
        ++count;
    }
    return count;
}

int HistoryList::countVisits(const string& url) const {
    int count = 0;

    for (Node* page = head; page != nullptr; page = page->next) {
        if (page->url == url) {
            ++count;
        }
    }
    return count;
}

const Node* HistoryList::mostVisitedPage() const {
    const Node* best = nullptr;
    int highest = 0;
    for (Node* page = tail; page != nullptr; page = page->prev) {
        int visits = countVisits(page->url);

        if (visits > highest) {
            highest = visits;
            best = page;
        }
    }
    return best;
}

int HistoryList::countUniquePages() const {
    int unique = 0;

    for (Node* page = head; page != nullptr; page = page->next) {
        if (searchByUrl(page->url) == page) {
            ++unique;
        }
    }
    return unique;
}

static string resultRow(const Node* page, int position) {
    return to_string(position) + ". "
        + page->title + " | "
        + page->url + "\n";
}

string HistoryList::searchByDomain(const string& domain) const {
    string host = siteName(domain);
    if (host.empty()) {
        return "Enter a website name.";
    }

    string results;
    int position = 1;

    for (Node* page = head; page != nullptr; page = page->next, ++position) {
        if (siteName(page->url) == host) {
            results += resultRow(page, position);
        }
    }

    return results.empty() ? "No matching sites." : results;
}

string HistoryList::searchAllByTitle(const string& keyword) const {
    if (keyword.empty()) {
        return "Enter a title keyword.";
    }

    string results;
    int position = 1;

    for (Node* page = head; page != nullptr; page = page->next, ++position) {
        if (page->title.find(keyword) != string::npos) {
            results += resultRow(page, position);
        }
    }

    return results.empty() ? "No matching titles." : results;
}

string HistoryList::displayRecentPages(int count) const {
    string results;
    int position = size;

    for (Node* page = tail; page != nullptr && count > 0; page = page->prev) {
        results += resultRow(page, position);
        --position;
        --count;
    }

    return results.empty() ? "No recent pages." : results;
}

string HistoryList::displayTopSites() const {
    struct Site {
        string name;
        int visits;
    };

    vector<Site> sites;
    for (Node* page = tail; page != nullptr; page = page->prev) {
        string host = siteName(page->url);
        if (host.empty()) {
            continue;
        }

        size_t i = 0;
        while (i < sites.size() && sites[i].name != host) {
            ++i;
        }

        if (i == sites.size()) {
            sites.push_back({ host, 1 });
        }
        else {
            ++sites[i].visits;
        }
    }
    for (size_t i = 1; i < sites.size(); ++i) {
        size_t j = i;
        while (j > 0 && sites[j].visits > sites[j - 1].visits) {
            swap(sites[j], sites[j - 1]);
            --j;
        }
    }

    string result = "Top sites\n";

    for (size_t i = 0; i < sites.size() && i < 3; ++i) {
        result += to_string(i + 1) + ". "
            + sites[i].name
            + " (" + to_string(sites[i].visits) + ")\n";
    }

    if (sites.empty()) {
        result += "No sites recorded.";
    }
    return result;
}

string HistoryList::statistics() const {
    string result = "Visits in history: " + to_string(size);
    result += "\nUnique URLs: " + to_string(countUniquePages());

    const Node* best = mostVisitedPage();
    if (best != nullptr) {
        result += "\nMost visited URL: " + best->url;
        result += " (" + to_string(countVisits(best->url)) + ")";
    }

    return result + "\n\n" + displayTopSites();
}