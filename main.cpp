#include "Adaptive.h"
#include "Workload.h"
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    std::unique_ptr<AdaptiveCache> cache;
    unsigned int randomSeed = 1;
    std::vector<std::string> lastSequence; // last generated workload (GET keys)

    void printHelp()
    {
        std::cout
            << "Commands:\n"
            << "  CREATE <capacity> [W E]        new empty cache (default W=100, E=25, mode FIFO)\n"
            << "  PUT <key> <value>\n"
            << "  GET <key>\n"
            << "  REMOVE <key>\n"
            << "  DISPLAY\n"
            << "  STATS\n"
            << "  MODE <FIFO|LRU|ADAPTIVE>\n"
            << "  CLEAR\n"
            << "  SEED <seed> [length] [keyCount]  set seed; with length, generate a random sequence\n"
            << "  SAVE <file>                      save the last generated sequence\n"
            << "  REPLAY <REPEATED|SCAN|CHANGING> <count> [hotSetSize]\n"
            << "  REPLAY SAVED                     replay the last generated sequence\n"
            << "  REPLAY FILE <file>               lines: GET k | PUT k v | REMOVE k\n"
            << "  COMPARE <REPEATED|SCAN|CHANGING|SAVED> [count] [hotSetSize]\n"
            << "  HELP\n"
            << "  EXIT\n";
    }

    bool requireCache()
    {
        if (cache)
            return true;
        std::cout << "Create a cache first using CREATE.\n";
        return false;
    }

    std::vector<std::string> makeWorkload(const std::string &type, int count, int hot)
    {
        if (count <= 0)
            throw std::invalid_argument("request count must be positive");
        if (type == "REPEATED")
            return Workload::generateRepeatedHotSet(count, hot, randomSeed);
        if (type == "SCAN")
            return Workload::generateScanWithHotSet(hot, 10, count);
        if (type == "CHANGING")
        {
            std::vector<std::string> r =
                Workload::generateChangingHotSet(count, hot, count / 2, 0, 10000, randomSeed);
            for (int i = 0; i < hot; ++i) // final revisit of the second hot set
                r.push_back(std::to_string(10000 + i));
            return r;
        }
        throw std::invalid_argument("unknown workload type");
    }

    // GET each key; on a miss load it with PUT (normal cache-aside usage).
    void run(AdaptiveCache &c, const std::vector<std::string> &keys)
    {
        for (const std::string &key : keys)
        {
            std::string v;
            if (!c.get(key, v))
                c.put(key, "value_" + key);
        }
    }

    void replayFile(const std::string &path)
    {
        std::ifstream in(path);
        if (!in)
            throw std::runtime_error("cannot open file " + path);
        std::string line;
        std::size_t n = 0;
        while (std::getline(in, line))
        {
            std::istringstream ls(line);
            std::string op, key, value;
            ls >> op >> key;
            if (op.empty())
                continue;
            if (op == "GET")
            {
                std::string v;
                cache->get(key, v);
            }
            else if (op == "PUT")
            {
                ls >> value;
                cache->put(key, value);
            }
            else if (op == "REMOVE")
                cache->remove(key);
            else
                throw std::runtime_error("bad line: " + line);
            ++n;
        }
        std::cout << "Replayed " << n << " operations from file.\n";
    }

    void printStats(const AdaptiveCache &c)
    {
        const CacheStats &s = c.stats();
        const std::size_t total = s.hits + s.misses;
        std::cout << "Policy: " << c.policyName() << '\n'
                  << "Capacity: " << c.capacity() << "  Size: " << c.size() << '\n'
                  << "Hits: " << s.hits << '\n'
                  << "Misses: " << s.misses << '\n';
        if (total == 0)
            std::cout << "Hit rate: N/A\n";
        else
            std::cout << "Hit rate: " << std::fixed << std::setprecision(2)
                      << 100.0 * s.hits / total << "%\n";
        std::cout << "Evictions: " << s.evictions << '\n';
        if (c.mode() == AdaptiveCache::Mode::Automatic)
        {
            std::cout << "Window W=" << c.windowSize() << " E=" << c.evaluationInterval() << '\n'
                      << "Evaluations: " << c.evaluationCount() << '\n'
                      << "Policy switches: " << c.policySwitchCount() << '\n';
            if (c.evaluationCount() > 0)
                std::cout << "Last evaluation - FIFO shadow: " << c.fifoWindowHitRate()
                          << "%, LRU shadow: " << c.lruWindowHitRate() << "%\n";
        }
    }

    void printRow(const std::string &name, const AdaptiveCache &c, bool adaptive)
    {
        const CacheStats &s = c.stats();
        const std::size_t total = s.hits + s.misses;
        std::cout << std::left << std::setw(10) << name << std::right
                  << std::setw(8) << total << std::setw(8) << s.hits
                  << std::setw(8) << s.misses << std::setw(10) << std::fixed
                  << std::setprecision(2) << (total ? 100.0 * s.hits / total : 0.0) << "%"
                  << std::setw(11) << s.evictions << std::setw(10)
                  << (adaptive ? std::to_string(c.policySwitchCount()) : std::string("N/A"))
                  << '\n';
    }

    void compare(const std::vector<std::string> &keys, const AdaptiveCache &cfg)
    {
        AdaptiveCache f(cfg.capacity(), cfg.windowSize(), cfg.evaluationInterval(), AdaptiveCache::Mode::FIFO);
        AdaptiveCache l(cfg.capacity(), cfg.windowSize(), cfg.evaluationInterval(), AdaptiveCache::Mode::LRU);
        AdaptiveCache a(cfg.capacity(), cfg.windowSize(), cfg.evaluationInterval(), AdaptiveCache::Mode::Automatic);
        run(f, keys);
        run(l, keys);
        run(a, keys);
        std::cout << "Capacity " << cfg.capacity() << ", W=" << cfg.windowSize()
                  << ", E=" << cfg.evaluationInterval() << ", " << keys.size() << " requests\n"
                  << std::left << std::setw(10) << "Policy" << std::right
                  << std::setw(8) << "GETs" << std::setw(8) << "Hits" << std::setw(8) << "Misses"
                  << std::setw(11) << "Hit rate" << std::setw(11) << "Evictions"
                  << std::setw(10) << "Switches" << '\n';
        printRow("FIFO", f, false);
        printRow("LRU", l, false);
        printRow("ADAPTIVE", a, true);
    }
}

