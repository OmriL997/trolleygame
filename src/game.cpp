#include "game.hpp"
#include "spawn.hpp"
#include <algorithm>

namespace trolley {
Game::Game() { reset(); }
void Game::reset() {
    selected_ = 1; score_ = 0; misses_ = 0; junctions_ = 0; phase_ = Phase::Playing;
    activeObstacleCount_ = 0; ticksSinceSpawn_ = 0; spawn_obstacle();
}
void Game::move_left() {
    if (phase_ == Phase::Playing) selected_ = std::max(0, selected_ - 1);
}
void Game::move_right() {
    if (phase_ == Phase::Playing) selected_ = std::min(kTracks - 1, selected_ + 1);
}
void Game::tick() {
    if (phase_ != Phase::Playing)
        return;
    int i = 0;
    while (i < activeObstacleCount_) {
        auto& obstacle = activeObstacles_[i];
        ++obstacle.position;
        // Obstacle reached the trolley.
        if (obstacle.position >= kObstaclePositions) {
            if (selected_ == obstacle.track) {
                ++misses_;
            } else {
                score_ += kSuccessScore;
            }
            ++junctions_;
            // Remove the resolved obstacle.
            for (int j = i; j < activeObstacleCount_ - 1; ++j) {
                activeObstacles_[j] = activeObstacles_[j + 1];
            }
            --activeObstacleCount_;
            if (misses_ >= 3) {
                phase_ = Phase::GameOver;
                return;
            }
            // Do not increment i: another obstacle may have shifted into this slot.
        } else {
            ++i;
        }
    }
    ++ticksSinceSpawn_;
    if (ticksSinceSpawn_ >= calculate_spawn_interval(score_)) {
        spawn_obstacle();
    }
}
Snapshot Game::snapshot() const {
    Snapshot s;
    s.selected_track = selected_;
    s.score = score_;
    s.misses = misses_;
    s.completed_junctions = junctions_;
    s.phase = phase_;
    s.trolley[selected_] = true;
    for (int i = 0; i < misses_; ++i) {
        s.segments[
            static_cast<std::size_t>(Segment::Miss1) + i
        ] = true;
    }
    s.segments[
        static_cast<std::size_t>(Segment::Junction)
    ] = true;
    for (int i = 0; i < activeObstacleCount_; ++i) {
        const auto& obstacle = activeObstacles_[i];

        s.obstacles[obstacle.track][obstacle.position] = true;
    }
    // Temporary compatibility fields.
    s.ticks_until_junction =
        calculate_spawn_interval(score_) - ticksSinceSpawn_;
    if (activeObstacleCount_ > 0) {
        s.blocked_track = activeObstacles_[0].track;
        s.obstacle_position = activeObstacles_[0].position;
    }
    s.segments[
        static_cast<std::size_t>(Segment::Warning)
    ] = s.ticks_until_junction <= 2;
    return s;
}
void Game::spawn_obstacle() {
    if (activeObstacleCount_ >= kMaxActiveObstacles)
        return;
    for (int i = 0; i < activeObstacleCount_; ++i) { // At least one empty column between obstacles.
        if (activeObstacles_[i].position <= 1)
            return;
    }
    std::uniform_int_distribution<int> trackDist(0, kTracks - 1);
    activeObstacles_[activeObstacleCount_] = {
        trackDist(rng_),
        0
    };
    ++activeObstacleCount_;
    ticksSinceSpawn_ = 0;
}
}// namespace trolley
