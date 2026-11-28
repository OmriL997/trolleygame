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
}
void DisplayController::start_game_over() {
    state_ = DisplayState::GameOverBlink;
    elapsed_ = std::chrono::milliseconds(0);
    blink_steps_ = 0;
}
}