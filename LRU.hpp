#pragma once
#include <stdexcept>
#include <vector>
#include <utility>
#include <string>
#include <algorithm>
#include "Cache.hpp"
#include "Dlist.hpp"
#include "HashTable.hpp"
using namespace std;

class LRUCache : public Cache
{
public:
    explicit LRUCache(size_t cap);


    // گرفتن مقدار یک کلید
    bool get(const string &key, string &out) override;
    

    // اضافه کردن اطلاعات 
    void put(const string &key, const string &value) override;

    // حذف یک کلید 
    bool remove(const string &key) override;

    // پاک کردن همه اطلاعات کش
    void clear() override;


    vector<pair<string, string>> display() const override;
    

    size_t size() const override;
   
 
    size_t capacity() const override;
    

    string policyName() const override;
   

private:
    size_t cap_;
    DList order_; 
    HashTable index_;

    // حذف کم استفاده ترین اطلاعات
    void evictLeastRecent();

};