#include "Game.h"

#include <algorithm>
#include <cstdlib>

void Game::reset() {
    state_ = GameState::Ready;
    player_ = Rect{kPlayerX, kGroundY - kPlayerH, kPlayerW, kPlayerH};
    vy_ = 0.f;
    onGround_ = true;
    coyote_ = 0.f;
    jumpBuffer_ = 0.f;
    speed_ = 0.f;
    distance_ = 0.f;
    score_ = 0;
    animTime_ = 0.f;
    squash_ = 0.f;
    shakeTime_ = 0.f;
    flashTime_ = 0.f;
    obstacles_.clear();
    nextSpawnDistance_ = 500.f;
}

void Game::onJumpPressed() {
    switch (state_) {
        case GameState::Ready:
            state_ = GameState::Running;
            jumpBuffer_ = kJumpBuffer;
            break;
        case GameState::Running:
            jumpBuffer_ = kJumpBuffer;
            break;
        case GameState::Dead:
            reset();
            state_ = GameState::Running;
            jumpBuffer_ = kJumpBuffer;
            break;
    }
}

void Game::onJumpReleased() {
    // Variable jump height: releasing early clamps the upward velocity.
    if (state_ == GameState::Running && vy_ < -160.f) {
        vy_ = -160.f;
    }
}

void Game::update(float dt) {
    time_ += dt;
    squash_ = std::max(0.f, squash_ - dt * 0.9f);
    shakeTime_ = std::max(0.f, shakeTime_ - dt);
    flashTime_ = std::max(0.f, flashTime_ - dt);

    if (state_ != GameState::Running) return;

    speed_ = std::min(kMaxSpeed, kStartSpeed + distance_ * kAcceleration);
    distance_ += speed_ * dt;
    score_ = static_cast<int>(distance_ / 16.f);
    best_ = std::max(best_, score_);

    if (onGround_) {
        coyote_ = kCoyoteTime;
    } else {
        coyote_ = std::max(0.f, coyote_ - dt);
    }
    jumpBuffer_ = std::max(0.f, jumpBuffer_ - dt);

    if (jumpBuffer_ > 0.f && jumpAvailable()) {
        vy_ = kJumpVelocity;
        onGround_ = false;
        coyote_ = 0.f;
        jumpBuffer_ = 0.f;
    }

    vy_ += kGravity * dt;
    player_.y += vy_ * dt;
    const float floorY = kGroundY - player_.h;
    if (player_.y >= floorY) {
        if (!onGround_) squash_ = 0.22f;
        player_.y = floorY;
        vy_ = 0.f;
        onGround_ = true;
    } else {
        onGround_ = false;
    }

    if (onGround_) animTime_ += dt;

    for (auto &o : obstacles_) o.x -= speed_ * dt;
    obstacles_.erase(std::remove_if(obstacles_.begin(), obstacles_.end(),
                                    [](const Obstacle &o) { return o.x + o.w < -8.f; }),
                     obstacles_.end());

    // Spawn on a distance cadence. The gap always leaves enough room for a
    // full jump arc plus reaction time at the current speed.
    while (distance_ >= nextSpawnDistance_) {
        spawnPattern();
        const float airtime = 2.f * -kJumpVelocity / kGravity;
        const float gap = speed_ * (airtime + 0.35f) + 60.f + float(std::rand() % 120);
        nextSpawnDistance_ += gap;
    }

    // AABB collision with 2px forgiveness on the player.
    const Rect p{player_.x + 2, player_.y + 2, player_.w - 4, player_.h - 4};
    for (const auto &o : obstacles_) {
        const Rect r{o.x + 1, kGroundY - o.h, o.w - 2, o.h};
        if (p.overlaps(r)) {
            state_ = GameState::Dead;
            shakeTime_ = 0.15f;
            flashTime_ = 0.12f;
            best_ = std::max(best_, score_);
            break;
        }
    }
}

void Game::spawnPattern() {
    const float x = kWorldW + 12.f;
    switch (std::rand() % 3) {
        case 0:
            obstacles_.push_back({x, 10.f, 14.f}); // low bar
            break;
        case 1:
            obstacles_.push_back({x, 10.f, 26.f}); // tall bar
            break;
        default: // double low bar
            obstacles_.push_back({x, 10.f, 14.f});
            obstacles_.push_back({x + 30.f, 10.f, 14.f});
            break;
    }
}
