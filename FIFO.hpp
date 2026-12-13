#pragma once
#include <stdexcept>
#include "Cache.hpp"
#include "DList.hpp"
#include "HashTable.hpp"
using namespace std;

class FIFOCache : public Cache
{
public:
    FIFOCache(size_t cap);
    
    bool get(const string &key, string &out) override;

    void put(const string &key, const string &value) override;

    bool remove(const string &key) override;

    void clear() override;


    vector<pair<string, string>> display() const override;

    size_t size() const override;

    size_t capacity() const override;


    string policyName() const override;

private:
    size_t cap_;
    DList order_;
    HashTable index_;

    void evictOldest();
};