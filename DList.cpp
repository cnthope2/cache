#include "Dlist.hpp"

using namespace std;

// سازنده نود خالی
Node::Node()
{
    prev = nullptr;
    next = nullptr;
}

// سازنده نود با کلید و مقدار
Node::Node(const string &k, const string &v)
{
    key = k;
    value = v;
    prev = nullptr;
    next = nullptr;
}

// سازنده لیست
DList::DList()
{
    count = 0;

    head = new Node();
    tail = new Node();

    head->next = tail;
    tail->prev = head;
}

// مخرب لیست
DList::~DList()
{
    clear();

    delete head;
    delete tail;
}

// اضافه کردن نود به اول لیست
void DList::pushFront(Node *n)
{
    insertAfter(head, n);
}

// اضافه کردن نود به آخر لیست
void DList::pushBack(Node *n)
{
    insertAfter(tail->prev, n);
}

// جدا کردن یک نود از لیست
void DList::unlink(Node *n)
{
    n->prev->next = n->next;
    n->next->prev = n->prev;

    n->prev = nullptr;
    n->next = nullptr;

    --count;
}

// بردن نود به اول لیست
void DList::moveToFront(Node *n)
{
    unlink(n);
    pushFront(n);
}

// گرفتن اولین نود
Node *DList::front() const
{
    return empty() ? nullptr : head->next;
}

// گرفتن آخرین نود
Node *DList::back() const
{
    return empty() ? nullptr : tail->prev;
}

// بررسی خالی بودن لیست
bool DList::empty() const
{
    return count == 0;
}

// تعداد نودهای لیست
size_t DList::size() const
{
    return count;
}

// پاک کردن همه نودهای لیست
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

// گرفتن اولین نود برای پیمایش
Node *DList::begin() const
{
    return head->next;
}

// مشخص کردن انتهای لیست
Node *DList::end() const
{
    return tail;
}

// قرار دادن یک نود بعد از نود مشخص شده
void DList::insertAfter(Node *pos, Node *n)
{
    n->prev = pos;
    n->next = pos->next;

    pos->next->prev = n;
    pos->next = n;

    ++count;
}