#pragma once

#include <atomic>
#include <array>
#include <cstdint>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <vector>
#include <unordered_set>
#include <string>
#include <android/asset_manager.h>
// CodeAssist does not propagate the SDK target's compile definitions.
#ifndef AID_ENABLE_BUNKER_ASSAULT_COMPAT
#define AID_ENABLE_BUNKER_ASSAULT_COMPAT 1
#endif

#include "../../../../../SDK/AIDEngine/include/core/FixedStepClock.h"
#include "../../../../../SDK/AIDEngine/include/input/InputSystem.h"
#include "../../../../../SDK/AIDEngine/include/renderer/GLRenderer.h"
#include "../../../../../SDK/AIDEngine/include/world/LevelLoader.h"
#include "../../../../../SDK/AIDEngine/include/ai/core/AIManager.h"
#include "../../../../../SDK/AIDEngine/include/ai/SquadCoordinator.h"
#include "../../../../../SDK/AIDEngine/include/ai/core/AIProfiles.h"
#include "../../../../../SDK/AIDEngine/include/ai/perception/PerceptionSystem.h"
#include "../../../../../SDK/AIDEngine/include/ai/events/AIEventBus.h"
#include "../../../../../SDK/AIDEngine/include/ai/decision/UtilityAI.h"
#include "../../../../../SDK/AIDEngine/include/ai/navigation/CoverSystem.h"
#include "../../../../../SDK/AIDEngine/include/ai/Navigation.h"
#include "../../../../../SDK/AIDEngine/include/ai/NavigationMesh.h"


namespace aid2d {

class AndroidPlatform;

struct EngineStats {
    float deltaSeconds = 0.0f;
    float fps = 0.0f;
    float ups = 0.0f;
    float frameTimeMs = 0.0f;
    float interpolationAlpha = 0.0f;
    std::uint64_t frameIndex = 0;
    std::uint64_t updateCount = 0;
};

class Engine {
public:
    Engine();
    ~Engine();

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    bool start(void* nativeWindow, AAssetManager* assetManager, const std::string& customLevelJson = {}, const std::string& customTextureDirectory = {}, const std::string& customLevelsDirectory = {});
    void stop();
    void resize(int width, int height);
    void setTouch(int pointerId, float x, float y, bool down);
    void setKey(int keyCode, bool down);
    void setGamepadAxis(int axis, float value);
    void selectWeapon(int weaponIndex);
    void setPaused(bool paused);
    void setControlLayout(float ml,float mt,float mr,float mb,float ax,float ay,float ar,
                          float sx,float sy,float sr,float rx,float ry,float rr,float joystickRadiusScale,float joystickSensitivity);
    void clearTouches();

private:
    void run(void* nativeWindow);
    void update(float fixedDeltaSeconds);
    void render();
    bool loadLevelByIndex(int index, std::string* error=nullptr);
    bool loadLevelById(const std::string& id, std::string* error=nullptr);
    void resetCurrentLevelState(int retainedKills=0);

    std::atomic<bool> running_{false};
    std::atomic<bool> stopRequested_{false};
    std::thread renderThread_;
    std::mutex inputMutex_;
    std::mutex startupMutex_;
    std::condition_variable startupCv_;
    bool startupComplete_ = false;
    bool startupSuccess_ = false;
    int surfaceWidth_ = 0;
    int surfaceHeight_ = 0;
    FPSGameState gameState_{};
    LevelDefinition level_{};
    LevelLoader levelLoader_{};
    int currentLevelIndex_ = 0;
    std::string customTextureDirectory_;
    std::string customLevelsDirectory_;
    static constexpr int kTotalLevels = 10;
    float respawnTimer_ = 0.0f;
    float fireCooldown_ = 0.0f;
    float reloadTimer_ = 0.0f;
    float enemyAttackCooldown_ = 0.0f;
    std::atomic<int> requestedWeapon_{-1};
    std::atomic<bool> paused_{false};
    std::array<int,5> weaponMagazines_{{12,5,30,6,0}};
    std::array<int,5> weaponReserves_{{48,30,120,36,0}};
    InputSystem input_;
    ai::AIManager aiManager_{};
    ai::PerceptionSystem perceptionSystem_{};
    ai::AIEventBus aiEvents_{};
    ai::UtilityAI utilityAI_{};
    ai::CoverSystem coverSystem_{};
    std::vector<ai::CoverObstacle> coverObstacles_{};
    std::vector<ai::SquadMember> squadMembers_{};
    ai::SquadCoordinator squadCoordinator_{};
    float playerNoisePublishTimer_ = 0.0f;
    float playerGunshotPublishTimer_ = 0.0f;
    ai::AIHandle primaryAIHandle_{};
    ai::PerceptionMemory primaryPerception_{};
    std::uint64_t primaryLastEventSequence_ = 0;
    float primaryPreviousHealth_ = 100.0f;
    float primaryMaxHealth_ = 100.0f;
    float primaryEnemyYaw_ = 0.0f;
    float primaryRepathTimer_ = 0.0f;
    std::vector<ai::GridPoint> primaryPath_{};
    std::vector<Vec3> primaryNavPath_{};
    std::size_t primaryNavPathIndex_ = 0;
    ai::NavigationMeshPathfinder navigationMeshPathfinder_{};
    std::unordered_set<std::string> activeTriggerIds_{};
    std::unordered_set<std::string> firedTriggerIds_{};
    std::unordered_set<std::string> heldOpenDoors_{};
    bool saveProgress_ = false;
    std::atomic<float> lookStickX_{0.0f};
    std::atomic<float> lookStickY_{0.0f};
    std::size_t primaryPathIndex_ = 0;
    EngineStats stats_{};

    std::unique_ptr<AndroidPlatform> platform_;
    std::unique_ptr<class AssetManager> assets_;
    std::unique_ptr<GLRenderer> renderer_;
};

} // namespace aid2d
