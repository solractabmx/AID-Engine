#pragma once
#include "../world/World.h"
#include <vector>

namespace aid2d::ai {
class NavigationMeshPathfinder {
public:
    bool findPath(const std::vector<NavigationPolygon>& polygons, float sx, float sz,
                  float tx, float tz, std::vector<Vec3>& out, int maxExpanded=2048) const;
};
}
