#include "CoverSystem.h"
#include <algorithm>
#include <cmath>

namespace aid2d::ai {
CoverResult CoverSystem::findBestCover(const CoverQuery& q,const std::vector<CoverObstacle>& obstacles) const {
    CoverResult best{};
    const float maxR=std::max(0.5f,q.searchRadius);
    for(const auto& o:obstacles) {
        const float dx=o.center.x-q.threatPosition.x, dz=o.center.z-q.threatPosition.z;
        const float len=std::sqrt(dx*dx+dz*dz);
        if(len<0.001f) continue;
        const float nx=dx/len,nz=dz/len;
        const float offset=std::max(o.halfWidth,o.halfDepth)+0.75f;
        const Vec2 candidate{o.center.x+nx*offset,o.center.z+nz*offset};
        bool overlapsObstacle=false;
        for(const auto& other:obstacles) {
            if(std::fabs(candidate.x-other.center.x)<other.halfWidth+0.32f &&
               std::fabs(candidate.z-other.center.z)<other.halfDepth+0.32f) {
                overlapsObstacle=true; break;
            }
        }
        if(overlapsObstacle) continue;
        const float ax=candidate.x-q.actorPosition.x, az=candidate.z-q.actorPosition.z;
        const float actorDistance=std::sqrt(ax*ax+az*az);
        const float threatDistance=std::sqrt((candidate.x-q.threatPosition.x)*(candidate.x-q.threatPosition.x)+
                                             (candidate.z-q.threatPosition.z)*(candidate.z-q.threatPosition.z));
        if(actorDistance>maxR || threatDistance<q.minimumThreatDistance ||
           threatDistance>q.maximumThreatDistance) continue;
        const float distanceScore=1.0f-actorDistance/maxR;
        const float separationScore=std::clamp(threatDistance/q.maximumThreatDistance,0.0f,1.0f);
        const float score=distanceScore*0.55f+separationScore*0.45f;
        if(score>best.score) best={candidate,score,true};
    }
    return best;
}
}
