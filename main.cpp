#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <limits>
#include "Adaptive.h"
#include "Cache.h"
#include "Compare.h"
#include "FIFO.h"
#include "LRU.h"
#include "Replay.h"
#include "Workload.h"

using namespace std;

static const long long LIMIT = 10000000;

static size_t curW = 100;
static size_t curE = 25;

static string upper(string s)
{
    transform(s.begin(), s.end(), s.begin(),
              [](unsigned char c)
              {
                  return static_cast<char>(toupper(c));
              });

    return s;
}

static bool readInteger(const string &s, long long &value)
{
    istringstream in(s);

    if (!(in >> value))
    {
        return false;
    }

    string extra;

    return !(in >> extra);
}

static bool hasExtra(istringstream &in)
{
    string extra;

    return static_cast<bool>(in >> extra);
}

static vector<string> restOf(istringstream &in)
{
    vector<string> rest;
    string t;

    while (in >> t)
    {
        rest.push_back(t);
    }

    return rest;
}

static bool parseWE(const vector<string> &t, size_t pos, size_t &w, size_t &e)
{
    long long a, b;

    if (pos + 1 >= t.size() || !readInteger(t[pos], a) ||
        !readInteger(t[pos + 1], b) || a <= 0 || b <= 0 ||
        a > LIMIT || b > LIMIT)
    {
        return false;
    }

    w = static_cast<size_t>(a);
    e = static_cast<size_t>(b);

    return true;
}

static Cache *makeCache(const string &mode, size_t cap)
{
    if (mode == "LRU")
    {
        return new LRUCache(cap);
    }

    if (mode == "ADAPTIVE")
    {
        return new AdaptiveCache(cap, curW, curE, AdaptiveCache::Mode::Automatic);
    }

    return new FIFOCache(cap);
}

static string activePolicy(const Cache &c)
{
    return c.policyName().find("FIFO") != string::npos ? "FIFO" : "LRU";
}

static size_t policySwitches(const Cache &c)
{
    const AdaptiveCache *ad = dynamic_cast<const AdaptiveCache *>(&c);

    return ad != nullptr ? ad->policySwitchCount() : 0;
}

static Cache *switchMode(Cache *old, const string &mode)
{
    Cache *nc = makeCache(mode, old->capacity());

    auto items = old->display();

    for (const auto &p : items)
    {
        nc->put(p.first, p.second);
    }

    nc->setStats(old->stats());

    delete old;

    return nc;
}

static void printStats(const Cache &c, const string &mode)
{
    const CacheStats &s = c.stats();
    size_t total = s.hits + s.misses;

    if (mode == "ADAPTIVE")
    {
        cout << "Mode: ADAPTIVE (active: " << activePolicy(c) << ")\n";
    }
    else
    {
        cout << "Mode: " << mode << "\n";
    }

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
    cout << "Policy switches: " << policySwitches(c) << "\n";

    const AdaptiveCache *ad = dynamic_cast<const AdaptiveCache *>(&c);

    if (ad != nullptr)
    {
        cout << "Evaluations: " << ad->evaluationCount() << "\n";
        cout << "Window (W=" << ad->windowSize() << ", E="
             << ad->evaluationInterval() << ")\n";

        if (ad->evaluationCount() == 0)
        {
            cout << "Window hit rate: N/A (no evaluation yet)\n";
        }
        else
        {
            cout << "Window hit rate: FIFO " << fixed << setprecision(2)
                 << ad->fifoWindowHitRate() << "%, LRU "
                 << ad->lruWindowHitRate() << "%\n";
        }
    }
}

