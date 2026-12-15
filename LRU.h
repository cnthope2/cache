#pragma once
#include <stdexcept>
#include <vector>
#include <utility>
#include <string>
#include <algorithm>
#include "Cache.h"
#include "DList.h"
#include "HashTable.h"

class LRUCache : public Cache
{
public:
    explicit LRUCache(std::size_t cap);

    bool get(const std::string &key, std::string &out) override;

    void put(const std::string &key, const std::string &value) override;

    bool remove(const std::string &key) override;

    void clear() override;

    std::vector<std::pair<std::string, std::string>> display() const override;

    std::size_t size() const override;

    std::size_t capacity() const override;

    std::string policyName() const override;

private:
    std::size_t cap_;
    DList order_;
    HashTable index_;

    void evictLeastRecent();
};