#pragma once
#include <string>
#include <vector>
#include <utility>
#include <cstddef>

struct CacheStats
{
    std::size_t hits = 0;
    std::size_t misses = 0;
    std::size_t evictions = 0;
};

class Cache
{
public:
    virtual ~Cache();

    virtual bool get(const std::string &key, std::string &out) = 0;

    virtual void put(const std::string &key, const std::string &value) = 0;

    virtual bool remove(const std::string &key) = 0;

    virtual void clear() = 0;

    virtual std::vector<std::pair<std::string, std::string>> display() const = 0;

    virtual std::size_t size() const = 0;

    virtual std::size_t capacity() const = 0;

    virtual std::string policyName() const = 0;

    const CacheStats &stats() const;

    const std::string &lastEvictedKey() const;

    void resetStats();

    void setStats(const CacheStats &s);

protected:
    CacheStats st;
    std::string lastEvicted;
};