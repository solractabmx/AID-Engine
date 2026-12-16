#pragma once
#include "../AIController.h"

namespace aid2d::ai {
// Runtime scheduling policy. Values are clamped by AIManager.
struct SchedulerConfig {
    float nearDistance = 8.0f;
    float mediumDistance = 18.0f;
    float nearInterval = 1.0f / 30.0f;
    float mediumInterval = 1.0f / 15.0f;
    float farInterval = 1.0f / 5.0f;
    float minimumPriorityScale = 0.5f;
    float maximumPriorityScale = 2.0f;
};
}
