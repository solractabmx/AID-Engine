#pragma once
#include "../AIController.h"
#include <cstdint>

namespace aid2d::ai {
enum class StimulusType : std::uint8_t { Visual, Audio, Damage, AllyCallout };
struct Stimulus {
    StimulusType type = StimulusType::Visual;
    Vec2 position{};
    float strength = 0.0f;
    float age = 0.0f;
    std::uint32_t sourceId = 0;
};
struct PerceptionMemory {
    Vec2 lastKnownPosition{};
    Vec2 lastDamageDirection{};
    float visualConfidence = 0.0f;
    float audioConfidence = 0.0f;
    float threat = 0.0f;
    float timeSinceVisual = 1000.0f;
    float timeSinceAudio = 1000.0f;
    bool hasLastKnownPosition = false;
};
struct PerceptionInput {
    Vec2 observerPosition{};
    Vec2 observerFacing{0.0f,-1.0f};
    Vec2 targetPosition{};
    float targetNoise = 0.0f;
    float illumination = 1.0f;
    float dt = 1.0f/60.0f;
    float viewRange = 16.0f;
    float viewHalfAngle = 0.85f;
    float hearingRange = 8.0f;
    float alertness = 1.0f;
    bool lineOfSight = false;
    bool targetAlive = true;
    bool damaged = false;
    Vec2 damageSource{};
};
struct PerceptionResult {
    bool seesTarget = false;
    bool hearsTarget = false;
    bool sensedDamage = false;
    Vec2 investigatePosition{};
    float confidence = 0.0f;
};
class PerceptionSystem {
public:
    PerceptionResult update(const PerceptionInput& input, PerceptionMemory& memory) const;
    void reset(PerceptionMemory& memory) const;
};
}
