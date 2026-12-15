#include "DList.h"

Node::Node()
    : prev(nullptr), next(nullptr)
{
}

Node::Node(const std::string &k, const std::string &v)
    : key(k), value(v), prev(nullptr), next(nullptr)
{
}

DList::DList()
    : head(new Node()), tail(new Node()), count(0)
{
    head->next = tail;
    tail->prev = head;
}

DList::~DList()
{
    clear();

    delete head;
    delete tail;
}

void DList::pushFront(Node *n)
{
    if (n == nullptr || n->prev != nullptr || n->next != nullptr)
        return;

    insertAfter(head, n);
}

void DList::pushBack(Node *n)
{
    if (n == nullptr || n->prev != nullptr || n->next != nullptr)
        return;

    insertAfter(tail->prev, n);
}

void DList::unlink(Node *n)
{
    if (n == nullptr || n->prev == nullptr || n->next == nullptr)
        return;

    n->prev->next = n->next;
    n->next->prev = n->prev;

    n->prev = nullptr;
    n->next = nullptr;

    --count;
}

void DList::moveToFront(Node *n)
{
    if (n == nullptr || n->prev == nullptr || n->next == nullptr)
        return;

    if (head->next == n)
        return;

    unlink(n);
    pushFront(n);
}

Node *DList::front() const
{
    return empty() ? nullptr : head->next;
}

Node *DList::back() const
{
    return empty() ? nullptr : tail->prev;
}

bool DList::empty() const
{
    return count == 0;
}

std::size_t DList::size() const
{
    return count;
}

void DList::clear()
{
    Node *cur = head->next;

    while (cur != tail)
    {
        Node *nxt = cur->next;

        cur->prev = nullptr;
        cur->next = nullptr;

        delete cur;
        cur = nxt;
    }

    head->next = tail;
    tail->prev = head;
    count = 0;
}

Node *DList::begin() const
{
    return head->next;
}

Node *DList::end() const
{
    return tail;
}

void DList::insertAfter(Node *pos, Node *n)
{
    if (pos == nullptr || n == nullptr || pos->next == nullptr)
        return;

    n->prev = pos;
    n->next = pos->next;

    pos->next->prev = n;
    pos->next = n;

    ++count;
}