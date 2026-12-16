#pragma once

#include "../animation/AnimationPlayer.h"
#include "../input/InputSystem.h"

namespace aid2d {

enum class FacingDirection : int {
    Down = 0,
    Left = 1,
    Right = 2,
    Up = 3
};

enum class PlayerAnimation : int {
    Idle = 0,
    Walk = 1,
    Run = 2,
    Attack = 3
};

struct PlayerState {
    float x = 800.0f;
    float y = 600.0f;
    float stamina = 100.0f;
    float sprintCooldown = 0.0f;
    float attackTime = 0.0f;
    FacingDirection facing = FacingDirection::Down;
    PlayerAnimation animation = PlayerAnimation::Idle;
    int animationFrame = 0;
    bool sprinting = false;
    bool attacking = false;
    bool animationFinished = false;
};

class PlayerController {
public:
    void reset(float x, float y);
    void update(const InputSnapshot& input, float deltaSeconds);
    const PlayerState& state() const { return state_; }

private:
    void selectAnimation(PlayerAnimation animation, bool restart = false);

    PlayerState state_{};
    AnimationPlayer animator_;
    PlayerAnimation activeAnimation_ = PlayerAnimation::Idle;
    float attackCooldown_ = 0.0f;
    bool wasSprinting_ = false;
};

} // namespace aid2d
