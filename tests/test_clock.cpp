#include "game.hpp"
#include "clock.hpp"
#include "speed.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <stdexcept>
using namespace trolley;
using namespace std::chrono_literals;
int main() {
    Game g;
    GameClock clock(800ms);
    clock.advance(799ms,g);
    assert(g.snapshot().ticks_until_junction==5);
    clock.advance(1ms,g);
    assert(g.snapshot().ticks_until_junction==4);
    clock.advance(3200ms,g);
    assert(g.snapshot().completed_junctions==1);
    assert(g.snapshot().ticks_until_junction==5); // fixed duration by default
    assert(g.snapshot().score==10);
    clock.reset();
    assert(clock.progress()==0);
    g.reset();
    bool caught=false;
    try { GameClock bad(0ms); } catch(const std::invalid_argument&) { caught=true; }
    assert(caught);
    GameClock speedTest(std::chrono::milliseconds(1000));
    speedTest.set_interval(std::chrono::milliseconds(950));
    assert(speedTest.interval() == std::chrono::milliseconds(950));
    Game speedGame;
    speedTest.advance(std::chrono::milliseconds(949), speedGame);
    assert(speedGame.snapshot().obstacle_position == 0);
    speedTest.advance(std::chrono::milliseconds(1), speedGame);
    assert(speedGame.snapshot().obstacle_position == 1);
    speedTest.advance(std::chrono::milliseconds(950), speedGame);
    assert(speedGame.snapshot().obstacle_position == 2);
    assert(calculate_tick_ms(0, kSuccessScore) == 1000);
    assert(calculate_tick_ms(9, kSuccessScore) == 1000);
    assert(calculate_tick_ms(10, kSuccessScore) == 900);
    assert(calculate_tick_ms(19, kSuccessScore) == 900);
    assert(calculate_tick_ms(20, kSuccessScore) == 800);
    assert(calculate_tick_ms(70, kSuccessScore) == 300);
    assert(calculate_tick_ms(80, kSuccessScore) == 200);
    assert(calculate_tick_ms(90, kSuccessScore) == 100);
    assert(calculate_tick_ms(100, kSuccessScore) == 100);
    std::cout << "Clock tests passed.\n";
}
