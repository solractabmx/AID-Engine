#pragma once

#include <array>
#include <cstddef>
#include <mutex>

namespace aid2d {

enum class InputKey : int {
    MoveUp = 0,
    MoveDown = 1,
    MoveLeft = 2,
    MoveRight = 3,
    Attack = 4,
    Sprint = 5,
    Reload = 6
};

struct InputSnapshot {
    float moveX = 0.0f;
    float moveY = 0.0f;
    float lookDeltaX = 0.0f;
    float lookDeltaY = 0.0f;

    bool attackDown = false;
    bool attackPressed = false;
    bool attackReleased = false;

    bool sprintDown = false;
    bool sprintPressed = false;
    bool sprintReleased = false;
    bool reloadDown = false;
    bool reloadPressed = false;
    bool reloadReleased = false;

    bool joystickActive = false;
    float joystickBaseX = 0.0f;
    float joystickBaseY = 0.0f;
    float joystickKnobX = 0.0f;
    float joystickKnobY = 0.0f;
    float joystickRadius = 1.0f;
};

// Platform-independent input state. Android/JNI only forwards raw events.
class InputSystem {
public:
    static constexpr std::size_t kMaxPointers = 10;
    static constexpr std::size_t kKeyCount = 7;

    void setViewport(float width, float height);
    void setControlLayout(float moveLeft, float moveTop, float moveRight, float moveBottom,
                          float attackX, float attackY, float attackRadius,
                          float sprintX, float sprintY, float sprintRadius,
                          float reloadX, float reloadY, float reloadRadius,
                          float joystickRadiusScale, float joystickSensitivity);
    void touch(int pointerId, float x, float y, bool down);
    void setKey(InputKey key, bool down);
    void setGamepadAxis(int axis, float value);
    void clear();

    InputSnapshot snapshot() const;
    void finishUpdate();

private:
    struct Pointer {
        int id = -1;
        float x = 0.0f;
        float y = 0.0f;
        bool active = false;
    };

    Pointer* findPointerLocked(int pointerId);
    Pointer* allocatePointerLocked(int pointerId, float x, float y);
    void updateJoystickLocked(float x, float y);
    void updateActionEdgesLocked(bool previousAttack, bool previousSprint, bool previousReload);
    bool attackDownLocked() const;
    bool sprintDownLocked() const;
    bool reloadDownLocked() const;
    void releasePointerLocked(int pointerId);

    mutable std::mutex mutex_;
    std::array<Pointer, kMaxPointers> pointers_{};
    std::array<bool, kKeyCount> keys_{};

    float viewportWidth_ = 1.0f;
    float viewportHeight_ = 1.0f;

    float touchMoveX_ = 0.0f;
    float touchMoveY_ = 0.0f;
    float gamepadMoveX_ = 0.0f;
    float gamepadMoveY_ = 0.0f;

    float joystickBaseX_ = 0.0f;
    float joystickBaseY_ = 0.0f;
    float joystickKnobX_ = 0.0f;
    float joystickKnobY_ = 0.0f;
    float joystickRadius_ = 1.0f;
    float joystickRadiusScale_ = 0.145f;
    float joystickSensitivity_ = 1.0f;
    float moveLeft_ = 0.0f, moveTop_ = 0.0f, moveRight_ = 0.52f, moveBottom_ = 1.0f;
    float attackX_ = 0.88f, attackY_ = 0.78f, attackRadius_ = 0.105f;
    float sprintX_ = 0.70f, sprintY_ = 0.78f, sprintRadius_ = 0.105f;
    float reloadX_ = 0.58f, reloadY_ = 0.62f, reloadRadius_ = 0.105f;

    int movementPointerId_ = -1;
    int attackPointerId_ = -1;
    int sprintPointerId_ = -1;
    int reloadPointerId_ = -1;
    int lookPointerId_ = -1;
    float lookDeltaX_ = 0.0f;
    float lookDeltaY_ = 0.0f;

    bool touchAttackDown_ = false;
    bool touchSprintDown_ = false;
    bool touchReloadDown_ = false;
    bool attackPressedPending_ = false;
    bool attackReleasedPending_ = false;
    bool sprintPressedPending_ = false;
    bool sprintReleasedPending_ = false;
    bool reloadPressedPending_ = false;
    bool reloadReleasedPending_ = false;
};

} // namespace aid2d
