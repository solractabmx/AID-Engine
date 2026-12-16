#pragma once
#include <cstdint>
#include <limits>

namespace aid2d::ai {
struct AIHandle {
    static constexpr std::uint32_t InvalidIndex = std::numeric_limits<std::uint32_t>::max();
    std::uint32_t index = InvalidIndex;
    std::uint32_t generation = 0;

    constexpr bool valid() const { return index != InvalidIndex; }
    constexpr explicit operator bool() const { return valid(); }
    friend constexpr bool operator==(AIHandle a, AIHandle b) {
        return a.index == b.index && a.generation == b.generation;
    }
    friend constexpr bool operator!=(AIHandle a, AIHandle b) { return !(a == b); }
};
}
