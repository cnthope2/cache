#pragma once
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

class RingBuffer
{
public:
    explicit RingBuffer(std::size_t capacity)
        : data_(capacity), head_(0), count_(0)
    {
        if (capacity == 0)
            throw std::invalid_argument("window size must be positive");
    }

    void push(const std::string &key)
    {
        const std::size_t cap = data_.size();
        if (count_ < cap)
        {
            data_[(head_ + count_) % cap] = key;
            ++count_;
        }
        else
        {
            data_[head_] = key;
            head_ = (head_ + 1) % cap;
        }
    }

    const std::string &at(std::size_t i) const
    {
        if (i >= count_)
            throw std::out_of_range("ring buffer index");
        return data_[(head_ + i) % data_.size()];
    }

    std::size_t size() const { return count_; }
    std::size_t capacity() const { return data_.size(); }

    void clear()
    {
        head_ = 0;
        count_ = 0;
    }

private:
    std::vector<std::string> data_;
    std::size_t head_;
    std::size_t count_;
};
