#include "NavigationMesh.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <unordered_map>

namespace aid2d::ai {
namespace {
Vec3 center(const NavigationPolygon& p){Vec3 c{};for(const auto& v:p.vertices){c.x+=v.x;c.z+=v.z;}const float n=static_cast<float>(p.vertices.size());if(n>0){c.x/=n;c.z/=n;}return c;}
bool contains(const NavigationPolygon& p,float x,float z){bool inside=false;for(std::size_t i=0,j=p.vertices.size()-1;i<p.vertices.size();j=i++){const auto&a=p.vertices[i];const auto&b=p.vertices[j];const bool cross=((a.z>z)!=(b.z>z))&&(x<(b.x-a.x)*(z-a.z)/(b.z-a.z+1e-12f)+a.x);if(cross)inside=!inside;}return inside;}
float distance(const Vec3&a,const Vec3&b){return std::hypot(a.x-b.x,a.z-b.z);}
}
bool NavigationMeshPathfinder::findPath(const std::vector<NavigationPolygon>& polygons,float sx,float sz,float tx,float tz,std::vector<Vec3>&out,int maxExpanded)const{
 out.clear();if(polygons.empty()||polygons.size()>2048)return false;
 std::unordered_map<std::string,std::size_t> index;index.reserve(polygons.size());for(std::size_t i=0;i<polygons.size();++i)index.emplace(polygons[i].id,i);
 auto nearest=[&](float x,float z){std::size_t best=0;float bestD=std::numeric_limits<float>::infinity();for(std::size_t i=0;i<polygons.size();++i){if(contains(polygons[i],x,z))return i;const Vec3 c=center(polygons[i]);const float d=std::hypot(c.x-x,c.z-z);if(d<bestD){bestD=d;best=i;}}return best;};
 const std::size_t start=nearest(sx,sz),goal=nearest(tx,tz);if(start==goal){out.push_back({tx,0.0f,tz});return true;}
 struct Node{std::size_t id;float f;};struct Greater{bool operator()(const Node&a,const Node&b)const{return a.f>b.f;}};
 std::priority_queue<Node,std::vector<Node>,Greater> open;std::vector<float> g(polygons.size(),std::numeric_limits<float>::infinity());std::vector<std::size_t> parent(polygons.size(),polygons.size());std::vector<unsigned char> closed(polygons.size(),0);
 const Vec3 goalCenter=center(polygons[goal]);g[start]=0;open.push({start,distance(center(polygons[start]),goalCenter)});int expanded=0;
 while(!open.empty()&&expanded<std::clamp(maxExpanded,1,8192)){const auto id=open.top().id;open.pop();if(closed[id])continue;closed[id]=1;++expanded;if(id==goal)break;const Vec3 from=center(polygons[id]);for(const auto& name:polygons[id].neighbors){const auto it=index.find(name);if(it==index.end())continue;const auto next=it->second;if(closed[next])continue;const float candidate=g[id]+distance(from,center(polygons[next]));if(candidate<g[next]){g[next]=candidate;parent[next]=id;open.push({next,candidate+distance(center(polygons[next]),goalCenter)});}}}
 if(!closed[goal])return false;std::vector<std::size_t> route;for(std::size_t at=goal;at!=start;at=parent[at]){if(at>=polygons.size())return false;route.push_back(at);}std::reverse(route.begin(),route.end());for(auto id:route)out.push_back(center(polygons[id]));out.back()={tx,0.0f,tz};return true;
}
}
