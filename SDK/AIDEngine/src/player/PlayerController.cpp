#include "PlayerController.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace aid2d {
namespace {

// The current player.png is a 4x4 sheet: one row per facing direction and
// four columns per row. Clips are data-driven and can be replaced per character.
constexpr std::uint16_t kIdleFrames[]   = {0};
constexpr std::uint16_t kWalkFrames[]   = {0, 1, 2, 3};
constexpr std::uint16_t kRunFrames[]    = {0, 1, 2, 3};
constexpr std::uint16_t kAttackFrames[] = {0, 1, 2, 3};

const AnimationClip kIdleClip{ kIdleFrames, 1, 0.32f, true };
const AnimationClip kWalkClip{ kWalkFrames, 4, 0.12f, true };
const AnimationClip kRunClip{ kRunFrames, 4, 0.075f, true };
const AnimationClip kAttackClip{ kAttackFrames, 4, 0.065f, false };

const AnimationClip& clipFor(PlayerAnimation animation) {
    switch (animation) {
        case PlayerAnimation::Walk: return kWalkClip;
        case PlayerAnimation::Run: return kRunClip;
        case PlayerAnimation::Attack: return kAttackClip;
        case PlayerAnimation::Idle:
        default: return kIdleClip;
    }
}

} // namespace

void PlayerController::reset(float x, float y) {
    state_ = PlayerState{};
    state_.x = std::isfinite(x) ? x : 800.0f;
    state_.y = std::isfinite(y) ? y : 600.0f;
    animator_.reset();
    activeAnimation_ = PlayerAnimation::Idle;
    animator_.play(kIdleClip, true);
    attackCooldown_ = 0.0f;
    wasSprinting_ = false;
}

void PlayerController::selectAnimation(PlayerAnimation animation, bool restart) {
    if (animation != activeAnimation_ || restart) {
        activeAnimation_ = animation;
        animator_.play(clipFor(animation), true);
    }
    state_.animation = animation;
}

void PlayerController::update(const InputSnapshot& input, float deltaSeconds) {
    const float dt = std::isfinite(deltaSeconds)
        ? std::clamp(deltaSeconds, 0.0f, 0.05f)
        : 0.0f;

    attackCooldown_ = std::max(0.0f, attackCooldown_ - dt);
    state_.sprintCooldown = std::max(0.0f, state_.sprintCooldown - dt);
    state_.attackTime = std::max(0.0f, state_.attackTime - dt);

    const float moveX = std::isfinite(input.moveX) ? std::clamp(input.moveX, -1.0f, 1.0f) : 0.0f;
    const float moveY = std::isfinite(input.moveY) ? std::clamp(input.moveY, -1.0f, 1.0f) : 0.0f;
    const float magnitude = std::sqrt(moveX * moveX + moveY * moveY);
    const bool moving = magnitude > 0.12f;

    // Keep the last meaningful movement direction while idle and attacking.
    if (moving) {
        if (std::fabs(moveX) > std::fabs(moveY)) {
            state_.facing = moveX < 0.0f ? FacingDirection::Left : FacingDirection::Right;
        } else {
            state_.facing = moveY < 0.0f ? FacingDirection::Up : FacingDirection::Down;
        }
    }

    const bool canSprint = input.sprintDown && moving &&
        state_.sprintCooldown <= 0.0f && state_.stamina > 1.0f;
    state_.sprinting = canSprint;

    constexpr float kWalkSpeed = 180.0f;
    constexpr float kSprintMultiplier = 1.65f;
    constexpr float kStaminaDrain = 34.0f;
    constexpr float kStaminaRegen = 23.0f;

    const float speed = kWalkSpeed * (state_.sprinting ? kSprintMultiplier : 1.0f);
    if (moving) {
        // Normalize diagonal input to prevent faster diagonal movement.
        const float inverseMagnitude = magnitude > 1.0f ? 1.0f / magnitude : 1.0f;
        state_.x += moveX * inverseMagnitude * speed * dt;
        state_.y += moveY * inverseMagnitude * speed * dt;
    }

    state_.x = std::clamp(state_.x, 48.0f, 1552.0f);
    state_.y = std::clamp(state_.y, 48.0f, 1152.0f);

    if (state_.sprinting) {
        state_.stamina = std::max(0.0f, state_.stamina - kStaminaDrain * dt);
        if (state_.stamina <= 0.0f) {
            state_.sprinting = false;
            state_.sprintCooldown = 2.5f;
        }
    } else {
        if (wasSprinting_ && input.sprintReleased) {
            state_.sprintCooldown = std::max(state_.sprintCooldown, 0.65f);
        }
        if (state_.sprintCooldown <= 0.0f) {
            state_.stamina = std::min(100.0f, state_.stamina + kStaminaRegen * dt);
        }
    }
    wasSprinting_ = state_.sprinting;

    if (input.attackPressed && attackCooldown_ <= 0.0f) {
        state_.attacking = true;
        state_.attackTime = 0.26f;
        attackCooldown_ = 0.30f;
        selectAnimation(PlayerAnimation::Attack, true);
    }

    if (state_.attacking) {
        if (activeAnimation_ != PlayerAnimation::Attack) {
            selectAnimation(PlayerAnimation::Attack, true);
        }
        animator_.update(dt);
        if (animator_.finished()) {
            state_.attacking = false;
            state_.attackTime = 0.0f;
        }
    }

    if (!state_.attacking) {
        const PlayerAnimation desired = state_.sprinting
            ? PlayerAnimation::Run
            : (moving ? PlayerAnimation::Walk : PlayerAnimation::Idle);
        selectAnimation(desired);
        animator_.update(dt);
    }

    state_.animationFrame = static_cast<int>(animator_.frame());
    state_.animationFinished = animator_.finished();
}

} // namespace aid2d
