#include "Adaptive.h"
#include "FIFO.hpp"
#include "LRU.hpp"
#include "Workload.h"
#include <cstdlib>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    std::unique_ptr<Cache> cache;
    std::size_t cacheCapacity = 0;
    unsigned int randomSeed = 1;

    void printHelp()
    {
        std::cout
            << "Commands:\n"
            << "  CREATE <capacity> <FIFO|LRU|ADAPTIVE>\n"
            << "  PUT <key> <value>\n"
            << "  GET <key>\n"
            << "  REMOVE <key>\n"
            << "  DISPLAY\n"
            << "  STATS\n"
            << "  MODE <FIFO|LRU|ADAPTIVE>\n"
            << "  CLEAR\n"
            << "  SEED <number>\n"
            << "  REPLAY <REPEATED|SCAN|CHANGING> <requestCount> [hotSetSize]\n"
            << "  COMPARE <REPEATED|SCAN|CHANGING> <requestCount> [hotSetSize]\n"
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

    std::vector<std::string> makeWorkload(const std::string &type, int count, int hotSetSize)
    {
        if (type == "REPEATED")
            return Workload::generateRepeatedHotSet(count, hotSetSize, randomSeed);
        if (type == "SCAN")
            return Workload::generateSequentialScan(count);
        if (type == "CHANGING")
            return Workload::generateChangingHotSet(
                count, hotSetSize, count / 2, 0, 10000, randomSeed);
        throw std::invalid_argument("unknown workload type");
    }

    void replay(const std::vector<std::string> &requests)
    {
        if (!requireCache())
            return;
        for (const std::string &key : requests)
        {
            std::string value;
            if (!cache->get(key, value))
                cache->put(key, "value_" + key);
        }
    }

    void printStats(const Cache &c)
    {
        const CacheStats &s = c.stats();
        const std::size_t total = s.hits + s.misses;
        const double rate = total ? 100.0 * s.hits / total : 0.0;
        std::cout << "Policy: " << c.policyName() << '\n'
                  << "Size: " << c.size() << "/" << c.capacity() << '\n'
                  << "Hits: " << s.hits << '\n'
                  << "Misses: " << s.misses << '\n'
                  << "Evictions: " << s.evictions << '\n'
                  << "Hit rate: " << rate << "%\n";

        const AdaptiveCache *adaptive = dynamic_cast<const AdaptiveCache *>(&c);
        if (adaptive)
        {
            std::cout << "Evaluations: " << adaptive->evaluationCount() << '\n'
                      << "Policy switches: " << adaptive->policySwitchCount() << '\n'
                      << "FIFO window hit rate: " << adaptive->fifoWindowHitRate() << "%\n"
                      << "LRU window hit rate: " << adaptive->lruWindowHitRate() << "%\n";
        }
    }

    void compare(const std::vector<std::string> &requests, std::size_t cap)
    {
        FIFOCache fifo(cap);
        LRUCache lru(cap);
        for (const std::string &key : requests)
        {
            std::string value;
            if (!fifo.get(key, value))
                fifo.put(key, "value_" + key);
            if (!lru.get(key, value))
                lru.put(key, "value_" + key);
        }
        std::cout << "FIFO: hits=" << fifo.stats().hits
                  << ", misses=" << fifo.stats().misses
                  << ", evictions=" << fifo.stats().evictions << '\n';
        std::cout << "LRU : hits=" << lru.stats().hits
                  << ", misses=" << lru.stats().misses
                  << ", evictions=" << lru.stats().evictions << '\n';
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
            {
                printHelp();
            }
            else if (command == "EXIT")
            {
                break;
            }
            else if (command == "CREATE")
            {
                std::size_t cap;
                std::string policy;
                if (!(input >> cap >> policy))
                {
                    std::cout << "Usage: CREATE <capacity> <FIFO|LRU|ADAPTIVE>\n";
                    continue;
                }
                if (policy == "FIFO")
                    cache.reset(new FIFOCache(cap));
                else if (policy == "LRU")
                    cache.reset(new LRUCache(cap));
                else if (policy == "ADAPTIVE")
                    cache.reset(new AdaptiveCache(cap));
                else
                {
                    std::cout << "Unknown policy.\n";
                    continue;
                }
                cacheCapacity = cap;
                std::cout << "Created " << policy << " cache with capacity "
                          << cacheCapacity << ".\n";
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
                    cache->put(key, value);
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
                        std::cout << value << '\n';
                    else
                        std::cout << "MISS\n";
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
                    std::cout << (cache->remove(key) ? "Removed\n" : "Not found\n");
            }
            else if (command == "DISPLAY")
            {
                if (requireCache())
                {
                    for (const auto &item : cache->display())
                        std::cout << item.first << " -> " << item.second << '\n';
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
                AdaptiveCache *adaptive = dynamic_cast<AdaptiveCache *>(cache.get());
                if (!adaptive)
                {
                    std::cout << "MODE is available only for an ADAPTIVE cache.\n";
                    continue;
                }
                if (mode == "FIFO")
                    adaptive->setMode(AdaptiveCache::Mode::FIFO);
                else if (mode == "LRU")
                    adaptive->setMode(AdaptiveCache::Mode::LRU);
                else if (mode == "ADAPTIVE")
                    adaptive->setMode(AdaptiveCache::Mode::Automatic);
                else
                {
                    std::cout << "Unknown mode.\n";
                    continue;
                }
                std::cout << "Mode: " << adaptive->policyName() << '\n';
            }
            else if (command == "CLEAR")
            {
                if (requireCache())
                    cache->clear();
            }
            else if (command == "SEED")
            {
                if (!(input >> randomSeed))
                    std::cout << "Usage: SEED <number>\n";
                else
                    std::cout << "Seed set to " << randomSeed << '\n';
            }
            else if (command == "REPLAY" || command == "COMPARE")
            {
                std::string type;
                int count, hotSetSize = 4;
                if (!(input >> type >> count))
                {
                    std::cout << "Usage: " << command
                              << " <REPEATED|SCAN|CHANGING> <requestCount> [hotSetSize]\n";
                    continue;
                }
                input >> hotSetSize;
                const auto requests = makeWorkload(type, count, hotSetSize);
                if (command == "REPLAY")
                {
                    replay(requests);
                    std::cout << "Replayed " << requests.size() << " requests.\n";
                }
                else
                {
                    if (!requireCache())
                        continue;
                    compare(requests, cache->capacity());
                }
            }
            else
            {
                std::cout << "Unknown command. Type HELP.\n";
            }
        }
        catch (const std::exception &e)
        {
            std::cout << "Error: " << e.what() << '\n';
        }
    }
    return 0;
}
