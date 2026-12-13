#ifndef CHROMERUNNER_GAME_H
#define CHROMERUNNER_GAME_H

#include <vector>

struct Rect {
    float x, y, w, h;

    bool overlaps(const Rect &o) const {
        return x < o.x + o.w && x + w > o.x && y < o.y + o.h && y + h > o.y;
    }
};

enum class GameState {
    Ready, Running, Dead
};

struct Obstacle {
    float x, w, h;
};

// Pure game logic: no GL and no Android types, advanced in fixed steps.
class Game {
public:
    static constexpr float kWorldW = 320.f;
    static constexpr float kWorldH = 180.f;
    static constexpr float kGroundY = 150.f; // y of the ground line
    static constexpr float kPlayerX = 48.f;
    static constexpr float kPlayerW = 12.f;
    static constexpr float kPlayerH = 16.f;

    static constexpr float kGravity = 1400.f;
    static constexpr float kJumpVelocity = -430.f;
    static constexpr float kCoyoteTime = 0.09f;
    static constexpr float kJumpBuffer = 0.12f;

    static constexpr float kStartSpeed = 110.f;
    static constexpr float kMaxSpeed = 320.f;
    static constexpr float kAcceleration = 0.02f; // px/s gained per px travelled

    Game() { reset(); }

    void reset();
    void onJumpPressed(); // edge-triggered from touch or key input
    void onJumpReleased(); // cuts the jump short for variable height
    void update(float dt); // call with a fixed step

    GameState state() const { return state_; }
    const Rect &player() const { return player_; }
    const std::vector<Obstacle> &obstacles() const { return obstacles_; }
    bool onGround() const { return onGround_; }
    float time() const { return time_; }
    float speed() const { return speed_; }
    float distance() const { return distance_; }
    int score() const { return score_; }
    int best() const { return best_; }
    float animTime() const { return animTime_; }
    float squash() const { return squash_; }
    float shakeTime() const { return shakeTime_; }
    bool flashActive() const { return flashTime_ > 0.f; }

private:
    void spawnPattern();
    bool jumpAvailable() const { return onGround_ || coyote_ > 0.f; }

    GameState state_ = GameState::Ready;
    Rect player_{kPlayerX, kGroundY - kPlayerH, kPlayerW, kPlayerH};
    float vy_ = 0.f;
    bool onGround_ = true;
    float coyote_ = 0.f;
    float jumpBuffer_ = 0.f;

    float time_ = 0.f;
    float speed_ = 0.f;
    float distance_ = 0.f;
    int score_ = 0;
    int best_ = 0;
    float animTime_ = 0.f;
    float squash_ = 0.f;
    float shakeTime_ = 0.f;
    float flashTime_ = 0.f;
    float nextSpawnDistance_ = 0.f;
    std::vector<Obstacle> obstacles_;
};

#endif //CHROMERUNNER_GAME_H
