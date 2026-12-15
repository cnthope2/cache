#include "Workload.h"
#include <limits>
#include <random>
#include <stdexcept>

namespace
{
    void validateCount(int count)
    {
        if (count < 0)
            throw std::invalid_argument("request count cannot be negative");
    }
    void validateRange(int start, int count)
    {
        validateCount(count);
        if (count == 0)
            return;
        const long long last = static_cast<long long>(start) + count - 1;
        if (last > std::numeric_limits<int>::max())
            throw std::out_of_range("key range exceeds integer limit");
    }
    std::string keyOf(int value) { return std::to_string(value); }
}

std::vector<std::string> Workload::generateRepeatedHotSet(
    int requestCount, int hotSetSize, unsigned int seed)
{
    validateCount(requestCount);
    if (hotSetSize <= 0)
        throw std::invalid_argument("hot set size must be positive");
    validateRange(0, hotSetSize);

    std::mt19937 rng(seed);
    std::vector<std::string> result;
    result.reserve(static_cast<std::size_t>(requestCount));

    std::vector<int> weighted;
    weighted.push_back(0);
    weighted.push_back(0);
    if (hotSetSize > 1)
    {
        weighted.push_back(1);
        weighted.push_back(1);
    }
    for (int i = 2; i < hotSetSize; ++i)
        weighted.push_back(i);

    std::uniform_int_distribution<std::size_t> pick(0, weighted.size() - 1);
    for (int i = 0; i < requestCount; ++i)
        result.push_back(keyOf(weighted[pick(rng)]));
    return result;
}

std::vector<std::string> Workload::generateSequentialScan(
    int requestCount, int startKey)
{
    validateRange(startKey, requestCount);
    std::vector<std::string> result;
    result.reserve(static_cast<std::size_t>(requestCount));
    for (int i = 0; i < requestCount; ++i)
        result.push_back(keyOf(startKey + i));
    return result;
}

std::vector<std::string> Workload::generateChangingHotSet(
    int requestCount, int hotSetSize, int phaseLength,
    int firstStartKey, int secondStartKey, unsigned int seed)
{
    validateCount(requestCount);
    if (hotSetSize <= 0)
        throw std::invalid_argument("hot set size must be positive");
    if (phaseLength < 0 || phaseLength > requestCount)
        throw std::invalid_argument("phase length must be within request count");

    validateRange(firstStartKey, hotSetSize);
    validateRange(secondStartKey, hotSetSize);
    const long long firstEnd = static_cast<long long>(firstStartKey) + hotSetSize - 1;
    const long long secondEnd = static_cast<long long>(secondStartKey) + hotSetSize - 1;
    if (static_cast<long long>(firstStartKey) <= secondEnd &&
        static_cast<long long>(secondStartKey) <= firstEnd)
        throw std::invalid_argument("the two hot sets must not overlap");

    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> offset(0, hotSetSize - 1);
    std::vector<std::string> result;
    result.reserve(static_cast<std::size_t>(requestCount));

    for (int i = 0; i < requestCount; ++i)
    {
        const int start = i < phaseLength ? firstStartKey : secondStartKey;
        result.push_back(keyOf(start + offset(rng)));
    }
    return result;
}

std::vector<std::string> Workload::generateScanWithHotSet(
    int hotSetSize, int hotRounds, int scanLength, int scanStartKey)
{
    if (hotSetSize <= 0)
        throw std::invalid_argument("hot set size must be positive");
    if (hotRounds < 0)
        throw std::invalid_argument("hot rounds cannot be negative");
    validateCount(scanLength);
    validateRange(scanStartKey, scanLength);
    if (scanStartKey < hotSetSize)
        throw std::invalid_argument("scan keys must not overlap the hot set");

    std::vector<std::string> result;
    for (int r = 0; r < hotRounds; ++r)
        for (int k = 0; k < hotSetSize; ++k)
            result.push_back(keyOf(k));
    for (int i = 0; i < scanLength; ++i)
        result.push_back(keyOf(scanStartKey + i));
    for (int r = 0; r < hotRounds; ++r)
        for (int k = 0; k < hotSetSize; ++k)
            result.push_back(keyOf(k));
    return result;
}
