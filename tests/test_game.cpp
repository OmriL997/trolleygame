#include "game.hpp"
#include "spawn.hpp"
#include <array>
#include <cassert>
#include <cstddef>
#include <iostream>

using namespace trolley;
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
int obstacleTrackAt(const Snapshot& snap, int position) {
    int result = -1;
    for (int track = 0; track < kTracks; ++track) {
        if (snap.obstacles[track][position]) {
            assert(result == -1);
            result = track;
        }
    }
    return result;
}

void moveToTrack(Game& game, int target) {
    assert(target >= 0 && target < kTracks);
    while (game.snapshot().selected_track < target) {
        game.move_right();
    }
    while (game.snapshot().selected_track > target) {
        game.move_left();
    }
}

void verifySnapshot(const Snapshot& snap) {
    assert(snap.selected_track >= 0);
    assert(snap.selected_track < kTracks);
    assert(snap.misses >= 0 && snap.misses <= 3);
    assert(snap.score >= 0);
    int trolleyCount = 0;
    for (int track = 0; track < kTracks; ++track) {
        if (snap.trolley[track]) {
            ++trolleyCount;
            assert(track == snap.selected_track);
        }
    }
    assert(trolleyCount == 1);
    std::array<bool, kObstaclePositions> occupied{};
    for (int pos = 0; pos < kObstaclePositions; ++pos) {
        const int track = obstacleTrackAt(snap, pos);
        occupied[pos] = track != -1;
        if (pos > 0) {
            assert(!(occupied[pos] && occupied[pos - 1]));
        }
    }
    assert(countObstacles(snap) <= kMaxActiveObstacles);
    // Each resolved obstacle causes exactly one success or miss.
    assert(snap.completed_junctions ==
           snap.score / kSuccessScore + snap.misses);
    if (snap.phase == Phase::GameOver) {
        assert(snap.misses == 3);
    }
    for (int miss = 0; miss < 3; ++miss) {
        const bool expected = miss < snap.misses;
        assert(snap.segments[static_cast<std::size_t>(Segment::Miss1) + miss] == expected);
    }
}

void testMovementAndReset() {
    Game game;
    assert(game.snapshot().selected_track == 1);
    game.move_left();
    game.move_left();
    assert(game.snapshot().selected_track == 0);
    game.move_right();
    game.move_right();
    game.move_right();
    assert(game.snapshot().selected_track == 2);
    game.reset();
    const auto snap = game.snapshot();
    assert(snap.selected_track == 1);
    assert(snap.score == 0);
    assert(snap.misses == 0);
    assert(snap.completed_junctions == 0);
    assert(snap.phase == Phase::Playing);
    assert(countObstacles(snap) == 1);
    assert(obstacleTrackAt(snap, 0) != -1);
    verifySnapshot(snap);
}

void testObstacleMovement() {
    Game game;
    const int firstTrack =
        obstacleTrackAt(game.snapshot(), 0);
    assert(firstTrack != -1);
    for (int pos = 1; pos < kObstaclePositions; ++pos) {
        game.tick();
        const auto snap = game.snapshot();
        assert(countObstacles(snap) == 1);
        assert(obstacleTrackAt(snap, pos) == firstTrack);
        verifySnapshot(snap);
    }
    // Avoid the approaching obstacle.
    const int safeTrack = (firstTrack + 1) % kTracks;
    moveToTrack(game, safeTrack);
    game.tick();
    const auto snap = game.snapshot();
    assert(snap.score == kSuccessScore);
    assert(snap.misses == 0);
    assert(snap.completed_junctions == 1);
    // At the initial difficulty, a new obstacle
    // appears after five ticks.
    assert(countObstacles(snap) == 1);
    assert(obstacleTrackAt(snap, 0) != -1);
    verifySnapshot(snap);
}

void testCollisionAndGameOver() {
    Game game;
    for (int miss = 1; miss <= 3; ++miss) {
        const auto before = game.snapshot();
        // At score zero, the newly spawned obstacle
        // starts at column zero.
        const int blockedTrack = obstacleTrackAt(before, 0);
        assert(blockedTrack != -1);
        moveToTrack(game, blockedTrack);
        for (int tick = 0; tick < kObstaclePositions; ++tick) {
            game.tick();
        }
        const auto after = game.snapshot();
        assert(after.misses == miss);
        assert(after.score == 0);
        assert(after.completed_junctions == miss);
        assert(after.segments[static_cast<std::size_t>(Segment::Miss1) + miss - 1]);
        if (miss < 3) {
            assert(after.phase == Phase::Playing);
            assert(countObstacles(after) == 1);
        }
    }
    const auto gameOver = game.snapshot();
    assert(gameOver.phase == Phase::GameOver);
    assert(gameOver.misses == 3);
    game.tick();
    game.move_left();
    game.move_right();
    const auto frozen = game.snapshot();
    assert(frozen.phase == Phase::GameOver);
    assert(frozen.score == gameOver.score);
    assert(frozen.misses == gameOver.misses);
    assert(frozen.completed_junctions == gameOver.completed_junctions);
    assert(frozen.selected_track == gameOver.selected_track);
    game.reset();
    const auto reset = game.snapshot();
    assert(reset.phase == Phase::Playing);
    assert(reset.score == 0);
    assert(reset.misses == 0);
    assert(reset.completed_junctions == 0);
    assert(reset.selected_track == 1);
    assert(countObstacles(reset) == 1);
    verifySnapshot(reset);
}

void testDifficultyFunctions() {
    assert(calculate_spawn_interval(0) == 5);
    assert(calculate_spawn_interval(14) == 5);
    assert(calculate_spawn_interval(15) == 4);
    assert(calculate_spawn_interval(34) == 4);
    assert(calculate_spawn_interval(35) == 3);
    assert(calculate_spawn_interval(54) == 3);
    assert(calculate_spawn_interval(55) == 2);
    assert(calculate_spawn_interval(100) == 2);
    assert(kMaxActiveObstacles == (kObstaclePositions + 1) / 2);
}

void testMultipleObstaclesAndScoring() {
    Game game;
    bool sawTwoObstacles = false;
    bool sawThreeObstacles = false;
    // Advance through all difficulty thresholds,
    // avoiding every obstacle as it reaches the trolley.
    for (int tick = 0; tick < 1000; ++tick) {
        const auto before = game.snapshot();
        verifySnapshot(before);
        const int active = countObstacles(before);
        if (before.score >= 15 && active >= 2) {
            sawTwoObstacles = true;
        }
        if (before.score >= 55 && active >= 3) {
            sawThreeObstacles = true;
        }
        if (before.score >= 70 && sawThreeObstacles) {
            break;
        }
        const int approachingTrack =
            obstacleTrackAt(before, kObstaclePositions - 1);
        if (approachingTrack != -1) {
            const int safeTrack =
                (approachingTrack + 1) % kTracks;
            moveToTrack(game, safeTrack);
        }
        game.tick();
        const auto after = game.snapshot();
        verifySnapshot(after);
        // This test always avoids imminent obstacles.
        assert(after.misses == 0);
        assert(after.phase == Phase::Playing);
        assert(after.score >= before.score);
        assert(after.score <= before.score + kSuccessScore);
    }
    const auto finalSnap = game.snapshot();
    assert(finalSnap.score >= 70);
    assert(finalSnap.misses == 0);
    assert(sawTwoObstacles);
    assert(sawThreeObstacles);
}
} // namespace
int main() {
    testMovementAndReset();
    testObstacleMovement();
    testCollisionAndGameOver();
    testDifficultyFunctions();
    testMultipleObstaclesAndScoring();
    std::cout << "All game tests passed.\n";
}