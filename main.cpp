#include <iostream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include <vector>
#include "Cache.hpp"
#include "FIFO.hpp"
#include "LRU.hpp"
#include "Compare.hpp"
#include "Replay.hpp"
#include "Workload.h"

using namespace std;

static string upper(string s)
{
    transform(s.begin(), s.end(), s.begin(),
              [](unsigned char c)
              {
                  return toupper(c);
              });

    return s;
}

static Cache *makeCache(const string &policy, size_t cap)
{
    if (policy == "LRU")
    {
        return new LRUCache(cap);
    }

    return new FIFOCache(cap);
}

static Cache *switchPolicy(Cache *old, const string &policy)
{
    Cache *nc = makeCache(policy, old->capacity());

    auto items = old->display();

    for (auto &p : items)
    {
        nc->put(p.first, p.second);
    }

    nc->setStats(old->stats());

    delete old;

    return nc;
}

static void printStats(const Cache &c)
{
    const CacheStats &s = c.stats();
    size_t total = s.hits + s.misses;

    cout << "Mode: " << c.policyName() << "\n";
    cout << "Capacity: " << c.capacity() << "   Size: " << c.size() << "\n";
    cout << "Hits: " << s.hits << "   Misses: " << s.misses << "\n";

    if (total == 0)
    {
        cout << "Hit rate: N/A\n";
    }
    else
    {
        cout << "Hit rate: " << fixed << setprecision(2)
             << (100.0 * s.hits / total) << "%\n";
    }

    cout << "Evictions: " << s.evictions << "\n";
    cout << "Policy switches: 0\n";
}

static void printDisplay(const Cache &c)
{
    auto items = c.display();

    if (c.policyName() == "FIFO")
    {
        cout << "[FIFO] oldest -> newest\n";
    }
    else
    {
        cout << "[LRU] least recently used -> most recently used\n";
    }

    if (items.empty())
    {
        cout << "  (empty)\n";
    }
    else
    {
        cout << "  ";

        for (size_t i = 0; i < items.size(); ++i)
        {
            if (i > 0)
            {
                cout << ", ";
            }

            cout << items[i].first << "=" << items[i].second;
        }

        cout << "\n";
    }

    cout << "  size " << c.size() << "/" << c.capacity() << "\n";
}

