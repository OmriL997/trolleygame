#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace trolley {
constexpr int kTracks = 3;
constexpr int kStartingTicks = 5;
constexpr int kObstaclePositions = 5;


enum class Phase : uint8_t { Playing, GameOver };
enum class Segment : uint8_t {
    TrolleyTop, TrolleyMiddle, TrolleyBottom,
    BlockTop, BlockMiddle, BlockBottom,
    Junction, Warning, Miss1, Miss2, Miss3, Count
};
using SegmentMap = std::array<bool, static_cast<std::size_t>(Segment::Count)>;

using ObstacleMap = std::array<
    std::array<bool, kObstaclePositions>,
    kTracks
>;

struct Snapshot {
    int selected_track = 1;
    int blocked_track = 0;
    int obstacle_position = 0; // logical column, NOT ROW NUMBER
    ObstacleMap obstacles{};
    int ticks_until_junction = kStartingTicks;
    int score = 0;
    int score_per_junction = 10;
    int misses = 0;
    int completed_junctions = 0;
    Phase phase = Phase::Playing;
    SegmentMap segments{};
};

class Game {
public:
    Game();
    void reset();
    void move_left();
    void move_right();
    void tick(); // one abstract game tick; real-time pacing belongs to GameClock
    void set_acceleration(bool enabled); // optional later difficulty mode
    Snapshot snapshot() const;
private:
    int selected_ = 1;
    int blocked_ = 0;
    int remaining_ = kStartingTicks;
    int score_ = 0;
    int misses_ = 0;
    int junctions_ = 0;
    Phase phase_ = Phase::Playing;
    bool acceleration_ = false;
    void next_junction();
};
} // namespace trolley
