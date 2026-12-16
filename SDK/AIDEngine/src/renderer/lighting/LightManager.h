#pragma once
#include <array>
#include <vector>
#include <cstddef>
namespace aid2d::render {
enum class LightType{Directional,Point,Spot};
struct Light {LightType type=LightType::Point;std::array<float,3> position{0,0,0},direction{0,-1,0},color{1,1,1};float intensity=1,range=8,innerCone=.8f,outerCone=.6f;bool enabled=true,castsShadow=false;};
class LightManager {public:void setAmbient(float r,float g,float b){ambient_={r,g,b};}const std::array<float,3>&ambient()const{return ambient_;}void clear(){lights_.clear();}void add(const Light&l){if(lights_.size()<capacity_)lights_.push_back(l);}const std::vector<Light>&lights()const{return lights_;}void setCapacity(std::size_t n){capacity_=n;if(lights_.size()>n)lights_.resize(n);}std::size_t capacity()const{return capacity_;}private:std::array<float,3>ambient_{.18f,.18f,.18f};std::vector<Light>lights_;std::size_t capacity_=64;};
}
