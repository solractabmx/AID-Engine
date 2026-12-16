#include "PerceptionSystem.h"
#include <algorithm>
#include <cmath>

namespace aid2d::ai {
namespace {
float length(Vec2 v) { return std::sqrt(v.x*v.x+v.z*v.z); }
Vec2 normalized(Vec2 v) { const float n=length(v); return n>1.0e-5f?Vec2{v.x/n,v.z/n}:Vec2{}; }
float dot(Vec2 a,Vec2 b) { return a.x*b.x+a.z*b.z; }
}
void PerceptionSystem::reset(PerceptionMemory& m) const { m=PerceptionMemory{}; }
PerceptionResult PerceptionSystem::update(const PerceptionInput& in, PerceptionMemory& m) const {
    const float dt=std::clamp(in.dt,0.0f,0.25f);
    m.timeSinceVisual=std::min(1000.0f,m.timeSinceVisual+dt);
    m.timeSinceAudio=std::min(1000.0f,m.timeSinceAudio+dt);
    m.visualConfidence=std::max(0.0f,m.visualConfidence-dt*0.22f);
    m.audioConfidence=std::max(0.0f,m.audioConfidence-dt*0.12f);
    m.threat=std::max(0.0f,m.threat-dt*0.035f);

    const Vec2 delta{in.targetPosition.x-in.observerPosition.x,in.targetPosition.z-in.observerPosition.z};
    const float distance=length(delta);
    const Vec2 direction=normalized(delta);
    const float cone=dot(normalized(in.observerFacing),direction);
    const float light=std::clamp(0.30f+in.illumination*0.70f,0.20f,1.0f);
    const float range=std::max(0.0f,in.viewRange)*light*std::clamp(in.alertness,0.5f,1.75f);
    const bool visible=in.targetAlive && in.lineOfSight && distance<=range &&
        (distance<1.25f || cone>=std::cos(std::clamp(in.viewHalfAngle,0.1f,3.0f)));
    const float noise=std::clamp(in.targetNoise,0.0f,2.0f);
    const bool audible=in.targetAlive && noise>0.01f &&
        distance<=std::max(0.0f,in.hearingRange)*std::max(0.15f,noise);

    if (visible) {
        m.lastKnownPosition=in.targetPosition; m.hasLastKnownPosition=true;
        m.visualConfidence=1.0f; m.timeSinceVisual=0.0f; m.threat=std::min(1.0f,m.threat+0.45f);
    }
    if (audible) {
        m.lastKnownPosition=in.targetPosition; m.hasLastKnownPosition=true;
        m.audioConfidence=std::max(m.audioConfidence,std::clamp(noise*0.55f,0.15f,1.0f));
        m.timeSinceAudio=0.0f; m.threat=std::min(1.0f,m.threat+0.22f);
    }
    if (in.damaged) {
        const Vec2 sourceDelta{in.damageSource.x-in.observerPosition.x,in.damageSource.z-in.observerPosition.z};
        m.lastDamageDirection=normalized(sourceDelta);
        m.threat=1.0f;
        if (!m.hasLastKnownPosition) { m.lastKnownPosition=in.damageSource; m.hasLastKnownPosition=true; }
    }
    if (m.visualConfidence<=0.01f && m.audioConfidence<=0.01f && m.timeSinceVisual>12.0f && m.timeSinceAudio>12.0f)
        m.hasLastKnownPosition=false;

    PerceptionResult out{};
    out.seesTarget=visible; out.hearsTarget=audible; out.sensedDamage=in.damaged;
    out.investigatePosition=m.lastKnownPosition;
    out.confidence=std::max(m.visualConfidence,m.audioConfidence);
    return out;
}
}
