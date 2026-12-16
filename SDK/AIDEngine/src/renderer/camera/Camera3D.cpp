#include "Camera3D.h"
#include <algorithm>
#include <cmath>
namespace aid2d::render { namespace {constexpr float PI=3.14159265358979323846f;float dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}Vec3 norm(Vec3 a){float l=std::sqrt(dot(a,a));if(l<1e-6f)return {};return {a.x/l,a.y/l,a.z/l};}Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}Mat4 mul(const Mat4&a,const Mat4&b){Mat4 o{};for(int c=0;c<4;c++)for(int r=0;r<4;r++)for(int k=0;k<4;k++)o.v[c*4+r]+=a.v[k*4+r]*b.v[c*4+k];return o;}}
void Camera3D::setPerspective(float f,float a,float n,float z){fov_=std::clamp(f,1.0f,179.0f);a=std::max(a,0.001f);n=std::max(n,0.001f);z=std::max(z,n+0.01f);float q=1/std::tan(fov_*PI/360);projection_={};projection_.v[0]=q/a;projection_.v[5]=q;projection_.v[10]=(z+n)/(n-z);projection_.v[11]=-1;projection_.v[14]=2*z*n/(n-z);orthographic_=false;}
void Camera3D::setOrthographic(float l,float r,float b,float t,float n,float f){projection_={};projection_.v[0]=2/(r-l);projection_.v[5]=2/(t-b);projection_.v[10]=-2/(f-n);projection_.v[12]=-(r+l)/(r-l);projection_.v[13]=-(t+b)/(t-b);projection_.v[14]=-(f+n)/(f-n);projection_.v[15]=1;orthographic_=true;}
void Camera3D::setRotation(float y,float p){yaw_=y;pitch_=std::clamp(p,-1.5533f,1.5533f);dirty_=true;}
Vec3 Camera3D::forward()const{return norm({std::sin(yaw_)*std::cos(pitch_),std::sin(pitch_),-std::cos(yaw_)*std::cos(pitch_)});}
Mat4 Camera3D::view()const{if(!dirty_)return view_;Vec3 f=forward(),up0{0,1,0},s=norm(cross(f,up0)),u=cross(s,f);view_={};view_.v[0]=s.x;view_.v[1]=u.x;view_.v[2]=-f.x;view_.v[4]=s.y;view_.v[5]=u.y;view_.v[6]=-f.y;view_.v[8]=s.z;view_.v[9]=u.z;view_.v[10]=-f.z;view_.v[12]=-dot(s,position_);view_.v[13]=-dot(u,position_);view_.v[14]=dot(f,position_);view_.v[15]=1;dirty_=false;return view_;}
Mat4 Camera3D::viewProjection()const{return mul(projection_,view());}
}
