#include "game.hpp"
#include "clock.hpp"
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
    std::cout << "Clock tests passed.\n";
}
