#include "Cache.h"

Cache::~Cache() {}

const CacheStats &Cache::stats() const
{
    return st;
}

void Cache::resetStats()
{
    st = CacheStats();
}

void Cache::setStats(const CacheStats &s)
{
    st = s;
}

const std::string &Cache::lastEvictedKey() const
{
    return lastEvicted;

}