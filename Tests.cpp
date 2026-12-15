#include "Adaptive.h"
#include "DList.hpp"
#include "FIFO.hpp"
#include "HashTable.hpp"
#include "LRU.hpp"
#include "RingBuffer.h"
#include "Workload.h"
#include <iostream>
#include <stdexcept>
#include <string>

static int checks = 0;
static int failures = 0;
#define CHECK(x)                                                              \
    do                                                                        \
    {                                                                         \
        ++checks;                                                             \
        if (!(x))                                                             \
        {                                                                     \
            ++failures;                                                       \
            std::cout << "FAILED line " << __LINE__ << ": " #x << std::endl;  \
        }                                                                     \
    } while (false)

template <class Ex, class F>
static bool throws(F f)
{
    try { f(); }
    catch (const Ex &) { return true; }
    catch (...) { return false; }
    return false;
}

static std::string keys(const Cache &c)
{
    std::string s;
    for (const auto &e : c.display())
        s += e.first;
    return s;
}


void testDList()
{
    DList l;
    CHECK(l.empty() && l.front() == nullptr && l.back() == nullptr);
    Node *a = new Node("A", "1"), *b = new Node("B", "2"), *c = new Node("C", "3");
    l.pushBack(a);
    l.pushBack(b);
    l.pushFront(c); 
    CHECK(l.size() == 3 && l.front() == c && l.back() == b);
    l.moveToFront(b); 
    CHECK(l.front() == b && l.back() == a);
    l.moveToFront(b);
    CHECK(l.front() == b && l.size() == 3);
    l.unlink(c);
    CHECK(l.size() == 2 && l.front() == b && l.back() == a);
    delete c;
    l.unlink(a);
    l.unlink(b);
    CHECK(l.empty());
    delete a;
    delete b;
}


void testHashTable()
{
    HashTable h;
    Node n("x", "y");
    CHECK(h.find("x") == nullptr && h.empty());
    h.insert("x", &n);
    CHECK(h.find("x") == &n && h.size() == 1);
    Node m("x", "z");
    h.insert("x", &m); 
    CHECK(h.find("x") == &m && h.size() == 1);
    CHECK(h.erase("x") && !h.erase("x") && h.empty());


    std::vector<Node> nodes(1000);
    for (int i = 0; i < 1000; ++i)
        h.insert(std::to_string(i), &nodes[i]);
    CHECK(h.size() == 1000);
    bool all = true;
    for (int i = 0; i < 1000; ++i)
        all = all && h.find(std::to_string(i)) == &nodes[i];
    CHECK(all);
    for (int i = 0; i < 1000; i += 2)
        h.erase(std::to_string(i));
    CHECK(h.size() == 500 && h.find("0") == nullptr && h.find("1") == &nodes[1]);
    h.clear();
    CHECK(h.empty());
}


void testFifoInsertGet()
{
    FIFOCache c(3);
    std::string v;
    c.put("A", "1");
    CHECK(c.get("A", v) && v == "1");
    CHECK(!c.get("nope", v));
    CHECK(c.stats().hits == 1 && c.stats().misses == 1);
}

void testFifoSpecExample()
{
    FIFOCache c(3);
    std::string v;
    c.put("A", "1");
    c.put("B", "2");
    c.put("C", "3");
    c.get("A", v); 
    c.put("D", "4");
    CHECK(keys(c) == "BCD");
    CHECK(!c.get("A", v));
    CHECK(c.stats().evictions == 1);
}

void testFifoUpdateKeepsPosition()
{
    FIFOCache c(3);
    c.put("A", "1");
    c.put("B", "2");
    c.put("C", "3");
    c.put("A", "new");
    CHECK(c.size() == 3 && c.stats().evictions == 0);
    std::string v;
    CHECK(c.get("A", v) && v == "new");
    c.put("D", "4"); 
    CHECK(keys(c) == "BCD");
}

void testFifoRemove()
{
    FIFOCache c(3);
    c.put("A", "1");
    c.put("B", "2");
    CHECK(c.remove("A") && !c.remove("A") && !c.remove("zzz"));
    CHECK(keys(c) == "B" && c.size() == 1);
    std::string v;
    CHECK(!c.get("A", v));
}

void testCapacityOneAndInvalid()
{
    FIFOCache f(1);
    LRUCache l(1);
    f.put("A", "1");
    f.put("B", "2");
    l.put("A", "1");
    l.put("B", "2");
    CHECK(keys(f) == "B" && keys(l) == "B");
    CHECK(f.stats().evictions == 1 && l.stats().evictions == 1);
    CHECK(throws<std::invalid_argument>([] { FIFOCache c(0); }));
    CHECK(throws<std::invalid_argument>([] { LRUCache c(0); }));
    CHECK(throws<std::invalid_argument>([] { AdaptiveCache c(0); }));
}


