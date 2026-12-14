#include <iostream>
#include <cassert>
#include "FIFO.hpp"
#include "LRU.hpp"
using namespace std;

static int passed = 0;
#define CHECK(cond)   \
    do                \
    {                 \
        assert(cond); \
        ++passed;     \
    } while (0)

static string keys(const Cache &c)
{
    string s;
    for (auto &p : c.display())
        s += p.first;
    return s;
}

void testPutGet()
{
    FIFOCache c(3);
    c.put("A", "1");
    string v;
    CHECK(c.get("A", v) && v == "1");
    CHECK(c.stats().hits == 1);
}

void testMissingKey()
{
    LRUCache c(3);
    string v;
    CHECK(!c.get("Z", v));
    CHECK(c.stats().misses == 1);
}

void testUpdateNoDuplicate()
{
    FIFOCache f(3);
    f.put("A", "1");
    f.put("A", "2");
    string v;
    CHECK(f.size() == 1);
    CHECK(f.get("A", v) && v == "2");

    LRUCache l(3);
    l.put("A", "1");
    l.put("A", "2");
    CHECK(l.size() == 1);
    CHECK(l.get("A", v) && v == "2");
}

void testRemove()
{
    LRUCache c(3);
    c.put("A", "1");
    string v;
    CHECK(c.remove("A"));
    CHECK(!c.get("A", v));
    CHECK(!c.remove("A")); // کلید ناموجود
    CHECK(c.size() == 0);
}

void testFIFOEviction()
{
    FIFOCache c(3);
    c.put("A", "1");
    c.put("B", "2");
    c.put("C", "3");
    string v;
    c.get("A", v); // GET نباید ترتیب رو عوض کنه
    c.put("D", "4");
    CHECK(keys(c) == "BCD");
    CHECK(c.stats().evictions == 1);
}

void testFIFOUpdateKeepsPosition()
{
    FIFOCache c(3);
    c.put("A", "1");
    c.put("B", "2");
    c.put("C", "3");
    c.put("A", "9"); // جای A ثابت می‌مونه
    c.put("D", "4");
    CHECK(keys(c) == "BCD");
}

void testLRUEviction()
{
    LRUCache c(3);
    c.put("A", "1");
    c.put("B", "2");
    c.put("C", "3");
    string v;
    c.get("A", v);
    c.put("D", "4");
    CHECK(keys(c) == "CAD"); // LRU -> MRU
    CHECK(c.stats().evictions == 1);
}

void testLRUUpdateRefreshes()
{
    LRUCache c(3);
    c.put("A", "1");
    c.put("B", "2");
    c.put("C", "3");
    c.put("A", "9"); // A به MRU می‌ره
    c.put("D", "4");
    CHECK(keys(c) == "CAD");
}

void testLRUMissDoesNotReorder()
{
    LRUCache c(3);
    c.put("A", "1");
    c.put("B", "2");
    c.put("C", "3");
    string v;
    c.get("Z", v);
    CHECK(keys(c) == "ABC");
}

void testCapacityOne()
{
    FIFOCache f(1);
    f.put("A", "1");
    f.put("B", "2");
    CHECK(keys(f) == "B");
    LRUCache l(1);
    l.put("A", "1");
    l.put("B", "2");
    CHECK(keys(l) == "B");
}

void testInvalidCapacity()
{
    bool threw = false;
    try
    {
        FIFOCache c(0);
    }
    catch (const invalid_argument &)
    {
        threw = true;
    }
    CHECK(threw);
    threw = false;
    try
    {
        LRUCache c(0);
    }
    catch (const invalid_argument &)
    {
        threw = true;
    }
    CHECK(threw);
}

void testClear()
{
    LRUCache c(3);
    c.put("A", "1");
    c.put("B", "2");
    c.clear();
    string v;
    CHECK(c.size() == 0);
    CHECK(!c.get("A", v));
    c.put("C", "3"); // بعد از clear باید کار کنه
    CHECK(c.size() == 1);
}

void testManyKeysRehash()
{
    LRUCache c(1000);
    for (int i = 0; i < 1000; ++i)
        c.put("k" + to_string(i), "v");
    string v;
    CHECK(c.size() == 1000);
    for (int i = 0; i < 1000; ++i)
        CHECK(c.get("k" + to_string(i), v));
}

int main()
{
    testPutGet();
    testMissingKey();
    testUpdateNoDuplicate();
    testRemove();
    testFIFOEviction();
    testFIFOUpdateKeepsPosition();
    testLRUEviction();
    testLRUUpdateRefreshes();
    testLRUMissDoesNotReorder();
    testCapacityOne();
    testInvalidCapacity();
    testClear();
    testManyKeysRehash();
    cout << "All tests passed (" << passed << " checks)\n";
    return 0;
}