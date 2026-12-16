#pragma once
#include <cstdint>
#include "../AIController.h"

namespace aid2d::ai {
struct AIWorld {
    Vec2 playerPosition{};
    float playerNoise = 0.0f;
    float illumination = 1.0f;
    std::uint64_t frameIndex = 0;
    bool playerAlive = true;
};
}
