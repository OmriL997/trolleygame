#pragma once

namespace trolley {

constexpr int kInitialSpawnInterval = 5;
constexpr int kMinSpawnInterval = 2;

inline int calculate_spawn_interval(int score) {
    if (score >= 55) return 2;
    if (score >= 35) return 3;
    if (score >= 15) return 4;
    return kInitialSpawnInterval;
}

} // namespace trolley