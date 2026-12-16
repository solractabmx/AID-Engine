#define AID_ENABLE_BUNKER_ASSAULT_COMPAT 1
#include "../../include/renderer/GLRenderer.h"
#include "../../include/renderer/pipeline/Visibility.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include <android/log.h>

namespace aid2d {
void GLRenderer::drawFPSScene(const FPSGameState& s,const InputSnapshot& input,float deltaSeconds,float fps,float ups,const LevelDefinition& level){
    if(!initialized_)return;
    renderStats_.resetFrame(); ++renderStats_.frame;
    renderQueue_.clear();pendingDraws_.clear();transparentQueueActive_=false; renderStats_.fps=fps; renderStats_.cpuFrameMs=0.0f;
    renderState_.beginFrame();
    glBindFramebuffer(GL_FRAMEBUFFER, postProcessEnabled_ ? sceneFramebuffer_ : 0);
    glViewport(0,0,width_,height_); glClearColor(0.018f,0.025f,0.035f,1.0f); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glUseProgram(program_); glUniform1i(samplerLocation_,0);glUniform1i(unlitLocation_,0); glBindVertexArray(vao_);
    render::Camera3D camera; camera.setPerspective(70.0f,static_cast<float>(width_)/static_cast<float>(height_),0.08f,80.0f);
    camera.setPosition({s.x,1.62f,s.z}); camera.setRotation(s.yaw,s.pitch);
    cameraX_=s.x;cameraY_=1.62f;cameraZ_=s.z;
    const render::Mat4 cameraVP=camera.viewProjection(); Mat4 vp{}; for(int i=0;i<16;++i) vp.v[i]=cameraVP.v[i];
    render::Frustum worldFrustum;worldFrustum.extract(cameraVP);
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE);
    float lightPos[48]{}, lightColor[48]{}, lightParams[32]{}, lightDir[48]{}, lightCone[32]{};
    GLint lightType[16]{};
    int lightCount=0;
    lightManager_.clear();
    lightManager_.setCapacity(16);
    lightManager_.setAmbient(level.ambientLight,level.ambientLight,level.ambientLight);
    std::vector<std::pair<float,const WorldObject*>> visibleLights;
    visibleLights.reserve(level.objects.size()+16);
    // Levels without any authored light get ceiling lamps laid out over the floor.
    float ceilingY=3.23f;
    const WorldObject* floorObject=nullptr;
    bool hasAuthoredLights=false;
    for(const auto& object:level.objects) {
        if(object.type==WorldObjectType::Light) hasAuthoredLights=true;
        else if(object.type==WorldObjectType::Floor && !floorObject) floorObject=&object;
        else if(object.type==WorldObjectType::Ceiling) ceilingY=object.position.y-std::fabs(object.scale.y)*0.5f;
    }
    std::vector<WorldObject> autoLamps;
    if(!hasAuthoredLights && floorObject) {
        constexpr float kSpacing=6.0f;
        const float sx=std::fabs(floorObject->scale.x), sz=std::fabs(floorObject->scale.z);
        const int nx=std::clamp(static_cast<int>(sx/kSpacing),1,4);
        const int nz=std::clamp(static_cast<int>(sz/kSpacing),1,4);
        autoLamps.reserve(static_cast<std::size_t>(nx*nz));
        for(int ix=0;ix<nx;++ix) for(int iz=0;iz<nz;++iz) {
            WorldObject lamp{};
            lamp.type=WorldObjectType::Light;
            lamp.position={floorObject->position.x+(ix-(nx-1)*0.5f)*kSpacing,ceilingY-0.35f,
                           floorObject->position.z+(iz-(nz-1)*0.5f)*kSpacing};
            lamp.lightType="point";
            lamp.lightColor={1.0f,0.78f,0.50f};
            lamp.lightIntensity=7.0f;
            lamp.lightRadius=7.5f;
            lamp.lightEnabled=true;
            lamp.castsShadow=false;
            autoLamps.push_back(lamp);
        }
    }
    auto considerLight=[&](const WorldObject& object) {
        if(!object.lightEnabled || object.lightIntensity<=0.001f) return;
        const float dx=object.position.x-s.x,dy=object.position.y-1.62f,dz=object.position.z-s.z;
        const float d2=dx*dx+dy*dy+dz*dz;
        // Generous reach so distant rooms do not pop into light while walking.
        const float reach=object.lightRadius+24.0f;
        if(object.lightType=="directional" || d2<=reach*reach)
            visibleLights.emplace_back(object.lightType=="directional"?-1.0f:d2,&object);
    };
    for(const auto& object:level.objects)
        if(object.type==WorldObjectType::Light) considerLight(object);
    for(const auto& lamp:autoLamps) considerLight(lamp);
    glUniform3f(cameraForwardLocation_,vp.v[3],vp.v[7],vp.v[11]);
    glUniform1f(muzzleLocation_,std::clamp(s.muzzleFlash,0.0f,1.0f));
    glUniform1f(ceilingLocation_,ceilingY);
    std::stable_sort(visibleLights.begin(),visibleLights.end(),[](const auto&a,const auto&b){
        if(a.first<0.0f)return b.first>=0.0f;
        if(b.first<0.0f)return false;
        return a.first<b.first;
    });
    for(const auto& entry:visibleLights) {
        if(lightManager_.lights().size()>=lightManager_.capacity())break;
        const WorldObject&o=*entry.second;
        render::Light light{};
        light.type=o.lightType=="directional"?render::LightType::Directional:
            (o.lightType=="spot"?render::LightType::Spot:render::LightType::Point);
        light.position={o.position.x,o.position.y,o.position.z};
        light.direction={o.lightDirection.x,o.lightDirection.y,o.lightDirection.z};
        light.color={o.lightColor.x,o.lightColor.y,o.lightColor.z};
        light.intensity=o.lightIntensity;light.range=o.lightRadius;
        light.innerCone=o.lightInnerCone;light.outerCone=o.lightOuterCone;
        light.enabled=o.lightEnabled;light.castsShadow=o.castsShadow;
        lightManager_.add(light);
    }
    for(const render::Light&light:lightManager_.lights()) {
        const int base=lightCount*3;
        lightPos[base]=light.position[0];lightPos[base+1]=light.position[1];lightPos[base+2]=light.position[2];
        lightColor[base]=light.color[0];lightColor[base+1]=light.color[1];lightColor[base+2]=light.color[2];
        lightDir[base]=light.direction[0];lightDir[base+1]=light.direction[1];lightDir[base+2]=light.direction[2];
        lightParams[lightCount*2]=std::clamp(light.intensity,0.0f,16.0f);
        lightParams[lightCount*2+1]=std::clamp(light.range,0.05f,64.0f);
        lightCone[lightCount*2]=light.innerCone;lightCone[lightCount*2+1]=light.outerCone;
        lightType[lightCount]=light.type==render::LightType::Directional?1:
            (light.type==render::LightType::Spot?2:0);
        ++lightCount;
    }
    glUniform1f(ambientLocation_,std::clamp(level.ambientLight,0.0f,1.0f));
    glUniform1i(lightCountLocation_,lightCount);
    glUniform3f(cameraPositionLocation_,s.x,1.62f,s.z);
    glUniform3f(fogColorLocation_,0.018f,0.025f,0.035f);
    const float fogMode=level.fog.mode==FogMode::Linear?0.0f:
        level.fog.mode==FogMode::Exponential?1.0f:
        level.fog.mode==FogMode::ExponentialSquared?2.0f:
        level.fog.mode==FogMode::Height?3.0f:0.0f;
    glUniform3f(fogColorLocation_,level.fog.color.x,level.fog.color.y,level.fog.color.z);
    glUniform4f(fogParamsLocation_,level.fog.mode==FogMode::Disabled?0.0f:1.0f,
        fogMode,level.fog.density,level.fog.start);
    glUniform2f(fogExtraLocation_,level.fog.end,level.fog.height);
    if(lightCount>0) {
        glUniform3fv(lightPosLocation_,lightCount,lightPos);
        glUniform3fv(lightColorLocation_,lightCount,lightColor);
        glUniform2fv(lightParamsLocation_,lightCount,lightParams);
        glUniform1iv(lightTypeLocation_,lightCount,lightType);
        glUniform3fv(lightDirLocation_,lightCount,lightDir);
        glUniform2fv(lightConeLocation_,lightCount,lightCone);
    }
    // Data-driven world: renderable geometry is created exclusively from the
    // validated LevelDefinition. Collision and hitscan consume this same data.
    auto textureFor = [this, &level](const std::string& name) -> GLuint {
        if (name.rfind("custom:", 0) == 0 && assetManager_) {
            const GLuint custom = createCustomTexture(*assetManager_, name);
            if (custom) return custom;
        }
        if (name == "floor_metal") return textures_[1];
        if (name == "ceiling_panel") return textures_[2];
        if (name == "door_metal") return textures_[3];
        if (name == "pillar_stone") return textures_[12];
        if (name == "wall_trim") return textures_[0];
        if (name == "medkit") return textures_[10];
        if (name == "ammo_box") return textures_[14];
        return textures_[0];
    };
    for (const auto& object : level.objects) {
        if (!object.active) continue;
        if (object.type == WorldObjectType::PlayerSpawn || object.type == WorldObjectType::EnemySpawn ||
            object.type == WorldObjectType::Trigger || object.type == WorldObjectType::Light) continue;
        if (object.type == WorldObjectType::Pickup) continue; // Transparent pickups are drawn in the actor pass.
        const float radius=0.5f*std::sqrt(object.scale.x*object.scale.x+object.scale.y*object.scale.y+object.scale.z*object.scale.z);
        // Large, thin room slabs are especially vulnerable to conservative
        // sphere/frustum edge cases after camera rotation. Keep floor and ceiling
        // candidates; the GPU clips their triangles exactly.
        if(object.type!=WorldObjectType::Floor && object.type!=WorldObjectType::Ceiling &&
           !worldFrustum.intersectsSphere({object.position.x,object.position.y,object.position.z},radius)) {
            ++renderStats_.culledObjects;continue;
        }
        ++renderStats_.visibleObjects;
        if(object.type==WorldObjectType::Model){drawObjModel(vp,object);continue;}
        Vec3 pos = object.position;
        if (object.type == WorldObjectType::Door) {
            if (object.openAmount >= 0.92f) continue;
            pos.y += object.openAmount * (object.scale.y + 0.15f);
        }
        const GLuint tex = textureFor(object.texture);
        float uvX = 1.0f, uvY = 1.0f;
        float renderScaleX = std::fabs(object.scale.x);
        float renderScaleY = std::fabs(object.scale.y);
        float renderScaleZ = std::fabs(object.scale.z);
        if (object.type == WorldObjectType::Floor || object.type == WorldObjectType::Ceiling) {
            // Preserve authored geometry size while scaling texture repeats to
            // the actual slab dimensions. Large levels will use world chunks.
            uvX = std::max(1.0f, renderScaleX * 0.5f);
            uvY = std::max(1.0f, renderScaleZ * 0.5f);
        }
        else if (object.type == WorldObjectType::Pillar) { uvX = 1.0f; uvY = 3.0f; }
        else if (object.type == WorldObjectType::Wall) {
            uvX = std::max(1.0f, std::max(std::fabs(object.scale.x), std::fabs(object.scale.z)));
            uvY = std::max(1.0f, std::fabs(object.scale.y) * 1.15f);
        } else if (object.type == WorldObjectType::Door) { uvX = 1.0f; uvY = 2.0f; }
        drawBox(vp,pos.x,pos.y,pos.z,renderScaleX,renderScaleY,
                renderScaleZ,tex,object.baseColor.x,object.baseColor.y,object.baseColor.z,1,uvX,uvY,object.rotation.y*0.01745329251994329577f);
        if(!pendingDraws_.empty()) { PendingDraw& materialDraw=pendingDraws_.back();materialDraw.metallic=object.metallic;materialDraw.roughness=object.roughness;materialDraw.occlusion=object.occlusion;materialDraw.emissiveR=object.emissive.x;materialDraw.emissiveG=object.emissive.y;materialDraw.emissiveB=object.emissive.z;materialDraw.unlit=object.materialUnlit; }
    }
    // Chunk tilemap runtime pass: sparse authored cells are culled around the player.
    // Coordinates are cell indices; the editor-authored cellSize is preserved in the level.
    if (!level.tileChunks.empty()) {
        const float tileSize = std::clamp(level.tileCellSize, 0.125f, 4.0f);
        constexpr float kTileStreamRadius = 96.0f;
        const float streamRadiusSq = kTileStreamRadius * kTileStreamRadius;
        for (const auto& chunk : level.tileChunks) {
            const float minX = static_cast<float>(chunk.x * level.tileChunkSize) * tileSize;
            const float minZ = static_cast<float>(chunk.z * level.tileChunkSize) * tileSize;
            const float maxX = minX + static_cast<float>(level.tileChunkSize) * tileSize;
            const float maxZ = minZ + static_cast<float>(level.tileChunkSize) * tileSize;
            const float cx = (minX + maxX) * 0.5f, cz = (minZ + maxZ) * 0.5f;
            const float halfDiagonal = std::sqrt((maxX-minX)*(maxX-minX)+(maxZ-minZ)*(maxZ-minZ))*0.5f;
            const float dx = cx-s.x, dz=cz-s.z;
            if (dx*dx+dz*dz > (kTileStreamRadius+halfDiagonal)*(kTileStreamRadius+halfDiagonal)) continue;
            for (const auto& cell : chunk.cells) {
                const float x = (static_cast<float>(cell.x) + 0.5f) * tileSize;
                const float z = (static_cast<float>(cell.z) + 0.5f) * tileSize;
                const GLuint tileTexture = textureFor(cell.texture);
                drawBox(vp, x, -0.10f, z, tileSize, 0.08f, tileSize, tileTexture,
                        1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f);
            }
        }
    }

