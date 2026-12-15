#pragma once
#include <string>
#include <cstddef>

struct Node
{
    std::string key;
    std::string value;
    Node *prev;
    Node *next;

    Node();

    Node(const std::string &k, const std::string &v);
};

class DList
{
public:
    DList();
    ~DList();
    DList(const DList &) = delete;
    DList &operator=(const DList &) = delete;

    void pushFront(Node *n);

    void pushBack(Node *n);

    void unlink(Node *n);

    void moveToFront(Node *n);

    Node *front() const;

    Node *back() const;

    bool empty() const;

    std::size_t size() const;

    void clear();

    Node *begin() const;

    Node *end() const;

private:
    Node *head;
    Node *tail;
    std::size_t count;

    void insertAfter(Node *pos, Node *n);
};