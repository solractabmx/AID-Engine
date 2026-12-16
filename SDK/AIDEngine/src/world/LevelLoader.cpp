#include "LevelLoader.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace aid2d {
namespace {
float number(const JsonValue* v,float fallback){return v&&v->type==JsonValue::Type::Number?static_cast<float>(v->number):fallback;}
bool vec3(const JsonValue* v,Vec3& out){if(!v||v->type!=JsonValue::Type::Array||v->array.size()!=3)return false; for(const auto& n:v->array)if(n.type!=JsonValue::Type::Number||!std::isfinite(n.number)||std::fabs(n.number)>10000.0)return false; out={static_cast<float>(v->array[0].number),static_cast<float>(v->array[1].number),static_cast<float>(v->array[2].number)};return true;}
WorldObjectType objectType(const std::string& s){if(s=="wall")return WorldObjectType::Wall;if(s=="pillar")return WorldObjectType::Pillar;if(s=="floor")return WorldObjectType::Floor;if(s=="ceiling")return WorldObjectType::Ceiling;if(s=="door")return WorldObjectType::Door;if(s=="enemy_spawn")return WorldObjectType::EnemySpawn;if(s=="player_spawn")return WorldObjectType::PlayerSpawn;if(s=="pickup")return WorldObjectType::Pickup;if(s=="trigger")return WorldObjectType::Trigger;if(s=="light")return WorldObjectType::Light;if(s=="model")return WorldObjectType::Model;return WorldObjectType::Unknown;}
}
bool LevelLoader::load(const AssetManager& assets,const std::string& path,LevelDefinition& out,std::string* error) const {
    std::vector<std::uint8_t> bytes; if(!assets.readBytes(path,bytes)){if(error)*error="cannot read level asset";return false;} JsonLite parser;JsonValue root;if(!parser.parse(reinterpret_cast<const char*>(bytes.data()),bytes.size(),root)){if(error)*error=parser.error();return false;}return decode(root,out,error);
}
bool LevelLoader::loadFromJson(const std::string& json, LevelDefinition& out, std::string* error) const {
    if (json.empty() || json.size() > 2u * 1024u * 1024u) { if(error)*error="custom level JSON is empty or exceeds 2 MiB"; return false; }
    JsonLite parser; JsonValue root;
    if(!parser.parse(json.data(),json.size(),root)){if(error)*error=parser.error();return false;}
    return decode(root,out,error);
}
bool LevelLoader::decode(const JsonValue& root,LevelDefinition& out,std::string* error) const {
    out=LevelDefinition{}; if(root.type!=JsonValue::Type::Object){if(error)*error="root must be an object";return false;}
    const auto* schema=root.get("schemaVersion"); if(!schema||schema->type!=JsonValue::Type::Number||schema->number!=1){if(error)*error="unsupported schemaVersion";return false;}out.schemaVersion=1;
    const auto* id=root.get("levelId");const auto* name=root.get("name");if(!id||id->type!=JsonValue::Type::String||id->string.empty()||!name||name->type!=JsonValue::Type::String){if(error)*error="levelId and name are required";return false;}out.levelId=id->string;out.name=name->string;
    const auto* spawn=root.get("playerSpawn");
    if(spawn) {
        if(spawn->type!=JsonValue::Type::Object || !vec3(spawn->get("position"),out.playerPosition) ||
           !vec3(spawn->get("rotation"),out.playerRotation)) {
            if(error)*error="playerSpawn requires finite position and rotation vec3 values";
            return false;
        }
    }
    const auto* settings=root.get("settings");if(settings&&settings->type==JsonValue::Type::Object){out.ambientLight=std::clamp(number(settings->get("ambientLight"),0.35f),0.0f,1.0f);out.gravity=std::clamp(number(settings->get("worldGravity"),9.81f),0.0f,100.0f);}
    const auto* fog=settings&&settings->type==JsonValue::Type::Object?settings->get("fog"):nullptr;
    if(fog&&fog->type==JsonValue::Type::Object) {
        const auto* mode=fog->get("mode");
        if(mode&&mode->type==JsonValue::Type::String) {
            if(mode->string=="linear")out.fog.mode=FogMode::Linear;
            else if(mode->string=="exp")out.fog.mode=FogMode::Exponential;
            else if(mode->string=="exp2")out.fog.mode=FogMode::ExponentialSquared;
            else if(mode->string=="height")out.fog.mode=FogMode::Height;
        }
        vec3(fog->get("color"),out.fog.color);
        out.fog.density=std::clamp(number(fog->get("density"),0.015f),0.0f,2.0f);
        out.fog.start=std::clamp(number(fog->get("start"),8.0f),0.0f,9999.0f);
        out.fog.end=std::clamp(number(fog->get("end"),60.0f),out.fog.start+0.01f,10000.0f);
        out.fog.height=std::clamp(number(fog->get("height"),0.0f),-10000.0f,10000.0f);
    }
    const auto* objects=root.get("objects");if(!objects||objects->type!=JsonValue::Type::Array||objects->array.size()>4096){if(error)*error="objects must be an array (max 4096)";return false;}
    for(const auto& item:objects->array){if(item.type!=JsonValue::Type::Object){if(error)*error="object entry must be an object";return false;}WorldObject o;const auto* oid=item.get("id");const auto* type=item.get("type");if(!oid||oid->type!=JsonValue::Type::String||oid->string.empty()||!type||type->type!=JsonValue::Type::String){if(error)*error="object id/type missing";return false;}o.id=oid->string;o.type=objectType(type->string);if(o.type==WorldObjectType::Unknown){if(error)*error="unknown object type: "+type->string;return false;}
        if(!vec3(item.get("position"),o.position)||!vec3(item.get("rotation"),o.rotation)||!vec3(item.get("scale"),o.scale)){if(error)*error="invalid transform for "+o.id;return false;}if(std::fabs(o.scale.x)<0.001f||std::fabs(o.scale.y)<0.001f||std::fabs(o.scale.z)<0.001f||std::fabs(o.scale.x)>100.0f||std::fabs(o.scale.y)>100.0f||std::fabs(o.scale.z)>100.0f){if(error)*error="scale out of range for "+o.id;return false;}
        const auto* tex=item.get("texture");
        if(tex&&tex->type==JsonValue::Type::String)o.texture=tex->string;
        const auto* model=item.get("model");
        if(model&&model->type==JsonValue::Type::String)o.model=model->string;
        const auto* material=item.get("material");
        if(material&&material->type==JsonValue::Type::String)o.material=material->string;
        // Optional metallic-roughness material factors. Legacy level files keep safe defaults.
        vec3(item.get("baseColor"),o.baseColor);
        vec3(item.get("emissive"),o.emissive);
        o.baseColor.x=std::clamp(o.baseColor.x,0.0f,1.0f);o.baseColor.y=std::clamp(o.baseColor.y,0.0f,1.0f);o.baseColor.z=std::clamp(o.baseColor.z,0.0f,1.0f);
        o.emissive.x=std::clamp(o.emissive.x,0.0f,32.0f);o.emissive.y=std::clamp(o.emissive.y,0.0f,32.0f);o.emissive.z=std::clamp(o.emissive.z,0.0f,32.0f);
        o.metallic=std::clamp(number(item.get("metallic"),0.0f),0.0f,1.0f);
        o.roughness=std::clamp(number(item.get("roughness"),0.82f),0.04f,1.0f);
        o.occlusion=std::clamp(number(item.get("occlusion"),1.0f),0.0f,1.0f);
        o.alphaCutoff=std::clamp(number(item.get("alphaCutoff"),0.5f),0.0f,1.0f);
        const auto* unlit=item.get("unlit");o.materialUnlit=unlit&&unlit->type==JsonValue::Type::Boolean&&unlit->boolean;
        const auto* active=item.get("active");o.active=!(active&&active->type==JsonValue::Type::Boolean&&!active->boolean);
        const auto* enemy=item.get("enemyType");
        if(enemy&&enemy->type==JsonValue::Type::String)o.enemyType=enemy->string;
        const auto* exitFlag=item.get("exit");
        o.exitDoor=exitFlag&&exitFlag->type==JsonValue::Type::Boolean&&exitFlag->boolean;
        const auto* pickup=item.get("pickupType");
        if(pickup&&pickup->type==JsonValue::Type::String)o.pickupType=pickup->string;
        const auto* target=item.get("targetLevel");
        if(target&&target->type==JsonValue::Type::String)o.targetLevel=target->string;
        const auto* triggerAction=item.get("triggerAction");
        if(triggerAction&&triggerAction->type==JsonValue::Type::String)o.triggerAction=triggerAction->string;
        const auto* triggerTarget=item.get("triggerTarget");
        if(triggerTarget&&triggerTarget->type==JsonValue::Type::String)o.triggerTarget=triggerTarget->string;
        const auto* triggerOnce=item.get("triggerOnce");
        o.triggerOnce=!(triggerOnce&&triggerOnce->type==JsonValue::Type::Boolean&&!triggerOnce->boolean);
        const auto* lightColor=item.get("lightColor");
        if(lightColor && lightColor->type==JsonValue::Type::Array && lightColor->array.size()==3) {
            o.lightColor.x=std::clamp(number(&lightColor->array[0],1.0f),0.0f,1.0f);
            o.lightColor.y=std::clamp(number(&lightColor->array[1],0.92f),0.0f,1.0f);
            o.lightColor.z=std::clamp(number(&lightColor->array[2],0.68f),0.0f,1.0f);
        }
        o.lightIntensity=std::clamp(number(item.get("lightIntensity"),1.5f),0.0f,8.0f);
        o.lightRadius=std::clamp(number(item.get("lightRadius"),6.0f),0.25f,32.0f);
        const auto* lightEnabled=item.get("lightEnabled");
        o.lightEnabled=!(lightEnabled && lightEnabled->type==JsonValue::Type::Boolean && !lightEnabled->boolean);
        const auto* lightType=item.get("lightType");
        if(lightType && lightType->type==JsonValue::Type::String) {
            if(lightType->string=="point" || lightType->string=="directional" || lightType->string=="spot")
                o.lightType=lightType->string;
        }
        vec3(item.get("lightDirection"),o.lightDirection);
        const float directionLength=std::sqrt(o.lightDirection.x*o.lightDirection.x+
            o.lightDirection.y*o.lightDirection.y+o.lightDirection.z*o.lightDirection.z);
        if(directionLength>0.0001f) {
            o.lightDirection.x/=directionLength;o.lightDirection.y/=directionLength;o.lightDirection.z/=directionLength;
        } else o.lightDirection={0.0f,-1.0f,0.0f};
        o.lightInnerCone=std::clamp(number(item.get("lightInnerCone"),0.80f),-1.0f,1.0f);
        o.lightOuterCone=std::clamp(number(item.get("lightOuterCone"),0.60f),-1.0f,1.0f);
        const auto* castsShadow=item.get("castsShadow");
        o.castsShadow=castsShadow && castsShadow->type==JsonValue::Type::Boolean && castsShadow->boolean;
        if(o.type==WorldObjectType::Model && (o.model.empty() || o.model.find("..")!=std::string::npos || o.model.front()=='/')) {
            if(error)*error="model object requires a safe relative model asset path: "+o.id;
            return false;
        }
        const auto* col=item.get("collider");if(col&&col->type==JsonValue::Type::Object){const auto* enabled=col->get("enabled");o.colliderEnabled=enabled&&enabled->type==JsonValue::Type::Boolean&&enabled->boolean;const auto* ct=col->get("type");if(ct&&ct->type==JsonValue::Type::String){if(ct->string=="box")o.colliderType=ColliderType::Box;else if(ct->string=="sphere")o.colliderType=ColliderType::Sphere;else if(ct->string=="polygon")o.colliderType=ColliderType::Polygon;}if(o.colliderType==ColliderType::Polygon){const auto* points=col->get("points");if(!points||points->type!=JsonValue::Type::Array||points->array.size()<3||points->array.size()>64){if(error)*error="polygon collider requires 3–64 vertices: "+o.id;return false;}for(const auto& point:points->array){if(point.type!=JsonValue::Type::Array||point.array.size()!=2||point.array[0].type!=JsonValue::Type::Number||point.array[1].type!=JsonValue::Type::Number||!std::isfinite(point.array[0].number)||!std::isfinite(point.array[1].number)||std::fabs(point.array[0].number)>100.0||std::fabs(point.array[1].number)>100.0){if(error)*error="invalid polygon vertex: "+o.id;return false;}o.collisionPolygon.push_back({static_cast<float>(point.array[0].number),0.0f,static_cast<float>(point.array[1].number)});}double polygonArea=0.0;for(std::size_t pi=0;pi<o.collisionPolygon.size();++pi){const auto& a=o.collisionPolygon[pi];const auto& b=o.collisionPolygon[(pi+1)%o.collisionPolygon.size()];polygonArea+=static_cast<double>(a.x)*b.z-static_cast<double>(b.x)*a.z;}if(std::fabs(polygonArea)<0.0001){if(error)*error="polygon collider has zero area: "+o.id;return false;}}if(o.colliderEnabled&&o.colliderType==ColliderType::None){if(error)*error="enabled collider requires box, sphere or polygon: "+o.id;return false;}}
        for(const auto& prior:out.objects) {
            if(prior.id==o.id){if(error)*error="duplicate object id: "+o.id;return false;}
        }
        out.objects.push_back(std::move(o));
    }
    const auto* editorData=root.get("editorData");
    const auto* tilemap=editorData&&editorData->type==JsonValue::Type::Object?editorData->get("tilemap"):nullptr;
    if(tilemap&&tilemap->type==JsonValue::Type::Object){
        const auto* chunkSize=tilemap->get("chunkSize");if(chunkSize&&chunkSize->type==JsonValue::Type::Number)out.tileChunkSize=std::clamp(static_cast<int>(chunkSize->number),4,64);
        out.tileCellSize=std::clamp(number(tilemap->get("cellSize"),0.5f),0.125f,4.0f);
        const auto* chunks=tilemap->get("chunks");if(chunks&&chunks->type==JsonValue::Type::Array){
            for(const auto& chunk:chunks->array){if(chunk.type!=JsonValue::Type::Object)continue;const auto* cells=chunk.get("cells");if(!cells||cells->type!=JsonValue::Type::Array)continue;
                TileChunkDefinition runtimeChunk;const auto* chunkX=chunk.get("x");const auto* chunkZ=chunk.get("z");if((chunkX&&chunkX->type==JsonValue::Type::Number&&(std::fabs(chunkX->number)>3125000.0))||(chunkZ&&chunkZ->type==JsonValue::Type::Number&&(std::fabs(chunkZ->number)>3125000.0))){if(error)*error="tile chunk coordinate out of range";return false;}runtimeChunk.x=chunkX&&chunkX->type==JsonValue::Type::Number?static_cast<int>(chunkX->number):0;runtimeChunk.z=chunkZ&&chunkZ->type==JsonValue::Type::Number?static_cast<int>(chunkZ->number):0;
                for(const auto& cell:cells->array){if(cell.type!=JsonValue::Type::Object)continue;const auto* x=cell.get("x");const auto* z=cell.get("z");const auto* texture=cell.get("texture");if(!x||!z||x->type!=JsonValue::Type::Number||z->type!=JsonValue::Type::Number||!texture||texture->type!=JsonValue::Type::String)continue;
                    if(std::fabs(x->number)>100000000.0||std::fabs(z->number)>100000000.0||texture->string.empty()||texture->string.size()>256){if(error)*error="invalid chunk tile cell";return false;}
                    const auto* rotation=cell.get("rotation");const auto* flip=cell.get("flipX");TileCellDefinition tile;tile.x=static_cast<int>(x->number);tile.z=static_cast<int>(z->number);tile.texture=texture->string;tile.rotation=rotation&&rotation->type==JsonValue::Type::Number?static_cast<int>(rotation->number):0;tile.flipX=flip&&flip->type==JsonValue::Type::Boolean&&flip->boolean;runtimeChunk.cells.push_back(std::move(tile));if(runtimeChunk.cells.size()>4096){if(error)*error="tile chunk exceeds 4096 cells";return false;}
                }
                if(!runtimeChunk.cells.empty())out.tileChunks.push_back(std::move(runtimeChunk));
                if(out.tileChunks.size()>65536){if(error)*error="tilemap exceeds 65,536 chunks";return false;}
            }
        }
    }
    const auto* areas=editorData&&editorData->type==JsonValue::Type::Object?editorData->get("areas"):nullptr;
    if(areas&&areas->type==JsonValue::Type::Array){
        if(areas->array.size()>2048){if(error)*error="too many editor areas";return false;}
        for(const auto& area:areas->array){
            if(area.type!=JsonValue::Type::Object)continue;
            const auto* kind=area.get("kind");if(!kind||kind->type!=JsonValue::Type::String)continue;
            const auto* points=area.get("points");if(!points||points->type!=JsonValue::Type::Array||points->array.size()<3||points->array.size()>64){if(error)*error="editor polygon requires 3–64 vertices";return false;}
            std::vector<Vec3> vertices;double signedArea=0.0;
            for(const auto& point:points->array){if(point.type!=JsonValue::Type::Array||point.array.size()!=2||point.array[0].type!=JsonValue::Type::Number||point.array[1].type!=JsonValue::Type::Number||!std::isfinite(point.array[0].number)||!std::isfinite(point.array[1].number)||std::fabs(point.array[0].number)>1000000.0||std::fabs(point.array[1].number)>1000000.0){if(error)*error="invalid editor polygon vertex";return false;}vertices.push_back({static_cast<float>(point.array[0].number),0.0f,static_cast<float>(point.array[1].number)});}
            for(std::size_t i=0;i<vertices.size();++i){const auto& a=vertices[i];const auto& b=vertices[(i+1)%vertices.size()];signedArea+=static_cast<double>(a.x)*b.z-static_cast<double>(b.x)*a.z;}
            if(std::fabs(signedArea)<0.0001){if(error)*error="editor polygon has zero area";return false;}
            const auto* aid=area.get("id");const std::string areaId=aid&&aid->type==JsonValue::Type::String?aid->string:std::string{};
            if(kind->string=="navigation") { NavigationPolygon poly;poly.id=areaId;poly.vertices=std::move(vertices);const auto* neighbors=area.get("neighbors");if(neighbors&&neighbors->type==JsonValue::Type::Array){for(const auto& n:neighbors->array)if(n.type==JsonValue::Type::String&&n.string!=poly.id)poly.neighbors.push_back(n.string);}out.navigation.push_back(std::move(poly)); }
            else if(kind->string=="trigger") { TriggerAreaDefinition trigger;trigger.id=areaId;trigger.vertices=std::move(vertices);const auto* action=area.get("action");if(action&&action->type==JsonValue::Type::String)trigger.action=action->string;const auto* target=area.get("target");if(target&&target->type==JsonValue::Type::String)trigger.target=target->string;const auto* once=area.get("once");trigger.once=!(once&&once->type==JsonValue::Type::Boolean&&!once->boolean);out.triggerAreas.push_back(std::move(trigger)); }

        }
    }
    for(const auto& polygon:out.navigation) for(const auto& neighbor:polygon.neighbors) {
        const bool exists=std::any_of(out.navigation.begin(),out.navigation.end(),[&](const NavigationPolygon& candidate){return candidate.id==neighbor;});
        if(!exists){if(error)*error="navigation polygon references missing neighbor: "+neighbor;return false;}
    }
    out.valid=true;return true;
}
}
