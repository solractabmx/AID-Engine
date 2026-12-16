#include "AIManager.h"
#include <algorithm>
#include <cmath>

namespace aid2d::ai {
AIManager::AIManager(SchedulerConfig scheduler) : scheduler_(scheduler) {
    scheduler_.nearDistance = std::max(0.1f, scheduler_.nearDistance);
    scheduler_.mediumDistance = std::max(scheduler_.nearDistance, scheduler_.mediumDistance);
    scheduler_.nearInterval = std::clamp(scheduler_.nearInterval, 1.0f / 120.0f, 0.25f);
    scheduler_.mediumInterval = std::clamp(scheduler_.mediumInterval, scheduler_.nearInterval, 0.5f);
    scheduler_.farInterval = std::clamp(scheduler_.farInterval, scheduler_.mediumInterval, 1.0f);
    scheduler_.minimumPriorityScale = std::clamp(scheduler_.minimumPriorityScale, 0.1f, 1.0f);
    scheduler_.maximumPriorityScale = std::clamp(scheduler_.maximumPriorityScale,
                                                  scheduler_.minimumPriorityScale, 4.0f);
}

AIHandle AIManager::registerAgent(const Config& config, float priority) {
    std::size_t index = 0;
    for (; index < slots_.size(); ++index) {
        if (!slots_[index].agent.active) break;
    }
    if (index >= AIHandle::InvalidIndex) return {};
    if (index == slots_.size()) slots_.push_back({});
    Slot& slot = slots_[index];
    if (slot.generation == 0) slot.generation = 1;
    AIAgent agent{};
    agent.handle = {static_cast<std::uint32_t>(index), slot.generation};
    agent.controller = Controller(config);
    agent.priority = std::clamp(priority, scheduler_.minimumPriorityScale,
                                scheduler_.maximumPriorityScale);
    agent.active = true;
    slot.agent = agent;
    ++stats_.activeAgents;
    return agent.handle;
}

AIAgent* AIManager::find(AIHandle handle) {
    if (!handle.valid() || handle.index >= slots_.size()) return nullptr;
    Slot& slot = slots_[handle.index];
    return slot.agent.active && slot.generation == handle.generation ? &slot.agent : nullptr;
}
const AIAgent* AIManager::find(AIHandle handle) const {
    if (!handle.valid() || handle.index >= slots_.size()) return nullptr;
    const Slot& slot = slots_[handle.index];
    return slot.agent.active && slot.generation == handle.generation ? &slot.agent : nullptr;
}

bool AIManager::unregisterAgent(AIHandle handle) {
    AIAgent* agent = find(handle);
    if (!agent) return false;
    Slot& slot = slots_[handle.index];
    slot.agent = AIAgent{};
    ++slot.generation;
    if (slot.generation == 0) ++slot.generation;
    if (stats_.activeAgents > 0) --stats_.activeAgents;
    return true;
}

void AIManager::reset() {
    for (Slot& slot : slots_) {
        if (slot.agent.active) {
            slot.agent = AIAgent{};
            ++slot.generation;
            if (slot.generation == 0) ++slot.generation;
        }
    }
    stats_ = {};
}

float AIManager::intervalFor(const Input& input, float priority) const {
    const float dx = input.player.x - input.position.x;
    const float dz = input.player.z - input.position.z;
    const float distance = std::sqrt(dx * dx + dz * dz);
    float interval = distance <= scheduler_.nearDistance ? scheduler_.nearInterval :
                     distance <= scheduler_.mediumDistance ? scheduler_.mediumInterval :
                     scheduler_.farInterval;
    // High-priority agents think more often; lower-priority agents use fewer CPU slices.
    return std::clamp(interval / std::clamp(priority, scheduler_.minimumPriorityScale,
                                            scheduler_.maximumPriorityScale),
                      1.0f / 120.0f, 1.0f);
}

Output AIManager::updateAgent(AIHandle handle, const Input& input) {
    AIAgent* agent = find(handle);
    if (!agent) {
        Output invalid{};
        invalid.state = State::Dead;
        return invalid;
    }
    if (!input.alive) {
        Input deadInput = input;
        deadInput.dt = std::clamp(input.dt, 0.0f, 0.05f);
        agent->lastOutput = agent->controller.update(deadInput);
        agent->hasUpdated = true;
        ++agent->updateCount;
        ++stats_.totalUpdates;
        return agent->lastOutput;
    }

    agent->updateInterval = intervalFor(input, agent->priority);
    agent->accumulatedTime = std::min(agent->accumulatedTime +
        std::clamp(input.dt, 0.0f, 0.05f), 0.25f);

    if (!agent->hasUpdated || agent->accumulatedTime >= agent->updateInterval ||
        input.damaged) {
        Input scheduledInput = input;
        scheduledInput.dt = std::clamp(agent->accumulatedTime, 0.0f, 0.25f);
        agent->accumulatedTime = 0.0f;
        agent->lastOutput = agent->controller.update(scheduledInput);
        agent->hasUpdated = true;
        ++agent->updateCount;
        ++stats_.totalUpdates;
    } else {
        ++stats_.skippedUpdates;
    }
    return agent->lastOutput;
}

bool AIManager::isValid(AIHandle handle) const { return find(handle) != nullptr; }
}
