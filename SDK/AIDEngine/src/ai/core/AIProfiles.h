#pragma once
#include "../AIController.h"
#include <string>

namespace aid2d::ai {
struct AgentProfile {
    Config controller{};
    float schedulerPriority = 1.0f;
    float maximumHealth = 100.0f;
};
AgentProfile profileFor(const std::string& enemyType, bool boss = false);
}
