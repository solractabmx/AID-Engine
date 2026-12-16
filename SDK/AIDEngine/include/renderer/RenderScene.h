#pragma once
#include <cstdint>
#include "../world/World.h"

namespace aid2d::render {
// Game-independent camera description consumed by the renderer.
struct SceneCamera {
    Vec3 position{0.0f, 1.6f, 6.5f};
    float yawRadians = 0.0f;
    float pitchRadians = 0.0f;
    float verticalFovDegrees = 70.0f;
    float nearPlane = 0.08f;
    float farPlane = 250.0f;
};
struct SceneEnvironment {
    Vec3 clearColor{0.018f, 0.025f, 0.035f};
    float ambientLight = 0.35f;
    FogSettings fog{};
};
struct RenderScene {
    const LevelDefinition* world = nullptr;
    SceneCamera camera{};
    SceneEnvironment environment{};
};
struct FrameMetrics {
    float fps = 0.0f;
    float ups = 0.0f;
};
} // namespace aid2d::render
