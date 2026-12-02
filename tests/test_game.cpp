#include "game.hpp"
#include "spawn.hpp"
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
    assert(g.snapshot().score == kSuccessScore);
    assert(g.snapshot().completed_junctions == 1);
    int blockedTrack = g.snapshot().blocked_track;
    while (g.snapshot().selected_track < blockedTrack) {
        g.move_right();
    }
    while (g.snapshot().selected_track > blockedTrack) {
        g.move_left();
    }
    for (int i = 0; i < kStartingTicks; ++i) {
        g.tick();
    }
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
    Game matrixTest;
    for (int i = 0; i < kStartingTicks*2; ++i) {
        matrixTest.tick();
        auto snap = matrixTest.snapshot();
        int activeSegments = 0;
        for (int track = 0; track < kTracks; ++track) {
            for (int pos = 0; pos < kObstaclePositions; ++pos) {
                if (snap.obstacles[track][pos]) {
                    ++activeSegments;
                }
            }
        }
        assert(activeSegments == 1);
        assert(snap.obstacles[snap.blocked_track][snap.obstacle_position]);
    }
    Game trolleyTest;
    auto snap = trolleyTest.snapshot();
    assert(snap.trolley[1]);
    assert(!snap.trolley[0]);
    assert(!snap.trolley[2]);
    trolleyTest.move_left();
    assert(trolleyTest.snapshot().trolley[0]);
    assert(!trolleyTest.snapshot().trolley[1]);
    assert(!trolleyTest.snapshot().trolley[2]);
    for (int i = 0; i < 2; i++) trolleyTest.move_right();
    assert(!trolleyTest.snapshot().trolley[0]);
    assert(!trolleyTest.snapshot().trolley[1]);
    assert(trolleyTest.snapshot().trolley[2]);
    trolleyTest.reset();
    assert(trolleyTest.snapshot().trolley[1]);
    Game randomTest;
    for (int i = 0; i < 100; ++i) {
        auto snap = randomTest.snapshot();
        assert(snap.blocked_track >= 0);
        assert(snap.blocked_track < kTracks);
        for (int tick = 0; tick < kStartingTicks; ++tick) {
            randomTest.tick();
        }
        if (randomTest.snapshot().phase == Phase::GameOver) {
            randomTest.reset();
        }
    }
    assert(calculate_spawn_interval(0) == 5);
    assert(calculate_spawn_interval(14) == 5);
    assert(calculate_spawn_interval(15) == 4);
    assert(calculate_spawn_interval(34) == 4);
    assert(calculate_spawn_interval(35) == 3);
    assert(calculate_spawn_interval(54) == 3);
    assert(calculate_spawn_interval(55) == 2);
    assert(calculate_spawn_interval(100) == 2);
    Game obstacleStorageTest;
    for (int tick = 0; tick < kStartingTicks * 3; ++tick) {
        auto snap = obstacleStorageTest.snapshot();
        int obstacleCount = 0;
        for (int track = 0; track < kTracks; ++track) {
            for (int pos = 0; pos < kObstaclePositions; ++pos) {
                if (snap.obstacles[track][pos]) {
                    ++obstacleCount;
                }
            }
        }
        assert(obstacleCount == 1);
        obstacleStorageTest.tick();
        if (obstacleStorageTest.snapshot().phase == Phase::GameOver) {
            obstacleStorageTest.reset();
        }
    }
    Game independentMovementTest;
    for (int position = 0; position < kObstaclePositions; ++position) {
        auto snap = independentMovementTest.snapshot();
        int activeCount = 0;
        for (int track = 0; track < kTracks; ++track) {
            for (int pos = 0; pos < kObstaclePositions; ++pos) {
                if (snap.obstacles[track][pos]) {
                    ++activeCount;
                    assert(pos == position);
                }
            }
        }
        assert(activeCount == 1);
        if (position < kObstaclePositions - 1) {
            independentMovementTest.tick();
        }
    }
    Game multipleObstacleTest;
    for (int tick = 0; tick < 200; ++tick) {
        auto snap = multipleObstacleTest.snapshot();
        int count = 0;
        bool occupiedColumns[kObstaclePositions] = {};
        for (int track = 0; track < kTracks; ++track) {
            for (int pos = 0; pos < kObstaclePositions; ++pos) {
                if (snap.obstacles[track][pos]) {
                    ++count;
                    // No two obstacles in the same column.
                    assert(!occupiedColumns[pos]);
                    occupiedColumns[pos] = true;
                }
            }
        }
        assert(count <= kMaxActiveObstacles);
        // At least one empty column between obstacles.
        for (int pos = 0; pos < kObstaclePositions - 1; ++pos) {
            assert(!(occupiedColumns[pos] && occupiedColumns[pos + 1]));
        }
        multipleObstacleTest.tick();
        if (multipleObstacleTest.snapshot().phase == Phase::GameOver) {
            multipleObstacleTest.reset();
        }
    }
    std::cout << "All tests passed.\n";
}
