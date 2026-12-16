#include "UtilityAI.h"
#include "BehaviorTree.h"
#include <algorithm>

namespace aid2d::ai {
namespace {
struct EvaluationContext { const UtilityInput* input=nullptr; UtilityAction selected=UtilityAction::Idle; };
BTStatus retreatNode(void* raw,float) {
    auto& c=*static_cast<EvaluationContext*>(raw);
    const auto& i=*c.input;
    const float danger=(1.0f-std::clamp(i.health/100.0f,0.0f,1.0f))*0.55f+
                       std::clamp(i.threat,0.0f,1.0f)*0.45f;
    if(std::clamp(i.health/100.0f,0.0f,1.0f)<0.42f || danger>0.72f) {
        c.selected=i.hasCover?UtilityAction::TakeCover:UtilityAction::Retreat;
        return BTStatus::Success;
    }
    return BTStatus::Failure;
}
BTStatus attackNode(void* raw,float) {
    auto& c=*static_cast<EvaluationContext*>(raw);
    if(c.input->seesTarget && c.input->canAttack) { c.selected=UtilityAction::Attack; return BTStatus::Success; }
    return BTStatus::Failure;
}
BTStatus engageNode(void* raw,float) {
    auto& c=*static_cast<EvaluationContext*>(raw);
    if(c.input->seesTarget) { c.selected=UtilityAction::Engage; return BTStatus::Success; }
    return BTStatus::Failure;
}
BTStatus investigateNode(void* raw,float) {
    auto& c=*static_cast<EvaluationContext*>(raw);
    if(c.input->state==State::Investigate) { c.selected=UtilityAction::Investigate; return BTStatus::Success; }
    if(c.input->state==State::Search) { c.selected=UtilityAction::Search; return BTStatus::Success; }
    return BTStatus::Failure;
}
BTStatus idleNode(void* raw,float) {
    static_cast<EvaluationContext*>(raw)->selected=UtilityAction::Idle;
    return BTStatus::Success;
}
}
UtilityResult UtilityAI::evaluate(const UtilityInput& in) const {
    EvaluationContext context{&in,UtilityAction::Idle};
    BTAction retreat(retreatNode,&context), attack(attackNode,&context),
             engage(engageNode,&context), investigate(investigateNode,&context),
             idle(idleNode,&context);
    BTSelector selector;
    selector.add(&retreat); selector.add(&attack); selector.add(&engage);
    selector.add(&investigate); selector.add(&idle);
    selector.tick(0.0f);

    const float health=std::clamp(in.health/100.0f,0.0f,1.0f);
    const float threat=std::clamp(in.threat,0.0f,1.0f);
    const float confidence=std::clamp(in.confidence,0.0f,1.0f);
    float score=0.08f;
    switch(context.selected) {
        case UtilityAction::TakeCover: score=0.95f; break;
        case UtilityAction::Retreat: score=0.60f+(1.0f-health)*0.35f+threat*0.05f; break;
        case UtilityAction::Attack: score=0.82f+confidence*0.18f; break;
        case UtilityAction::Engage: score=0.55f+confidence*0.25f; break;
        case UtilityAction::Investigate: score=0.35f+confidence*0.35f; break;
        case UtilityAction::Search: score=0.30f+confidence*0.25f; break;
        case UtilityAction::Idle: default: break;
    }
    return {context.selected,std::clamp(score,0.0f,1.0f)};
}
}
