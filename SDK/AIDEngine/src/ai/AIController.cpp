#include "AIController.h"
#include <algorithm>
#include <cmath>

namespace aid2d::ai {
namespace {
float length(Vec2 v) { return std::sqrt(v.x*v.x+v.z*v.z); }
Vec2 normalized(Vec2 v) { const float n=length(v); return n>1e-5f?Vec2{v.x/n,v.z/n}:Vec2{}; }
float dot(Vec2 a,Vec2 b) { return a.x*b.x+a.z*b.z; }
}
void Controller::reset() { state_=State::Idle; lastKnown_={}; lostSight_=searchTimer_=alertTimer_=0.0f; hasLastKnown_=false; }
Output Controller::update(const Input& in) {
    Output out{}; out.state=state_; out.lookAt=in.player;
    if (!in.alive) { state_=State::Dead; out.state=state_; return out; }
    const float dt=std::clamp(in.dt,0.0f,0.25f);
    const Vec2 toPlayer{in.player.x-in.position.x,in.player.z-in.position.z};
    const float distance=length(toPlayer);
    const Vec2 direction=normalized(toPlayer);
    const Vec2 facing=normalized(in.facing);
    const float cone=dot(facing,direction);
    const float lightFactor=std::clamp(0.35f+in.illumination*0.65f,0.25f,1.0f);
    const float effectiveRange=config_.viewRange*lightFactor*std::clamp(config_.alertness,0.5f,1.5f);
    const bool visible=in.lineOfSight && distance<=effectiveRange && (distance<1.5f || cone>=std::cos(config_.viewHalfAngle));
    const Vec2 heardPosition=in.hasLastKnownPlayer?in.lastKnownPlayer:in.player;
    const Vec2 heardDelta{heardPosition.x-in.position.x,heardPosition.z-in.position.z};
    const float heardDistance=length(heardDelta);
    const bool audible=in.playerNoise>0.01f &&
        heardDistance<=config_.hearingRange*std::clamp(in.playerNoise,0.0f,2.0f);
    out.sawPlayer=visible; out.heardPlayer=audible;
    if (visible) { lastKnown_=in.player; hasLastKnown_=true; lostSight_=0.0f; alertTimer_=1.5f; }
    else lostSight_+=dt;
    if (in.damaged) { state_=State::Alert; alertTimer_=2.0f; if (!hasLastKnown_) {lastKnown_=in.player;hasLastKnown_=true;} }
    else if (visible) state_=distance<=config_.attackRange?State::Attack:State::Chase;
    else if (audible && state_!=State::Chase && state_!=State::Attack) { lastKnown_=in.hasLastKnownPlayer?in.lastKnownPlayer:in.player;hasLastKnown_=true;state_=State::Investigate; }
    else if (state_==State::Attack || state_==State::Chase) {
        if (lostSight_>config_.loseSightSeconds) { state_=State::Search; searchTimer_=config_.searchSeconds; }
        else if (hasLastKnown_) state_=State::Investigate;
    } else if (state_==State::Alert) { alertTimer_=std::max(0.0f,alertTimer_-dt); if(alertTimer_<=0) state_=hasLastKnown_?State::Investigate:State::Idle; }
    else if (state_==State::Search) { searchTimer_=std::max(0.0f,searchTimer_-dt); if(searchTimer_<=0) state_=State::Idle; }
    out.state=state_; out.lookAt=visible?in.player:(hasLastKnown_?lastKnown_:in.player);
    if (state_==State::Chase || state_==State::Investigate || state_==State::Search) {
        const Vec2 target=state_==State::Chase?in.player:lastKnown_;
        const Vec2 delta{target.x-in.position.x,target.z-in.position.z};
        const float d=length(delta);
        if(d>0.35f) { const float speed=state_==State::Chase?config_.runSpeed:config_.walkSpeed; const Vec2 n=normalized(delta); out.move={n.x*speed,n.z*speed}; }
        out.confidence=state_==State::Chase?1.0f:std::clamp(1.0f-lostSight_/std::max(config_.loseSightSeconds,0.1f),0.15f,0.8f);
    }
    out.canAttack=state_==State::Attack && visible && distance<=config_.attackRange;
    return out;
}
}
