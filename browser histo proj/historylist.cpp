//member 1 (Mostafa) 
#include "BrowserHistory.h"
#include <utility>

HistoryList::HistoryList(int capacity) : maxCapacity(capacity) 
{

}

HistoryList::~HistoryList() {
    clearHistory();
}

bool HistoryList::isEmpty() const { return head == nullptr; }
int HistoryList::getSize() const { return size; }
Node* HistoryList::getCurrent() const { return current; }

void HistoryList::insertAfter(Node* ref, Node* newNode) {
    if (ref == nullptr) ref = tail;
    if (ref == nullptr) {
        head = newNode;
        current = newNode;
    }
    else {
        newNode->next = ref->next;
        ref->next = newNode;
        newNode->prev = ref;
    }

    if (newNode->next != nullptr) {
        newNode->next->prev = newNode;
    }
    else {
        tail = newNode;
    }
    ++size;
    enforceCapacity();
}

void HistoryList::removeNode(Node* n) {
    if (n == nullptr) return;
    clearUndoStack(); 

    if (current == n) {
        current = n->prev != nullptr ? n->prev : n->next;
    }
    if (n->prev != nullptr) {
        n->prev->next = n->next; 
    }
    else {
        head = n->next;
    }
    if (n->next != nullptr) {
        n->next->prev = n->prev; 
    }
    else {
        tail = n->prev; 
    }
    delete n;
    --size;
}

Node* HistoryList::getNodeAt(int position) const {
    if (position < 1 || position > size) return nullptr;
    if (position - 1 <= size - position) {
        Node* page = head;
        for (int i = 1; i < position; ++i)
            page = page->next;
        return page;
    }

    Node* page = tail;
    for (int i = size; i > position; --i)
        page = page->prev;
    return page;
}

int HistoryList::getNodeIndex(const Node* target) const {
    int position = 1;
    for (Node* page = head; page; page = page->next) {
        if (page == target) return position;
        ++position;
    }
    return 0;
}
void HistoryList::insertBefore(Node* ref, Node* newNode) {
    if (!ref || ref->prev) {
        insertAfter(ref ? ref->prev : nullptr, newNode);
        return;
    }
    newNode->prev = nullptr;
    newNode->next = head;
    head->prev = newNode;
    head = newNode;
    ++size;
    enforceCapacity();
}

void HistoryList::swapPages(HistoryList& other) {
    swap(head, other.head);
    swap(tail, other.tail);
    swap(current, other.current);
    swap(size, other.size);
    swap(maxCapacity, other.maxCapacity);
}

void HistoryList::copyHistory(HistoryList& destination) const {
    if (&destination == this) return;
    HistoryList copy(maxCapacity);
    for (Node* page = tail; page; page = page->prev) {
        Node* duplicate = new Node{ page->url, page->title };
        copy.insertBefore(copy.head, duplicate);
        if (page == current) copy.current = duplicate;
    }
    destination.clearUndoStack();
    destination.swapPages(copy);
}

bool HistoryList::validateLinks() const {
    if (size == 0) return !head && !tail && !current;
    if (!head || !tail || head->prev || tail->next) return false;
    if (maxCapacity > 0 && size > maxCapacity) return false;

    int count = 0;
    bool foundCurrent = false;
    Node* previous = nullptr;
    for (Node* page = head; page; page = page->next) {
        if (++count > size || page->prev != previous) return false;
        if (page == current) foundCurrent = true;
        previous = page;
    }
    return count == size && previous == tail && foundCurrent;
}
