#pragma once
#include <cstddef>
#include <string>
#include <vector>
#include "Cache.h"
#include "Replay.h"

void runKeys(Cache &cache, const std::vector<std::string> &keys);
void compareKeys(const std::vector<std::string> &keys, std::size_t capacity);
void compareRequests(const std::vector<Request> &reqs, std::size_t capacity);