void testLruSpecExample()
{
    LRUCache c(3);
    std::string v;
    c.put("A", "1");
    c.put("B", "2");
    c.put("C", "3");
    CHECK(c.get("A", v));
    c.put("D", "4");      
    CHECK(keys(c) == "CAD");
    CHECK(!c.get("B", v));
    CHECK(c.stats().evictions == 1);
}

void testLruMissDoesNotReorder()
{
    LRUCache c(3);
    std::string v;
    c.put("A", "1");
    c.put("B", "2");
    c.put("C", "3");
    c.get("zzz", v);
    CHECK(keys(c) == "ABC");
}

void testLruPutExistingMovesToFront()
{
    LRUCache c(3);
    c.put("A", "1");
    c.put("B", "2");
    c.put("C", "3");
    c.put("A", "new");
    CHECK(c.size() == 3 && keys(c) == "BCA");
    c.put("D", "4");
    CHECK(keys(c) == "CAD");
    std::string v;
    CHECK(c.get("A", v) && v == "new");
}

void testLruRemove()
{
    LRUCache c(3);
    c.put("A", "1");
    c.put("B", "2");
    c.put("C", "3");
    CHECK(c.remove("B") && !c.remove("B"));
    CHECK(keys(c) == "AC");
    c.put("D", "4");
    c.put("E", "5"); 
    CHECK(keys(c) == "CDE");
}

void testClear()
{
    FIFOCache f(2);
    LRUCache l(2);
    f.put("A", "1");
    l.put("A", "1");
    f.clear();
    l.clear();
    std::string v;
    CHECK(f.size() == 0 && l.size() == 0 && !f.get("A", v) && !l.get("A", v));
    f.put("B", "2");
    CHECK(keys(f) == "B");
}

void testRingBuffer()
{
    RingBuffer r(3);
    r.push("a");
    r.push("b");
    CHECK(r.size() == 2 && r.at(0) == "a" && r.at(1) == "b");
    r.push("c");
    r.push("d");
    r.push("e");
    CHECK(r.size() == 3 && r.at(0) == "c" && r.at(1) == "d" && r.at(2) == "e");
    r.clear();
    CHECK(r.size() == 0);
    CHECK(throws<std::invalid_argument>([] { RingBuffer x(0); }));
    CHECK(throws<std::out_of_range>([&] { r.at(0); }));
}


static void feedHotAndStream(AdaptiveCache &c, int gets)
{
    std::string v;
    int stream = 0;
    for (int i = 0; i < gets; ++i)
    {
        const std::string key = (i % 2 == 0) ? "H" : "S" + std::to_string(stream++);
        if (!c.get(key, v))
            c.put(key, "x");
    }
}

void testAdaptiveEvaluationTiming()
{
    AdaptiveCache c(3, 10, 5, AdaptiveCache::Mode::Automatic);
    std::string v;
    for (int i = 0; i < 9; ++i)
        c.get("k", v);
    CHECK(c.evaluationCount() == 0);
    c.get("k", v);
    CHECK(c.evaluationCount() == 1); 
    for (int i = 0; i < 4; ++i)
        c.get("k", v);
    CHECK(c.evaluationCount() == 1);
    c.get("k", v);
    CHECK(c.evaluationCount() == 2); 
    CHECK(c.requestsInWindow() == 10);
}

void testAdaptiveSwitchesToLru()
{
    AdaptiveCache c(3, 20, 5, AdaptiveCache::Mode::Automatic);
    CHECK(c.activePolicy() == AdaptiveCache::Mode::FIFO);
    feedHotAndStream(c, 20);
    CHECK(c.evaluationCount() == 1);
    CHECK(c.lruShadowHits() > c.fifoShadowHits());
    CHECK(c.activePolicy() == AdaptiveCache::Mode::LRU);
    CHECK(c.policySwitchCount() == 1);
    CHECK(c.policyName() == "ADAPTIVE (LRU)");
}

void testAdaptiveTieKeepsPolicy()
{
    AdaptiveCache c(2, 10, 5, AdaptiveCache::Mode::Automatic);
    std::string v;
    for (int i = 0; i < 10; ++i)
        c.get("u" + std::to_string(i), v);
    CHECK(c.evaluationCount() == 1);
    CHECK(c.policySwitchCount() == 0);
    CHECK(c.activePolicy() == AdaptiveCache::Mode::FIFO);
}

void testAdaptiveSwitchKeepsContents()
{
    AdaptiveCache c(3, 4, 100, AdaptiveCache::Mode::FIFO);
    c.put("A", "1");
    c.put("B", "2");
    c.setMode(AdaptiveCache::Mode::LRU);
    CHECK(c.size() == 2 && c.policyName() == "LRU");
    std::string v;
    CHECK(c.get("A", v) && v == "1");
    CHECK(c.get("B", v) && v == "2");
    CHECK(c.policySwitchCount() == 0); 
}

