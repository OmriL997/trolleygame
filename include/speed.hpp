#pragma once
#include <algorithm>

namespace trolley {

    constexpr int kInitialTickMs = 1000;
    constexpr int kAccelerationStepMs = 100;
    constexpr int kLateAccelerationStepMs = 50;
    constexpr int kAccelerationThresholdMs = 500;
    constexpr int kSuccessesPerLevel = 10;
    constexpr int kMinimumTickMs = 100;

    // Returns the tick interval in milliseconds.
    inline int calculate_tick_ms(int score, int success_score) {
        const int acceleration_level = score / (success_score * kSuccessesPerLevel);

        const int levels_to_threshold = (kInitialTickMs - kAccelerationThresholdMs) / kAccelerationStepMs;
        if (acceleration_level <= levels_to_threshold) {
            return kInitialTickMs - acceleration_level * kAccelerationStepMs;
        }
        const int late_levels = acceleration_level - levels_to_threshold;
        const int new_interval = kAccelerationThresholdMs - late_levels * kLateAccelerationStepMs;
        return std::max(new_interval, kMinimumTickMs);
    }
}