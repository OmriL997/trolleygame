#include "display.hpp"
#include <cassert>
#include <chrono>
#include <iostream>

using namespace trolley;
using namespace std::chrono_literals;
int main() {
    DisplayController display;
    assert(display.state() == DisplayState::Playing);
    display.start_collision();
    assert(display.state() == DisplayState::Collision);
    display.advance(399ms);
    assert(display.state() == DisplayState::Collision);
    display.advance(1ms);
    assert(display.state() == DisplayState::Playing);
    display.advance(-100ms);
    assert(display.state() == DisplayState::Playing);
    display.start_collision();
    assert(display.state() == DisplayState::Collision);
    display.advance(300ms);
    assert(display.state() == DisplayState::Collision);
    display.start_collision();
    assert(display.state() == DisplayState::Collision);
    display.advance(399ms);
    assert(display.state() == DisplayState::Collision);
    display.advance(1ms);
    assert(display.state() == DisplayState::Playing);
    display.start_game_over();
    assert(display.state() == DisplayState::GameOverBlink);
    assert(display.game_over_visible());
    // Before the first transition: still visible
    display.advance(399ms);
    assert(display.state() == DisplayState::GameOverBlink);
    assert(display.game_over_visible());
    // 400ms: invisible
    display.advance(1ms);
    assert(display.state() == DisplayState::GameOverBlink);
    assert(!display.game_over_visible());
    // 800ms: visible again
    display.advance(400ms);
    assert(display.state() == DisplayState::GameOverBlink);
    assert(display.game_over_visible());
    // 1200ms: invisible
    display.advance(400ms);
    assert(display.state() == DisplayState::GameOverBlink);
    assert(!display.game_over_visible());
    // 1600ms: visible
    display.advance(400ms);
    assert(display.state() == DisplayState::GameOverBlink);
    assert(display.game_over_visible());
    // 2000ms: invisible
    display.advance(400ms);
    assert(display.state() == DisplayState::GameOverBlink);
    assert(!display.game_over_visible());
    // 2400ms: blinking ends, sprite remains visible
    display.advance(400ms);
    assert(display.state() == DisplayState::GameOverIdle);
    assert(display.game_over_visible());
    // Reset returns to normal display
    display.reset();
    assert(display.state() == DisplayState::Playing);
    assert(!display.game_over_visible());
    assert(display.state() == DisplayState::Playing);
    std::cout << "Display tests passed.\n";
}