    // Lights are illumination-only entities. Do not render a bulb/cube mesh;
    // the editor may show a placement gizmo, but gameplay shows only emitted light.
    // World primitives are closed boxes, but some imported/editor-generated
    // level transforms can invert winding (negative scale or mirrored geometry).
    // Render the opaque world double-sided so room surfaces (especially ceiling
    // undersides) cannot disappear as a large black wedge on mobile GLES drivers.
    // Depth testing still selects the nearest face; actor meshes restore culling.
    glDisable(GL_CULL_FACE);
    flushRenderQueue();
    glEnable(GL_CULL_FACE);
    transparentQueueActive_=true;
    // Transparent actors are depth-tested against the opaque world, but do not
    // write transparent sprite pixels into the depth buffer. Closed meshes keep
    // back-face culling enabled to avoid drawing their far-side texels twice.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    for (const auto& object : level.objects) {
        if (object.type != WorldObjectType::Pickup || !object.active) continue;
        const float bobY = object.position.y + std::sin(s.medkitBob + object.position.x) * 0.10f;
        GLuint pickupTexture = object.pickupType == "ammo" ? textures_[14] : textures_[10];
        if (!object.texture.empty()) { const GLuint custom = textureFor(object.texture); if (custom) pickupTexture = custom; }
        drawBox(vp,object.position.x,bobY,object.position.z,object.scale.x,object.scale.y,
                object.scale.z,pickupTexture,1,1,1,1,1,1,-s.yaw);
    }
    if(s.enemyAlive || (s.enemyState == EnemyAnimState::Death && s.enemyStateTimer > 0.0f)) {
        const float phase = s.enemyAnimTime * (s.enemyState == EnemyAnimState::Chase ? 11.0f : 5.0f);
        const float bob = (s.enemyState == EnemyAnimState::Chase ? std::fabs(std::sin(phase)) * 0.10f : std::sin(phase) * 0.025f);
        const float hitScale = s.enemyState == EnemyAnimState::Hit ? 1.12f : 1.0f;
        const float attackLean = s.enemyState == EnemyAnimState::Attack ? std::fabs(std::sin(phase)) * 0.22f : 0.0f;
        const float deathScale = s.enemyState == EnemyAnimState::Death ? std::max(0.05f, s.enemyStateTimer) : 1.0f;
        const float enemyYaw = std::atan2(s.x - s.enemyX, s.z - s.enemyZ);
        const float enemyAlpha = s.enemyState == EnemyAnimState::Death ? std::clamp(s.enemyStateTimer,0.0f,1.0f) : 1.0f;
        // Declare the fallback texture in the same scope as all enemy-type overrides.
        GLuint primaryEnemyTexture = textures_[17];
        if (s.enemyType == "guard") primaryEnemyTexture = textures_[18];
        else if (s.enemyType == "heavy") primaryEnemyTexture = textures_[19];
        else if (s.enemyType == "officer") primaryEnemyTexture = textures_[20];
        else if (s.enemyType == "boss") primaryEnemyTexture = textures_[13];
        else if (s.enemyType == "skeleton") primaryEnemyTexture = textures_[15];
        else if (s.enemyType == "brute") primaryEnemyTexture = textures_[16];
        drawBox(vp,s.enemyX+std::sin(enemyYaw)*attackLean,0.88f*deathScale+bob,s.enemyZ-std::cos(enemyYaw)*attackLean,
                (s.bossEnemy?1.55f:0.95f)*hitScale,(s.bossEnemy?2.45f:1.75f)*deathScale*hitScale,0.16f,
                primaryEnemyTexture,
                1.0f,1.0f-s.hitFlash*0.55f,1.0f-s.hitFlash*0.55f,enemyAlpha,1,1,enemyYaw);
        if (s.enemyMuzzleFlash > 0.01f) {
            const float fx=s.enemyX+std::sin(enemyYaw)*0.62f;
            const float fz=s.enemyZ-std::cos(enemyYaw)*0.62f;
            drawBox(vp,fx,1.05f,fz,0.18f,0.12f,0.10f,textures_[6],1.0f,0.55f,0.12f,s.enemyMuzzleFlash,1,1,enemyYaw);
        }
    }
    for (const auto& actor : s.additionalEnemies) {
        if (!actor.alive) continue;
        GLuint enemyTexture = textures_[17];
        if (actor.type == "guard") enemyTexture = textures_[18];
        else if (actor.type == "heavy") enemyTexture = textures_[19];
        else if (actor.type == "officer") enemyTexture = textures_[20];
        else if (actor.type == "skeleton") enemyTexture = textures_[15];
        else if (actor.type == "brute") enemyTexture = textures_[16];
        const float phase = actor.animTime * 8.0f;
        const float bob = std::fabs(std::sin(phase)) * 0.075f;
        const float yaw = std::atan2(s.x-actor.x,s.z-actor.z);
        const float size = (actor.type == "heavy" || actor.type == "brute") ? 1.12f : 0.88f;
        drawBox(vp,actor.x,0.86f+bob,actor.z,size,(actor.type=="heavy"||actor.type=="brute")?2.0f:1.72f,0.14f,
                enemyTexture,1,1,1,1,1,1,yaw);
        if (actor.muzzleFlash > 0.01f) {
            const float fx=actor.x+std::sin(yaw)*0.58f;
            const float fz=actor.z-std::cos(yaw)*0.58f;
            drawBox(vp,fx,1.02f,fz,0.16f,0.11f,0.09f,textures_[6],1.0f,0.55f,0.12f,actor.muzzleFlash,1,1,yaw);
        }
    }
    flushRenderQueue();
    transparentQueueActive_=false;
    // Screen-space HUD must not be affected by world-space point lights.
    glUniform1i(lightCountLocation_,0);
    glUniform1f(ambientLocation_,0.85f);
    // Restore a known render state before drawing UI decals.
    glDepthMask(GL_TRUE);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    hudProjection_=Mat4{}; hudProjection_.v[0]=1;hudProjection_.v[5]=1;hudProjection_.v[10]=0.1f;hudProjection_.v[15]=1;
    const float hp=std::clamp(s.health/100.0f,0.0f,1.0f);
    drawHudBox(-0.78f,0.86f,0.34f,0.075f,textures_[6],0.035f,0.045f,0.055f,0.92f);
    drawHudBox(-0.78f-0.17f*(1-hp),0.86f,0.34f*hp,0.045f,textures_[6],0.78f*(1-hp)+0.15f,0.18f+0.62f*hp,0.12f,1.0f);
    drawHudBox(-0.94f,0.86f,0.075f,0.09f,textures_[9],1.0f,1.0f,1.0f,1.0f);
    if(s.enemyAlive){
        const float eh=std::clamp(s.enemyHealth/(s.bossEnemy?520.0f:100.0f),0.0f,1.0f);
        drawHudBox(0.0f,0.88f,0.30f,0.045f,textures_[6],0.08f,0.025f,0.025f,0.9f);
        drawHudBox(-0.15f+0.15f*eh,0.88f,0.30f*eh,0.025f,textures_[6],0.75f,0.12f,0.08f,1.0f);
    }
    // Seven-segment numeric ammunition readout (magazine / reserve).
    auto drawDigit = [this](int value, float cx, float cy, float scale) {
        static const bool segments[10][7] = {
            {1,1,1,1,1,1,0},{0,1,1,0,0,0,0},{1,1,0,1,1,0,1},{1,1,1,1,0,0,1},
            {0,1,1,0,0,1,1},{1,0,1,1,0,1,1},{1,0,1,1,1,1,1},{1,1,1,0,0,0,0},
            {1,1,1,1,1,1,1},{1,1,1,1,0,1,1}
        };
        if(value<0 || value>9) return;
        const float w=0.012f*scale, h=0.025f*scale, gap=0.004f*scale;
        const float tint=0.92f;
        if(segments[value][0]) drawHudBox(cx,cy+h+gap,w*2.0f,h*0.22f,textures_[6],tint,0.82f,0.48f,1.0f);
        if(segments[value][1]) drawHudBox(cx+w+gap,cy+h*0.48f,w*0.22f,h,textures_[6],tint,0.82f,0.48f,1.0f);
        if(segments[value][2]) drawHudBox(cx+w+gap,cy-h*0.48f,w*0.22f,h,textures_[6],tint,0.82f,0.48f,1.0f);
        if(segments[value][3]) drawHudBox(cx,cy-h-gap,w*2.0f,h*0.22f,textures_[6],tint,0.82f,0.48f,1.0f);
        if(segments[value][4]) drawHudBox(cx-w-gap,cy-h*0.48f,w*0.22f,h,textures_[6],tint,0.82f,0.48f,1.0f);
        if(segments[value][5]) drawHudBox(cx-w-gap,cy+h*0.48f,w*0.22f,h,textures_[6],tint,0.82f,0.48f,1.0f);
        if(segments[value][6]) drawHudBox(cx,cy,w*2.0f,h*0.22f,textures_[6],tint,0.82f,0.48f,1.0f);
    };
    const int magTens=s.ammoInMagazine/10, magOnes=s.ammoInMagazine%10;
    const int reserveTens=s.reserveAmmo/10, reserveOnes=s.reserveAmmo%10;
    drawDigit(magTens,0.69f,0.90f,0.72f); drawDigit(magOnes,0.73f,0.90f,0.72f);
    drawDigit(reserveTens,0.83f,0.90f,0.72f); drawDigit(reserveOnes,0.87f,0.90f,0.72f);
    drawHudBox(0.79f,0.90f,0.012f,0.052f,textures_[6],0.65f,0.68f,0.72f,0.9f);
    // Magazine HUD: twelve discrete rounds; reserve ammunition is shown as compact pips.
    for(int i=0;i<12;++i) {
        const bool loaded = i < s.ammoInMagazine;
        const float x = 0.49f + static_cast<float>(i)*0.035f;
        drawHudBox(x,0.82f,0.022f,0.055f,textures_[6],loaded?0.92f:0.16f,loaded?0.72f:0.18f,loaded?0.28f:0.20f,0.95f);
    }
    for(int i=0;i<8;++i) {
        const bool stocked = i < (s.reserveAmmo+5)/6;
        drawHudBox(0.50f+static_cast<float>(i)*0.035f,0.74f,0.018f,0.018f,textures_[6],stocked?0.48f:0.12f,stocked?0.58f:0.14f,stocked?0.68f:0.16f,0.9f);
    }
    if(s.reloading) {
        drawHudBox(0.68f,0.66f,0.28f,0.025f,textures_[6],0.08f,0.09f,0.11f,0.9f);
        drawHudBox(0.68f-0.14f*(1.0f-s.reloadProgress),0.66f,0.28f*s.reloadProgress,0.012f,textures_[6],0.95f,0.68f,0.20f,1.0f);
    }
    const float kick=s.weaponKick*0.18f;
    drawHudBox(0.0f,-0.72f+kick,0.52f,0.62f,textures_[21+std::clamp(s.weaponIndex,0,4)],1,1,1,1);
    if(s.muzzleFlash>0.0f) drawHudBox(0.0f,-0.39f,0.20f*s.muzzleFlash,0.16f*s.muzzleFlash,textures_[6],1.0f,0.72f,0.30f,0.55f*s.muzzleFlash);
    // Crosshair and virtual joystick are owned by the Android XML HUD overlay.
    (void)input;
    // Performance indicators are intentionally visual only; numerical logging is in Logcat.
    (void)fps; (void)ups;
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glBindVertexArray(0);
    glUseProgram(0);
    runPostProcess();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}
} // namespace aid2d
