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
    g.set_acceleration(true);
    for(int i=0;i<15;++i)g.tick(); // 5+5+5 ticks, after 3 junctions becomes 4
    assert(g.snapshot().completed_junctions==3);
    assert(g.snapshot().ticks_until_junction==4);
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
    assert(calculate_tick_ms(0, 10) == 1000);
    assert(calculate_tick_ms(90, 10) == 1000);
    assert(calculate_tick_ms(100, 10) == 950);
    assert(calculate_tick_ms(200, 10) == 900);
    assert(calculate_tick_ms(300, 10) == 850);
    assert(calculate_tick_ms(1600, 10) == 200);
    assert(calculate_tick_ms(2000, 10) == 200);
    std::cout << "Clock tests passed.\n";
}
