#pragma once
#include "../AIController.h"
#include <array>
#include <cstdint>

namespace aid2d::ai {
enum class EventType : std::uint8_t { Noise, Gunshot, Explosion, Damage, AllySpotted, TargetLost };
struct AIEvent {
    EventType type = EventType::Noise;
    Vec2 position{};
    float radius = 0.0f;
    float strength = 0.0f;
    std::uint32_t sourceId = 0;
    std::uint64_t sequence = 0;
};
class AIEventBus {
public:
    static constexpr std::size_t Capacity = 128;
    void publish(AIEvent event);
    std::size_t readSince(std::uint64_t sequence, AIEvent* output, std::size_t capacity) const;
    std::uint64_t latestSequence() const { return nextSequence_ - 1; }
    void clear();
private:
    std::array<AIEvent, Capacity> events_{};
    std::uint64_t nextSequence_ = 1;
};
}
