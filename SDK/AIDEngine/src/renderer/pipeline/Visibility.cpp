#include "Visibility.h"
#include <cmath>
namespace aid2d::render {void Frustum::extract(const Mat4&m){const float r[6][4]={{m.v[3]+m.v[0],m.v[7]+m.v[4],m.v[11]+m.v[8],m.v[15]+m.v[12]},{m.v[3]-m.v[0],m.v[7]-m.v[4],m.v[11]-m.v[8],m.v[15]-m.v[12]},{m.v[3]+m.v[1],m.v[7]+m.v[5],m.v[11]+m.v[9],m.v[15]+m.v[13]},{m.v[3]-m.v[1],m.v[7]-m.v[5],m.v[11]-m.v[9],m.v[15]-m.v[13]},{m.v[3]+m.v[2],m.v[7]+m.v[6],m.v[11]+m.v[10],m.v[15]+m.v[14]},{m.v[3]-m.v[2],m.v[7]-m.v[6],m.v[11]-m.v[10],m.v[15]-m.v[14]}};for(int i=0;i<6;i++){float l=std::sqrt(r[i][0]*r[i][0]+r[i][1]*r[i][1]+r[i][2]*r[i][2]);if(l<1e-8f)l=1;planes_[i]={r[i][0]/l,r[i][1]/l,r[i][2]/l,r[i][3]/l};}}
bool Frustum::intersectsSphere(Vec3 c,float radius)const{for(const auto&p:planes_)if(p.x*c.x+p.y*c.y+p.z*c.z+p.w < -radius)return false;return true;}
bool Frustum::intersectsAabb(Vec3 mn,Vec3 mx)const{for(const auto&p:planes_){Vec3 v{p.x>=0?mx.x:mn.x,p.y>=0?mx.y:mn.y,p.z>=0?mx.z:mn.z};if(p.x*v.x+p.y*v.y+p.z*v.z+p.w<0)return false;}return true;}
LodLevel selectLod(float d,const std::array<float,3>&t){if(d<t[0])return LodLevel::Lod0;if(d<t[1])return LodLevel::Lod1;if(d<t[2])return LodLevel::Lod2;return LodLevel::Lod3;}}
