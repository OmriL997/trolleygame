#include "display.hpp"

namespace trolley {
DisplayController::DisplayController() = default;
DisplayState DisplayController::state() const {
    return state_;
}
void DisplayController::start_collision() {
    state_ = DisplayState::Collision;
    elapsed_ = std::chrono::milliseconds(0);
}
void DisplayController::advance(std::chrono::milliseconds elapsed) {
    if (elapsed.count() <= 0) {return;}
    if (state_ == DisplayState::Collision) {
        elapsed_ += elapsed;
        if (elapsed_ >= std::chrono::milliseconds(kCollisionDurationMs)) {
            state_ = DisplayState::Playing;
            elapsed_ = std::chrono::milliseconds(0);
        }
    }
    else if (state_ == DisplayState::GameOverBlink) {
        elapsed_ += elapsed;
        while (elapsed_ >= std::chrono::milliseconds(kBlinkHalfPeriodMs)) {
            elapsed_ -= std::chrono::milliseconds(kBlinkHalfPeriodMs);
            blink_steps_++;
            if (blink_steps_ >= kGameOverBlinks * 2) {
                state_ = DisplayState::GameOverIdle;
                break;
            }
        }
    }
}
void DisplayController::start_game_over() {
    state_ = DisplayState::GameOverBlink;
    elapsed_ = std::chrono::milliseconds(0);
    blink_steps_ = 0;
}
bool DisplayController::game_over_visible() const {
    if (state_ == DisplayState::GameOverBlink) {
        return blink_steps_ % 2 == 0;
    }
    else if (state_ == DisplayState::GameOverIdle) {
        return true;
    }
    return false;
}
void DisplayController::reset() {
    state_ = DisplayState::Playing;
    elapsed_ = std::chrono::milliseconds(0);
    blink_steps_ = 0;
}
}