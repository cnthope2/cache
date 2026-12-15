#pragma once
#include <string>
#include <vector>

class Workload
{
public:
    static std::vector<std::string> generateRepeatedHotSet(int requestCount, int hotSetSize, unsigned int seed = 1);

    static std::vector<std::string> generateSequentialScan(int requestCount, int startKey = 0);

    static std::vector<std::string> generateChangingHotSet(int requestCount, int hotSetSize, int phaseLength, int firstStartKey, int secondStartKey, unsigned int seed = 1);
    
    static std::vector<std::string> generateScanWithHotSet(int hotSetSize, int hotRounds, int scanLength, int scanStartKey = 1000);
};
