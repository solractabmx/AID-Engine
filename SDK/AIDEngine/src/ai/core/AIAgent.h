#pragma once
#include "AIHandle.h"
#include "../AIController.h"
#include <cstdint>

namespace aid2d::ai {
struct AIAgent {
    AIHandle handle{};
    Controller controller{};
    Output lastOutput{};
    float priority = 1.0f;
    float accumulatedTime = 0.0f;
    float updateInterval = 1.0f / 30.0f;
    std::uint64_t updateCount = 0;
    bool active = false;
    bool hasUpdated = false;
};
}
