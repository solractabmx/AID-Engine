#include "InputSystem.h"

#include <algorithm>
#include <cmath>

namespace aid2d {
namespace {
constexpr float kJoystickDeadZone = 0.12f;
constexpr float kGamepadDeadZone = 0.18f;

float applyDeadZone(float value, float deadZone) {
    if (!std::isfinite(value)) return 0.0f;
    const float magnitude = std::fabs(value);
    if (magnitude <= deadZone) return 0.0f;
    const float scaled = (magnitude - deadZone) / (1.0f - deadZone);
    return (value < 0.0f ? -1.0f : 1.0f) * std::clamp(scaled, 0.0f, 1.0f);
}
} // namespace

void InputSystem::setViewport(float width, float height) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (std::isfinite(width) && width > 0.0f) viewportWidth_ = width;
    if (std::isfinite(height) && height > 0.0f) viewportHeight_ = height;
    joystickRadius_ = std::clamp(std::min(viewportWidth_, viewportHeight_) * joystickRadiusScale_, 48.0f, 150.0f);
    if (movementPointerId_ == -1) {
        joystickBaseX_ = joystickKnobX_ = (moveLeft_ + moveRight_) * 0.5f * viewportWidth_;
        joystickBaseY_ = joystickKnobY_ = (moveTop_ + moveBottom_) * 0.5f * viewportHeight_;
    }
}


void InputSystem::setControlLayout(float moveLeft, float moveTop, float moveRight, float moveBottom,
                                   float attackX, float attackY, float attackRadius,
                                   float sprintX, float sprintY, float sprintRadius,
                                   float reloadX, float reloadY, float reloadRadius,
                                   float joystickRadiusScale, float joystickSensitivity) {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto finiteClamp = [](float value, float minimum, float maximum, float fallback) {
        if (!std::isfinite(value)) value = fallback;
        return std::clamp(value, minimum, maximum);
    };
    moveLeft_ = finiteClamp(moveLeft, 0.0f, 1.0f, 0.0f);
    moveTop_ = finiteClamp(moveTop, 0.0f, 1.0f, 0.0f);
    moveRight_ = finiteClamp(moveRight, 0.0f, 1.0f, 0.50f);
    moveBottom_ = finiteClamp(moveBottom, 0.0f, 1.0f, 1.0f);
    if (moveRight_ - moveLeft_ < 0.05f || moveBottom_ - moveTop_ < 0.05f) {
        moveLeft_ = 0.0f; moveTop_ = 0.0f; moveRight_ = 0.50f; moveBottom_ = 1.0f;
    }
    attackX_ = finiteClamp(attackX, 0.0f, 1.0f, 0.88f);
    attackY_ = finiteClamp(attackY, 0.0f, 1.0f, 0.78f);
    attackRadius_ = finiteClamp(attackRadius, 0.02f, 0.30f, 0.105f);
    sprintX_ = finiteClamp(sprintX, 0.0f, 1.0f, 0.70f);
    sprintY_ = finiteClamp(sprintY, 0.0f, 1.0f, 0.78f);
    sprintRadius_ = finiteClamp(sprintRadius, 0.02f, 0.30f, 0.105f);
    reloadX_ = finiteClamp(reloadX, 0.0f, 1.0f, 0.58f);
    reloadY_ = finiteClamp(reloadY, 0.0f, 1.0f, 0.62f);
    reloadRadius_ = finiteClamp(reloadRadius, 0.02f, 0.30f, 0.105f);
    joystickRadiusScale_ = finiteClamp(joystickRadiusScale, 0.08f, 0.24f, 0.145f);
    joystickSensitivity_ = finiteClamp(joystickSensitivity, 0.25f, 2.5f, 1.0f);
    joystickRadius_ = std::clamp(std::min(viewportWidth_, viewportHeight_) * joystickRadiusScale_, 48.0f, 150.0f);
    joystickBaseX_ = joystickKnobX_ = (moveLeft_ + moveRight_) * 0.5f * viewportWidth_;
    joystickBaseY_ = joystickKnobY_ = (moveTop_ + moveBottom_) * 0.5f * viewportHeight_;
}

InputSystem::Pointer* InputSystem::findPointerLocked(int pointerId) {
    for (auto& pointer : pointers_) {
        if (pointer.active && pointer.id == pointerId) return &pointer;
    }
    return nullptr;
}

InputSystem::Pointer* InputSystem::allocatePointerLocked(int pointerId, float x, float y) {
    for (auto& pointer : pointers_) {
        if (!pointer.active) {
            pointer = Pointer{pointerId, x, y, true};
            return &pointer;
        }
    }
    return nullptr;
}

bool InputSystem::attackDownLocked() const {
    return touchAttackDown_ || keys_[static_cast<std::size_t>(InputKey::Attack)];
}

bool InputSystem::sprintDownLocked() const {
    return touchSprintDown_ || keys_[static_cast<std::size_t>(InputKey::Sprint)];
}

