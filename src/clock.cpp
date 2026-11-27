#include "clock.hpp"
#include <stdexcept>
namespace trolley {
GameClock::GameClock(std::chrono::milliseconds interval) : interval_(interval) {
    if (interval_.count() <= 0) throw std::invalid_argument("tick interval must be positive");
}
void GameClock::set_interval(std::chrono::milliseconds interval) {
    if (interval.count() <= 0) {
        throw std::invalid_argument("tick interval must be positive");
    }
    interval_ = interval;
}
void GameClock::advance(std::chrono::milliseconds elapsed, Game& game) {
    if (elapsed.count() <= 0 || game.snapshot().phase == Phase::GameOver) return;
    accumulated_ += elapsed;
    while (accumulated_ >= interval_ && game.snapshot().phase == Phase::Playing) {
        accumulated_ -= interval_;
        game.tick();
    }
    if (game.snapshot().phase == Phase::GameOver) accumulated_ = std::chrono::milliseconds(0);
}
void GameClock::reset() { accumulated_ = std::chrono::milliseconds(0); }
double GameClock::progress() const {
    return static_cast<double>(accumulated_.count()) / static_cast<double>(interval_.count());
}
} // namespace trolley
