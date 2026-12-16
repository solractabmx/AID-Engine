#pragma once

#include <GLES3/gl3.h>
#include <string>
#include <vector>
#include <unordered_map>
#include <string>
#include "../assets/AssetManager.h"
#include "../input/InputSystem.h"
#include "../world/World.h"
#include "../ai/AIController.h"
#include "../ai/core/AIHandle.h"
#include "../ai/perception/PerceptionSystem.h"
#include "../ai/Navigation.h"
#include "core/RenderCore.h"
#include "pipeline/RenderQueue.h"
#include "geometry/Mesh.h"
#include "assets/ObjLoader.h"
#include "camera/Camera3D.h"
#include "lighting/LightManager.h"
#include "renderer/RenderScene.h"

namespace aid2d {

#ifdef AID_ENABLE_BUNKER_ASSAULT_COMPAT
enum class EnemyAnimState : int { Idle = 0, Chase = 1, Attack = 2, Hit = 3, Death = 4 };
struct EnemyActor { float x=0,z=0,health=100,animTime=0,stateTimer=0,fireCooldown=0.0f,muzzleFlash=0.0f,yaw=0.0f; std::string type="imp"; bool alive=true; ai::State aiState=ai::State::Idle; float repathTimer=0.0f; std::vector<ai::GridPoint> path{}; std::size_t pathIndex=0; ai::AIHandle aiHandle{}; ai::PerceptionMemory perception{}; std::uint64_t lastEventSequence=0; float previousHealth=100.0f; };

struct FPSGameState {
    float x = 0.0f;
    float z = 6.5f;
    float yaw = 0.0f;
    float pitch = 0.0f;
    float health = 100.0f;
    float enemyHealth = 100.0f;
    float enemyX = 0.0f;
    float enemyZ = -5.0f;
    float weaponKick = 0.0f;
    float muzzleFlash = 0.0f;
    float hitFlash = 0.0f;
    float doorOpenAmount = 0.0f;
    float reloadProgress = 0.0f;
    float enemyAnimTime = 0.0f;
    float enemyStateTimer = 0.0f;
    float enemyMuzzleFlash = 0.0f;
    float medkitBob = 0.0f;
    int ammoInMagazine = 12;
    int reserveAmmo = 48;
    int kills = 0;
    int weaponIndex = 0;
    EnemyAnimState enemyState = EnemyAnimState::Idle;
    bool reloading = false;
    bool doorOpen = false;
    bool enemyAlive = true;
    bool medkitActive = true;
    bool bossEnemy = false;
    std::string enemyType = "infantry";
    std::vector<EnemyActor> additionalEnemies;
};

#endif // AID_ENABLE_BUNKER_ASSAULT_COMPAT

class GLRenderer {
public:
    bool initialize(int width, int height, const AssetManager& assets, const std::string& customTextureDirectory = {});
    void shutdown();
    void resize(int width, int height);
    // General-purpose scene rendering API. No gameplay or FPS state is required.
    void drawScene(const render::RenderScene& scene, const render::FrameMetrics& metrics = {});
#ifdef AID_ENABLE_BUNKER_ASSAULT_COMPAT
    // Optional legacy bridge; compiled only by the Bunker Assault gameplay target.
    void drawFPSScene(const FPSGameState& state, const InputSnapshot& input,
                      float deltaSeconds, float fps, float ups, const LevelDefinition& level);
#endif
    const render::RenderStatistics& statistics() const { return renderStats_; }
    const render::GpuCapabilities& capabilities() const { return renderDevice_.capabilities(); }

private:
    struct Mat4 { float v[16]{}; };
    struct PendingDraw {
        Mat4 vp{};
        float x=0,y=0,z=0,sx=1,sy=1,sz=1;
        float r=1,g=1,b=1,a=1,uvX=1,uvY=1,rotationY=0;
        GLuint texture=0;
        float metallic=0.0f,roughness=0.82f,occlusion=1.0f;
        float emissiveR=0.0f,emissiveG=0.0f,emissiveB=0.0f;
        bool unlit=false;
        std::string modelPath;
    };
    bool createProgram();
    bool createPostProcess();
    bool resizeSceneTarget();
    void destroySceneTarget();
    void runPostProcess();
    GLuint createTexture(const AssetManager& assets, const std::string& path);
    GLuint createCustomTexture(const AssetManager& assets, const std::string& key);
    void drawBox(const Mat4& vp, float x, float y, float z,
                 float sx, float sy, float sz, GLuint texture,
                 float r=1.0f, float g=1.0f, float b=1.0f, float a=1.0f,
                 float uvX=1.0f, float uvY=1.0f, float rotationY=0.0f);
    void flushRenderQueue();
    bool ensureObjModel(const std::string& path);
    void drawObjModel(const Mat4& vp,const WorldObject& object);
    void drawHudBox(float x, float y, float w, float h, GLuint texture,
                    float r, float g, float b, float a=1.0f);
    Mat4 perspective(float fov, float aspect, float nearPlane, float farPlane) const;
    Mat4 lookAt(float ex, float ey, float ez, float cx, float cy, float cz) const;
    Mat4 multiply(const Mat4& a, const Mat4& b) const;
    Mat4 model(float x, float y, float z, float sx, float sy, float sz, float ry) const;

