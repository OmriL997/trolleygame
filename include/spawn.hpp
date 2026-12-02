#pragma once

namespace trolley {

constexpr int kInitialSpawnInterval = 5;
constexpr int kMinSpawnInterval = 2;

inline int calculate_spawn_interval(int score) {
    if (score >= 55) return kMinSpawnInterval;
    if (score >= 35) return kMinSpawnInterval+1;
    if (score >= 15) return kMinSpawnInterval+2;
    return kInitialSpawnInterval;
}

} // namespace trolley