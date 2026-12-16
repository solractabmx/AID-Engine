#pragma once
#include "../AIController.h"
#include <cstdint>

namespace aid2d::ai {
enum class UtilityAction : std::uint8_t { Idle, Investigate, Engage, Attack, Retreat, Search, TakeCover };
struct UtilityInput {
    State state = State::Idle;
    float health = 100.0f;
    float distanceToTarget = 1000.0f;
    float confidence = 0.0f;
    float threat = 0.0f;
    bool seesTarget = false;
    bool canAttack = false;
    bool hasCover = false;
};
struct UtilityResult {
    UtilityAction action = UtilityAction::Idle;
    float score = 0.0f;
};
class UtilityAI {
public:
    UtilityResult evaluate(const UtilityInput& input) const;
};
}
