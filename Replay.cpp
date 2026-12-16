#include "Replay.h"
#include <cctype>
#include <random>
#include <fstream>
#include <sstream>

std::vector<Request> generateOps(int length, unsigned int seed)
{
    std::vector<Request> ops;

    if (length <= 0)
        return ops;

    std::mt19937 rng(seed);

    for (int i = 0; i < length; i++)
    {
        Request req;

        req.key = std::string(1, static_cast<char>('A' + rng() % 8));

        int r = static_cast<int>(rng() % 100);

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
    for (const Request &req : ops)
    {
        if (req.key.empty())
            return false;

        if (req.type != "GET" &&
            req.type != "PUT" &&
            req.type != "REMOVE")
            return false;

        if (req.type == "PUT" && req.value.empty())
            return false;
    }

    std::ofstream out(path);

    if (!out)
        return false;

    for (const Request &req : ops)
    {
        out << req.type << " " << req.key;

        if (req.type == "PUT")
            out << " " << req.value;

        out << "\n";
    }

    return static_cast<bool>(out);
}

bool loadOps(const std::string &path, std::vector<Request> &ops,
             std::string &error)
{
    error.clear();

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
        ++lineNo;

        std::istringstream ls(line);
        Request req;

        if (!(ls >> req.type))
            continue;

        for (std::size_t i = 0; i < req.type.size(); ++i)
        {
            req.type[i] = static_cast<char>(
                std::toupper(static_cast<unsigned char>(req.type[i])));
        }

        bool ok = false;

        if (req.type == "GET" || req.type == "REMOVE")
        {
            ok = static_cast<bool>(ls >> req.key);
        }
        else if (req.type == "PUT")
        {
            ok = static_cast<bool>(ls >> req.key >> req.value);
        }

        std::string extra;

        if (ok && (ls >> extra))
            ok = false;

        if (!ok || req.key.empty() ||
            (req.type == "PUT" && req.value.empty()))
        {
            error = "invalid command at line " + std::to_string(lineNo);
            return false;
        }

        result.push_back(req);
    }

    if (in.bad())
    {
        error = "error while reading file '" + path + "'";
        return false;
    }

    ops = result;
    return true;
}

void runOps(Cache &cache, const std::vector<Request> &ops)
{
    std::string out;

    for (const Request &req : ops)
    {
        if (req.type == "GET")
        {
            cache.get(req.key, out);
        }
        else if (req.type == "PUT")
        {
            cache.put(req.key, req.value);
        }
        else if (req.type == "REMOVE")
        {
            cache.remove(req.key);
        }
    }
}