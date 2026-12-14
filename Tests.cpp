#include "Adaptive.h"
#include "FIFO.hpp"
#include "LRU.hpp"
#include "Workload.h"
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>

static int checks = 0;
#define CHECK(x) do { assert(x); ++checks; } while (false)

void testAdaptiveBasics() 
{
    AdaptiveCache c(3, 10, 2);
    c.put("A", "1");
    c.put("B", "2");
    std::string value;
    CHECK(c.get("A", value));
    CHECK(value == "1");
    CHECK(c.stats().hits == 1);
    CHECK(c.requestsInWindow() == 1);
    CHECK(c.evaluationCount() == 0);
    c.get("missing", value);
    CHECK(c.evaluationCount() == 1);
    CHECK(c.requestsInWindow() == 2);
}

void testAdaptiveBothPoliciesReceiveWrites() 
{
    AdaptiveCache c(2, 10, 100);
    c.put("A", "1");
    c.put("B", "2");
    c.setMode(AdaptiveCache::Mode::FIFO);
    std::string value;
    CHECK(c.get("A", value));
    c.setMode(AdaptiveCache::Mode::LRU);
    CHECK(c.get("A", value));
    CHECK(value == "1");
}

void testAdaptiveWindowBound() 
{
    AdaptiveCache c(5, 3, 100);
    c.put("x", "1");
    std::string value;
    c.get("x", value);
    c.get("x", value);
    c.get("x", value);
    c.get("x", value);
    CHECK(c.requestsInWindow() == 3);
}

void testAdaptiveManualMode() 
{
    AdaptiveCache c(3);
    c.setMode(AdaptiveCache::Mode::FIFO);
    CHECK(c.policyName() == "FIFO");
    c.setMode(AdaptiveCache::Mode::LRU);
    CHECK(c.policyName() == "LRU");
    c.setMode(AdaptiveCache::Mode::Automatic);
    CHECK(c.policyName().find("ADAPTIVE") == 0);
}

void testWorkloads() 
{
    const auto repeated = Workload::generateRepeatedHotSet(157, 4, 17);
    CHECK(repeated.size() == 157);
    for (const auto& key : repeated) CHECK(key == "0" || key == "1" || key == "2" || key == "3");

    const auto scan = Workload::generateSequentialScan(5, 10);
    CHECK(scan.size() == 5);
    CHECK(scan[0] == "10" && scan[4] == "14");

    const auto changing = Workload::generateChangingHotSet(20, 3, 10, 0, 10, 9);
    CHECK(changing.size() == 20);
    for (int i = 0; i < 10; ++i) CHECK(changing[i] >= "0" && changing[i] <= "2");
    for (int i = 10; i < 20; ++i) CHECK(changing[i] >= "10" && changing[i] <= "12");
}

void testWorkloadInvalidInputs() 
{
    bool threw = false;
    try { Workload::generateSequentialScan(-1); }
    catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);

    threw = false;
    try { Workload::generateChangingHotSet(10, 3, 5, 0, 2); }
    catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
}

void testAdaptiveStatsAndClear() 
{
    AdaptiveCache c(1, 5, 100);
    c.put("A", "1");
    c.put("B", "2");
    CHECK(c.stats().evictions == 1);
    c.clear();
    CHECK(c.size() == 0);
    CHECK(c.stats().evictions == 1);
}

int main() 
{
    testAdaptiveBasics();
    testAdaptiveBothPoliciesReceiveWrites();
    testAdaptiveWindowBound();
    testAdaptiveManualMode();
    testWorkloads();
    testWorkloadInvalidInputs();
    testAdaptiveStatsAndClear();
    std::cout << "All project tests passed (" << checks << " checks).\n";
    return 0;
}
