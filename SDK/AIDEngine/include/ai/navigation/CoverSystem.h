#pragma once
#include "../AIController.h"
#include <vector>

namespace aid2d::ai {
struct CoverObstacle { Vec2 center{}; float halfWidth=0.5f; float halfDepth=0.5f; };
struct CoverQuery {
    Vec2 actorPosition{};
    Vec2 threatPosition{};
    float searchRadius=8.0f;
    float minimumThreatDistance=1.2f;
    float maximumThreatDistance=8.0f;
};
struct CoverResult { Vec2 position{}; float score=0.0f; bool found=false; };
class CoverSystem {
public:
    CoverResult findBestCover(const CoverQuery& query,
                              const std::vector<CoverObstacle>& obstacles) const;
};
}
