#include "AIProfiles.h"

namespace aid2d::ai {
AgentProfile profileFor(const std::string& type,bool boss) {
    AgentProfile p{};
    if(boss) {
        p.controller.viewRange=20.0f; p.controller.hearingRange=14.0f;
        p.controller.walkSpeed=0.95f; p.controller.runSpeed=1.38f;
        p.controller.attackRange=3.0f; p.schedulerPriority=1.5f;
        p.maximumHealth=520.0f; return p;
    }
    if(type=="officer") {
        p.controller.viewRange=22.0f; p.controller.hearingRange=11.0f;
        p.controller.walkSpeed=0.9f; p.controller.runSpeed=1.55f;
        p.schedulerPriority=1.25f; p.maximumHealth=150.0f;
    } else if(type=="heavy") {
        p.controller.viewRange=19.0f; p.controller.hearingRange=8.0f;
        p.controller.walkSpeed=0.62f; p.controller.runSpeed=0.92f;
        p.schedulerPriority=0.85f; p.maximumHealth=210.0f;
    } else if(type=="guard") {
        p.controller.viewRange=16.0f; p.controller.hearingRange=8.0f;
        p.controller.walkSpeed=0.82f; p.controller.runSpeed=1.10f;
        p.maximumHealth=125.0f;
    } else if(type=="brute") {
        p.controller.viewRange=16.0f; p.controller.hearingRange=8.0f;
        p.controller.walkSpeed=0.88f; p.controller.runSpeed=1.18f;
        p.maximumHealth=160.0f;
    } else {
        p.controller.viewRange=16.0f; p.controller.hearingRange=8.0f;
        p.controller.walkSpeed=0.98f; p.controller.runSpeed=1.28f;
        p.maximumHealth=100.0f;
    }
    p.controller.attackRange=3.0f;
    return p;
}
}
