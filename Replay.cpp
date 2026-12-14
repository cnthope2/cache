#include "Replay.hpp"
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>

using namespace std;

vector<Request> generateOps(int length, unsigned int seed)
{
    vector<Request> ops;

    srand(seed);

    for (int i = 0; i < length; i++)
    {
        Request req;

        req.key = string(1, static_cast<char>('A' + rand() % 8));

        int r = rand() % 100;

        if (r < 60)
        {
            req.type = "GET";
        }
        else if (r < 90)
        {
            req.type = "PUT";
            req.value = to_string(i + 1);
        }
        else
        {
            req.type = "REMOVE";
        }

        ops.push_back(req);
    }

    return ops;
}

bool saveOps(const vector<Request> &ops, const string &path)
{
    ofstream out(path);

    if (!out)
    {
        return false;
    }

    for (size_t i = 0; i < ops.size(); i++)
    {
        out << ops[i].type << " " << ops[i].key;

        if (ops[i].type == "PUT")
        {
            out << " " << ops[i].value;
        }

        out << "\n";
    }

    return true;
}

bool loadOps(const string &path, vector<Request> &ops, string &error)
{
    ifstream in(path);

    if (!in)
    {
        error = "cannot open file '" + path + "'";
        return false;
    }

    vector<Request> result;
    string line;
    int lineNo = 0;

    while (getline(in, line))
    {
        lineNo++;

        istringstream ls(line);
        Request req;

        if (!(ls >> req.type))
        {
            continue;
        }

        for (size_t i = 0; i < req.type.size(); i++)
        {
            req.type[i] = static_cast<char>(
                toupper(static_cast<unsigned char>(req.type[i])));
        }

        bool ok = false;

        if (req.type == "GET" || req.type == "REMOVE")
        {
            if (ls >> req.key)
            {
                ok = true;
            }
        }
        else if (req.type == "PUT")
        {
            if (ls >> req.key >> req.value)
            {
                ok = true;
            }
        }

        if (!ok)
        {
            error = "invalid command at line " + to_string(lineNo);
            return false;
        }

        result.push_back(req);
    }

    ops = result;
    return true;
}

void runOps(Cache &cache, const vector<Request> &ops)
{
    string out;

    for (size_t i = 0; i < ops.size(); i++)
    {
        if (ops[i].type == "GET")
        {
            cache.get(ops[i].key, out);
        }
        else if (ops[i].type == "PUT")
        {
            cache.put(ops[i].key, ops[i].value);
        }
        else
        {
            cache.remove(ops[i].key);
        }
    }
}