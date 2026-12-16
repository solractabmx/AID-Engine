#pragma once
#include "AIAgent.h"
#include "AIConfig.h"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace aid2d::ai {
struct AIManagerStats {
    std::size_t activeAgents = 0;
    std::uint64_t totalUpdates = 0;
    std::uint64_t skippedUpdates = 0;
};

class AIManager {
public:
    explicit AIManager(SchedulerConfig scheduler = {});
    AIHandle registerAgent(const Config& config = {}, float priority = 1.0f);
    bool unregisterAgent(AIHandle handle);
    void reset();

    // Returns the cached output between scheduled thinking ticks.
    Output updateAgent(AIHandle handle, const Input& input);
    bool isValid(AIHandle handle) const;
    std::size_t activeCount() const { return stats_.activeAgents; }
    const AIManagerStats& stats() const { return stats_; }

private:
    struct Slot {
        AIAgent agent{};
        std::uint32_t generation = 1;
    };
    AIAgent* find(AIHandle handle);
    const AIAgent* find(AIHandle handle) const;
    float intervalFor(const Input& input, float priority) const;

    SchedulerConfig scheduler_{};
    std::vector<Slot> slots_{};
    AIManagerStats stats_{};
};
}
