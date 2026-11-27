#pragma once
#include "game.hpp"
#include <chrono>

namespace trolley {
// Platform-independent deterministic scheduler. UI passes elapsed real time.
class GameClock {
public:
    explicit GameClock(std::chrono::milliseconds interval = std::chrono::milliseconds(1000));
    void set_interval(std::chrono::milliseconds interval);
    void advance(std::chrono::milliseconds elapsed, Game& game);
    void reset();
    double progress() const; // [0,1) progress toward next tick
    std::chrono::milliseconds interval() const { return interval_; }
private:
    std::chrono::milliseconds interval_;
    std::chrono::milliseconds accumulated_{0};
};
} // namespace trolley
