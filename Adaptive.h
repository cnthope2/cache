#pragma once
#include "Cache.hpp"
#include "RingBuffer.h"
#include <memory>
#include <string>
#include <utility>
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

    explicit AdaptiveCache(std::size_t capacity,
                           std::size_t windowSize = 100,
                           std::size_t evaluationInterval = 25,
                           Mode mode = Mode::FIFO);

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
    Mode activePolicy() const;

    void evaluatePolicy();
    std::size_t evaluationCount() const;
    std::size_t policySwitchCount() const;
    std::size_t windowSize() const;
    std::size_t evaluationInterval() const;
    std::size_t requestsInWindow() const;
    double fifoWindowHitRate() const;
    double lruWindowHitRate() const;
    std::size_t fifoShadowHits() const;
    std::size_t lruShadowHits() const;

private:
    std::unique_ptr<Cache> main_;
    std::unique_ptr<Cache> fifoShadow_;
    std::unique_ptr<Cache> lruShadow_;
    Mode mode_;
    Mode active_;
    std::size_t capacity_;
    std::size_t windowLimit_;
    std::size_t interval_;
    RingBuffer window_;
    bool firstEvalDone_;
    std::size_t getsSinceEval_;
    std::size_t evaluationCount_;
    std::size_t switchCount_;
    std::size_t lastFifoHits_;
    std::size_t lastLruHits_;
    std::size_t lastEvalSize_;

    static std::unique_ptr<Cache> makeCache(Mode policy, std::size_t cap);
    void switchTo(Mode policy);
    void absorb(const CacheStats &before);
};
