#pragma once
#include <string>
#include <vector>
#include <utility>
#include <cstddef>

using namespace std;

struct CacheStats
{
    size_t hits = 0;
    size_t misses = 0;
    size_t evictions = 0;
};

class Cache
{
public:
    virtual ~Cache();

    virtual bool get(const string &key, string &out) = 0;

    virtual void put(const string &key, const string &value) = 0;

    virtual bool remove(const string &key) = 0;

    virtual void clear() = 0;

    virtual vector<pair<string, string>> display() const = 0;

    virtual size_t size() const = 0;

    virtual size_t capacity() const = 0;

    virtual string policyName() const = 0;

    const CacheStats &stats() const;

    const string &lastEvictedKey() const;

    void resetStats();

    void setStats(const CacheStats &s);

protected:
    CacheStats st;
    string lastEvicted;
};