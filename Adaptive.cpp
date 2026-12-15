#include "Adaptive.h"
#include "FIFO.h"
#include "LRU.h"
#include <stdexcept>

std::unique_ptr<Cache> AdaptiveCache::makeCache(Mode policy, std::size_t cap)
{
    if (policy == Mode::LRU)
        return std::unique_ptr<Cache>(new LRUCache(cap));
    return std::unique_ptr<Cache>(new FIFOCache(cap));
}

AdaptiveCache::AdaptiveCache(std::size_t capacity, std::size_t windowSize,
                             std::size_t evaluationInterval, Mode mode)
    : main_(makeCache(mode == Mode::LRU ? Mode::LRU : Mode::FIFO, capacity)),
      fifoShadow_(makeCache(Mode::FIFO, capacity)),
      lruShadow_(makeCache(Mode::LRU, capacity)),
      mode_(mode),
      active_(mode == Mode::LRU ? Mode::LRU : Mode::FIFO),
      capacity_(capacity),
      windowLimit_(windowSize),
      interval_(evaluationInterval),
      window_(windowSize),
      firstEvalDone_(false),
      getsSinceEval_(0),
      evaluationCount_(0),
      switchCount_(0),
      lastFifoHits_(0),
      lastLruHits_(0),
      lastEvalSize_(0)
{
    if (windowSize == 0 || evaluationInterval == 0)
        throw std::invalid_argument("window size and evaluation interval must be positive");
}

void AdaptiveCache::absorb(const CacheStats &before)
{
    const CacheStats &now = main_->stats();
    st.hits += now.hits - before.hits;
    st.misses += now.misses - before.misses;
    st.evictions += now.evictions - before.evictions;
}

bool AdaptiveCache::get(const std::string &key, std::string &out)
{
    const CacheStats before = main_->stats();
    const bool hit = main_->get(key, out);
    absorb(before);

    window_.push(key);

    if (mode_ == Mode::Automatic)
    {
        if (!firstEvalDone_)
        {
            if (window_.size() >= windowLimit_)
                evaluatePolicy();
        }
        else if (++getsSinceEval_ >= interval_)
        {
            evaluatePolicy();
        }
    }

    return hit;
}

void AdaptiveCache::put(const std::string &key, const std::string &value)
{
    const CacheStats before = main_->stats();
    main_->put(key, value);
    absorb(before);

    if (main_->stats().evictions > before.evictions)
        lastEvicted = main_->lastEvictedKey();
}

bool AdaptiveCache::remove(const std::string &key)
{
    return main_->remove(key);
}

void AdaptiveCache::clear()
{
    main_->clear();
    fifoShadow_->clear();
    lruShadow_->clear();

    main_->resetStats();
    fifoShadow_->resetStats();
    lruShadow_->resetStats();

    lastEvicted.clear();

    window_.clear();

    firstEvalDone_ = false;
    getsSinceEval_ = 0;

    evaluationCount_ = 0;
    switchCount_ = 0;

    lastFifoHits_ = 0;
    lastLruHits_ = 0;
    lastEvalSize_ = 0;
}

std::vector<std::pair<std::string, std::string>> AdaptiveCache::display() const
{
    return main_->display();
}

std::size_t AdaptiveCache::size() const
{
    return main_->size();
}

std::size_t AdaptiveCache::capacity() const
{
    return capacity_;
}

std::string AdaptiveCache::policyName() const
{
    const std::string active = active_ == Mode::LRU ? "LRU" : "FIFO";
    return mode_ == Mode::Automatic ? "ADAPTIVE (" + active + ")" : active;
}

void AdaptiveCache::switchTo(Mode policy)
{
    if (policy == active_)
        return;

    std::unique_ptr<Cache> next = makeCache(policy, capacity_);

    for (const auto &entry : main_->display())
        next->put(entry.first, entry.second);

    main_ = std::move(next);
    active_ = policy;
}

void AdaptiveCache::setMode(Mode mode)
{
    mode_ = mode;

    if (mode == Mode::FIFO)
        switchTo(Mode::FIFO);
    else if (mode == Mode::LRU)
        switchTo(Mode::LRU);
}

AdaptiveCache::Mode AdaptiveCache::mode() const
{
    return mode_;
}

AdaptiveCache::Mode AdaptiveCache::activePolicy() const
{
    return active_;
}

void AdaptiveCache::evaluatePolicy()
{
    if (mode_ != Mode::Automatic || window_.size() == 0)
        return;

    firstEvalDone_ = true;
    getsSinceEval_ = 0;
    ++evaluationCount_;

    fifoShadow_->clear();
    fifoShadow_->resetStats();

    lruShadow_->clear();
    lruShadow_->resetStats();

    for (std::size_t i = 0; i < window_.size(); ++i)
    {
        const std::string &key = window_.at(i);
        std::string v;

        if (!fifoShadow_->get(key, v))
            fifoShadow_->put(key, "1");

        if (!lruShadow_->get(key, v))
            lruShadow_->put(key, "1");
    }

    lastFifoHits_ = fifoShadow_->stats().hits;
    lastLruHits_ = lruShadow_->stats().hits;
    lastEvalSize_ = window_.size();

    Mode best = active_;

    if (lastFifoHits_ > lastLruHits_)
        best = Mode::FIFO;
    else if (lastLruHits_ > lastFifoHits_)
        best = Mode::LRU;

    if (best != active_)
    {
        switchTo(best);
        ++switchCount_;
    }
}

std::size_t AdaptiveCache::evaluationCount() const
{
    return evaluationCount_;
}

std::size_t AdaptiveCache::policySwitchCount() const
{
    return switchCount_;
}

std::size_t AdaptiveCache::windowSize() const
{
    return windowLimit_;
}

std::size_t AdaptiveCache::evaluationInterval() const
{
    return interval_;
}

std::size_t AdaptiveCache::requestsInWindow() const
{
    return window_.size();
}

std::size_t AdaptiveCache::fifoShadowHits() const
{
    return lastFifoHits_;
}

std::size_t AdaptiveCache::lruShadowHits() const
{
    return lastLruHits_;
}

double AdaptiveCache::fifoWindowHitRate() const
{
    return lastEvalSize_ ? 100.0 * lastFifoHits_ / lastEvalSize_ : 0.0;
}

double AdaptiveCache::lruWindowHitRate() const
{
    return lastEvalSize_ ? 100.0 * lastLruHits_ / lastEvalSize_ : 0.0;
}