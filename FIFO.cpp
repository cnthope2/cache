#include "FIFO.h"

FIFOCache::FIFOCache(std::size_t cap)
{
    cap_ = cap;

    if (cap == 0)
    {
        throw std::invalid_argument("capacity must be positive");
    }
}

bool FIFOCache::get(const std::string &key, std::string &out)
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

void FIFOCache::put(const std::string &key, const std::string &value)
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

bool FIFOCache::remove(const std::string &key)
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

std::vector<std::pair<std::string, std::string>> FIFOCache::display() const
{
    std::vector<std::pair<std::string, std::string>> v;

    for (Node *n = order_.begin(); n != order_.end(); n = n->next)
    {
        v.push_back(std::make_pair(n->key, n->value));
    }

    return v;
}

std::size_t FIFOCache::size() const
{
    return order_.size();
}

std::size_t FIFOCache::capacity() const
{
    return cap_;
}

std::string FIFOCache::policyName() const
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