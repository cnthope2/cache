#pragma once
#include <string>
#include <cstddef>
#include "Dlist.hpp"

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

    // محاسبه هش کلید
    static size_t hashKey(const string& s);

    // پیدا کردن شماره خانه در جدول
    static size_t indexFor(const string& key, size_t n);

    // تغییر اندازه جدول
    void rehash(size_t newCount);

public:
 
    HashTable();
    ~HashTable();

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    // پیدا کردن یک کلید
    Node* find(const string& key) const;

    // اضافه کردن یک کلید
    void insert(const string& key, Node* node);

    // حذف یک کلید
    bool erase(const string& key);

    // پاک کردن جدول
    void clear();

    // تعداد اطلاعات جدول
    size_t size() const;

    // بررسی خالی بودن جدول
    bool empty() const;
};