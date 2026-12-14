#pragma once
#include "Cache.hpp"
#include <deque>
#include <memory>
#include <string>
#include <vector>

class AdaptiveCache : public Cache
{
public:
    enum class Mode
    {
        Automatic,
        FIFO,
        LRU
    };

    explicit AdaptiveCache(std::size_t capacity, std::size_t windowSize = 100, std::size_t evaluationInterval = 25);

    bool get(const std::string &key, std::string &out) override;
    void put(const std::string &key, const std::string &value) override;
    bool remove(const std::string &key) override;
    void clear() override;
    std::vector<std::pair<std::string, std::string>> display() const override;
    std::size_t size() const override;
    std::size_t capacity() const override;
    std::string policyName() const override;

    void setMode(Mode mode);
    Mode mode() const;
    void evaluatePolicy();
    std::size_t evaluationCount() const;
    std::size_t policySwitchCount() const;
    std::size_t windowSize() const;
    std::size_t requestsInWindow() const;
    double fifoWindowHitRate() const;
    double lruWindowHitRate() const;

private:
    struct WindowResult
    {
        bool fifoHit;
        bool lruHit;
    };

    std::unique_ptr<Cache> fifoShadow_;
    std::unique_ptr<Cache> lruShadow_;
    Mode mode_;
    Mode activePolicy_;
    std::size_t capacity_;
    std::size_t windowLimit_;
    std::size_t evaluationInterval_;
    std::size_t requestsSinceEvaluation_;
    std::size_t evaluationCount_;
    std::size_t policySwitchCount_;
    std::deque<WindowResult> rollingWindow_;

    Cache &activeCache();
    const Cache &activeCache() const;
    double hitRateFor(bool fifo) const;
};
