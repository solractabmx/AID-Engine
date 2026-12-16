#pragma once
#include "AIController.h"
#include <vector>
#include <cstdint>
namespace aid2d::ai {
enum class Tactic : std::uint8_t { Hold, Advance, FlankLeft, FlankRight, Retreat, TakeCover };
struct SquadMember { Vec2 position{}; float health=100.0f; bool alive=true; bool hasLineOfSight=false; };
struct SquadOrder { Tactic tactic=Tactic::Advance; Vec2 target{}; };
class SquadCoordinator {
public:
    void update(Vec2 player, const std::vector<SquadMember>& members);
    SquadOrder order(std::size_t index) const;
private: std::vector<SquadOrder> orders_;
};
}
