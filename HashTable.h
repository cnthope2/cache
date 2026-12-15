#pragma once
#include <string>
#include <cstddef>
#include "DList.h"

class HashTable
{
private:
    struct Entry
    {
        std::string key;
        Node *node;
        Entry *next;
    };

    Entry **buckets;
    std::size_t bucketCount;
    std::size_t count;

    static std::size_t hashKey(const std::string &s);

    static std::size_t indexFor(const std::string &key, std::size_t n);

    void rehash(std::size_t newCount);

public:
    HashTable();
    ~HashTable();

    HashTable(const HashTable &) = delete;
    HashTable &operator=(const HashTable &) = delete;

    Node *find(const std::string &key) const;

    void insert(const std::string &key, Node *node);

    bool erase(const std::string &key);

    void clear();

    std::size_t size() const;

    bool empty() const;
};