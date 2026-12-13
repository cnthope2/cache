#pragma once
#include <string>
#include <vector>
#include <utility>
#include <cstddef>

using namespace std;

// نگهداری تعداد درخواست های کش
struct CacheStats
{
    size_t hits = 0;
    size_t misses = 0;
    size_t evictions = 0;
};

class Cache
{
public:
    virtual ~Cache();

    // گرفتن مقدار یک کلید
    virtual bool get(const string &key, string &out) = 0;

    // اضافه کردن به کش
    virtual void put(const string &key, const string &value) = 0;

    // حذف
    virtual bool remove(const string &key) = 0;

    // پاک کردن کش
    virtual void clear() = 0;

    // نمایش اطلاعات کش
    virtual vector<pair<string, string>> display() const = 0;

  
    virtual size_t size() const = 0;

    // ظرفیت کش
    virtual size_t capacity() const = 0;

    // نام روش استفاده شده
    virtual string policyName() const = 0;

    // گرفتن آمار
    const CacheStats &stats() const;

    // صفر کردن 
    void resetStats();

    // تنظیم آمار
    void setStats(const CacheStats &s);

protected:
    CacheStats st;
};