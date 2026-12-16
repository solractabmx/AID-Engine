#include "world/LevelLoader.h"
#include "assets/AssetManager.h"
#include <cassert>
namespace aid2d {
bool AssetManager::readBytes(const std::string&,std::vector<std::uint8_t>&)const{return false;}
}
int main(){
    using namespace aid2d;
    AssetManager assets(nullptr);
    LevelLoader loader;
    LevelDefinition level;
    const char* json=R"({"schemaVersion":1,"levelId":"test","name":"Render Test","settings":{"ambientLight":0.25,"fog":{"mode":"exp2","color":[0.1,0.2,0.3],"density":0.04,"start":5,"end":40,"height":1}},"objects":[{"id":"sun","type":"light","position":[0,4,0],"rotation":[0,0,0],"scale":[1,1,1],"lightType":"directional","lightDirection":[0.2,-1,0.1],"lightColor":[1,0.9,0.8],"lightIntensity":2.5,"castsShadow":true},{"id":"spot","type":"light","position":[1,2,3],"rotation":[0,0,0],"scale":[1,1,1],"lightType":"spot","lightDirection":[0,-1,0],"lightInnerCone":0.9,"lightOuterCone":0.65},{"id":"pbr_model","type":"model","position":[0,0,0],"rotation":[0,0,0],"scale":[1,1,1],"model":"models/test.obj","material":"materials/metal.mat","baseColor":[0.8,0.6,0.4],"emissive":[0.1,0.0,0.2],"metallic":0.7,"roughness":0.25,"occlusion":0.6,"unlit":false}]})";
    std::string error;
    assert(loader.loadFromJson(json,level,&error));
    assert(level.objects.size()==3);
    assert(level.objects[0].lightType=="directional"&&level.objects[0].castsShadow);
    assert(level.objects[1].lightType=="spot"&&level.objects[1].lightInnerCone>0.89f);
    assert(level.objects[2].metallic>0.69f&&level.objects[2].roughness<0.26f);
    assert(level.objects[2].baseColor.x>0.79f&&level.objects[2].emissive.z>0.19f);
    assert(level.objects[2].occlusion>0.59f);
    assert(level.objects[2].material=="materials/metal.mat");
    assert(level.fog.mode==FogMode::ExponentialSquared);
    assert(level.fog.density>0.039f&&level.fog.end>39.0f);
    LevelDefinition polygonLevel;
    const char* polygonJson=R"({"schemaVersion":1,"levelId":"poly","name":"Polygon","objects":[{"id":"poly_wall","type":"wall","position":[0,0,0],"rotation":[0,0,0],"scale":[2,1,2],"collider":{"enabled":true,"type":"polygon","points":[[-1,-1],[1,-1],[0.5,1],[-0.5,1]]}}]})";
    assert(loader.loadFromJson(polygonJson,polygonLevel,&error));
    assert(polygonLevel.objects.size()==1);
    assert(polygonLevel.objects[0].colliderType==ColliderType::Polygon);
    assert(polygonLevel.objects[0].collisionPolygon.size()==4);
    LevelDefinition invalidPolygon;
    const char* invalidPolygonJson=R"({"schemaVersion":1,"levelId":"badpoly","name":"Bad Polygon","objects":[{"id":"bad","type":"wall","position":[0,0,0],"rotation":[0,0,0],"scale":[1,1,1],"collider":{"enabled":true,"type":"polygon","points":[[0,0],[1,1],[2,2]]}}]})";
    assert(!loader.loadFromJson(invalidPolygonJson,invalidPolygon,&error));
    LevelDefinition legacy;
    const char* old=R"({"schemaVersion":1,"levelId":"old","name":"Legacy","settings":{"ambientLight":0.3},"objects":[]})";
    assert(loader.loadFromJson(old,legacy,&error));
    assert(legacy.fog.mode==FogMode::Disabled);
    return 0;
}
