#pragma once
#include <stdexcept>
#include "Cache.hpp"
#include "DList.hpp"
#include "HashTable.hpp"
using namespace std;

class FIFOCache : public Cache
{
public:
    FIFOCache(size_t cap);
    // گرفتن مقدار 
    bool get(const string &key, string &out) override;

    // اضافه کردن اطلاعات 
    void put(const string &key, const string &value) override;

    // حذف یک کلید از کش
    bool remove(const string &key) override;

    // پاک کردن همه اطلاعات
    void clear() override;

    // نمایش اطلاعات 
    vector<pair<string, string>> display() const override;

    size_t size() const override;

    // ظرفیت
    size_t capacity() const override;

    // نام روش
    string policyName() const override;

private:
    size_t cap_;
    DList order_;
    HashTable index_;

    void evictOldest();
};