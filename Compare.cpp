#include "Compare.h"
#include <iomanip>
#include <iostream>
#include "Adaptive.h"
#include "FIFO.h"
#include "LRU.h"

void runKeys(Cache &cache, const std::vector<std::string> &keys)
{
    std::string out;

    for (std::size_t i = 0; i < keys.size(); ++i)
    {
        if (!cache.get(keys[i], out))
        {
            cache.put(keys[i], keys[i]);
        }
    }
}

static void printHeader()
{
    std::cout << std::left << std::setw(10) << "Policy"
              << std::right << std::setw(8) << "GETs"
              << std::setw(8) << "Hits"
              << std::setw(8) << "Misses"
              << std::setw(11) << "HitRate"
              << std::setw(11) << "Evictions"
              << std::setw(10) << "Switches"
              << std::setw(8) << "Evals" << "\n";
}

static void printRow(const std::string &label, const Cache &c)
{
    const CacheStats &s = c.stats();
    std::size_t total = s.hits + s.misses;
    double rate = (total == 0) ? 0.0 : 100.0 * s.hits / total;

    std::cout << std::left << std::setw(10) << label
              << std::right << std::setw(8) << total
              << std::setw(8) << s.hits
              << std::setw(8) << s.misses
              << std::setw(10) << std::fixed << std::setprecision(2) << rate << "%"
              << std::setw(11) << s.evictions;

    const AdaptiveCache *ad = dynamic_cast<const AdaptiveCache *>(&c);

    if (ad != nullptr)
    {
        std::cout << std::setw(10) << ad->policySwitchCount() << std::setw(8) << ad->evaluationCount();
    }
    else
    {
        std::cout << std::setw(10) << "-" << std::setw(8) << "-";
    }

    std::cout << "\n";
}

static void printAll(const Cache &fifo, const Cache &lru, const Cache &adaptive)
{
    printHeader();
    printRow("FIFO", fifo);
    printRow("LRU", lru);
    printRow("ADAPTIVE", adaptive);
}

void compareKeys(const std::vector<std::string> &keys, std::size_t capacity, std::size_t window, std::size_t interval)
{
    FIFOCache fifo(capacity);
    LRUCache lru(capacity);
    AdaptiveCache adaptive(capacity, window, interval, AdaptiveCache::Mode::Automatic);

    runKeys(fifo, keys);
    runKeys(lru, keys);
    runKeys(adaptive, keys);

    printAll(fifo, lru, adaptive);
}

void compareRequests(const std::vector<Request> &reqs, std::size_t capacity, std::size_t window, std::size_t interval)
{
    FIFOCache fifo(capacity);
    LRUCache lru(capacity);
    AdaptiveCache adaptive(capacity, window, interval, AdaptiveCache::Mode::Automatic);

    runOps(fifo, reqs);
    runOps(lru, reqs);
    runOps(adaptive, reqs);

    printAll(fifo, lru, adaptive);
}