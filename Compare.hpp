#pragma once
#include <vector>
#include <cstddef>
#include "Cache.hpp"
using namespace std;

void runSequence(Cache& cache, const vector<int>& keys);
void compareFifoLru(const vector<int>& keys, size_t capacity);