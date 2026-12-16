#pragma once
#include <string>
#include <vector>

namespace aid2d {
struct Vec3 { float x=0.0f, y=0.0f, z=0.0f; };
enum class WorldObjectType { Wall, Pillar, Floor, Ceiling, Door, EnemySpawn, PlayerSpawn, Pickup, Trigger, Light, Model, Unknown };
enum class ColliderType { None, Box, Sphere, Polygon };
struct WorldObject {
    std::string id;
    WorldObjectType type=WorldObjectType::Unknown;
    Vec3 position{};
    Vec3 rotation{};
    Vec3 scale{1.0f,1.0f,1.0f};
    std::string texture;
    std::string model;
    std::string material;
    Vec3 baseColor{1.0f,1.0f,1.0f};
    Vec3 emissive{0.0f,0.0f,0.0f};
    float metallic=0.0f;
    float roughness=0.82f;
    float occlusion=1.0f;
    float alphaCutoff=0.5f;
    bool materialUnlit=false;
    std::string enemyType;
    ColliderType colliderType=ColliderType::None;
    bool colliderEnabled=false;
    std::vector<Vec3> collisionPolygon;
    bool exitDoor=false;
    bool active=true;
    float openAmount=0.0f;
    std::string pickupType;
    std::string targetLevel;
    std::string triggerAction = "activate";
    std::string triggerTarget;
    bool triggerOnce = true;
    Vec3 lightColor{1.0f, 0.92f, 0.68f};
    float lightIntensity=1.5f;
    float lightRadius=6.0f;
    bool lightEnabled=true;
    std::string lightType="point";
    Vec3 lightDirection{0.0f,-1.0f,0.0f};
    float lightInnerCone=0.80f;
    float lightOuterCone=0.60f;
    bool castsShadow=false;
};
enum class FogMode { Disabled, Linear, Exponential, ExponentialSquared, Height };
struct FogSettings {
    FogMode mode=FogMode::Disabled;
    Vec3 color{0.018f,0.025f,0.035f};
    float density=0.015f;
    float start=8.0f;
    float end=60.0f;
    float height=0.0f;
};
struct TileCellDefinition { int x=0; int z=0; std::string texture; int rotation=0; bool flipX=false; };
struct TileChunkDefinition { int x=0; int z=0; std::vector<TileCellDefinition> cells; };
struct TriggerAreaDefinition { std::string id; std::vector<Vec3> vertices; std::string action="activate"; std::string target; bool once=true; };
struct NavigationPolygon {
    std::string id;
    std::vector<Vec3> vertices;
    std::vector<std::string> neighbors;
};
struct LevelDefinition {
    int schemaVersion=1;
    std::string levelId;
    std::string name;
    Vec3 playerPosition{0.0f,0.0f,6.5f};
    Vec3 playerRotation{};
    float ambientLight=0.35f;
    float gravity=9.81f;
    FogSettings fog{};
    std::vector<WorldObject> objects;
    std::vector<NavigationPolygon> navigation;
    std::vector<TriggerAreaDefinition> triggerAreas;
    std::vector<TileChunkDefinition> tileChunks;
    int tileChunkSize=32;
    float tileCellSize=0.5f;
    bool valid=false;
};
}
