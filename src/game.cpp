#include "game.hpp"
#include <algorithm>

namespace trolley {
Game::Game() { reset(); }
void Game::reset() {
    selected_ = 1; blocked_ = 0; remaining_ = kStartingTicks;
    score_ = 0; misses_ = 0; junctions_ = 0; phase_ = Phase::Playing;
}
void Game::move_left() {
    if (phase_ == Phase::Playing) selected_ = std::max(0, selected_ - 1);
}
void Game::move_right() {
    if (phase_ == Phase::Playing) selected_ = std::min(kTracks - 1, selected_ + 1);
}
void Game::set_acceleration(bool enabled) { acceleration_ = enabled; }
void Game::next_junction() {
    ++junctions_;
    // Deterministic first prototype: rotating blocked tracks, no RNG dependency.
    blocked_ = (junctions_ * 2) % kTracks;
    // V2 default: fixed junction duration. Optional future accelerated mode.
    remaining_ = kStartingTicks;
}
void Game::tick() {
    const int success_score = 10;
    if (phase_ != Phase::Playing) return;
    if (--remaining_ > 0) return;
    if (selected_ == blocked_) {
        ++misses_;
        if (misses_ >= 3) { phase_ = Phase::GameOver; remaining_ = 0; return; }
    } else { score_ += success_score; }
    next_junction();
}
Snapshot Game::snapshot() const {
    Snapshot s;
    s.selected_track = selected_; s.blocked_track = blocked_; s.obstacle_position = std::min(kStartingTicks - remaining_, kStartingTicks - 1);
    s.ticks_until_junction = remaining_; s.score = score_;
    s.misses = misses_; s.completed_junctions = junctions_; s.phase = phase_;
    s.segments[static_cast<std::size_t>(Segment::TrolleyTop) + selected_] = true;
    s.segments[static_cast<std::size_t>(Segment::BlockTop) + blocked_] = true;
    s.segments[static_cast<std::size_t>(Segment::Junction)] = true;
    s.segments[static_cast<std::size_t>(Segment::Warning)] = remaining_ <= 2;
    for (int i = 0; i < misses_; ++i)
        s.segments[static_cast<std::size_t>(Segment::Miss1) + i] = true;
    s.obstacles[blocked_][s.obstacle_position] = true;
    return s;
}
} // namespace trolley
