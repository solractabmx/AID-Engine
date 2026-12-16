#include "AIEventBus.h"
#include <algorithm>

namespace aid2d::ai {
void AIEventBus::publish(AIEvent event) {
    event.sequence=nextSequence_++;
    events_[static_cast<std::size_t>((event.sequence-1)%Capacity)]=event;
}
std::size_t AIEventBus::readSince(std::uint64_t sequence, AIEvent* output, std::size_t capacity) const {
    if (!output || capacity==0 || nextSequence_<=1) return 0;
    const std::uint64_t oldest=nextSequence_>Capacity?nextSequence_-Capacity:1;
    std::uint64_t cursor=std::max(sequence+1,oldest);
    std::size_t count=0;
    while (cursor<nextSequence_ && count<capacity) {
        const AIEvent& e=events_[static_cast<std::size_t>((cursor-1)%Capacity)];
        if (e.sequence==cursor) output[count++]=e;
        ++cursor;
    }
    return count;
}
void AIEventBus::clear() { events_={}; nextSequence_=1; }
}