int main()
{
    std::cout << "Adaptive Cache Engine\nType HELP for commands.\n";
    std::string line;

    while (std::cout << "> " && std::getline(std::cin, line))
    {
        std::istringstream input(line);
        std::string command;
        input >> command;
        if (command.empty())
            continue;

        try
        {
            if (command == "HELP")
                printHelp();
            else if (command == "EXIT")
                break;
            else if (command == "CREATE")
            {
                long long cap, w = 100, e = 25;
                if (!(input >> cap))
                {
                    std::cout << "Usage: CREATE <capacity> [W E]\n";
                    continue;
                }
                if (cap <= 0)
                {
                    std::cout << "Error: capacity must be a positive integer.\n";
                    continue;
                }
                if (input >> w)
                {
                    if (!(input >> e))
                    {
                        std::cout << "Usage: CREATE <capacity> [W E]\n";
                        continue;
                    }
                }
                if (w <= 0 || e <= 0)
                {
                    std::cout << "Error: W and E must be positive.\n";
                    continue;
                }
                cache.reset(new AdaptiveCache(static_cast<std::size_t>(cap),
                                              static_cast<std::size_t>(w),
                                              static_cast<std::size_t>(e)));
                std::cout << "Created cache with capacity " << cap << " (mode FIFO).\n";
            }
            else if (command == "PUT")
            {
                std::string key, value;
                if (!(input >> key >> value))
                {
                    std::cout << "Usage: PUT <key> <value>\n";
                    continue;
                }
                if (requireCache())
                {
                    const std::size_t ev = cache->stats().evictions;
                    cache->put(key, value);
                    std::cout << (cache->stats().evictions > ev ? "OK (evicted)\n" : "OK\n");
                }
            }
            else if (command == "GET")
            {
                std::string key, value;
                if (!(input >> key))
                {
                    std::cout << "Usage: GET <key>\n";
                    continue;
                }
                if (requireCache())
                {
                    if (cache->get(key, value))
                        std::cout << "HIT: " << value << '\n';
                    else
                        std::cout << "MISS: key not found\n";
                }
            }
            else if (command == "REMOVE")
            {
                std::string key;
                if (!(input >> key))
                {
                    std::cout << "Usage: REMOVE <key>\n";
                    continue;
                }
                if (requireCache())
                    std::cout << (cache->remove(key) ? "Removed\n" : "NOT PRESENT (no change)\n");
            }
            else if (command == "DISPLAY")
            {
                if (requireCache())
                {
                    std::cout << (cache->activePolicy() == AdaptiveCache::Mode::FIFO
                                      ? "[FIFO] oldest -> newest (insertion order)\n"
                                      : "[LRU] least recently used -> most recently used\n");
                    for (const auto &item : cache->display())
                        std::cout << "  " << item.first << " = " << item.second << '\n';
                    std::cout << "  size " << cache->size() << "/" << cache->capacity() << '\n';
                }
            }
            else if (command == "STATS")
            {
                if (requireCache())
                    printStats(*cache);
            }
            else if (command == "MODE")
            {
                std::string mode;
                if (!(input >> mode))
                {
                    std::cout << "Usage: MODE <FIFO|LRU|ADAPTIVE>\n";
                    continue;
                }
                if (!requireCache())
                    continue;
                if (mode == "FIFO")
                    cache->setMode(AdaptiveCache::Mode::FIFO);
                else if (mode == "LRU")
                    cache->setMode(AdaptiveCache::Mode::LRU);
                else if (mode == "ADAPTIVE")
                    cache->setMode(AdaptiveCache::Mode::Automatic);
                else
                {
                    std::cout << "Unknown mode.\n";
                    continue;
                }
                std::cout << "Mode: " << cache->policyName() << '\n';
            }
            else if (command == "CLEAR")
            {
                if (requireCache())
                {
                    cache->clear();
                    std::cout << "Cache cleared.\n";
                }
            }
            else if (command == "SEED")
            {
                long long length = 0, keyCount = 8;
                if (!(input >> randomSeed))
                {
                    std::cout << "Usage: SEED <seed> [length] [keyCount]\n";
                    continue;
                }
                std::cout << "Seed set to " << randomSeed << '\n';
                if (input >> length)
                {
                    input >> keyCount;
                    if (length <= 0 || keyCount <= 0)
                    {
                        std::cout << "Error: length and keyCount must be positive.\n";
                        continue;
                    }
                    std::mt19937 rng(randomSeed);
                    std::uniform_int_distribution<long long> pick(0, keyCount - 1);
                    lastSequence.clear();
                    for (long long i = 0; i < length; ++i)
                    {
                        const long long k = pick(rng);
                        lastSequence.push_back(keyCount <= 26 ? std::string(1, char('A' + k))
                                                              : "K" + std::to_string(k));
                    }
                    std::cout << "Generated " << length << " random requests (saved; use REPLAY SAVED).\n";
                }
            }
            else if (command == "SAVE")
            {
                std::string path;
                if (!(input >> path) || lastSequence.empty())
                {
                    std::cout << "Usage: SAVE <file> (needs a generated sequence)\n";
                    continue;
                }
                std::ofstream out(path);
                for (const std::string &k : lastSequence)
                    out << "GET " << k << '\n';
                std::cout << "Saved " << lastSequence.size() << " requests to " << path << '\n';
            }
            else if (command == "REPLAY")
            {
                if (!requireCache())
                    continue;
                std::string type;
                if (!(input >> type))
                {
                    std::cout << "Usage: REPLAY <REPEATED|SCAN|CHANGING> <count> [hotSetSize] | SAVED | FILE <file>\n";
                    continue;
                }
                if (type == "FILE")
                {
                    std::string path;
                    input >> path;
                    replayFile(path);
                }
                else if (type == "SAVED")
                {
                    run(*cache, lastSequence);
                    std::cout << "Replayed " << lastSequence.size() << " requests.\n";
                }
                else
                {
                    int count = 0, hot = 4;
                    if (!(input >> count))
                    {
                        std::cout << "Usage: REPLAY <REPEATED|SCAN|CHANGING> <count> [hotSetSize]\n";
                        continue;
                    }
                    input >> hot;
                    lastSequence = makeWorkload(type, count, hot);
                    run(*cache, lastSequence);
                    std::cout << "Replayed " << lastSequence.size() << " requests.\n";
                }
            }
            else if (command == "COMPARE")
            {
                if (!requireCache())
                    continue;
                std::string type;
                if (!(input >> type))
                {
                    std::cout << "Usage: COMPARE <REPEATED|SCAN|CHANGING|SAVED> [count] [hotSetSize]\n";
                    continue;
                }
                if (type == "SAVED")
                {
                    compare(lastSequence, *cache);
                }
                else
                {
                    int count = 0, hot = 4;
                    if (!(input >> count))
                    {
                        std::cout << "Usage: COMPARE <REPEATED|SCAN|CHANGING|SAVED> [count] [hotSetSize]\n";
                        continue;
                    }
                    input >> hot;
                    lastSequence = makeWorkload(type, count, hot);
                    compare(lastSequence, *cache);
                }
            }
            else
                std::cout << "Unknown command. Type HELP.\n";
        }
        catch (const std::exception &ex)
        {
            std::cout << "Error: " << ex.what() << '\n';
        }
    }
    return 0;
}
