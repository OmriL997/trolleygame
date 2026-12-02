#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <random>

namespace trolley {
constexpr int kTracks = 3;
constexpr int kObstaclePositions = 5;
constexpr int kStartingTicks = kObstaclePositions;
constexpr int kSuccessScore = 1;
constexpr int kMaxActiveObstacles = (kObstaclePositions+1)/2;

enum class Phase : uint8_t { Playing, GameOver };
enum class Segment : uint8_t {
    Junction, Warning, Miss1, Miss2, Miss3, Count
};
using SegmentMap = std::array<bool, static_cast<std::size_t>(Segment::Count)>;

using TrolleyMap = std::array<bool, kTracks>;

using ObstacleMap = std::array<
    std::array<bool, kObstaclePositions>,
    kTracks
>;

struct ActiveObstacle {
    int track = 0;
    int position = 0;
};

struct Snapshot {
    int selected_track = 1;
    int blocked_track = 0;
    int obstacle_position = 0; // logical column, NOT ROW NUMBER
    ObstacleMap obstacles{};
    int ticks_until_junction = kStartingTicks;
    int score = 0;
    int score_per_junction = kSuccessScore;
    int misses = 0;
    int completed_junctions = 0;
    Phase phase = Phase::Playing;
    SegmentMap segments{};
    TrolleyMap trolley{};
};

class Game {
public:
    Game();
    void reset();
    void move_left();
    void move_right();
    void tick(); // one abstract game tick; real-time pacing belongs to GameClock
    Snapshot snapshot() const;
private:
    int selected_ = 1;
    int score_ = 0;
    int misses_ = 0;
    int junctions_ = 0;
    int activeObstacleCount_ = 0;
    Phase phase_ = Phase::Playing;
    std::mt19937 rng_{std::random_device{}()};
    std::array<ActiveObstacle, kMaxActiveObstacles> activeObstacles_{};
    int ticksSinceSpawn_ = 0;
    void spawn_obstacle();
};
} // namespace trolley