bool InputSystem::reloadDownLocked() const {
    return touchReloadDown_ || keys_[static_cast<std::size_t>(InputKey::Reload)];
}

void InputSystem::updateActionEdgesLocked(bool previousAttack, bool previousSprint, bool previousReload) {
    const bool attackNow = attackDownLocked();
    const bool sprintNow = sprintDownLocked();
    const bool reloadNow = reloadDownLocked();
    if (!previousAttack && attackNow) attackPressedPending_ = true;
    if (previousAttack && !attackNow) attackReleasedPending_ = true;
    if (!previousSprint && sprintNow) sprintPressedPending_ = true;
    if (previousSprint && !sprintNow) sprintReleasedPending_ = true;
    if (!previousReload && reloadNow) reloadPressedPending_ = true;
    if (previousReload && !reloadNow) reloadReleasedPending_ = true;
}

void InputSystem::updateJoystickLocked(float x, float y) {
    const float dx = x - joystickBaseX_;
    const float dy = y - joystickBaseY_;
    const float distance = std::sqrt(dx * dx + dy * dy);
    const float clampedDistance = std::min(distance, joystickRadius_);
    const float scale = distance > joystickRadius_ && distance > 0.0001f
        ? joystickRadius_ / distance : 1.0f;

    joystickKnobX_ = joystickBaseX_ + dx * scale;
    joystickKnobY_ = joystickBaseY_ + dy * scale;

    if (distance <= joystickRadius_ * kJoystickDeadZone || distance <= 0.0001f) {
        touchMoveX_ = 0.0f;
        touchMoveY_ = 0.0f;
        return;
    }

    const float normalized = clampedDistance / joystickRadius_;
    const float magnitude = (normalized - kJoystickDeadZone) / (1.0f - kJoystickDeadZone);
    const float directionX = dx / distance;
    const float directionY = dy / distance;
    touchMoveX_ = std::clamp(directionX * magnitude * joystickSensitivity_, -1.0f, 1.0f);
    touchMoveY_ = std::clamp(directionY * magnitude * joystickSensitivity_, -1.0f, 1.0f);
}

void InputSystem::touch(int pointerId, float x, float y, bool down) {
    if (!std::isfinite(x) || !std::isfinite(y)) return;
    std::lock_guard<std::mutex> lock(mutex_);

    const bool previousAttack = attackDownLocked();
    const bool previousSprint = sprintDownLocked();
    const bool previousReload = reloadDownLocked();
    Pointer* pointer = findPointerLocked(pointerId);

    if (!down) {
        releasePointerLocked(pointerId);
        updateActionEdgesLocked(previousAttack, previousSprint, previousReload);
        return;
    }

    if (pointer != nullptr) {
        const float dx = x - pointer->x;
        const float dy = y - pointer->y;
        pointer->x = x;
        pointer->y = y;
        if (pointerId == movementPointerId_) updateJoystickLocked(x, y);
        if (pointerId == lookPointerId_) { lookDeltaX_ += dx; lookDeltaY_ += dy; }
        updateActionEdgesLocked(previousAttack, previousSprint, previousReload);
        return;
    }

    if (!allocatePointerLocked(pointerId, x, y)) return;

    const float nx = x / viewportWidth_;
    const float ny = y / viewportHeight_;
    const float buttonRadiusPx = std::min(viewportWidth_, viewportHeight_);
    const auto inside = [this, buttonRadiusPx](float px, float py, float cx, float cy, float radius) {
        const float dx = px - cx * viewportWidth_;
        const float dy = py - cy * viewportHeight_;
        const float r = radius * buttonRadiusPx;
        return dx * dx + dy * dy <= r * r;
    };

    // The movement region and action hit areas are supplied by the Android XML layout.
    if (nx >= moveLeft_ && nx <= moveRight_ && ny >= moveTop_ && ny <= moveBottom_ &&
        movementPointerId_ == -1) {
        movementPointerId_ = pointerId;
        joystickBaseX_ = (moveLeft_ + moveRight_) * 0.5f * viewportWidth_;
        joystickBaseY_ = (moveTop_ + moveBottom_) * 0.5f * viewportHeight_;
        joystickKnobX_ = x;
        joystickKnobY_ = y;
        updateJoystickLocked(x, y);
    } else if (inside(x, y, attackX_, attackY_, attackRadius_) && attackPointerId_ == -1) {
        attackPointerId_ = pointerId;
        touchAttackDown_ = true;
    } else if (inside(x, y, sprintX_, sprintY_, sprintRadius_) && sprintPointerId_ == -1) {
        sprintPointerId_ = pointerId;
        touchSprintDown_ = true;
    } else if (inside(x, y, reloadX_, reloadY_, reloadRadius_) && reloadPointerId_ == -1) {
        reloadPointerId_ = pointerId;
        touchReloadDown_ = true;
    } else if (lookPointerId_ == -1) {
        lookPointerId_ = pointerId;
    }

    updateActionEdgesLocked(previousAttack, previousSprint, previousReload);
}