int main()
{
    Cache *cache = nullptr;
    string line;

    const long long LIMIT = 10000000;

    vector<Request> workload;

    cout << "Adaptive Cache Engine. Type EXIT to quit.\n";

    while (true)
    {
        cout << "cache> ";

        if (!getline(cin, line))
        {
            break;
        }

        istringstream in(line);
        string cmd;

        if (!(in >> cmd))
        {
            continue;
        }

        cmd = upper(cmd);

        if (cmd == "EXIT")
        {
            break;
        }

        if (cmd == "CREATE")
        {
            long long cap;

            if (!(in >> cap) || cap <= 0)
            {
                cout << "ERROR: capacity must be a positive integer\n";
                continue;
            }

            if (cap > LIMIT)
            {
                cout << "ERROR: values must not exceed " << LIMIT << "\n";
                continue;
            }

            string policy = (cache != nullptr) ? cache->policyName() : "FIFO";

            delete cache;
            cache = makeCache(policy, static_cast<size_t>(cap));

            cout << "OK: cache created (capacity " << cap
                 << ", mode " << policy << ")\n";

            continue;
        }

        if (cmd == "COMPARE")
        {
            string type;
            long long cap, n;
            long long hotSize = 4;

            if (!(in >> type >> cap >> n) || cap <= 0 || n <= 0)
            {
                cout << "ERROR: usage: COMPARE HOT|SCAN|CHANGING <capacity> <requests> [hotSize]\n";
                continue;
            }

            if (in >> hotSize)
            {
                if (hotSize <= 0)
                {
                    cout << "ERROR: hotSize must be positive\n";
                    continue;
                }
            }
            else
            {
                hotSize = 4;
            }
            if (n > LIMIT || hotSize > LIMIT || cap > LIMIT)
            {
                cout << "ERROR: values must not exceed " << LIMIT << "\n";
                continue;
            }

            type = upper(type);
            vector<int> keys;

            try
            {
                if (type == "HOT")
                {
                    keys = Workload::generateRepeatedHotSet(
                        static_cast<int>(n), static_cast<int>(hotSize));
                }
                else if (type == "SCAN")
                {
                    keys = Workload::generateSequentialScan(
                        static_cast<int>(n));
                }
                else if (type == "CHANGING")
                {
                    keys = Workload::generateChangingHotSet(
                        static_cast<int>(n), static_cast<int>(hotSize),
                        static_cast<int>(n / 2), 0, 100000);
                }
                else
                {
                    cout << "ERROR: unknown workload type '" << type << "'\n";
                    continue;
                }
            }
            catch (const exception &e)
            {
                cout << "ERROR: " << e.what() << "\n";
                continue;
            }

            compareFifoLru(keys, static_cast<size_t>(cap));

            continue;
        }

        if (cmd == "SEED")
        {
            long long len;
            long long seed = 1;

            if (!(in >> len) || len <= 0)
            {
                cout << "ERROR: usage: SEED <length> [seed]\n";
                continue;
            }

            if (!(in >> seed))
            {
                seed = 1;
            }

            if (len > LIMIT)
            {
                cout << "ERROR: values must not exceed " << LIMIT << "\n";
                continue;
            }

            workload = generateOps(static_cast<int>(len),
                                   static_cast<unsigned int>(seed));

            if (saveOps(workload, "workload.txt"))
            {
                cout << "OK: generated " << len << " operations (seed " << seed
                     << "), saved to workload.txt\n";
            }
            else
            {
                cout << "OK: generated " << len << " operations (could not save file)\n";
            }

            continue;
        }

        if (cache == nullptr)
        {
            cout << "ERROR: no cache. Use CREATE <capacity> first\n";
            continue;
        }

        if (cmd == "REPLAY")
        {
            string path;

            if (in >> path)
            {
                string err;

                if (!loadOps(path, workload, err))
                {
                    cout << "ERROR: " << err << "\n";
                    continue;
                }
            }

            if (workload.empty())
            {
                cout << "ERROR: no workload. Use SEED <length> or REPLAY <file>\n";
                continue;
            }

            CacheStats before = cache->stats();

            runOps(*cache, workload);

            const CacheStats &after = cache->stats();

            cout << "OK: replayed " << workload.size() << " operations\n";
            cout << "  Hits: " << (after.hits - before.hits)
                 << "   Misses: " << (after.misses - before.misses)
                 << "   Evictions: " << (after.evictions - before.evictions) << "\n";

            continue;
        }

        if (cmd == "PUT")
        {
            string k, v;

            if (!(in >> k >> v))
            {
                cout << "ERROR: usage: PUT <key> <value>\n";
                continue;
            }

            size_t before = cache->stats().evictions;

            cache->put(k, v);

            if (cache->stats().evictions > before)
            {
                cout << "OK  (evicted " << cache->lastEvictedKey() << ")\n";
            }
            else
            {
                cout << "OK\n";
            }
        }

        else if (cmd == "GET")
        {
            string k, v;
            if (!(in >> k))
            {
                cout << "ERROR: usage: GET <key>\n";
                continue;
            }

            if (cache->get(k, v))
            {
                cout << "HIT: " << v << "\n";
            }
            else
            {
                cout << "MISS: key not found\n";
            }
        }

        else if (cmd == "REMOVE")
        {
            string k;

            if (!(in >> k))
            {
                cout << "ERROR: usage: REMOVE <key>\n";
                continue;
            }

            if (cache->remove(k))
            {
                cout << "REMOVED\n";
            }
            else
            {
                cout << "NOT PRESENT (no change)\n";
            }
        }

        else if (cmd == "DISPLAY")
        {
            printDisplay(*cache);
        }

        else if (cmd == "STATS")
        {
            printStats(*cache);
        }

        else if (cmd == "CLEAR")
        {
            cache->clear();

            cout << "OK: cache cleared\n";
        }

        else if (cmd == "MODE")
        {
            string m;

            if (!(in >> m))
            {
                cout << "ERROR: usage: MODE FIFO|LRU|ADAPTIVE\n";
                continue;
            }

            m = upper(m);

            if (m == "FIFO" || m == "LRU")
            {
                cache = switchPolicy(cache, m);
                cout << "OK: mode " << m << "\n";
            }
            else if (m == "ADAPTIVE")
            {
                cout << "Adaptive mode not connected yet\n";
            }
            else
            {
                cout << "ERROR: usage: MODE FIFO|LRU|ADAPTIVE\n";
            }
        }

        else
        {
            cout << "ERROR: unknown command '" << cmd << "'\n";
        }
    }

    delete cache;

    return 0;
}