#pragma once
#include <algorithm>

namespace trolley {
constexpr int kInitialTickMs = 1000;
constexpr int kAccelerationStepMs = 100;
constexpr int kSuccessesPerLevel = 10;
constexpr int kMinimumTickMs = 100;

// Returns the tick interval in milliseconds.
inline int calculate_tick_ms(int score, int success_score) {
    int acceleration_level = score / (success_score * kSuccessesPerLevel);
    int new_interval = kInitialTickMs - (acceleration_level * kAccelerationStepMs);
    return std::max(new_interval, kMinimumTickMs);
}

}