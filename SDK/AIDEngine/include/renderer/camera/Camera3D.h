#pragma once
#include <array>
namespace aid2d::render {
struct Vec3 {float x=0,y=0,z=0;}; struct Mat4 {float v[16]{};};
class Camera3D {
public: void setPerspective(float fovDegrees,float aspect,float nearPlane,float farPlane); void setOrthographic(float left,float right,float bottom,float top,float nearPlane,float farPlane); void setPosition(Vec3 p){position_=p;dirty_=true;} void setRotation(float yawRadians,float pitchRadians); Vec3 position()const{return position_;} Mat4 view()const; Mat4 projection()const{return projection_;} Mat4 viewProjection()const; Vec3 forward()const; float fovDegrees()const{return fov_;}
private: Vec3 position_{};float yaw_=0,pitch_=0,fov_=70;Mat4 projection_{};mutable Mat4 view_{};mutable bool dirty_=true; bool orthographic_=false;
};
}
