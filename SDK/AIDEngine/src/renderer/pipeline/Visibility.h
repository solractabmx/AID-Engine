#pragma once
#include "../camera/Camera3D.h"
#include <array>
namespace aid2d::render {
struct Plane{float x=0,y=0,z=0,w=0;};
class Frustum {public:void extract(const Mat4&viewProjection);bool intersectsSphere(Vec3 center,float radius)const;bool intersectsAabb(Vec3 min,Vec3 max)const;private:std::array<Plane,6>planes_{};};
enum class LodLevel{Lod0,Lod1,Lod2,Lod3};LodLevel selectLod(float distance,const std::array<float,3>&thresholds);
}
