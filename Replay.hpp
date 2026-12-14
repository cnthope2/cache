#pragma once
#include <string>
#include <vector>
#include "Cache.hpp"

using namespace std;


struct Request
{
    string type;
    string key;
    string value;
};

vector<Request> generateOps(int length, unsigned int seed);
bool saveOps(const vector<Request> &ops, const string &path);
bool loadOps(const string &path, vector<Request> &ops, string &error);
void runOps(Cache &cache, const vector<Request> &ops);