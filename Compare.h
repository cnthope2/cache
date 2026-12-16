#pragma once
#include <cstddef>
#include <string>
#include <vector>
#include "Cache.h"
#include "Replay.h"

void runKeys(Cache &cache, const std::vector<std::string> &keys);
void compareKeys(const std::vector<std::string> &keys, std::size_t capacity, std::size_t window = 100, std::size_t interval = 25);
void compareRequests(const std::vector<Request> &reqs, std::size_t capacity, std::size_t window = 100, std::size_t interval = 25);