void testAdaptiveShadowStatsIndependent()
{
    AdaptiveCache a(3, 20, 5, AdaptiveCache::Mode::Automatic);
    feedHotAndStream(a, 60);
    CHECK(a.evaluationCount() > 1);
    CHECK(a.stats().hits + a.stats().misses == 60);
    AdaptiveCache f(3, 20, 5, AdaptiveCache::Mode::FIFO);
    FIFOCache ref(3);
    std::string v;
    int stream = 0, stream2 = 0;
    for (int i = 0; i < 60; ++i)
    {
        const std::string k1 = (i % 2 == 0) ? "H" : "S" + std::to_string(stream++);
        const std::string k2 = (i % 2 == 0) ? "H" : "S" + std::to_string(stream2++);
        if (!f.get(k1, v)) f.put(k1, "x");
        if (!ref.get(k2, v)) ref.put(k2, "x");
    }
    CHECK(f.stats().hits == ref.stats().hits);
    CHECK(f.stats().misses == ref.stats().misses);
    CHECK(f.stats().evictions == ref.stats().evictions);
}

void testAdaptiveWindowBound()
{
    AdaptiveCache c(5, 3, 100, AdaptiveCache::Mode::FIFO);
    c.put("x", "1");
    std::string v;
    for (int i = 0; i < 6; ++i)
        c.get("x", v);
    CHECK(c.requestsInWindow() == 3);
}

void testAdaptivePutRemoveNotInWindow()
{
    AdaptiveCache c(3, 10, 5, AdaptiveCache::Mode::Automatic);
    c.put("A", "1");
    c.remove("A");
    CHECK(c.requestsInWindow() == 0);
}

void testAdaptiveClearAndEvictions()
{
    AdaptiveCache c(1, 5, 100);
    c.put("A", "1");
    c.put("B", "2");
    CHECK(c.stats().evictions == 1);
    c.clear();
    CHECK(c.size() == 0 && c.requestsInWindow() == 0);
    CHECK(c.stats().evictions == 1); 
}

void testAdaptiveManualMode()
{
    AdaptiveCache c(3);
    c.setMode(AdaptiveCache::Mode::LRU);
    CHECK(c.policyName() == "LRU");
    c.setMode(AdaptiveCache::Mode::FIFO);
    CHECK(c.policyName() == "FIFO");
    c.setMode(AdaptiveCache::Mode::Automatic);
    CHECK(c.policyName().find("ADAPTIVE") == 0);
}


void testWorkloads()
{
    const auto repeated = Workload::generateRepeatedHotSet(157, 4, 17);
    CHECK(repeated.size() == 157);
    for (const auto &key : repeated)
        CHECK(key == "0" || key == "1" || key == "2" || key == "3");
    CHECK(repeated == Workload::generateRepeatedHotSet(157, 4, 17)); // reproducible

    const auto scan = Workload::generateSequentialScan(5, 10);
    CHECK(scan.size() == 5 && scan[0] == "10" && scan[4] == "14");

    const auto changing = Workload::generateChangingHotSet(20, 3, 10, 0, 10, 9);
    CHECK(changing.size() == 20);
    for (int i = 0; i < 10; ++i)
        CHECK(std::stoi(changing[i]) >= 0 && std::stoi(changing[i]) <= 2);
    for (int i = 10; i < 20; ++i)
        CHECK(std::stoi(changing[i]) >= 10 && std::stoi(changing[i]) <= 12);

    const auto mixed = Workload::generateScanWithHotSet(2, 3, 4, 100);
    CHECK(mixed.size() == 6 + 4 + 6);
    CHECK(mixed[6] == "100" && mixed[9] == "103" && mixed[10] == "0");
}

void testWorkloadInvalidInputs()
{
    CHECK(throws<std::invalid_argument>([] { Workload::generateSequentialScan(-1); }));
    CHECK(throws<std::invalid_argument>([] { Workload::generateChangingHotSet(10, 3, 5, 0, 2); }));
    CHECK(throws<std::invalid_argument>([] { Workload::generateRepeatedHotSet(10, 0); }));
    CHECK(throws<std::invalid_argument>([] { Workload::generateScanWithHotSet(5, 1, 3, 2); }));
}

int main()
{
    testDList();
    testHashTable();
    testFifoInsertGet();
    testFifoSpecExample();
    testFifoUpdateKeepsPosition();
    testFifoRemove();
    testCapacityOneAndInvalid();
    testLruSpecExample();
    testLruMissDoesNotReorder();
    testLruPutExistingMovesToFront();
    testLruRemove();
    testClear();
    testRingBuffer();
    testAdaptiveEvaluationTiming();
    testAdaptiveSwitchesToLru();
    testAdaptiveTieKeepsPolicy();
    testAdaptiveSwitchKeepsContents();
    testAdaptiveShadowStatsIndependent();
    testAdaptiveWindowBound();
    testAdaptivePutRemoveNotInWindow();
    testAdaptiveClearAndEvictions();
    testAdaptiveManualMode();
    testWorkloads();
    testWorkloadInvalidInputs();

    if (failures == 0)
        std::cout << "All tests passed (" << checks << " checks).\n";
    else
        std::cout << failures << " of " << checks << " checks FAILED.\n";
    return failures == 0 ? 0 : 1;
}
