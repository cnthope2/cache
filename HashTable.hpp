#pragma once
#include <string>
#include <cstddef>
#include "DList.hpp"

using namespace std;

class HashTable {
private:
 
    struct Entry {
        string key;
        Node* node;
        Entry* next;
    };

    Entry** buckets;
    size_t bucketCount;
    size_t count;

    
    static size_t hashKey(const string& s);

   
    static size_t indexFor(const string& key, size_t n);

    void rehash(size_t newCount);

public:
 
    HashTable();
    ~HashTable();

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    Node* find(const string& key) const;

    void insert(const string& key, Node* node);

   
    bool erase(const string& key);

    
    void clear();

    
    size_t size() const;

    bool empty() const;
};