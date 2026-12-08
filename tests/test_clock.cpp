#include "game.hpp"
#include "clock.hpp"
#include "speed.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <stdexcept>

using namespace trolley;
using namespace std::chrono_literals;

namespace {

int countObstacles(const Snapshot& snap) {
    int count = 0;
    for (int track = 0; track < kTracks; ++track) {
        for (int pos = 0; pos < kObstaclePositions; ++pos) {
            if (snap.obstacles[track][pos]) {
                ++count;
            }
        }
    }
    return count;
}

void testClockAccumulation() {
    Game game;
    GameClock clock(800ms);
    assert(clock.interval() == 800ms);
    assert(clock.progress() == 0.0);
    clock.advance(799ms, game);
    assert(game.snapshot().completed_junctions == 0);
    assert(game.snapshot().obstacle_position == 0);
    assert(clock.progress() > 0.0);
    assert(clock.progress() < 1.0);
    clock.advance(1ms, game);
    assert(game.snapshot().obstacle_position == 1);
    assert(game.snapshot().completed_junctions == 0);
    assert(clock.progress() == 0.0);
    // Four further ticks resolve the first obstacle.
    clock.advance(3200ms, game);
    const auto snap = game.snapshot();
    assert(snap.completed_junctions == 1);
    // Whether the first obstacle was hit is random.
    assert(snap.score + snap.misses == 1);
    assert(snap.phase == Phase::Playing);
    assert(countObstacles(snap) == 1);
    assert(snap.obstacle_position == 0);
    assert(clock.progress() == 0.0);
}

void testClockReset() {
    Game game;
    GameClock clock(1000ms);
    clock.advance(450ms, game);
    assert(clock.progress() > 0.0);
    assert(game.snapshot().completed_junctions == 0);
    clock.reset();
    assert(clock.progress() == 0.0);
    clock.advance(999ms, game);
    assert(game.snapshot().obstacle_position == 0);
    clock.advance(1ms, game);
    assert(game.snapshot().obstacle_position == 1);
}

void testInvalidIntervals() {
    bool caught = false;
    try {
        GameClock invalid(0ms);
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);
    caught = false;
    try {
        GameClock invalid(-1ms);
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);
    GameClock clock(1000ms);
    caught = false;
    try {
        clock.set_interval(0ms);
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);
    assert(clock.interval() == 1000ms);
}

void testIntervalChanges() {
    Game game;
    GameClock clock(1000ms);
    clock.set_interval(950ms);
    assert(clock.interval() == 950ms);
    clock.advance(949ms, game);
    assert(game.snapshot().obstacle_position == 0);
    clock.advance(1ms, game);
    assert(game.snapshot().obstacle_position == 1);
    clock.advance(950ms, game);
    assert(game.snapshot().obstacle_position == 2);
    clock.set_interval(500ms);
    assert(clock.interval() == 500ms);
    clock.advance(500ms, game);
    assert(game.snapshot().obstacle_position == 3);
}

void testNonPositiveElapsed() {
    Game game;
    GameClock clock(1000ms);
    const auto before = game.snapshot();
    clock.advance(0ms, game);
    clock.advance(-100ms, game);
    const auto after = game.snapshot();
    assert(after.obstacle_position == before.obstacle_position);
    assert(after.completed_junctions == before.completed_junctions);
    assert(after.score == before.score);
    assert(after.misses == before.misses);
    assert(clock.progress() == 0.0);
}

void testSpeedCalculation() {
    assert(calculate_tick_ms(0, kSuccessScore) == 1000);
    assert(calculate_tick_ms(9, kSuccessScore) == 1000);
    assert(calculate_tick_ms(10, kSuccessScore) == 900);
    assert(calculate_tick_ms(20, kSuccessScore) == 800);
    assert(calculate_tick_ms(30, kSuccessScore) == 700);
    assert(calculate_tick_ms(40, kSuccessScore) == 600);
    assert(calculate_tick_ms(49, kSuccessScore) == 600);
    assert(calculate_tick_ms(50, kSuccessScore) == 500);
    assert(calculate_tick_ms(59, kSuccessScore) == 500);
    assert(calculate_tick_ms(60, kSuccessScore) == 450);
    assert(calculate_tick_ms(70, kSuccessScore) == 400);
    assert(calculate_tick_ms(80, kSuccessScore) == 350);
    assert(calculate_tick_ms(90, kSuccessScore) == 300);
    assert(calculate_tick_ms(100, kSuccessScore) == 250);
    assert(calculate_tick_ms(110, kSuccessScore) == 200);
    assert(calculate_tick_ms(120, kSuccessScore) == 150);
    assert(calculate_tick_ms(129, kSuccessScore) == 150);
    assert(calculate_tick_ms(130, kSuccessScore) == 100);
    assert(calculate_tick_ms(140, kSuccessScore) == 100);
    assert(calculate_tick_ms(1000, kSuccessScore) == kMinimumTickMs);
}

} // namespace
int main() {
    testClockAccumulation();
    testClockReset();
    testInvalidIntervals();
    testIntervalChanges();
    testNonPositiveElapsed();
    testSpeedCalculation();
    std::cout << "All clock tests passed.\n";
}