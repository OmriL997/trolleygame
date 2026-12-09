#pragma once

namespace trolley {
constexpr int kInitialSpawnInterval = 5;
constexpr int kMinSpawnInterval = 2;
constexpr int kFirstSpawnThreshold = 20;
constexpr int kSecondSpawnThreshold = 60;
constexpr int kThirdSpawnThreshold = 150;
inline int calculate_spawn_interval(int score) {
    if (score >= kThirdSpawnThreshold) return kMinSpawnInterval;
    if (score >= kSecondSpawnThreshold) return kMinSpawnInterval + 1;
    if (score >= kFirstSpawnThreshold) return kMinSpawnInterval + 2;
    return kInitialSpawnInterval;
}
} // namespace trolley
