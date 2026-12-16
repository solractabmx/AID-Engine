#pragma once
#include <cstdint>
#include <vector>

namespace aid2d::ai {
struct GridPoint { int x=0, z=0; };
struct WorldPoint { float x=0.0f, z=0.0f; };
class NavigationGrid {
public:
    NavigationGrid() = default;
    NavigationGrid(int width, int height, float cellSize, float originX, float originZ);
    void reset(int width, int height, float cellSize, float originX, float originZ);
    void setBlocked(int x, int z, bool blocked);
    bool isBlocked(int x, int z) const;
    bool worldToCell(float x, float z, GridPoint& out) const;
    WorldPoint cellToWorld(int x, int z) const;
    bool findPath(float sx, float sz, float tx, float tz, std::vector<GridPoint>& out, int maxExpanded=4096) const;
    int width() const { return width_; }
    int height() const { return height_; }
private:
    int width_=0,height_=0; float cellSize_=1,originX_=0,originZ_=0;
    std::vector<std::uint8_t> blocked_;
};
}
