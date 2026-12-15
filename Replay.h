#pragma once
#include <string>
#include <vector>
#include "Cache.h"

struct Request
{
    std::string type;
    std::string key;
    std::string value;
};

std::vector<Request> generateOps(int length, unsigned int seed);
bool saveOps(const std::vector<Request> &ops, const std::string &path);
bool loadOps(const std::string &path, std::vector<Request> &ops, std::string &error);
void runOps(Cache &cache, const std::vector<Request> &ops);