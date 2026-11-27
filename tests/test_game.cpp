#include "game.hpp"
#include <cassert>
#include <iostream>
using namespace trolley;
int main() {
    Game g;
    assert(g.snapshot().selected_track == 1);
    g.move_left(); g.move_left();
    assert(g.snapshot().selected_track == 0);
    g.move_right(); g.move_right(); g.move_right();
    assert(g.snapshot().selected_track == 2);
    g.reset();
    for (int i=0; i<kStartingTicks; ++i) g.tick();
    assert(g.snapshot().score == 10); // middle track is safe when top is blocked
    assert(g.snapshot().completed_junctions == 1);
    assert(g.snapshot().blocked_track == 2);
    g.move_right();
    for (int i=0; i<kStartingTicks; ++i) g.tick();
    assert(g.snapshot().misses == 1);
    assert(g.snapshot().segments[static_cast<std::size_t>(Segment::Miss1)]);
    g.reset();
    assert(g.snapshot().score == 0 && g.snapshot().misses == 0);
    Game movementTest;
    assert(movementTest.snapshot().obstacle_position == 0);
    for (int i = 1; i < kStartingTicks; ++i) {
        movementTest.tick();
        assert(movementTest.snapshot().obstacle_position == i);
    }
    movementTest.tick();
    assert(movementTest.snapshot().obstacle_position == 0);
    assert(movementTest.snapshot().completed_junctions == 1);
    Game gameOverTest;
    for (int miss = 0; miss < 3; ++miss) {
        int blockedTrack = gameOverTest.snapshot().blocked_track;
        while (gameOverTest.snapshot().selected_track < blockedTrack) {gameOverTest.move_right();}
        while (gameOverTest.snapshot().selected_track > blockedTrack) {gameOverTest.move_left();}
        for (int tick = 0; tick < kStartingTicks; ++tick) {gameOverTest.tick();}
    }
    assert(gameOverTest.snapshot().phase == Phase::GameOver);
    assert(gameOverTest.snapshot().misses == 3);
    assert(gameOverTest.snapshot().obstacle_position == kStartingTicks - 1);
    gameOverTest.tick();
    assert(gameOverTest.snapshot().phase == Phase::GameOver);
    assert(gameOverTest.snapshot().obstacle_position == kStartingTicks - 1);
    assert(gameOverTest.snapshot().misses == 3);
    gameOverTest.reset();
    assert(gameOverTest.snapshot().phase == Phase::Playing);
    assert(gameOverTest.snapshot().misses == 0);
    assert(gameOverTest.snapshot().obstacle_position == 0);
    std::cout << "All tests passed.\n";
}
