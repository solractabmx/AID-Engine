#pragma once
#include "AIHandle.h"
#include "AIWorld.h"

namespace aid2d::ai {
struct AIContext {
    AIHandle self{};
    const AIWorld* world = nullptr;
};
}
