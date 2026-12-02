#include "display.hpp"
#include <cassert>
#include <chrono>
#include <iostream>

using namespace trolley;
using namespace std::chrono_literals;

namespace {

void testInitialState() {
    DisplayController display;
    assert(display.state() == DisplayState::Playing);
    assert(!display.game_over_visible());
}

void testCollisionDuration() {
    DisplayController display;
    const auto duration = std::chrono::milliseconds(kCollisionDurationMs);
    display.start_collision();
    assert(display.state() == DisplayState::Collision);
    display.advance(duration - 1ms);
    assert(display.state() == DisplayState::Collision);
    display.advance(1ms);
    assert(display.state() == DisplayState::Playing);
}

void testCollisionRestart() {
    DisplayController display;
    const auto duration = std::chrono::milliseconds(kCollisionDurationMs);
    display.start_collision();
    display.advance(duration - 100ms);
    assert(display.state() == DisplayState::Collision);
    // Starting another collision resets its timer.
    display.start_collision();
    display.advance(duration - 1ms);
    assert(display.state() == DisplayState::Collision);
    display.advance(1ms);
    assert(display.state() == DisplayState::Playing);
}

void testNonPositiveElapsed() {
    DisplayController display;
    display.start_collision();
    display.advance(0ms);
    display.advance(-100ms);
    assert(display.state() == DisplayState::Collision);
    display.advance(std::chrono::milliseconds(kCollisionDurationMs));
    assert(display.state() == DisplayState::Playing);
}

void testGameOverBlink() {
    DisplayController display;
    const auto halfPeriod = std::chrono::milliseconds(kBlinkHalfPeriodMs);
    display.start_game_over();
    assert(display.state() == DisplayState::GameOverBlink);
    assert(display.game_over_visible());
    // Each half-period alternates visibility.
    for (int step = 1; step <= kGameOverBlinks * 2; ++step) {
        display.advance(halfPeriod - 1ms);
        if (step < kGameOverBlinks * 2) {
            assert(display.state() == DisplayState::GameOverBlink);
            assert(display.game_over_visible() == ((step - 1) % 2 == 0));
        }
        display.advance(1ms);
        if (step < kGameOverBlinks * 2) {
            assert(display.state() == DisplayState::GameOverBlink);
            assert(display.game_over_visible() == (step % 2 == 0));
        } else {
            assert(display.state() ==
                   DisplayState::GameOverIdle);
            assert(display.game_over_visible());
        }
    }
    // The final Game Over sprite stays visible.
    display.advance(5000ms);
    assert(display.state() == DisplayState::GameOverIdle);
    assert(display.game_over_visible());
}

void testLargeElapsed() {
    DisplayController display;
    const auto halfPeriod = std::chrono::milliseconds(kBlinkHalfPeriodMs);
    display.start_game_over();
    display.advance(halfPeriod * (kGameOverBlinks * 2));
    assert(display.state() == DisplayState::GameOverIdle);
    assert(display.game_over_visible());
}

void testReset() {
    DisplayController display;
    display.start_collision();
    display.reset();
    assert(display.state() == DisplayState::Playing);
    assert(!display.game_over_visible());
    display.start_game_over();
    display.advance(std::chrono::milliseconds(kBlinkHalfPeriodMs));
    display.reset();
    assert(display.state() == DisplayState::Playing);
    assert(!display.game_over_visible());
    // Restarting Game Over begins with a visible sprite.
    display.start_game_over();
    assert(display.state() == DisplayState::GameOverBlink);
    assert(display.game_over_visible());
}
} // namespace
int main() {
    testInitialState();
    testCollisionDuration();
    testCollisionRestart();
    testNonPositiveElapsed();
    testGameOverBlink();
    testLargeElapsed();
    testReset();
    std::cout << "All display tests passed.\n";
}