#include "Navigation.h"
#include <algorithm>
#include <cmath>
#include <queue>
#include <limits>

namespace aid2d::ai {
NavigationGrid::NavigationGrid(int w,int h,float c,float ox,float oz){reset(w,h,c,ox,oz);}
void NavigationGrid::reset(int w,int h,float c,float ox,float oz){width_=std::clamp(w,1,256);height_=std::clamp(h,1,256);cellSize_=std::max(.1f,c);originX_=ox;originZ_=oz;blocked_.assign(static_cast<std::size_t>(width_*height_),0);}
void NavigationGrid::setBlocked(int x,int z,bool b){if(x>=0&&z>=0&&x<width_&&z<height_)blocked_[static_cast<std::size_t>(z*width_+x)]=b?1:0;}
bool NavigationGrid::isBlocked(int x,int z)const{return x<0||z<0||x>=width_||z>=height_||blocked_[static_cast<std::size_t>(z*width_+x)]!=0;}
bool NavigationGrid::worldToCell(float x,float z,GridPoint&o)const{o.x=static_cast<int>(std::floor((x-originX_)/cellSize_));o.z=static_cast<int>(std::floor((z-originZ_)/cellSize_));return o.x>=0&&o.z>=0&&o.x<width_&&o.z<height_;}
WorldPoint NavigationGrid::cellToWorld(int x,int z)const{return {originX_+(static_cast<float>(x)+0.5f)*cellSize_,originZ_+(static_cast<float>(z)+0.5f)*cellSize_};}
bool NavigationGrid::findPath(float sx,float sz,float tx,float tz,std::vector<GridPoint>&out,int maxExpanded)const{
 out.clear();GridPoint s{},g{};if(!worldToCell(sx,sz,s)||!worldToCell(tx,tz,g)||isBlocked(s.x,s.z)||isBlocked(g.x,g.z))return false;
 const int n=width_*height_,start=s.z*width_+s.x,goal=g.z*width_+g.x;const float inf=std::numeric_limits<float>::infinity();
 std::vector<float> cost(static_cast<std::size_t>(n),inf);std::vector<int> parent(static_cast<std::size_t>(n),-1);std::vector<std::uint8_t> closed(static_cast<std::size_t>(n),0);
 struct Node{int id;float f;};struct Greater{bool operator()(const Node&a,const Node&b)const{return a.f>b.f;}};std::priority_queue<Node,std::vector<Node>,Greater> open;
 auto heuristic=[&](int id){int x=id%width_,z=id/width_;return static_cast<float>(std::abs(x-g.x)+std::abs(z-g.z));};cost[start]=0;open.push({start,heuristic(start)});int expanded=0;
 constexpr int dx[4]={1,-1,0,0},dz[4]={0,0,1,-1};
 while(!open.empty()&&expanded< std::clamp(maxExpanded,1,16384)){int id=open.top().id;open.pop();if(closed[id])continue;closed[id]=1;++expanded;if(id==goal)break;int x=id%width_,z=id/width_;for(int k=0;k<4;++k){int nx=x+dx[k],nz=z+dz[k];if(isBlocked(nx,nz))continue;int ni=nz*width_+nx;float nc=cost[id]+1.0f;if(nc<cost[ni]){cost[ni]=nc;parent[ni]=id;open.push({ni,nc+heuristic(ni)});}}}
 if (!closed[goal]) return false;
 for (int id=goal; id!=start; id=parent[id]) {
     if (id<0) return false;
     out.push_back({id%width_, id/width_});
 }
 std::reverse(out.begin(),out.end());
 return true;
}
}