void InputSystem::releasePointerLocked(int pointerId) {
    if (movementPointerId_ == pointerId) {
        movementPointerId_ = -1;
        touchMoveX_ = touchMoveY_ = 0.0f;
        joystickKnobX_ = joystickBaseX_;
        joystickKnobY_ = joystickBaseY_;
    }
    if (attackPointerId_ == pointerId) {
        attackPointerId_ = -1;
        touchAttackDown_ = false;
    }
    if (sprintPointerId_ == pointerId) {
        sprintPointerId_ = -1;
        touchSprintDown_ = false;
    }
    if (reloadPointerId_ == pointerId) {
        reloadPointerId_ = -1;
        touchReloadDown_ = false;
    }
    if (lookPointerId_ == pointerId) lookPointerId_ = -1;
    if (Pointer* pointer = findPointerLocked(pointerId)) {
        pointer->active = false;
        pointer->id = -1;
    }
}

void InputSystem::setKey(InputKey key, bool down) {
    const int index = static_cast<int>(key);
    if (index < 0 || static_cast<std::size_t>(index) >= kKeyCount) return;
    std::lock_guard<std::mutex> lock(mutex_);
    const bool previousAttack = attackDownLocked();
    const bool previousSprint = sprintDownLocked();
    const bool previousReload = reloadDownLocked();
    keys_[static_cast<std::size_t>(index)] = down;
    updateActionEdgesLocked(previousAttack, previousSprint, previousReload);
}

void InputSystem::setGamepadAxis(int axis, float value) {
    if (!std::isfinite(value)) return;
    std::lock_guard<std::mutex> lock(mutex_);
    const float adjusted = applyDeadZone(std::clamp(value, -1.0f, 1.0f), kGamepadDeadZone);
    if (axis == 0) gamepadMoveX_ = adjusted;
    else if (axis == 1) gamepadMoveY_ = adjusted;
}

void InputSystem::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    const bool previousAttack = attackDownLocked();
    const bool previousSprint = sprintDownLocked();
    const bool previousReload = reloadDownLocked();
    for (auto& pointer : pointers_) pointer = Pointer{};
    keys_.fill(false);
    movementPointerId_ = attackPointerId_ = sprintPointerId_ = reloadPointerId_ = lookPointerId_ = -1;
    lookDeltaX_ = lookDeltaY_ = 0.0f;
    touchMoveX_ = touchMoveY_ = gamepadMoveX_ = gamepadMoveY_ = 0.0f;
    touchAttackDown_ = touchSprintDown_ = touchReloadDown_ = false;
    joystickKnobX_ = joystickBaseX_;
    joystickKnobY_ = joystickBaseY_;
    updateActionEdgesLocked(previousAttack, previousSprint, previousReload);
}

InputSnapshot InputSystem::snapshot() const {
    std::lock_guard<std::mutex> lock(mutex_);
    float keyX = 0.0f;
    float keyY = 0.0f;
    if (keys_[static_cast<std::size_t>(InputKey::MoveLeft)]) keyX -= 1.0f;
    if (keys_[static_cast<std::size_t>(InputKey::MoveRight)]) keyX += 1.0f;
    if (keys_[static_cast<std::size_t>(InputKey::MoveUp)]) keyY -= 1.0f;
    if (keys_[static_cast<std::size_t>(InputKey::MoveDown)]) keyY += 1.0f;

    float x = touchMoveX_ + gamepadMoveX_ + keyX;
    float y = touchMoveY_ + gamepadMoveY_ + keyY;
    const float magnitude = std::sqrt(x * x + y * y);
    if (magnitude > 1.0f) {
        x /= magnitude;
        y /= magnitude;
    }

    InputSnapshot result;
    result.moveX = x;
    result.moveY = y;
    result.lookDeltaX = lookDeltaX_;
    result.lookDeltaY = lookDeltaY_;
    result.attackDown = attackDownLocked();
    result.attackPressed = attackPressedPending_;
    result.attackReleased = attackReleasedPending_;
    result.sprintDown = sprintDownLocked();
    result.sprintPressed = sprintPressedPending_;
    result.sprintReleased = sprintReleasedPending_;
    result.reloadDown = reloadDownLocked();
    result.reloadPressed = reloadPressedPending_;
    result.reloadReleased = reloadReleasedPending_;
    result.joystickActive = movementPointerId_ != -1;
    result.joystickBaseX = joystickBaseX_;
    result.joystickBaseY = joystickBaseY_;
    result.joystickKnobX = joystickKnobX_;
    result.joystickKnobY = joystickKnobY_;
    result.joystickRadius = joystickRadius_;
    return result;
}

void InputSystem::finishUpdate() {
    std::lock_guard<std::mutex> lock(mutex_);
    attackPressedPending_ = attackReleasedPending_ = false;
    lookDeltaX_ = lookDeltaY_ = 0.0f;
    sprintPressedPending_ = sprintReleasedPending_ = false;
    reloadPressedPending_ = reloadReleasedPending_ = false;
}

} // namespace aid2d
