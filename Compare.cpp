
#include "Compare.hpp"
#include <iostream>
#include <iomanip>
#include <string>
#include "FIFO.hpp"
#include "LRU.hpp"

using namespace std;

void runSequence(Cache &cache, const vector<int> &keys)
{
    string out;

    for (size_t i = 0; i < keys.size(); ++i)
    {
        string k = to_string(keys[i]);

        if (!cache.get(k, out))
        {
            cache.put(k, k);
        }
    }
}

static void printRow(const Cache &c)
{
    const CacheStats &s = c.stats();
    size_t total = s.hits + s.misses;
    double rate = (total == 0) ? 0.0 : 100.0 * s.hits / total;

    cout << left << setw(8) << c.policyName()
         << right << setw(8) << total
         << setw(8) << s.hits
         << setw(8) << s.misses
         << setw(9) << fixed << setprecision(2) << rate << "%"
         << setw(11) << s.evictions << "\n";
}

void compareFifoLru(const vector<int> &keys, size_t capacity)
{
    FIFOCache fifo(capacity);
    LRUCache lru(capacity);

    runSequence(fifo, keys);
    runSequence(lru, keys);

    cout << left << setw(8) << "Policy"
         << right << setw(8) << "Reqs"
         << setw(8) << "Hits"
         << setw(8) << "Misses"
         << setw(11) << "HitRate"
         << setw(11) << "Evictions" << "\n";

    printRow(fifo);
    printRow(lru);
}