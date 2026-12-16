#include "Engine.h"
#include "../../../../../SDK/AIDEngine/include/ai/SquadCoordinator.h"
#include "../../../../../SDK/AIDEngine/include/platform/android/AndroidPlatform.h"
#include "../../../../../SDK/AIDEngine/include/renderer/GLRenderer.h"
#include "../../../../../SDK/AIDEngine/include/assets/AssetManager.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <utility>
#include <thread>
#include <fstream>
#include <iterator>
#include <filesystem>
#include <android/native_window.h>
#include <android/log.h>

namespace aid2d {
namespace {
bool pointInsidePolygon(const std::vector<Vec3>& polygon,float x,float z,float scaleX,float scaleZ) {
    bool inside=false;const std::size_t n=polygon.size();if(n<3)return false;
    for(std::size_t i=0,j=n-1;i<n;j=i++) {const auto& ar=polygon[i];const auto& br=polygon[j];const float ax=ar.x*scaleX,az=ar.z*scaleZ,bx=br.x*scaleX,bz=br.z*scaleZ;const bool crosses=((az>z)!=(bz>z))&&(x<(bx-ax)*(z-az)/(bz-az+1e-12f)+ax);if(crosses)inside=!inside;}
    return inside;
}
float distanceToPolygonEdgesSquared(const std::vector<Vec3>& polygon,float x,float z,float scaleX,float scaleZ) {
    float best=1e30f;const std::size_t n=polygon.size();if(n<2)return best;
    for(std::size_t i=0;i<n;++i){const auto& ar=polygon[i];const auto& br=polygon[(i+1)%n];const float ax=ar.x*scaleX,az=ar.z*scaleZ,bx=br.x*scaleX,bz=br.z*scaleZ;const float dx=bx-ax,dz=bz-az;const float len=dx*dx+dz*dz;const float t=len>1e-8f?std::clamp(((x-ax)*dx+(z-az)*dz)/len,0.0f,1.0f):0.0f;const float ex=x-(ax+t*dx),ez=z-(az+t*dz);best=std::min(best,ex*ex+ez*ez);}
    return best;
}
}

Engine::Engine()
    : platform_(std::make_unique<AndroidPlatform>()),
      renderer_(std::make_unique<GLRenderer>()) {}

Engine::~Engine() {
    stop();
}

bool Engine::loadLevelByIndex(int index, std::string* error) {
    if (!assets_ || index < 0 || index >= kTotalLevels) {
        if (error) *error = "level index out of range";
        return false;
    }
    char path[64];
    std::snprintf(path, sizeof(path), "maps/levels/level_%03d.json", index + 1);
    LevelDefinition candidate;
    if (!levelLoader_.load(*assets_, path, candidate, error)) return false;
    level_ = std::move(candidate);
    currentLevelIndex_ = index;
    return true;
}

bool Engine::loadLevelById(const std::string& id, std::string* error) {
    if (id.empty() || id == "NEXT") return false;
    for (int i = 0; i < kTotalLevels; ++i) {
        LevelDefinition candidate;
        char path[64]; std::snprintf(path, sizeof(path), "maps/levels/level_%03d.json", i + 1);
        if (!assets_ || !levelLoader_.load(*assets_, path, candidate, nullptr)) continue;
        if (candidate.levelId == id) { level_ = std::move(candidate); currentLevelIndex_ = i; return true; }
    }
    if (!customLevelsDirectory_.empty() && id.find("..") == std::string::npos && id.find('/') == std::string::npos && id.find('\\') == std::string::npos) {
        const std::string path = customLevelsDirectory_ + "/" + id + ".json";
        std::ifstream in(path, std::ios::binary);
        if (in) {
            std::string json((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            LevelDefinition candidate;
            if (levelLoader_.loadFromJson(json, candidate, error) && candidate.levelId == id) { level_ = std::move(candidate); currentLevelIndex_ = -1; return true; }
        }
    }
    if (error) *error = "target level not found: " + id;
    return false;
}

void Engine::resetCurrentLevelState(int retainedKills) {
    activeTriggerIds_.clear();
    firedTriggerIds_.clear();
    heldOpenDoors_.clear();
    const int carriedWeapon = std::clamp(gameState_.weaponIndex, 0, 4);
    const int carriedMagazine = gameState_.ammoInMagazine;
    const int carriedReserve = gameState_.reserveAmmo;
    static constexpr int magazineCaps[5] = {12,5,30,6,0};
    gameState_ = FPSGameState{};
    gameState_.weaponIndex = carriedWeapon;
    gameState_.ammoInMagazine = std::clamp(carriedMagazine, 0, magazineCaps[carriedWeapon]);
    gameState_.reserveAmmo = std::clamp(carriedReserve, 0, 240);
    weaponMagazines_[carriedWeapon] = gameState_.ammoInMagazine;
    weaponReserves_[carriedWeapon] = gameState_.reserveAmmo;
    gameState_.x = level_.playerPosition.x;
    gameState_.z = level_.playerPosition.z;
    gameState_.yaw = level_.playerRotation.y * 0.01745329251994329577f;
    gameState_.kills = retainedKills;
    gameState_.enemyAlive = false;
    aiManager_.reset();
    aiEvents_.clear();
    coverObstacles_.clear();
    coverObstacles_.reserve(level_.objects.size());
    for(const auto& obstacle:level_.objects) {
        if(!obstacle.colliderEnabled || (obstacle.colliderType!=ColliderType::Box && obstacle.colliderType!=ColliderType::Polygon) ||
           obstacle.type==WorldObjectType::Door) continue;
        coverObstacles_.push_back({{obstacle.position.x,obstacle.position.z},
            std::fabs(obstacle.scale.x)*0.5f,std::fabs(obstacle.scale.z)*0.5f});
    }
    playerNoisePublishTimer_=0.0f;
    playerGunshotPublishTimer_=0.0f;
    primaryAIHandle_={};
    primaryPerception_=ai::PerceptionMemory{};
    primaryLastEventSequence_=0;
    primaryEnemyYaw_=0.0f;
    primaryRepathTimer_=0.0f;
    primaryPath_.clear();
    primaryNavPath_.clear();
    primaryNavPathIndex_ = 0;
    primaryPathIndex_=0;
    gameState_.additionalEnemies.clear();
    gameState_.medkitActive = false;
    for (auto& object : level_.objects) {
        if (object.type == WorldObjectType::EnemySpawn) {
            if (!gameState_.enemyAlive) {
                gameState_.enemyX = object.position.x;
                gameState_.enemyZ = object.position.z;
                gameState_.enemyAlive = true;
                gameState_.bossEnemy = object.enemyType == "boss";
                gameState_.enemyType = object.enemyType.empty() ? "infantry" : object.enemyType;
                gameState_.enemyHealth = gameState_.bossEnemy ? 520.0f :
                    (gameState_.enemyType == "heavy" ? 210.0f : gameState_.enemyType == "officer" ? 150.0f : gameState_.enemyType == "guard" ? 125.0f : 100.0f);
            } else {
                EnemyActor actor; actor.x=object.position.x; actor.z=object.position.z;
                actor.type=object.enemyType.empty()?"imp":object.enemyType;
                actor.health=actor.type=="heavy"?210.0f:actor.type=="officer"?150.0f:actor.type=="guard"?125.0f:actor.type=="brute"?160.0f:100.0f;
                actor.previousHealth=actor.health;
                const ai::AgentProfile profile=ai::profileFor(actor.type,false);
                actor.aiHandle=aiManager_.registerAgent(profile.controller,profile.schedulerPriority);
                gameState_.additionalEnemies.push_back(std::move(actor));
            }
        }
        if (object.type == WorldObjectType::Pickup) {
            object.active = true;
            if (object.pickupType != "ammo") gameState_.medkitActive = true;
        }
    }
    if (gameState_.enemyAlive) {
        const ai::AgentProfile primaryProfile=ai::profileFor(gameState_.enemyType,gameState_.bossEnemy);
        primaryAIHandle_=aiManager_.registerAgent(primaryProfile.controller,primaryProfile.schedulerPriority);
        primaryMaxHealth_=std::max(1.0f,gameState_.enemyHealth);
        primaryPreviousHealth_=gameState_.enemyHealth;
    }
    respawnTimer_ = 0.0f;
    fireCooldown_ = reloadTimer_ = enemyAttackCooldown_ = 0.0f;
}

bool Engine::start(void* nativeWindow, AAssetManager* assetManager, const std::string& customLevelJson, const std::string& customTextureDirectory, const std::string& customLevelsDirectory) {
    if (!nativeWindow || running_.load() || renderThread_.joinable()) return false;
    if (!assetManager) return false;
    assets_ = std::make_unique<AssetManager>(assetManager);
    customTextureDirectory_ = customTextureDirectory;
    if (!customTextureDirectory_.empty()) assets_->setExternalAssetRoot(std::filesystem::path(customTextureDirectory_).parent_path().string());
    customLevelsDirectory_ = customLevelsDirectory;
    saveProgress_ = customLevelJson.empty();
    int savedIndex = 0;
    if (saveProgress_) {
        std::ifstream progress(customLevelsDirectory_ + "/__progress.txt");
        if (!(progress >> savedIndex) || savedIndex < 0 || savedIndex >= kTotalLevels) savedIndex = 0;
    }
    std::string levelError;
    if (!customLevelJson.empty()) {
        LevelDefinition customLevel;
        if (!levelLoader_.loadFromJson(customLevelJson, customLevel, &levelError)) {
            __android_log_print(ANDROID_LOG_ERROR, "DoomEngine", "Custom level rejected: %s", levelError.c_str());
            assets_.reset();
            return false;
        }
        level_ = std::move(customLevel);
        currentLevelIndex_ = -1;
    } else if (!loadLevelByIndex(savedIndex, &levelError)) {
        __android_log_print(ANDROID_LOG_ERROR, "DoomEngine", "Level load failed: %s", levelError.c_str());
        assets_.reset();
        return false;
    }
    stopRequested_.store(false);
    fireCooldown_ = 0.0f;
    weaponMagazines_ = {{12,5,30,6,0}};
    weaponReserves_ = {{48,30,120,36,0}};
    requestedWeapon_.store(-1);
    paused_.store(false);
    reloadTimer_ = 0.0f;
    enemyAttackCooldown_ = 0.0f;
    {
        std::lock_guard<std::mutex> lock(startupMutex_);
        startupComplete_ = false;
        startupSuccess_ = false;
    }
    ANativeWindow_acquire(static_cast<ANativeWindow*>(nativeWindow));
    renderThread_ = std::thread(&Engine::run, this, nativeWindow);
    std::unique_lock<std::mutex> lock(startupMutex_);
    const bool signaled = startupCv_.wait_for(lock, std::chrono::seconds(15),
                                               [this] { return startupComplete_; });
    const bool success = signaled && startupSuccess_;
    if (!signaled) {
        __android_log_print(ANDROID_LOG_ERROR, "DoomEngine", "Renderer startup timed out after 15 seconds");
        stopRequested_.store(true);
    }
    lock.unlock();
    if (!success && renderThread_.joinable()) renderThread_.join();
    return success;
}

void Engine::stop() {
    stopRequested_.store(true);
    if (renderThread_.joinable()) renderThread_.join();
    running_.store(false);
}

void Engine::resize(int width, int height) {
    if (width <= 0 || height <= 0) return;
    {
        std::lock_guard<std::mutex> lock(inputMutex_);
        surfaceWidth_ = width;
        surfaceHeight_ = height;
    }
    input_.setViewport(static_cast<float>(width), static_cast<float>(height));
}

void Engine::setTouch(int pointerId, float x, float y, bool down) {
    input_.touch(pointerId, x, y, down);
}

void Engine::setKey(int keyCode, bool down) {
    if (keyCode < static_cast<int>(InputKey::MoveUp) ||
        keyCode > static_cast<int>(InputKey::Reload)) return;
    input_.setKey(static_cast<InputKey>(keyCode), down);
}

void Engine::setControlLayout(float ml,float mt,float mr,float mb,float ax,float ay,float ar,
                              float sx,float sy,float sr,float rx,float ry,float rr,float joystickRadiusScale,float joystickSensitivity) {
    input_.setControlLayout(ml,mt,mr,mb,ax,ay,ar,sx,sy,sr,rx,ry,rr,joystickRadiusScale,joystickSensitivity);
}

void Engine::setGamepadAxis(int axis, float value) {
    const float stick = std::fabs(value) < 0.15f ? 0.0f : value;
    if (axis == 2) { lookStickX_.store(stick); return; }
    if (axis == 3) { lookStickY_.store(stick); return; }
    input_.setGamepadAxis(axis, value);
}

void Engine::selectWeapon(int weaponIndex) {
    if (weaponIndex >= 0 && weaponIndex < 5) requestedWeapon_.store(weaponIndex);
}

void Engine::setPaused(bool paused) { paused_.store(paused); }

void Engine::clearTouches() {
    input_.clear();
}

void Engine::run(void* nativeWindow) {
    auto signalStartup = [this](bool success) {
        {
            std::lock_guard<std::mutex> lock(startupMutex_);
            startupSuccess_ = success;
            startupComplete_ = true;
        }
        startupCv_.notify_all();
    };

    if (!platform_->attach(nativeWindow)) {
        __android_log_print(ANDROID_LOG_ERROR, "DoomEngine", "EGL platform attach failed; see DoomEngineEGL diagnostics");
        ANativeWindow_release(static_cast<ANativeWindow*>(nativeWindow));
        signalStartup(false);
        return;
    }
    const auto size = platform_->surfaceSize();
    {
        std::lock_guard<std::mutex> lock(inputMutex_);
        surfaceWidth_ = size.first;
        surfaceHeight_ = size.second;
        resetCurrentLevelState();
    }
    input_.setViewport(static_cast<float>(size.first), static_cast<float>(size.second));
    if (size.first <= 0 || size.second <= 0) {
        __android_log_print(ANDROID_LOG_ERROR, "DoomEngine", "Invalid EGL surface dimensions: %dx%d", size.first, size.second);
        platform_->detach(); ANativeWindow_release(static_cast<ANativeWindow*>(nativeWindow)); signalStartup(false); return;
    }
    if (!renderer_->initialize(size.first, size.second, *assets_, customTextureDirectory_)) {
        __android_log_print(ANDROID_LOG_ERROR, "DoomEngine", "GLRenderer initialization failed after EGL context creation");
        renderer_->shutdown();
        platform_->detach();
        ANativeWindow_release(static_cast<ANativeWindow*>(nativeWindow));
        signalStartup(false);
        return;
    }
    running_.store(true);
    signalStartup(true);

    using clock = std::chrono::steady_clock;
    constexpr float kFixedDeltaSeconds = 1.0f / 60.0f;
    FixedStepClock gameClock(kFixedDeltaSeconds, 5, 0.25f);
    auto previous = clock::now();
    auto metricsStart = previous;
    std::uint32_t renderedFrames = 0;
    std::uint32_t fixedUpdates = 0;

    while (!stopRequested_.load()) {
        const auto frameStart = clock::now();
        const float measuredDelta =
            std::chrono::duration<float>(frameStart - previous).count();
        previous = frameStart;

        gameClock.beginFrame(measuredDelta);
        stats_.deltaSeconds = std::clamp(measuredDelta, 0.0f, 0.25f);

        while (gameClock.consumeStep()) {
            if (!paused_.load()) update(gameClock.fixedDeltaSeconds());
            ++stats_.updateCount;
            ++fixedUpdates;
        }
        gameClock.finishFrame();

        stats_.interpolationAlpha = gameClock.interpolationAlpha();
        render();
        ++stats_.frameIndex;
        ++renderedFrames;

        const auto now = clock::now();
        const float metricsElapsed =
            std::chrono::duration<float>(now - metricsStart).count();
        if (metricsElapsed >= 1.0f) {
            stats_.fps = static_cast<float>(renderedFrames) / metricsElapsed;
            stats_.ups = static_cast<float>(fixedUpdates) / metricsElapsed;
            renderedFrames = 0;
            fixedUpdates = 0;
            metricsStart = now;
        }

        // Avoid a busy loop while keeping touch-to-render latency low.
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        stats_.frameTimeMs =
            std::chrono::duration<float, std::milli>(clock::now() - frameStart).count();
    }
    running_.store(false);
    renderer_->shutdown();
    platform_->detach();
    ANativeWindow_release(static_cast<ANativeWindow*>(nativeWindow));
}

void Engine::update(float deltaSeconds) {
    const InputSnapshot input = input_.snapshot();
    const float dt = std::clamp(deltaSeconds, 0.0f, 0.05f);
    int requestedWeapon = requestedWeapon_.exchange(-1);
    if (requestedWeapon >= 0 && requestedWeapon < 5 && requestedWeapon != gameState_.weaponIndex) {
        weaponMagazines_[gameState_.weaponIndex] = gameState_.ammoInMagazine;
        weaponReserves_[gameState_.weaponIndex] = gameState_.reserveAmmo;
        gameState_.weaponIndex = requestedWeapon;
        gameState_.ammoInMagazine = weaponMagazines_[requestedWeapon];
        gameState_.reserveAmmo = weaponReserves_[requestedWeapon];
        gameState_.reloading = false;
        reloadTimer_ = 0.0f;
        fireCooldown_ = 0.0f;
    }
    static constexpr int kMagazineSizes[5] = {12,5,30,6,0};
    static constexpr float kFireIntervals[5] = {0.28f,0.82f,0.095f,0.72f,0.55f};
    static constexpr float kReloadTimes[5] = {1.35f,2.10f,1.85f,2.30f,0.0f};
    static constexpr float kWeaponDamage[5] = {24.0f,78.0f,19.0f,48.0f,45.0f};
    const int weaponIndex = std::clamp(gameState_.weaponIndex,0,4);
    const int magazineSize = kMagazineSizes[weaponIndex];

    // Mobile FPS look: increase vertical response and allow near-vertical ground/sky views.
    // Pitch is stored in radians; positive values look upward, negative values downward.
    constexpr float kLookYawSensitivity = 0.0045f;
    constexpr float kLookPitchSensitivity = 0.0055f;
    constexpr float kPitchLimitRadians = 1.4835298642f; // 85 degrees
    gameState_.yaw += input.lookDeltaX * kLookYawSensitivity + lookStickX_.load() * 2.6f * dt;
    gameState_.pitch = std::clamp(
        gameState_.pitch - input.lookDeltaY * kLookPitchSensitivity - lookStickY_.load() * 1.8f * dt,
        -kPitchLimitRadians,
        kPitchLimitRadians);
    gameState_.enemyAnimTime += dt;
    gameState_.medkitBob += dt * 2.4f;
    if (gameState_.weaponKick > 0.0f) gameState_.weaponKick = std::max(0.0f, gameState_.weaponKick - dt * 3.8f);
    else if (gameState_.weaponKick < 0.0f) gameState_.weaponKick = std::min(0.0f, gameState_.weaponKick + dt * 1.4f);
    gameState_.muzzleFlash = std::max(0.0f, gameState_.muzzleFlash - dt * 8.0f);
    gameState_.hitFlash = std::max(0.0f, gameState_.hitFlash - dt * 2.5f);
    fireCooldown_ = std::max(0.0f, fireCooldown_ - dt);
    enemyAttackCooldown_ = std::max(0.0f, enemyAttackCooldown_ - dt);

    // Reload is edge-triggered and cannot be interrupted by firing.
    if (input.reloadPressed && !gameState_.reloading &&
        gameState_.ammoInMagazine < magazineSize && gameState_.reserveAmmo > 0) {
        gameState_.reloading = true;
        reloadTimer_ = kReloadTimes[weaponIndex];
        gameState_.reloadProgress = 0.0f;
        gameState_.weaponKick = -0.35f;
    }
    if (gameState_.reloading) {
        reloadTimer_ = std::max(0.0f, reloadTimer_ - dt);
        gameState_.reloadProgress = 1.0f - reloadTimer_ / std::max(0.01f,kReloadTimes[weaponIndex]);
        if (reloadTimer_ <= 0.0f) {
            const int needed = magazineSize - gameState_.ammoInMagazine;
            const int loaded = std::min(needed, gameState_.reserveAmmo);
            gameState_.ammoInMagazine += loaded;
            gameState_.reserveAmmo -= loaded;
            gameState_.reloading = false;
            gameState_.reloadProgress = 0.0f;
            gameState_.weaponKick = 0.0f;
        }
    }

    // Runtime trigger integration: fire once on entry, resolve targets by stable object ID.
    std::unordered_set<std::string> currentTriggerIds;
    for (const auto& trigger : level_.objects) {
        if (trigger.type != WorldObjectType::Trigger || !trigger.active) continue;
        const float dx = gameState_.x - trigger.position.x;
        const float dz = gameState_.z - trigger.position.z;
        const float hx = std::max(0.25f, std::fabs(trigger.scale.x) * 0.5f);
        const float hz = std::max(0.25f, std::fabs(trigger.scale.z) * 0.5f);
        if (std::fabs(dx) > hx || std::fabs(dz) > hz) continue;
        currentTriggerIds.insert(trigger.id);
        const bool entered = activeTriggerIds_.find(trigger.id) == activeTriggerIds_.end();
        if (!entered || (trigger.triggerOnce && firedTriggerIds_.find(trigger.id) != firedTriggerIds_.end())) continue;
        if (trigger.triggerOnce) firedTriggerIds_.insert(trigger.id);
        for (auto& target : level_.objects) {
            if (target.id != trigger.triggerTarget) continue;
            if (trigger.triggerAction == "activate") target.active = true;
            else if (trigger.triggerAction == "open") { target.active = true; target.openAmount = 1.0f; heldOpenDoors_.insert(target.id); }
            else if (trigger.triggerAction == "complete") {
                target.active = true;
                if (target.type == WorldObjectType::Door) { target.exitDoor = true; target.openAmount = 1.0f; }
            }
            break;
        }
    }
    for (const auto& trigger : level_.triggerAreas) {
        if (!pointInsidePolygon(trigger.vertices, gameState_.x, gameState_.z, 1.0f, 1.0f)) continue;
        currentTriggerIds.insert(trigger.id);
        const bool entered=activeTriggerIds_.find(trigger.id)==activeTriggerIds_.end();
        if(!entered || (trigger.once && firedTriggerIds_.find(trigger.id)!=firedTriggerIds_.end()))continue;
        if(trigger.once)firedTriggerIds_.insert(trigger.id);
        for(auto& target:level_.objects){if(target.id!=trigger.target)continue;if(trigger.action=="activate")target.active=true;else if(trigger.action=="open"){target.active=true;target.openAmount=1.0f;heldOpenDoors_.insert(target.id);}else if(trigger.action=="complete"){target.active=true;if(target.type==WorldObjectType::Door){target.exitDoor=true;target.openAmount=1.0f;}}break;}
    }
    activeTriggerIds_.swap(currentTriggerIds);

    // Proximity-operated room doors: each door has independent runtime state.
    for (auto& object : level_.objects) {
        if (!object.active || object.type != WorldObjectType::Door) continue;
        const float dx = gameState_.x - object.position.x;
        const float dz = gameState_.z - object.position.z;
        const float distanceSq = dx * dx + dz * dz;
        bool enemiesRemain=gameState_.enemyAlive; for (const auto& actor : gameState_.additionalEnemies) enemiesRemain = enemiesRemain || actor.alive;
        bool enemyNearDoor=false;
        if (gameState_.enemyAlive) { const float ex=gameState_.enemyX-object.position.x, ez=gameState_.enemyZ-object.position.z; enemyNearDoor=(ex*ex+ez*ez)<1.9f*1.9f; }
        for (const auto& actor : gameState_.additionalEnemies) if (actor.alive) { const float ex=actor.x-object.position.x, ez=actor.z-object.position.z; if (ex*ex+ez*ez<1.9f*1.9f) enemyNearDoor=true; }
        const bool playerNearDoor = distanceSq < 2.65f * 2.65f;
        const bool mayOpen = object.exitDoor ? (!enemiesRemain && playerNearDoor) : (playerNearDoor || enemyNearDoor);
        if (mayOpen) object.openAmount = std::min(1.0f, object.openAmount + dt * 4.0f);
        else if (!object.exitDoor && heldOpenDoors_.count(object.id) == 0 && distanceSq > 3.35f * 3.35f) object.openAmount = std::max(0.0f, object.openAmount - dt * 1.25f);
        if (object.exitDoor) gameState_.doorOpenAmount = object.openAmount;
    }

    // Player movement with circle-vs-pillar and door collision.
    const float forward = -input.moveY;
    const float strafe = input.moveX;
    const float speed = input.sprintDown ? 4.7f : 3.15f;
    const float sinYaw = std::sin(gameState_.yaw);
    const float cosYaw = std::cos(gameState_.yaw);
    float nextX = std::clamp(gameState_.x + (sinYaw * forward + cosYaw * strafe) * speed * dt, -7.10f, 7.10f);
    float nextZ = std::clamp(gameState_.z + (-cosYaw * forward + sinYaw * strafe) * speed * dt, -12.10f, 12.10f);

    // Collision queries consume the exact same level objects as rendering.
    auto blockedByWorld = [this](float x, float z, float actorRadius) {
        for (const auto& object : level_.objects) {
            if (!object.active || !object.colliderEnabled || (object.colliderType != ColliderType::Box && object.colliderType != ColliderType::Polygon)) continue;
            if (object.type == WorldObjectType::Door && object.openAmount >= 0.92f) continue;
            const float c = std::cos(object.rotation.y * 0.01745329251994329577f);
            const float sn = std::sin(object.rotation.y * 0.01745329251994329577f);
            const float wx = x - object.position.x, wz = z - object.position.z;
            const float lx = c * wx + sn * wz;
            const float lz = -sn * wx + c * wz;
            const float hx = std::fabs(object.scale.x) * 0.5f;
            const float hz = std::fabs(object.scale.z) * 0.5f;
            if(object.colliderType==ColliderType::Polygon && object.collisionPolygon.size()>=3) {
                if(pointInsidePolygon(object.collisionPolygon,lx,lz,object.scale.x,object.scale.z) || distanceToPolygonEdgesSquared(object.collisionPolygon,lx,lz,object.scale.x,object.scale.z)<actorRadius*actorRadius) return true;
            } else {
                const float dx = std::max(std::fabs(lx) - hx, 0.0f);
                const float dz = std::max(std::fabs(lz) - hz, 0.0f);
                if (dx * dx + dz * dz < actorRadius * actorRadius) return true;
            }
        }
        return false;
    };
    if (nextZ < -11.45f) {
        // 2.60 m opening minus the player's 0.32 m collision radius.
        const bool insideDoorway = std::abs(nextX) < 1.27f;
        if (!insideDoorway || gameState_.doorOpenAmount < 0.92f) nextZ = -11.45f;
    }
    if (!blockedByWorld(nextX, gameState_.z, 0.32f)) gameState_.x = nextX;
    if (!blockedByWorld(gameState_.x, nextZ, 0.32f)) gameState_.z = nextZ;

    // Publish bounded world stimuli. Agents consume these events independently,
    // so sound perception is not tied to direct visual line-of-sight checks.
    playerNoisePublishTimer_=std::max(0.0f,playerNoisePublishTimer_-dt);
    const float movementMagnitude=input.moveX*input.moveX+input.moveY*input.moveY;
    if (movementMagnitude>0.20f && playerNoisePublishTimer_<=0.0f) {
        ai::AIEvent noise{};
        noise.type=input.sprintDown?ai::EventType::Noise:ai::EventType::Noise;
        noise.position={gameState_.x,gameState_.z};
        noise.radius=input.sprintDown?15.0f:8.0f;
        noise.strength=input.sprintDown?1.8f:0.85f;
        aiEvents_.publish(noise);
        playerNoisePublishTimer_=input.sprintDown?0.18f:0.32f;
    }
    // Gunshots are published below, only when a shot is really fired.
    playerGunshotPublishTimer_=std::max(0.0f,playerGunshotPublishTimer_-dt);

    // Soldiers cannot detect or attack the player through solid bunker geometry.
    auto hasLineOfSight = [&blockedByWorld](float fromX, float fromZ, float toX, float toZ) {
        const float dx = toX - fromX;
        const float dz = toZ - fromZ;
        const float distance = std::sqrt(dx * dx + dz * dz);
        if (distance < 0.55f) return true;
        const int steps = std::max(1, static_cast<int>(distance / 0.22f));
        for (int i = 1; i < steps; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(steps);
            if (blockedByWorld(fromX + dx * t, fromZ + dz * t, 0.035f)) return false;
        }
        return true;
    };

    // The exit door slides upward after the arena enemy is defeated.
    

    // Pickups are persistent world objects for this level. Ammo is carried between levels.
    for (auto& pickup : level_.objects) {
        if (pickup.type != WorldObjectType::Pickup || !pickup.active) continue;
        const float dx = gameState_.x - pickup.position.x;
        const float dz = gameState_.z - pickup.position.z;
        if (dx * dx + dz * dz > 0.82f * 0.82f) continue;
        if (pickup.pickupType == "ammo") {
            const int before = gameState_.reserveAmmo;
            gameState_.reserveAmmo = std::min(240, gameState_.reserveAmmo + 24);
            if (gameState_.reserveAmmo > before) { pickup.active = false; gameState_.hitFlash = 0.18f; }
        } else if (gameState_.health < 100.0f) {
            gameState_.health = std::min(100.0f, gameState_.health + 35.0f);
            pickup.active = false;
            gameState_.medkitActive = false;
            gameState_.hitFlash = 0.25f;
        }
    }

    // Hitscan ray: automatic weapons repeat while held; semi-automatic weapons fire on press.
    bool firedThisTick = false;
    bool primaryHit = false;
    const EnemyActor* extraTarget = nullptr;
    float extraDistance = 1.0e9f;
    const bool fireRequested = (weaponIndex == 2 ? input.attackDown : input.attackPressed);
    if (fireRequested && fireCooldown_ <= 0.0f && !gameState_.reloading) {
        if (weaponIndex == 4 || gameState_.ammoInMagazine > 0) {
            if (weaponIndex != 4) --gameState_.ammoInMagazine;
            fireCooldown_ = kFireIntervals[weaponIndex];
            firedThisTick = true;
            gameState_.weaponKick = 1.0f;
            gameState_.muzzleFlash = 1.0f;
            if (weaponIndex != 4 && playerGunshotPublishTimer_ <= 0.0f) {
                ai::AIEvent gunshot{};
                gunshot.type = ai::EventType::Gunshot;
                gunshot.position = {gameState_.x, gameState_.z};
                gunshot.radius = 24.0f;
                gunshot.strength = 2.0f;
                aiEvents_.publish(gunshot);
                playerGunshotPublishTimer_ = 0.20f;
            }
            // Pick the nearest visible secondary enemy before applying any damage.
            for (const auto& actor : gameState_.additionalEnemies) {
                if (!actor.alive) continue;
                const float ax = std::sin(gameState_.yaw) * std::cos(gameState_.pitch);
                const float ay = std::sin(gameState_.pitch);
                const float az = -std::cos(gameState_.yaw) * std::cos(gameState_.pitch);
                const float dx = actor.x - gameState_.x, dy = 0.85f - 1.62f, dz = actor.z - gameState_.z;
                const float proj = dx * ax + dy * ay + dz * az;
                const float range = weaponIndex == 4 ? 2.4f : weaponIndex == 1 ? 35.0f : weaponIndex == 3 ? 22.0f : weaponIndex == 2 ? 26.0f : 35.0f;
                if (proj <= 0.0f || proj >= range || proj >= extraDistance ||
                    dx * dx + dy * dy + dz * dz - proj * proj >= 0.62f * 0.62f) continue;
                bool occluded = false;
                for (float t = 0.25f; t < proj - 0.18f && !occluded; t += 0.25f)
                    occluded = blockedByWorld(gameState_.x + ax * t, gameState_.z + az * t, 0.015f);
                if (!occluded) { extraTarget = &actor; extraDistance = proj; }
            }
            if (gameState_.enemyAlive) {
                const float pitchCos = std::cos(gameState_.pitch);
                const float rayX = std::sin(gameState_.yaw) * pitchCos;
                const float rayY = std::sin(gameState_.pitch);
                const float rayZ = -std::cos(gameState_.yaw) * pitchCos;
                const float toX = gameState_.enemyX - gameState_.x;
                const float toY = 0.88f - 1.62f;
                const float toZ = gameState_.enemyZ - gameState_.z;
                const float projection = toX * rayX + toY * rayY + toZ * rayZ;
                const float distanceSq = toX * toX + toY * toY + toZ * toZ;
                const float perpendicularSq = std::max(0.0f, distanceSq - projection * projection);
                constexpr float enemyHitRadius = 0.92f;
                const float weaponRange = weaponIndex == 4 ? 2.4f : weaponIndex == 1 ? 35.0f : weaponIndex == 3 ? 22.0f : weaponIndex == 2 ? 26.0f : 35.0f;
                bool visibleHit = projection > 0.0f && projection < weaponRange &&
                                  perpendicularSq <= enemyHitRadius * enemyHitRadius;
                float enemyHitDistance = weaponRange;
                if (visibleHit) {
                    enemyHitDistance = projection - std::sqrt(std::max(0.0f,
                        enemyHitRadius * enemyHitRadius - perpendicularSq));
                    visibleHit = enemyHitDistance > 0.0f;
                }
                // 3D slab ray/AABB tests prevent shooting through the solid world colliders.
                auto rayBoxDistance = [rayX, rayY, rayZ, weaponRange](float ox, float oy, float oz,
                                                         float minX, float maxX,
                                                         float minY, float maxY,
                                                         float minZ, float maxZ) {
                    float tMin = 0.0f;
                    float tMax = weaponRange;
                    const float origins[3] = {ox, oy, oz};
                    const float directions[3] = {rayX, rayY, rayZ};
                    const float mins[3] = {minX, minY, minZ};
                    const float maxs[3] = {maxX, maxY, maxZ};
                    for (int axis = 0; axis < 3; ++axis) {
                        if (std::fabs(directions[axis]) < 0.00001f) {
                            if (origins[axis] < mins[axis] || origins[axis] > maxs[axis]) return weaponRange;
                            continue;
                        }
                        const float inv = 1.0f / directions[axis];
                        float a = (mins[axis] - origins[axis]) * inv;
                        float b = (maxs[axis] - origins[axis]) * inv;
                        if (a > b) std::swap(a, b);
                        tMin = std::max(tMin, a);
                        tMax = std::min(tMax, b);
                        if (tMax < tMin) return weaponRange;
                    }
                    return tMin;
                };
                float nearestBlock = weaponRange;
                if (visibleHit) {
                    for (const auto& object : level_.objects) {
                        if (!object.colliderEnabled || (object.colliderType != ColliderType::Box && object.colliderType != ColliderType::Polygon)) continue;
                        if (object.type == WorldObjectType::Door && object.openAmount >= 0.92f) continue;
                        const float blockDistance = rayBoxDistance(
                            gameState_.x, 1.62f, gameState_.z,
                            object.position.x - std::fabs(object.scale.x) * 0.5f,
                            object.position.x + std::fabs(object.scale.x) * 0.5f,
                            object.position.y - std::fabs(object.scale.y) * 0.5f,
                            object.position.y + std::fabs(object.scale.y) * 0.5f,
                            object.position.z - std::fabs(object.scale.z) * 0.5f,
                            object.position.z + std::fabs(object.scale.z) * 0.5f);
                        nearestBlock = std::min(nearestBlock, blockDistance);
                    }
                    visibleHit = enemyHitDistance < nearestBlock;
                }
                if (visibleHit && projection <= extraDistance) {
                    primaryHit = true;
                    gameState_.enemyHealth = std::max(0.0f, gameState_.enemyHealth - (gameState_.bossEnemy ? kWeaponDamage[weaponIndex] * 0.65f : kWeaponDamage[weaponIndex]));
                    gameState_.enemyState = EnemyAnimState::Hit;
                    gameState_.enemyStateTimer = 0.22f;
                    gameState_.hitFlash = 1.0f;
                    if (gameState_.enemyHealth <= 0.0f) {
                        gameState_.enemyAlive = false;
                        gameState_.enemyState = EnemyAnimState::Death;
                        gameState_.enemyStateTimer = 1.0f;
                        gameState_.doorOpen = true;
                        ++gameState_.kills;
                    }
                }
            }
        } else if (weaponIndex != 4 && gameState_.reserveAmmo > 0 && !gameState_.reloading) {
            gameState_.reloading = true;
            reloadTimer_ = kReloadTimes[weaponIndex];
            gameState_.reloadProgress = 0.0f;
        }
    }

    // Additional enemies use the same camera ray and remain independent combat actors.
    if (firedThisTick && extraTarget && !primaryHit) {
        const float rx=std::sin(gameState_.yaw)*std::cos(gameState_.pitch);
        const float ry=std::sin(gameState_.pitch);
        const float rz=-std::cos(gameState_.yaw)*std::cos(gameState_.pitch);
        // Damage ray only; agent thinking runs every fixed update below.
    for (auto& actor : gameState_.additionalEnemies) {
            if (!actor.alive || &actor != extraTarget) continue;
            const float dx=actor.x-gameState_.x, dz=actor.z-gameState_.z;
            const float proj=dx*rx + (0.85f-1.62f)*ry + dz*rz;
            const float dist2=dx*dx + (0.85f-1.62f)*(0.85f-1.62f) + dz*dz;
            const float perp2=std::max(0.0f,dist2-proj*proj);
            const float weaponRange = weaponIndex == 4 ? 2.4f : weaponIndex == 1 ? 35.0f : weaponIndex == 3 ? 22.0f : weaponIndex == 2 ? 26.0f : 35.0f;
            if (proj>0.0f && proj<weaponRange && perp2<0.62f*0.62f) {
                bool occluded=false;
                for (float t=0.25f; t<proj-0.18f; t+=0.25f) {
                    if (blockedByWorld(gameState_.x+rx*t,gameState_.z+rz*t,0.015f)) { occluded=true; break; }
                }
                if (!occluded) {
                    actor.health=std::max(0.0f,actor.health-kWeaponDamage[weaponIndex]);
                    if (actor.health<=0.0f) {
                        actor.alive=false;
                        if(actor.aiHandle.valid()) { aiManager_.unregisterAgent(actor.aiHandle); actor.aiHandle={}; }
                        ++gameState_.kills;
                    }
                    break;
                }
            }
        }
    }

    // Primary enemy and boss use the same AI 2.0 pipeline as squad agents.
    if (gameState_.enemyAlive && aiManager_.isValid(primaryAIHandle_)) {
        for (const auto& obstacle : level_.objects) {
            if (!obstacle.colliderEnabled || (obstacle.colliderType != ColliderType::Box && obstacle.colliderType != ColliderType::Polygon) ||
                (obstacle.type == WorldObjectType::Door && obstacle.openAmount >= 0.92f)) continue;
            const float c=std::cos(obstacle.rotation.y*0.01745329251994329577f);
            const float sn=std::sin(obstacle.rotation.y*0.01745329251994329577f);
            const float wx=gameState_.enemyX-obstacle.position.x;
            const float wz=gameState_.enemyZ-obstacle.position.z;
            const float lx=c*wx+sn*wz,lz=-sn*wx+c*wz;
            const float hx=std::fabs(obstacle.scale.x)*0.5f+0.34f;
            const float hz=std::fabs(obstacle.scale.z)*0.5f+0.34f;
            if(std::fabs(lx)<hx && std::fabs(lz)<hz) {
                const float px=hx-std::fabs(lx),pz=hz-std::fabs(lz);
                if(px<pz) gameState_.enemyX+=(lx>=0?1.0f:-1.0f)*px*c;
                else gameState_.enemyZ+=(lz>=0?1.0f:-1.0f)*pz*c;
            }
        }
        const float dx=gameState_.x-gameState_.enemyX;
        const float dz=gameState_.z-gameState_.enemyZ;
        const float distance=std::sqrt(dx*dx+dz*dz);
        const bool canSee=hasLineOfSight(gameState_.enemyX,gameState_.enemyZ,gameState_.x,gameState_.z);
        ai::AIEvent heard[8]{};
        const std::size_t heardCount=aiEvents_.readSince(primaryLastEventSequence_,heard,8);
        float noise=0.0f;
        for(std::size_t i=0;i<heardCount;++i) {
            const float ex=heard[i].position.x-gameState_.enemyX;
            const float ez=heard[i].position.z-gameState_.enemyZ;
            const float d=std::sqrt(ex*ex+ez*ez);
            if(d<=heard[i].radius) noise=std::max(noise,heard[i].strength*
                std::clamp(1.0f-d/std::max(heard[i].radius,0.1f),0.15f,1.0f));
            primaryLastEventSequence_=std::max(primaryLastEventSequence_,heard[i].sequence);
        }
        float illumination=std::clamp(level_.ambientLight,0.0f,1.0f);
        for(const auto& light:level_.objects) {
            if(light.type!=WorldObjectType::Light || !light.lightEnabled || light.lightRadius<=0.01f) continue;
            const float lx=gameState_.x-light.position.x,lz=gameState_.z-light.position.z;
            const float ld=std::sqrt(lx*lx+lz*lz);
            const float falloff=std::max(0.0f,1.0f-ld/light.lightRadius);
            illumination+=std::clamp(light.lightIntensity,0.0f,8.0f)*falloff*falloff*0.18f;
        }
        const bool damaged=gameState_.enemyHealth<primaryPreviousHealth_;
        ai::PerceptionInput pi{};
        pi.observerPosition={gameState_.enemyX,gameState_.enemyZ};
        pi.observerFacing={std::sin(primaryEnemyYaw_),-std::cos(primaryEnemyYaw_)};
        pi.targetPosition={gameState_.x,gameState_.z};
        pi.targetNoise=noise;
        pi.illumination=std::clamp(illumination,0.0f,1.5f);
        pi.dt=dt;
        pi.viewRange=gameState_.bossEnemy?20.0f:gameState_.enemyType=="officer"?22.0f:16.0f;
        pi.hearingRange=gameState_.bossEnemy?14.0f:9.0f;
        pi.lineOfSight=canSee;
        pi.damaged=damaged;
        pi.damageSource={gameState_.x,gameState_.z};
        const ai::PerceptionResult sensed=perceptionSystem_.update(pi,primaryPerception_);
        primaryPreviousHealth_=gameState_.enemyHealth;

        ai::Input aiInput{};
        aiInput.position={gameState_.enemyX,gameState_.enemyZ};
        aiInput.facing={std::sin(primaryEnemyYaw_),-std::cos(primaryEnemyYaw_)};
        aiInput.player={gameState_.x,gameState_.z};
        aiInput.lastKnownPlayer=primaryPerception_.lastKnownPosition;
        aiInput.hasLastKnownPlayer=primaryPerception_.hasLastKnownPosition;
        aiInput.dt=dt;
        aiInput.illumination=pi.illumination;
        aiInput.playerNoise=std::max(noise,primaryPerception_.audioConfidence);
        aiInput.lineOfSight=sensed.seesTarget;
        aiInput.alive=gameState_.enemyAlive;
        aiInput.damaged=damaged;
        ai::Output decision=aiManager_.updateAgent(primaryAIHandle_,aiInput);
        decision.canAttack=decision.canAttack && sensed.seesTarget && distance<=3.0f && !damaged;

        const bool primaryLowHealth=gameState_.enemyHealth/primaryMaxHealth_<0.42f;
        const ai::UtilityInput ui{
            decision.state,(gameState_.enemyHealth/primaryMaxHealth_)*100.0f,distance,
            sensed.confidence,primaryPerception_.threat,sensed.seesTarget,
            decision.canAttack,primaryLowHealth && !coverObstacles_.empty()
        };
        const ai::UtilityResult action=utilityAI_.evaluate(ui);
        const bool primaryRetreating=action.action==ai::UtilityAction::TakeCover ||
                                     action.action==ai::UtilityAction::Retreat;
        if(damaged) {
            gameState_.enemyState=EnemyAnimState::Hit;
            gameState_.enemyStateTimer=0.22f;
            decision.move={};
        } else if(action.action==ai::UtilityAction::Attack && decision.canAttack) {
            gameState_.enemyState=EnemyAnimState::Attack;
            if(enemyAttackCooldown_<=0.0f) {
                enemyAttackCooldown_=gameState_.bossEnemy?0.62f:
                    gameState_.enemyType=="heavy"?0.62f:0.88f;
                const float damage=gameState_.bossEnemy?10.0f:
                    gameState_.enemyType=="heavy"?8.0f:gameState_.enemyType=="officer"?7.0f:
                    gameState_.enemyType=="guard"?6.0f:5.0f;
                gameState_.health=std::max(0.0f,gameState_.health-damage);
                gameState_.enemyStateTimer=0.24f;
                gameState_.enemyMuzzleFlash=1.0f;
                gameState_.hitFlash=0.45f;
            }
            decision.move={};
        } else if(primaryRetreating) {
            ai::Vec2 target{gameState_.enemyX-primaryPerception_.lastDamageDirection.x*5.0f,
                            gameState_.enemyZ-primaryPerception_.lastDamageDirection.z*5.0f};
            if(!coverObstacles_.empty()) {
                const auto cover=coverSystem_.findBestCover(
                    {{gameState_.enemyX,gameState_.enemyZ},{gameState_.x,gameState_.z},8.0f,1.2f,8.0f},coverObstacles_);
                if(cover.found) target=cover.position;
            }
            const float tx=target.x-gameState_.enemyX,tz=target.z-gameState_.enemyZ;
            const float td=std::sqrt(tx*tx+tz*tz);
            if(td>0.35f) decision.move={tx/td*1.05f,tz/td*1.05f};
            gameState_.enemyState=EnemyAnimState::Chase;
        } else if(decision.state==ai::State::Chase || decision.state==ai::State::Investigate) {
            gameState_.enemyState=EnemyAnimState::Chase;
        } else {
            gameState_.enemyState=EnemyAnimState::Idle;
        }

        primaryRepathTimer_=std::max(0.0f,primaryRepathTimer_-dt);
        if(!primaryRetreating &&
           (decision.state==ai::State::Chase || decision.state==ai::State::Investigate) &&
           primaryRepathTimer_<=0.0f) {
            const ai::Vec2 target=decision.state==ai::State::Chase?
                ai::Vec2{gameState_.x,gameState_.z}:primaryPerception_.lastKnownPosition;
            primaryNavPath_.clear(); primaryNavPathIndex_=0;
            if(!level_.navigation.empty()) {
                if(!navigationMeshPathfinder_.findPath(level_.navigation,gameState_.enemyX,gameState_.enemyZ,target.x,target.z,primaryNavPath_)) primaryNavPath_.clear();
                primaryPath_.clear(); primaryPathIndex_=0;
            } else {
                ai::NavigationGrid grid(29,49,0.5f,-7.25f,-12.25f);
                for(int gz=0;gz<grid.height();++gz) for(int gx=0;gx<grid.width();++gx) { const auto wp=grid.cellToWorld(gx,gz); if(blockedByWorld(wp.x,wp.z,0.28f)) grid.setBlocked(gx,gz,true); }
                if(grid.findPath(gameState_.enemyX,gameState_.enemyZ,target.x,target.z,primaryPath_,1200)) primaryPathIndex_=0;
                else { primaryPath_.clear(); primaryPathIndex_=0; }
            }
            primaryRepathTimer_=0.4f;
        }
        if(!primaryRetreating && (decision.state==ai::State::Chase || decision.state==ai::State::Investigate)) {
            float waypointX=0.0f,waypointZ=0.0f;bool hasWaypoint=false;
            if(!primaryNavPath_.empty() && primaryNavPathIndex_<primaryNavPath_.size()) { waypointX=primaryNavPath_[primaryNavPathIndex_].x;waypointZ=primaryNavPath_[primaryNavPathIndex_].z;hasWaypoint=true; }
            else if(!primaryPath_.empty() && primaryPathIndex_<primaryPath_.size()) { const auto wp=ai::NavigationGrid(29,49,0.5f,-7.25f,-12.25f).cellToWorld(primaryPath_[primaryPathIndex_].x,primaryPath_[primaryPathIndex_].z);waypointX=wp.x;waypointZ=wp.z;hasWaypoint=true; }
            if(hasWaypoint){const float tx=waypointX-gameState_.enemyX,tz=waypointZ-gameState_.enemyZ;const float td=std::sqrt(tx*tx+tz*tz);if(td<0.38f){if(!primaryNavPath_.empty())++primaryNavPathIndex_;else ++primaryPathIndex_;}else{const float speed=std::sqrt(decision.move.x*decision.move.x+decision.move.z*decision.move.z);if(speed>0.001f)decision.move={tx/td*speed,tz/td*speed};}}
        }
        if(sensed.seesTarget || primaryPerception_.hasLastKnownPosition) {
            const ai::Vec2 look=sensed.seesTarget?ai::Vec2{gameState_.x,gameState_.z}:primaryPerception_.lastKnownPosition;
            primaryEnemyYaw_=std::atan2(look.x-gameState_.enemyX,-(look.z-gameState_.enemyZ));
        }
        const float nx=gameState_.enemyX+decision.move.x*dt;
        const float nz=gameState_.enemyZ+decision.move.z*dt;
        const float bx=std::clamp(nx,-7.05f,7.05f),bz=std::clamp(nz,-12.05f,12.05f);
        if(!blockedByWorld(bx,bz,0.30f)) { gameState_.enemyX=bx; gameState_.enemyZ=bz; }
        else {
            const bool xFree=!blockedByWorld(bx,gameState_.enemyZ,0.30f);
            const bool zFree=!blockedByWorld(gameState_.enemyX,bz,0.30f);
            if(xFree) gameState_.enemyX=bx;
            if(zFree) gameState_.enemyZ=bz;
        }
    } else if(gameState_.enemyState==EnemyAnimState::Death) {
        gameState_.enemyStateTimer=std::max(0.0f,gameState_.enemyStateTimer-dt);
        if(primaryAIHandle_.valid()) { aiManager_.unregisterAgent(primaryAIHandle_); primaryAIHandle_={}; }
    }

    // Squad coordination: living enemies receive complementary tactical positions.
    squadMembers_.clear();
    if(squadMembers_.capacity()<gameState_.additionalEnemies.size())
        squadMembers_.reserve(gameState_.additionalEnemies.size());
    for (const auto& member : gameState_.additionalEnemies) {
        const bool los = member.alive && hasLineOfSight(member.x, member.z, gameState_.x, gameState_.z);
        squadMembers_.push_back({{member.x, member.z}, member.health, member.alive, los});
    }
    squadCoordinator_.update({gameState_.x, gameState_.z}, squadMembers_);
    std::size_t squadIndex = 0;
    for (auto& actor : gameState_.additionalEnemies) {
        const ai::SquadOrder squadOrder=squadCoordinator_.order(squadIndex++);
        if (!actor.alive) continue;
        actor.animTime += dt;
        for (const auto& obstacle : level_.objects) {
            if (!obstacle.colliderEnabled || (obstacle.colliderType != ColliderType::Box && obstacle.colliderType != ColliderType::Polygon) ||
                (obstacle.type == WorldObjectType::Door && obstacle.openAmount >= 0.92f)) continue;
            const float hx=std::fabs(obstacle.scale.x)*0.5f+0.32f;
            const float hz=std::fabs(obstacle.scale.z)*0.5f+0.32f;
            const float ox=actor.x-obstacle.position.x, oz=actor.z-obstacle.position.z;
            if (std::fabs(ox)<hx && std::fabs(oz)<hz) {
                const float px=hx-std::fabs(ox), pz=hz-std::fabs(oz);
                if (px<pz) actor.x += (ox>=0?1.0f:-1.0f)*px;
                else actor.z += (oz>=0?1.0f:-1.0f)*pz;
            }
        }
        const float dx=gameState_.x-actor.x, dz=gameState_.z-actor.z;
        const float dist=std::sqrt(dx*dx+dz*dz);
        const bool actorCanSeePlayer = hasLineOfSight(actor.x, actor.z, gameState_.x, gameState_.z);
        actor.fireCooldown = std::max(0.0f, actor.fireCooldown - dt);
        actor.muzzleFlash = std::max(0.0f, actor.muzzleFlash - dt * 5.0f);
        float illumination=std::clamp(level_.ambientLight,0.0f,1.0f);
        for (const auto& light : level_.objects) {
            if (light.type!=WorldObjectType::Light || !light.lightEnabled || light.lightRadius<=0.01f) continue;
            const float lx=gameState_.x-light.position.x, lz=gameState_.z-light.position.z;
            const float ld=std::sqrt(lx*lx+lz*lz);
            const float falloff=std::max(0.0f,1.0f-ld/light.lightRadius);
            illumination += std::clamp(light.lightIntensity,0.0f,8.0f)*falloff*falloff*0.18f;
        }
        ai::AIEvent heardEvents[8]{};
        const std::size_t heardCount=aiEvents_.readSince(actor.lastEventSequence,heardEvents,8);
        float sensedNoise=0.0f;
        for (std::size_t eventIndex=0;eventIndex<heardCount;++eventIndex) {
            const auto& event=heardEvents[eventIndex];
            const float ex=event.position.x-actor.x, ez=event.position.z-actor.z;
            const float eventDistance=std::sqrt(ex*ex+ez*ez);
            if (eventDistance<=event.radius) sensedNoise=std::max(sensedNoise,event.strength*
                std::clamp(1.0f-eventDistance/std::max(event.radius,0.1f),0.15f,1.0f));
            actor.lastEventSequence=std::max(actor.lastEventSequence,event.sequence);
        }
        ai::PerceptionInput perceptionInput{};
        perceptionInput.observerPosition={actor.x,actor.z};
        perceptionInput.observerFacing={std::sin(actor.yaw),-std::cos(actor.yaw)};
        perceptionInput.targetPosition={gameState_.x,gameState_.z};
        perceptionInput.targetNoise=sensedNoise;
        perceptionInput.illumination=std::clamp(illumination,0.0f,1.5f);
        perceptionInput.dt=dt;
        perceptionInput.viewRange=actor.type=="officer"?22.0f:actor.type=="heavy"?19.0f:16.0f;
        perceptionInput.hearingRange=actor.type=="officer"?11.0f:8.0f;
        perceptionInput.lineOfSight=actorCanSeePlayer;
        perceptionInput.targetAlive=true;
        perceptionInput.damaged=actor.health<actor.previousHealth;
        perceptionInput.damageSource={gameState_.x,gameState_.z};
        const ai::PerceptionResult sensed=perceptionSystem_.update(perceptionInput,actor.perception);
        actor.previousHealth=actor.health;

        ai::Input aiInput{};
        aiInput.position={actor.x,actor.z}; aiInput.facing={std::sin(actor.yaw),-std::cos(actor.yaw)};
        aiInput.player={gameState_.x,gameState_.z}; aiInput.dt=dt;
        aiInput.lastKnownPlayer=actor.perception.lastKnownPosition;
        aiInput.hasLastKnownPlayer=actor.perception.hasLastKnownPosition;
        aiInput.illumination=std::clamp(illumination,0.0f,1.5f);
        aiInput.playerNoise=std::max(sensedNoise,actor.perception.audioConfidence);
        aiInput.lineOfSight=sensed.seesTarget; aiInput.alive=actor.alive;
        aiInput.damaged=sensed.sensedDamage;
        // Central scheduler caches decisions between thinking ticks.
        ai::Output decision=aiManager_.updateAgent(actor.aiHandle, aiInput);
        // A cached AI decision must never authorize an attack after current perception lost sight.
        decision.canAttack=decision.canAttack && sensed.seesTarget && dist<=3.0f;
        const ai::UtilityInput utilityInput{
            decision.state, actor.health, dist, sensed.confidence, actor.perception.threat,
            sensed.seesTarget, decision.canAttack, actor.health<42.0f && !coverObstacles_.empty()
        };
        const ai::UtilityResult tactical=utilityAI_.evaluate(utilityInput);
        const bool retreating=tactical.action==ai::UtilityAction::Retreat ||
                              tactical.action==ai::UtilityAction::TakeCover;
        if (retreating) {
            const ai::CoverResult cover=coverSystem_.findBestCover(
                {{actor.x,actor.z},{gameState_.x,gameState_.z},8.0f,1.2f,8.0f},coverObstacles_);
            const ai::Vec2 target=cover.found?cover.position:
                ai::Vec2{actor.x-actor.perception.lastDamageDirection.x*5.0f,
                         actor.z-actor.perception.lastDamageDirection.z*5.0f};
            float tx=target.x-actor.x,tz=target.z-actor.z;
            const float td=std::sqrt(tx*tx+tz*tz);
            if (td>0.35f) decision.move={tx/td*(actor.type=="heavy"?0.78f:1.05f),
                                          tz/td*(actor.type=="heavy"?0.78f:1.05f)};
        }
        actor.aiState=decision.state;
        // Squad roles use offset targets instead of all soldiers following the same line.
        if (decision.state==ai::State::Chase || decision.state==ai::State::Investigate) {
            float tx=squadOrder.target.x-actor.x, tz=squadOrder.target.z-actor.z;
            const float td=std::sqrt(tx*tx+tz*tz);
            if (td>0.45f) {
                const float speed=(squadOrder.tactic==ai::Tactic::Retreat)?-0.95f:(actor.type=="heavy"?0.72f:1.12f);
                decision.move={tx/td*speed,tz/td*speed};
            }
        }
        // Bounded A* replanning on a coarse collision grid; paths are refreshed at 2.5 Hz.
        actor.repathTimer=std::max(0.0f,actor.repathTimer-dt);
        if (!retreating && (decision.state==ai::State::Chase || decision.state==ai::State::Investigate) && actor.repathTimer<=0.0f) {
            ai::NavigationGrid grid(29,49,0.5f,-7.25f,-12.25f);
            for (int gz=0;gz<grid.height();++gz) for (int gx=0;gx<grid.width();++gx) {
                const auto wp=grid.cellToWorld(gx,gz);
                if (blockedByWorld(static_cast<float>(wp.x),static_cast<float>(wp.z),0.28f)) grid.setBlocked(gx,gz,true);
            }
            const ai::Vec2 target=(decision.state==ai::State::Chase)?aiInput.player:aiInput.lastKnownPlayer;
            if (grid.findPath(actor.x,actor.z,target.x,target.z,actor.path,1200)) actor.pathIndex=0;
            else { actor.path.clear(); actor.pathIndex=0; }
            actor.repathTimer=0.4f;
        }
        if (!retreating && !actor.path.empty() && actor.pathIndex<actor.path.size() &&
            (decision.state==ai::State::Chase || decision.state==ai::State::Investigate)) {
            const auto node=actor.path[actor.pathIndex];
            const auto waypoint=ai::NavigationGrid(29,49,0.5f,-7.25f,-12.25f).cellToWorld(node.x,node.z);
            const float tx=waypoint.x-actor.x, tz=waypoint.z-actor.z;
            const float td=std::sqrt(tx*tx+tz*tz);
            if (td<0.38f) ++actor.pathIndex;
            else { const float speed=std::sqrt(decision.move.x*decision.move.x+decision.move.z*decision.move.z); decision.move={tx/td*speed,tz/td*speed}; }
        }
        if (decision.lookAt.x!=actor.x || decision.lookAt.z!=actor.z)
            actor.yaw=std::atan2(decision.lookAt.x-actor.x, -(decision.lookAt.z-actor.z));
        if (decision.canAttack && actor.fireCooldown<=0.0f) {
            actor.fireCooldown = actor.type=="heavy" ? 0.58f : actor.type=="officer" ? 0.82f : 0.95f;
            const float rangedDamage=actor.type=="heavy"?8.0f:actor.type=="officer"?7.0f:actor.type=="guard"?6.0f:actor.type=="brute"?8.0f:5.0f;
            gameState_.health=std::max(0.0f,gameState_.health-rangedDamage);
            actor.muzzleFlash=1.0f; gameState_.hitFlash=0.42f;
        }
        const float nx=actor.x+decision.move.x*dt, nz=actor.z+decision.move.z*dt;
        if (!blockedByWorld(nx,nz,0.30f)) { actor.x=nx; actor.z=nz; }
        else {
            const bool xFree=!blockedByWorld(nx,actor.z,0.30f);
            const bool zFree=!blockedByWorld(actor.x,nz,0.30f);
            if(xFree) actor.x=nx;
            if(zFree) actor.z=nz;
            if(!xFree&&!zFree && (decision.move.x!=0.0f || decision.move.z!=0.0f)) {
                const float sideX=actor.x-decision.move.z*dt*0.65f;
                const float sideZ=actor.z+decision.move.x*dt*0.65f;
                if(!blockedByWorld(sideX,sideZ,0.30f)){actor.x=sideX;actor.z=sideZ;}
            }
        }

    }
    bool anyExtraAlive=false;
    for (const auto& actor : gameState_.additionalEnemies) anyExtraAlive = anyExtraAlive || actor.alive;
    if (!gameState_.enemyAlive && !anyExtraAlive) gameState_.doorOpen=true;

    if (gameState_.health <= 0.0f) {
        if (respawnTimer_ <= 0.0f) respawnTimer_ = 2.0f;
        respawnTimer_ -= dt;
        if (respawnTimer_ <= 0.0f) {
            resetCurrentLevelState(gameState_.kills);
        }
    }

    // Crossing the unlocked exit advances through the ten authored levels.
    if (gameState_.doorOpenAmount >= 0.92f && gameState_.z < -11.9f) {
        const int retainedKills = gameState_.kills;
        std::string targetId;
        for (const auto& object : level_.objects) if (object.type == WorldObjectType::Door && object.exitDoor && !object.targetLevel.empty()) { targetId = object.targetLevel; break; }
        std::string nextError;
        bool loaded = false;
        if (!targetId.empty() && targetId != "NEXT") loaded = loadLevelById(targetId, &nextError);
        else { const int nextIndex = (currentLevelIndex_ + 1 + kTotalLevels) % kTotalLevels; loaded = loadLevelByIndex(nextIndex, &nextError); }
        if (loaded) {
            resetCurrentLevelState(retainedKills);
            if (saveProgress_ && currentLevelIndex_ >= 0) {
                std::error_code ec;
                std::filesystem::create_directories(customLevelsDirectory_, ec);
                std::ofstream(customLevelsDirectory_ + "/__progress.txt") << currentLevelIndex_;
            }
            __android_log_print(ANDROID_LOG_INFO, "DoomEngine", "Loaded destination level: %s", level_.name.c_str());
        } else {
            __android_log_print(ANDROID_LOG_ERROR, "DoomEngine", "Level transition failed: %s", nextError.c_str());
            gameState_.z = -8.75f;
        }
    }
    weaponMagazines_[weaponIndex] = gameState_.ammoInMagazine;
    weaponReserves_[weaponIndex] = gameState_.reserveAmmo;
    input_.finishUpdate();
}

void Engine::render() {
    if (!renderer_) return;
    const InputSnapshot input = input_.snapshot();
    renderer_->drawFPSScene(
        gameState_, input, stats_.deltaSeconds, stats_.fps, stats_.ups, level_
    );
    platform_->present();
}

} // namespace aid2d
