
#include "Workload.h"

#include <limits>
#include <random>
#include <stdexcept>

namespace
{

    void validateKeyRange(int startKey, int count)
    {
        if (count < 0)
        {
            throw std::invalid_argument("The number of requests cannot be negative.");
        }

        if (count == 0)
        {
            return;
        }

        const long long lastKey = static_cast<long long>(startKey) + count - 1;

        if (lastKey > std::numeric_limits<int>::max())
        {
            throw std::out_of_range("The generated key range exceeds the int limit.");
        }
    }

    int randomKeyFromSet(int startKey, int setSize, std::mt19937 &generator)
    {
        std::uniform_int_distribution<int> distribution(startKey, startKey + setSize - 1);

        return distribution(generator);
    }

}

std::vector<int> Workload::generateRepeatedHotSet(int requestCount, int hotSetSize, unsigned int seed)
{
    if (requestCount < 0)
    {
        throw std::invalid_argument("The number of requests cannot be negative.");
    }

    if (hotSetSize <= 0)
    {
        throw std::invalid_argument("The hot set size must be greater than zero.");
    }

    validateKeyRange(0, hotSetSize);

    std::vector<int> requests;
    requests.reserve(static_cast<std::size_t>(requestCount));

    std::mt19937 generator(seed);

    for (int i = 0; i < requestCount; ++i)
    {
        int key = randomKeyFromSet(0, hotSetSize, generator);
        requests.push_back(key);
    }

    return requests;
}

std::vector<int> Workload::generateSequentialScan(int requestCount, int startKey)
{
    validateKeyRange(startKey, requestCount);

    std::vector<int> requests;
    requests.reserve(static_cast<std::size_t>(requestCount));

    for (int i = 0; i < requestCount; ++i)
    {
        requests.push_back(startKey + i);
    }

    return requests;
}

std::vector<int> Workload::generateChangingHotSet(int requestCount, int hotSetSize, int phaseLength, int firstStartKey, int secondStartKey, unsigned int seed)
{
    if (requestCount < 0)
    {
        throw std::invalid_argument("The number of requests cannot be negative.");
    }

    if (hotSetSize <= 0)
    {
        throw std::invalid_argument("The hot set size must be greater than zero.");
    }

    if (phaseLength < 0 || phaseLength > requestCount)
    {
        throw std::invalid_argument("The phase length must be between zero and request count.");
    }

    validateKeyRange(firstStartKey, hotSetSize);
    validateKeyRange(secondStartKey, hotSetSize);

    const long long firstEnd = static_cast<long long>(firstStartKey) + hotSetSize - 1;

    const long long secondEnd = static_cast<long long>(secondStartKey) + hotSetSize - 1;

    const bool rangesOverlap = static_cast<long long>(firstStartKey) <= secondEnd && static_cast<long long>(secondStartKey) <= firstEnd;

    if (rangesOverlap)
    {
        throw std::invalid_argument("The two hot sets must contain different keys.");
    }

    std::vector<int> requests;
    requests.reserve(static_cast<std::size_t>(requestCount));

    std::mt19937 generator(seed);

    for (int i = 0; i < requestCount; ++i)
    {

        if (i < phaseLength)
        {
            int key = randomKeyFromSet(firstStartKey, hotSetSize, generator);

            requests.push_back(key);
        }
        else
        {
            int key = randomKeyFromSet(secondStartKey, hotSetSize, generator);

            requests.push_back(key);
        }
    }

    return requests;
}
