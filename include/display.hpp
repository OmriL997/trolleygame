#pragma once
#include <cstdint>
#include <chrono>

namespace trolley {

    constexpr int kCollisionDurationMs = 400;
    constexpr int kBlinkHalfPeriodMs = 250;
    constexpr int kGameOverBlinks = 3;

    enum class DisplayState : uint8_t {
        Playing,
        Collision,
        GameOverBlink,
        GameOverIdle
    };
    enum class VisualAsset : uint8_t {
        TrolleyMoving,
        TrolleyGameOver,
        CollisionSprite,
        LifeIcon,
        ObstacleCow
    };

    class DisplayController {
    public:
        DisplayController();
        DisplayState state() const;
        void start_collision();
        void advance(std::chrono::milliseconds elapsed);
        void start_game_over();
        bool game_over_visible() const;
        void reset();
    private:
        DisplayState state_ = DisplayState::Playing;
        std::chrono::milliseconds elapsed_{0};
        int blink_steps_ = 0;
    };
}