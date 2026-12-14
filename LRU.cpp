#include "LRU.hpp"
#include <algorithm>

using namespace std;

LRUCache::LRUCache(size_t cap)
{
    cap_ = cap;

    if (cap == 0)
    {
        throw invalid_argument("capacity must be positive");
    }
}

bool LRUCache::get(const string &key, string &out)
{
    Node *n = index_.find(key);

    if (n == nullptr)
    {
        ++st.misses;
        return false;
    }

    ++st.hits;

    order_.moveToFront(n);
    out = n->value;

    return true;
}

void LRUCache::put(const string &key, const string &value)
{
    Node *n = index_.find(key);

    if (n != nullptr)
    {
        n->value = value;
        order_.moveToFront(n);
        return;
    }

    if (order_.size() >= cap_)
    {
        evictLeastRecent();
    }

    Node *nn = new Node(key, value);

    order_.pushFront(nn);
    index_.insert(key, nn);
}

bool LRUCache::remove(const string &key)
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

void LRUCache::clear()
{
    index_.clear();
    order_.clear();
}

vector<pair<string, string>> LRUCache::display() const
{
    vector<pair<string, string>> v;

    for (Node *n = order_.begin(); n != order_.end(); n = n->next)
    {
        v.push_back(make_pair(n->key, n->value));
    }

    reverse(v.begin(), v.end());

    return v;
}

size_t LRUCache::size() const
{
    return order_.size();
}

size_t LRUCache::capacity() const
{
    return cap_;
}

string LRUCache::policyName() const
{
    return "LRU";
}

void LRUCache::evictLeastRecent()
{
    Node *victim = order_.back();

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