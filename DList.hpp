#pragma once
#include <string>
#include <cstddef>
using namespace std;

struct Node
{
    string key;
    string value;
    Node *prev;
    Node *next;

    Node();

    Node(const string &k, const string &v);
};

class DList
{
public:
    DList();
    ~DList();
    DList(const DList &) = delete;
    DList &operator=(const DList &) = delete;

    // اضافه کردن گره به اول لیست
    void pushFront(Node *n);

    // اضافه کردن گره به آخر لیست
    void pushBack(Node *n);

    // جدا کردن یک گره از لیست
    void unlink(Node *n);

    // بردن گره به اول لیست
    void moveToFront(Node *n);

    // گرفتن اولین گره
    Node *front() const;

    // گرفتن آخرین گره
    Node *back() const;

    // بررسی خالی بودن لیست
    bool empty() const;

    // تعداد گره‌های لیست
    size_t size() const;

    // پاک کردن همه گره‌ها
    void clear();

    // شروع پیمایش لیست
    Node *begin() const;

    // پایان پیمایش لیست
    Node *end() const;

private:
    Node *head;
    Node *tail;
    size_t count;

    // اضافه کردن گره بعد از یک گره مشخص
    void insertAfter(Node *pos, Node *n);
};