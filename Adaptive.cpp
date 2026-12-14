#include "Adaptive.h"
#include "FIFO.hpp"
#include "LRU.hpp"
#include <stdexcept>

AdaptiveCache::AdaptiveCache(std::size_t capacity, std::size_t windowSize, std::size_t evaluationInterval)
    : fifoShadow_(new FIFOCache(capacity)),
      lruShadow_(new LRUCache(capacity)),
      mode_(Mode::Automatic),
      activePolicy_(Mode::LRU),
      capacity_(capacity),
      windowLimit_(windowSize),
      evaluationInterval_(evaluationInterval),
      requestsSinceEvaluation_(0),
      evaluationCount_(0),
      policySwitchCount_(0)
{
    if (capacity == 0)
        throw std::invalid_argument("capacity must be positive");
    if (windowSize == 0)
        throw std::invalid_argument("window size must be positive");
    if (evaluationInterval == 0)
        throw std::invalid_argument("evaluation interval must be positive");
}

Cache &AdaptiveCache::activeCache()
{
    return activePolicy_ == Mode::FIFO ? *fifoShadow_ : *lruShadow_;
}
const Cache &AdaptiveCache::activeCache() const
{
    return activePolicy_ == Mode::FIFO ? *fifoShadow_ : *lruShadow_;
}

bool AdaptiveCache::get(const std::string &key, std::string &out)
{
    std::string fifoValue, lruValue;
    const bool fifoHit = fifoShadow_->get(key, fifoValue);
    const bool lruHit = lruShadow_->get(key, lruValue);

    const bool activeHit = activePolicy_ == Mode::FIFO ? fifoHit : lruHit;
    if (activeHit)
    {
        ++st.hits;
        out = activePolicy_ == Mode::FIFO ? fifoValue : lruValue;
    }
    else
    {
        ++st.misses;
    }

    rollingWindow_.push_back(WindowResult{fifoHit, lruHit});
    if (rollingWindow_.size() > windowLimit_)
        rollingWindow_.pop_front();

    ++requestsSinceEvaluation_;
    if (mode_ == Mode::Automatic && requestsSinceEvaluation_ >= evaluationInterval_)
    {
        evaluatePolicy();
    }
    return activeHit;
}

void AdaptiveCache::put(const std::string &key, const std::string &value)
{
    const std::size_t before = activeCache().stats().evictions;
    fifoShadow_->put(key, value);
    lruShadow_->put(key, value);
    const std::size_t after = activeCache().stats().evictions;
    if (after > before)
        st.evictions += after - before;
}

bool AdaptiveCache::remove(const std::string &key)
{
    const bool fifoRemoved = fifoShadow_->remove(key);
    const bool lruRemoved = lruShadow_->remove(key);
    return activePolicy_ == Mode::FIFO ? fifoRemoved : lruRemoved;
}

void AdaptiveCache::clear()
{
    fifoShadow_->clear();
    lruShadow_->clear();
    rollingWindow_.clear();
    requestsSinceEvaluation_ = 0;
}

std::vector<std::pair<std::string, std::string>> AdaptiveCache::display() const
{
    return activeCache().display();
}
std::size_t AdaptiveCache::size() const { return activeCache().size(); }
std::size_t AdaptiveCache::capacity() const { return capacity_; }

std::string AdaptiveCache::policyName() const
{
    const std::string active = activePolicy_ == Mode::FIFO ? "FIFO" : "LRU";
    return mode_ == Mode::Automatic ? "ADAPTIVE (" + active + ")" : active;
}

void AdaptiveCache::setMode(Mode mode)
{
    mode_ = mode;
    if (mode == Mode::FIFO)
        activePolicy_ = Mode::FIFO;
    else if (mode == Mode::LRU)
        activePolicy_ = Mode::LRU;
}

AdaptiveCache::Mode AdaptiveCache::mode() const { return mode_; }

double AdaptiveCache::hitRateFor(bool fifo) const
{
    if (rollingWindow_.empty())
        return 0.0;
    std::size_t hits = 0;
    for (const WindowResult &r : rollingWindow_)
        if (fifo ? r.fifoHit : r.lruHit)
            ++hits;
    return 100.0 * static_cast<double>(hits) /
           static_cast<double>(rollingWindow_.size());
}

void AdaptiveCache::evaluatePolicy()
{
    ++evaluationCount_;
    requestsSinceEvaluation_ = 0;
    if (mode_ != Mode::Automatic || rollingWindow_.empty())
        return;

    const double fifoRate = hitRateFor(true);
    const double lruRate = hitRateFor(false);
    const Mode best = fifoRate > lruRate ? Mode::FIFO : (lruRate > fifoRate ? Mode::LRU : activePolicy_);

    if (best != activePolicy_)
    {
        activePolicy_ = best;
        ++policySwitchCount_;
    }
}

std::size_t AdaptiveCache::evaluationCount() const { return evaluationCount_; }
std::size_t AdaptiveCache::policySwitchCount() const { return policySwitchCount_; }
std::size_t AdaptiveCache::windowSize() const { return windowLimit_; }
std::size_t AdaptiveCache::requestsInWindow() const { return rollingWindow_.size(); }
double AdaptiveCache::fifoWindowHitRate() const { return hitRateFor(true); }
double AdaptiveCache::lruWindowHitRate() const { return hitRateFor(false); }
