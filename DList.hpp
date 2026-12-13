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

    void pushFront(Node *n);


    void pushBack(Node *n);


    void unlink(Node *n);


    void moveToFront(Node *n);

  
    Node *front() const;

 
    Node *back() const;

    bool empty() const;


    size_t size() const;

    void clear();

    Node *begin() const;

    Node *end() const;

private:
    Node *head;
    Node *tail;
    size_t count;


    void insertAfter(Node *pos, Node *n);
};