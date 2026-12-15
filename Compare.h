#pragma once
#include <vector>
#include <cstddef>
#include "Cache.h"
#include "Replay.h"

void runSequence(Cache& cache, const std::vector<int>& keys);
void compareFifoLru(const std::vector<int>& keys, std::size_t capacity);
void compareRequests(const std::vector<Request>& reqs, std::size_t capacity);