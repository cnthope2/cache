#include "Replay.h"
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>

std::vector<Request> generateOps(int length, unsigned int seed)
{
    std::vector<Request> ops;

    std::srand(seed);

    for (int i = 0; i < length; i++)
    {
        Request req;

        req.key = std::string(1, static_cast<char>('A' + std::rand() % 8));

        int r = std::rand() % 100;

        if (r < 60)
        {
            req.type = "GET";
        }
        else if (r < 90)
        {
            req.type = "PUT";
            req.value = std::to_string(i + 1);
        }
        else
        {
            req.type = "REMOVE";
        }

        ops.push_back(req);
    }

    return ops;
}

bool saveOps(const std::vector<Request> &ops, const std::string &path)
{
    std::ofstream out(path);

    if (!out)
    {
        return false;
    }

    for (std::size_t i = 0; i < ops.size(); i++)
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

bool loadOps(const std::string &path, std::vector<Request> &ops, std::string &error)
{
    std::ifstream in(path);

    if (!in)
    {
        error = "cannot open file '" + path + "'";
        return false;
    }

    std::vector<Request> result;
    std::string line;
    int lineNo = 0;

    while (std::getline(in, line))
    {
        lineNo++;

        std::istringstream ls(line);
        Request req;

        if (!(ls >> req.type))
        {
            continue;
        }

        for (std::size_t i = 0; i < req.type.size(); i++)
        {
            req.type[i] = static_cast<char>(
                std::toupper(static_cast<unsigned char>(req.type[i])));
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
            error = "invalid command at line " + std::to_string(lineNo);
            return false;
        }

        result.push_back(req);
    }

    ops = result;
    return true;
}

void runOps(Cache &cache, const std::vector<Request> &ops)
{
    std::string out;

    for (std::size_t i = 0; i < ops.size(); i++)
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