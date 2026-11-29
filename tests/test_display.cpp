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

    std::cout << "Display tests passed.\n";
}