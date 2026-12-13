
#ifndef WORKLOAD_H
#define WORKLOAD_H

#include <vector>

class Workload
{
public:
    static std::vector<int> generateRepeatedHotSet(int requestCount, int hotSetSize, unsigned int seed = 1);

    static std::vector<int> generateSequentialScan(int requestCount, int startKey = 0);

    static std::vector<int> generateChangingHotSet(int requestCount, int hotSetSize, int phaseLength, int firstStartKey, int secondStartKey, unsigned int seed = 1);
};

#endif
