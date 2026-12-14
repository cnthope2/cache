#include "FIFO.hpp"

using namespace std;

FIFOCache::FIFOCache(size_t cap)
{
    cap_ = cap;

    if (cap == 0)
    {
        throw invalid_argument("capacity must be positive");
    }
}
bool FIFOCache::get(const string &key, string &out)
{
    Node *n = index_.find(key);

    if (n == nullptr)
    {
        ++st.misses;
        return false;
    }

    ++st.hits;
    out = n->value;

    return true;
}

void FIFOCache::put(const string &key, const string &value)
{
    Node *n = index_.find(key);

    if (n != nullptr)
    {
        n->value = value;
        return;
    }

    if (order_.size() >= cap_)
    {
        evictOldest();
    }

    Node *nn = new Node(key, value);

    order_.pushBack(nn);
    index_.insert(key, nn);
}

bool FIFOCache::remove(const string &key)
{
    Node *n = index_.find(key);

    if (n == nullptr)
    {
        return false;
    }

    index_.erase(key);
    order_.unlink(n);
    delete n;

    return true;
}

void FIFOCache::clear()
{
    index_.clear();
    order_.clear();
}

vector<pair<string, string>> FIFOCache::display() const
{
    vector<pair<string, string>> v;

    for (Node *n = order_.begin(); n != order_.end(); n = n->next)
    {
        v.push_back(make_pair(n->key, n->value));
    }

    return v;
}

size_t FIFOCache::size() const
{
    return order_.size();
}

size_t FIFOCache::capacity() const
{
    return cap_;
}

string FIFOCache::policyName() const
{
    return "FIFO";
}

void FIFOCache::evictOldest()
{
    Node *victim = order_.front();

    if (victim == nullptr)
    {
        return;
    }

    lastEvicted = victim->key;

    index_.erase(victim->key);
    order_.unlink(victim);
    delete victim;

    ++st.evictions;
}