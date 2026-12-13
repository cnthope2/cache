#include "Dlist.hpp"

using namespace std;


Node::Node()
{
    prev = nullptr;
    next = nullptr;
}


Node::Node(const string &k, const string &v)
{
    key = k;
    value = v;
    prev = nullptr;
    next = nullptr;
}

DList::DList()
{
    count = 0;

    head = new Node();
    tail = new Node();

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
    insertAfter(head, n);
}


void DList::pushBack(Node *n)
{
    insertAfter(tail->prev, n);
}


void DList::unlink(Node *n)
{
    n->prev->next = n->next;
    n->next->prev = n->prev;

    n->prev = nullptr;
    n->next = nullptr;

    --count;
}

void DList::moveToFront(Node *n)
{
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


size_t DList::size() const
{
    return count;
}


void DList::clear()
{
    Node *cur = head->next;

    while (cur != tail)
    {
        Node *nxt = cur->next;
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
    n->prev = pos;
    n->next = pos->next;

    pos->next->prev = n;
    pos->next = n;

    ++count;
}