static void printDisplay(const Cache &c)
{
    auto items = c.display();

    if (activePolicy(c) == "FIFO")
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

static void printHelp()
{
    cout << "Commands:\n"
         << "  CREATE <capacity> [FIFO|LRU|ADAPTIVE] [W E]\n"
         << "  PUT <key> <value>\n"
         << "  GET <key>\n"
         << "  REMOVE <key>\n"
         << "  DISPLAY\n"
         << "  STATS\n"
         << "  MODE FIFO|LRU|ADAPTIVE\n"
         << "  CLEAR\n"
         << "  SEED <length> [seed]\n"
         << "  REPLAY [file]\n"
         << "  COMPARE HOT|SCAN|PURESCAN|CHANGING <capacity> <requests> [hotSize] [W E]\n"
         << "  COMPARE SEED <capacity> [W E]\n"
         << "  (W = adaptive window size, E = evaluation interval; default 100 25)\n"
         << "  HELP\n"
         << "  EXIT\n";
}

int main()
{
    Cache *cache = nullptr;
    string mode = "FIFO";
    string line;

    vector<Request> workload;
    unsigned int currentSeed = 1;

    cout << "Adaptive Cache Engine. Type EXIT to quit. (HELP for commands)\n";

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
            if (hasExtra(in))
            {
                cout << "ERROR: EXIT takes no arguments\n";
            }
            else
            {
                break;
            }

            continue;
        }

        if (cmd == "HELP")
        {
            if (hasExtra(in))
            {
                cout << "ERROR: HELP takes no arguments\n";
            }
            else
            {
                printHelp();
            }

            continue;
        }

        if (cmd == "CREATE")
        {
            string capText;
            long long cap;

            if (!(in >> capText) || !readInteger(capText, cap) ||
                cap <= 0 || cap > LIMIT)
            {
                cout << "ERROR: capacity must be a positive integer not exceeding "
                     << LIMIT << "\n";
                continue;
            }

            string m = mode;
            string extra;
            size_t newW = curW;
            size_t newE = curE;

            if (in >> extra)
            {
                m = upper(extra);

                if (m != "FIFO" && m != "LRU" && m != "ADAPTIVE")
                {
                    cout << "ERROR: usage: CREATE <capacity> [FIFO|LRU|ADAPTIVE] [W E]\n";
                    continue;
                }

                vector<string> rest = restOf(in);

                if (!rest.empty())
                {
                    if (rest.size() != 2 || !parseWE(rest, 0, newW, newE))
                    {
                        cout << "ERROR: W and E must be two positive integers not exceeding "
                             << LIMIT << "\n";
                        continue;
                    }
                }
            }

            curW = newW;
            curE = newE;

            Cache *next = makeCache(m, static_cast<size_t>(cap));

            delete cache;
            cache = next;
            mode = m;

            cout << "OK: cache created (capacity " << cap
                 << ", mode " << mode;

            if (mode == "ADAPTIVE")
            {
                cout << ", W=" << curW << ", E=" << curE;
            }

            cout << ")\n";

            continue;
        }

        if (cmd == "SEED")
        {
            string lenText;
            string seedText;
            long long len;
            long long seed = 1;

            if (!(in >> lenText) || !readInteger(lenText, len) ||
                len <= 0 || len > LIMIT)
            {
                cout << "ERROR: usage: SEED <length> [seed]\n";
                continue;
            }

            if (in >> seedText)
            {
                if (!readInteger(seedText, seed) ||
                    seed < 0 ||
                    seed > numeric_limits<unsigned int>::max())
                {
                    cout << "ERROR: seed must be a valid non-negative integer\n";
                    continue;
                }
            }

            if (hasExtra(in))
            {
                cout << "ERROR: too many arguments\n";
                continue;
            }

            currentSeed = static_cast<unsigned int>(seed);
            workload = generateOps(static_cast<int>(len), currentSeed);

            if (saveOps(workload, "workload.txt"))
            {
                cout << "OK: generated " << len << " operations (seed " << seed
                     << "), saved to workload.txt\n";
            }
            else
            {
                cout << "OK: generated " << len
                     << " operations (could not save file)\n";
            }

            continue;
        }

        if (cmd == "COMPARE")
        {
            string type;

            if (!(in >> type))
            {
                cout << "ERROR: usage: COMPARE HOT|SCAN|CHANGING <capacity> <requests> [hotSize] [W E]\n"
                     << "       COMPARE SEED <capacity> [W E]\n";
                continue;
            }

            type = upper(type);

            if (type == "SEED")
            {
                string capText;
                long long cap;

                size_t w = curW;
                size_t e = curE;

                if (!(in >> capText) || !readInteger(capText, cap) ||
                    cap <= 0 || cap > LIMIT)
                {
                    cout << "ERROR: usage: COMPARE SEED <capacity> [W E]\n";
                    continue;
                }

                vector<string> rest = restOf(in);

                if (!rest.empty() && (rest.size() != 2 || !parseWE(rest, 0, w, e)))
                {
                    cout << "ERROR: usage: COMPARE SEED <capacity> [W E]\n";
                    continue;
                }

                if (workload.empty())
                {
                    cout << "ERROR: no workload. Use SEED <length> or REPLAY <file> first\n";
                    continue;
                }

                compareRequests(workload, static_cast<size_t>(cap), w, e);

                continue;
            }

            string capText, nText;
            long long cap, n, hotSize = 4;
            size_t w = curW;
            size_t e = curE;

            if (!(in >> capText >> nText) ||
                !readInteger(capText, cap) ||
                !readInteger(nText, n) ||
                cap <= 0 || n <= 0 || cap > LIMIT || n > LIMIT)
            {
                cout << "ERROR: usage: COMPARE HOT|SCAN|CHANGING <capacity> <requests> [hotSize] [W E]\n";
                continue;
            }

            vector<string> rest = restOf(in);

            if (rest.size() != 0 && rest.size() != 1 && rest.size() != 3)
            {
                cout << "ERROR: usage: COMPARE HOT|SCAN|CHANGING <capacity> <requests> [hotSize] [W E]\n";
                continue;
            }

            if (!rest.empty())
            {
                if (!readInteger(rest[0], hotSize))
                {
                    cout << "ERROR: hotSize must be a positive integer\n";
                    continue;
                }

                if (rest.size() == 3 && !parseWE(rest, 1, w, e))
                {
                    cout << "ERROR: W and E must be two positive integers not exceeding "
                         << LIMIT << "\n";
                    continue;
                }
            }

            if (hotSize <= 0 || hotSize > LIMIT)
            {
                cout << "ERROR: hotSize must be a positive integer not exceeding "
                     << LIMIT << "\n";
                continue;
            }

            vector<string> keys;

            try
            {
                int count = static_cast<int>(n);
                int hot = static_cast<int>(hotSize);

                if (type == "HOT" || type == "REPEATED")
                {
                    keys = Workload::generateRepeatedHotSet(count, hot, currentSeed);
                }
                else if (type == "SCAN")
                {
                    keys = Workload::generateScanWithHotSet(hot, 10, count, hot + 1000);
                }
                else if (type == "PURESCAN")
                {
                    keys = Workload::generateSequentialScan(count);
                }
                else if (type == "CHANGING")
                {
                    keys = Workload::generateChangingHotSet(
                        count, hot, count / 2, 0, 100000, currentSeed);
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

            compareKeys(keys, static_cast<size_t>(cap), w, e);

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
                if (hasExtra(in))
                {
                    cout << "ERROR: usage: REPLAY [file]\n";
                    continue;
                }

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
            cout << "  Hits: " << after.hits - before.hits
                 << "   Misses: " << after.misses - before.misses
                 << "   Evictions: " << after.evictions - before.evictions << "\n";

            continue;
        }

        if (cmd == "PUT")
        {
            string k, v;

            if (!(in >> k >> v) || hasExtra(in))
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

            if (!(in >> k) || hasExtra(in))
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

            if (!(in >> k) || hasExtra(in))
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
            if (hasExtra(in))
            {
                cout << "ERROR: DISPLAY takes no arguments\n";
            }
            else
            {
                printDisplay(*cache);
            }
        }
        else if (cmd == "STATS")
        {
            if (hasExtra(in))
            {
                cout << "ERROR: STATS takes no arguments\n";
            }
            else
            {
                printStats(*cache, mode);
            }
        }
        else if (cmd == "CLEAR")
        {
            if (hasExtra(in))
            {
                cout << "ERROR: CLEAR takes no arguments\n";
                continue;
            }

            cache->clear();

            cout << "OK: cache cleared\n";
        }
        else if (cmd == "MODE")
        {
            string m;

            if (!(in >> m) || hasExtra(in))
            {
                cout << "ERROR: usage: MODE FIFO|LRU|ADAPTIVE\n";
                continue;
            }

            m = upper(m);

            if (m != "FIFO" && m != "LRU" && m != "ADAPTIVE")
            {
                cout << "ERROR: usage: MODE FIFO|LRU|ADAPTIVE\n";
                continue;
            }

            if (m != mode)
            {
                cache = switchMode(cache, m);
                mode = m;
            }

            cout << "OK: mode " << m << "\n";
        }
        else
        {
            cout << "ERROR: unknown command '" << cmd << "'\n";
        }
    }

    delete cache;

    return 0;
}