    render::RenderDevice renderDevice_{};
    render::RenderState renderState_{};
    render::RenderStatistics renderStats_{};
    render::RenderQueue renderQueue_{};
    std::vector<PendingDraw> pendingDraws_{};
    std::unordered_map<std::string,render::GpuMesh> modelMeshes_{};
    std::unordered_map<std::string,render::MeshData> modelCpuData_{};
    bool transparentQueueActive_=false;
    float cameraX_=0.0f,cameraY_=0.0f,cameraZ_=0.0f;
    render::LightManager lightManager_{};
    int width_ = 1;
    int height_ = 1;
    bool initialized_ = false;
    GLuint program_ = 0;
    GLuint postProgram_ = 0;
    GLuint postVao_ = 0;
    GLuint sceneFramebuffer_ = 0;
    GLuint sceneColorTexture_ = 0;
    GLuint sceneDepthBuffer_ = 0;
    GLint postSceneLocation_ = -1;
    GLint postResolutionLocation_ = -1;
    GLint postVignetteLocation_ = -1;
    bool postProcessEnabled_ = false;
    bool sceneTargetReady_ = false;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint textures_[26]{};
    std::string customTextureDirectory_;
    const AssetManager* assetManager_ = nullptr;
    std::unordered_map<std::string, GLuint> customTextures_;
    GLint mvpLocation_ = -1;
    GLint tintLocation_ = -1;
    GLint uvScaleLocation_ = -1;
    GLint normalMatrixLocation_ = -1;
    GLint samplerLocation_ = -1;
    GLint modelLocation_ = -1;
    GLint ambientLocation_ = -1;
    GLint lightCountLocation_ = -1;
    GLint lightPosLocation_ = -1;
    GLint lightColorLocation_ = -1;
    GLint lightParamsLocation_ = -1;
    GLint lightTypeLocation_ = -1;
    GLint lightDirLocation_ = -1;
    GLint lightConeLocation_ = -1;
    GLint cameraPositionLocation_ = -1;
    GLint fogColorLocation_ = -1;
    GLint fogParamsLocation_ = -1;
    GLint fogExtraLocation_ = -1;
    GLint unlitLocation_ = -1;
    GLint metallicLocation_ = -1;
    GLint roughnessLocation_ = -1;
    GLint occlusionLocation_ = -1;
    GLint emissiveLocation_ = -1;
    GLint cameraForwardLocation_ = -1;
    GLint muzzleLocation_ = -1;
    GLint ceilingLocation_ = -1;
    Mat4 hudProjection_{};
};

} // namespace aid2d
