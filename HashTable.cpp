#include "HashTable.hpp"

using namespace std;


HashTable::HashTable()
{
    bucketCount = 16;
    count = 0;
    buckets = new Entry *[bucketCount]();
}


HashTable::~HashTable()
{
    clear();
    delete[] buckets;
}

// محاسبه مقدار هش کلید
size_t HashTable::hashKey(const string &s)
{
    size_t h = 5381;

    for (size_t i = 0; i < s.size(); ++i)
    {
        h = h * 33 + static_cast<unsigned char>(s[i]);
    }

    return h;
}

// پیدا کردن شماره خانه کلید در جدول
size_t HashTable::indexFor(const string &key, size_t n)
{
    return hashKey(key) % n;
}

// پیدا کردن یک کلید
Node *HashTable::find(const string &key) const
{
    Entry *e = buckets[indexFor(key, bucketCount)];

    while (e != nullptr)
    {
        if (e->key == key)
        {
            return e->node;
        }

        e = e->next;
    }

    return nullptr;
}

// اضافه کردن یک کلید به جدول
void HashTable::insert(const string &key, Node *node)
{
    size_t idx = indexFor(key, bucketCount);

    Entry *e = buckets[idx];

    while (e != nullptr)
    {
        if (e->key == key)
        {
            e->node = node;
            return;
        }

        e = e->next;
    }

    // اگر جدول پر شد اندازه‌ی آن بیشتر شود
    if ((count + 1) * 4 > bucketCount * 3)
    {
        rehash(bucketCount * 2);
        idx = indexFor(key, bucketCount);
    }

    Entry *ne = new Entry();
    ne->key = key;
    ne->node = node;
    ne->next = buckets[idx];

    buckets[idx] = ne;
    ++count;
}

// حذف یک کلید از جدول
bool HashTable::erase(const string &key)
{
    size_t idx = indexFor(key, bucketCount);

    Entry *cur = buckets[idx];
    Entry *prev = nullptr;

    while (cur != nullptr)
    {
        if (cur->key == key)
        {
            if (prev == nullptr)
            {
                buckets[idx] = cur->next;
            }
            else
            {
                prev->next = cur->next;
            }

            delete cur;
            --count;

            return true;
        }

        prev = cur;
        cur = cur->next;
    }

    return false;
}

// پاک کردن همه اطلاعات جدول
void HashTable::clear()
{
    for (size_t i = 0; i < bucketCount; ++i)
    {
        Entry *cur = buckets[i];

        while (cur != nullptr)
        {
            Entry *nxt = cur->next;
            delete cur;
            cur = nxt;
        }

        buckets[i] = nullptr;
    }

    count = 0;
}

// تعداد کلیدهای جدول
size_t HashTable::size() const
{
    return count;
}

// بررسی خالی بودن جدول
bool HashTable::empty() const
{
    return count == 0;
}

// تغییر اندازه جدول
void HashTable::rehash(size_t newCount)
{
    Entry **nb = new Entry *[newCount]();

    for (size_t i = 0; i < bucketCount; ++i)
    {
        Entry *cur = buckets[i];

        while (cur != nullptr)
        {
            Entry *nxt = cur->next;
            size_t idx = indexFor(cur->key, newCount);

            cur->next = nb[idx];
            nb[idx] = cur;

            cur = nxt;
        }
    }

    delete[] buckets;

    buckets = nb;
    bucketCount = newCount;
}