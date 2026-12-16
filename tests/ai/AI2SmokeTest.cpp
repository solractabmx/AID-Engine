#include "ai/AIController.h"
#include "ai/core/AIManager.h"
#include "ai/core/AIProfiles.h"
#include "ai/perception/PerceptionSystem.h"
#include "ai/events/AIEventBus.h"
#include "ai/decision/UtilityAI.h"
#include "ai/decision/BehaviorTree.h"
#include "ai/navigation/CoverSystem.h"
#include <cassert>
using namespace aid2d::ai;
static BTStatus ok(void*,float){return BTStatus::Success;}
int main(){
 auto bossProfile=profileFor("boss",true); assert(bossProfile.maximumHealth==520.0f);
 Controller hearingBrain;
 Input hearing{}; hearing.position={0,0}; hearing.player={20,20};
 hearing.lastKnownPlayer={0,2}; hearing.hasLastKnownPlayer=true;
 hearing.playerNoise=0.8f; hearing.lineOfSight=false; hearing.dt=0.05f;
 auto heardDecision=hearingBrain.update(hearing);
 assert(heardDecision.state==State::Investigate);
 assert(heardDecision.lookAt.z==2.0f);
 AIManager manager;
 auto h=manager.registerAgent();
 assert(manager.isValid(h));
 Input in{}; in.alive=true; in.lineOfSight=true; in.position={0,0}; in.player={0,2}; in.dt=1.0f/30.0f;
 auto out=manager.updateAgent(h,in); (void)out;
 assert(manager.unregisterAgent(h)); assert(!manager.isValid(h));
 auto h2=manager.registerAgent(); assert(h2.generation!=h.generation);
 PerceptionSystem ps; PerceptionMemory memory; PerceptionInput pi{};
 pi.lineOfSight=true; pi.observerFacing={0,1}; pi.targetPosition={0,2}; pi.dt=.016f;
 auto pr=ps.update(pi,memory); assert(pr.seesTarget && memory.hasLastKnownPosition);
 pi.lineOfSight=false; pi.targetNoise=1.0f; pr=ps.update(pi,memory); assert(pr.hearsTarget);
 AIEventBus bus; AIEvent e{}; e.radius=10; bus.publish(e); AIEvent read[2]{}; assert(bus.readSince(0,read,2)==1);
 UtilityAI utility; UtilityInput ui{}; ui.health=10; auto ur=utility.evaluate(ui); assert(ur.action==UtilityAction::Retreat);
 BTAction action(ok,nullptr); assert(action.tick(.01f)==BTStatus::Success);
 CoverSystem cover; std::vector<CoverObstacle> obs{{{2,0},.5f,.5f}};
 auto cr=cover.findBestCover({{0,0},{5,0},8,1,8},obs); assert(cr.found);
}
