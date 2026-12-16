#include "ObjLoader.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <sstream>
#include <unordered_map>
namespace aid2d::render { namespace {
struct Key { int p=-1,t=-1,n=-1; bool operator==(const Key&o)const{return p==o.p&&t==o.t&&n==o.n;} };
struct Hash { std::size_t operator()(const Key&k)const { std::size_t h=std::size_t(k.p+1);h=h*16777619u+std::size_t(k.t+2);return h*16777619u+std::size_t(k.n+2); } };
int resolve(const std::string&s,std::size_t count){if(s.empty())return -1;char*e=nullptr;long n=std::strtol(s.c_str(),&e,10);if(e==s.c_str()||*e||n==0)return -2;long i=n>0?n-1:static_cast<long>(count)+n;return i>=0&&i<static_cast<long>(count)?static_cast<int>(i):-2;}
bool parse(const std::string&s,Key&k,std::size_t pc,std::size_t tc,std::size_t nc){
 auto a=s.find('/'),b=a==std::string::npos?std::string::npos:s.find('/',a+1);
 k.p=resolve(s.substr(0,a),pc);
 std::string t=a==std::string::npos?"":s.substr(a+1,(b==std::string::npos?s.size():b)-a-1);
 std::string n=b==std::string::npos?"":s.substr(b+1);
 k.t=t.empty()?-1:resolve(t,tc);k.n=n.empty()?-1:resolve(n,nc);
 return k.p>=0&&(t.empty()||k.t>=0)&&(n.empty()||k.n>=0);
}
using V3=std::array<float,3>;
V3 sub(V3 a,V3 b){return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};}
V3 cross(V3 a,V3 b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
float dot(V3 a,V3 b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
void norm(V3&v){float l=std::sqrt(dot(v,v));if(l>1e-8f)for(float&x:v)x/=l;}
}
ObjResult loadObj(const std::string&src){
 ObjResult out;std::istringstream in(src);std::string line,mat;
 std::vector<V3>p,n;std::vector<std::array<float,2>>uv;std::vector<bool>hasN;
 std::unordered_map<Key,std::uint32_t,Hash>map;std::uint32_t subStart=0,matIndex=0;
 auto close=[&](){auto end=static_cast<std::uint32_t>(out.mesh.indices.size());if(end>subStart)out.mesh.subMeshes.push_back({subStart,end-subStart,matIndex});subStart=end;};
 auto getMat=[&](const std::string&name){if(name.empty())return std::uint32_t(0);auto it=std::find(out.materialNames.begin(),out.materialNames.end(),name);if(it!=out.materialNames.end())return static_cast<std::uint32_t>(it-out.materialNames.begin());out.materialNames.push_back(name);return static_cast<std::uint32_t>(out.materialNames.size()-1);};
 while(std::getline(in,line)){std::istringstream s(line);std::string tag;s>>tag;if(tag.empty()||tag[0]=='#')continue;
  if(tag=="v"){V3 v{};if(!(s>>v[0]>>v[1]>>v[2])){out.error="Invalid OBJ position";return out;}p.push_back(v);}
  else if(tag=="vn"){V3 v{};if(!(s>>v[0]>>v[1]>>v[2])){out.error="Invalid OBJ normal";return out;}norm(v);n.push_back(v);}
  else if(tag=="vt"){std::array<float,2>v{};if(!(s>>v[0]>>v[1])){out.error="Invalid OBJ UV";return out;}uv.push_back(v);}
  else if(tag=="usemtl"){std::string name;s>>name;auto next=getMat(name);if(next!=matIndex){close();matIndex=next;}}
  else if(tag=="f"){std::vector<std::uint32_t>face;std::string tok;while(s>>tok){Key k;if(!parse(tok,k,p.size(),uv.size(),n.size())){out.error="Invalid OBJ face index: "+tok;return out;}auto it=map.find(k);if(it==map.end()){Vertex v{};for(int j=0;j<3;j++){v.position[j]=p[k.p][j];if(k.n>=0)v.normal[j]=n[k.n][j];}if(k.t>=0){v.uv[0]=uv[k.t][0];v.uv[1]=uv[k.t][1];}auto id=static_cast<std::uint32_t>(out.mesh.vertices.size());out.mesh.vertices.push_back(v);hasN.push_back(k.n>=0);map.emplace(k,id);face.push_back(id);}else face.push_back(it->second);}
   if(face.size()<3){out.error="OBJ face has fewer than three vertices";return out;}
   for(std::size_t i=1;i+1<face.size();++i){out.mesh.indices.push_back(face[0]);out.mesh.indices.push_back(face[i]);out.mesh.indices.push_back(face[i+1]);}
  }
 }
 close();if(!out.mesh.valid()){out.error="OBJ contains no renderable triangles";return out;}
 std::vector<V3>normal(out.mesh.vertices.size(),V3{0,0,0}),tangent(out.mesh.vertices.size(),V3{0,0,0}),bitangent(out.mesh.vertices.size(),V3{0,0,0});
 for(std::size_t i=0;i+2<out.mesh.indices.size();i+=3){auto ia=out.mesh.indices[i],ib=out.mesh.indices[i+1],ic=out.mesh.indices[i+2];auto&a=out.mesh.vertices[ia];auto&b=out.mesh.vertices[ib];auto&c=out.mesh.vertices[ic];
  V3 p0{a.position[0],a.position[1],a.position[2]},p1{b.position[0],b.position[1],b.position[2]},p2{c.position[0],c.position[1],c.position[2]};V3 e1=sub(p1,p0),e2=sub(p2,p0),fn=cross(e1,e2);
  for(auto id:{ia,ib,ic})if(!hasN[id])for(int j=0;j<3;j++)normal[id][j]+=fn[j];
  float du1=b.uv[0]-a.uv[0],dv1=b.uv[1]-a.uv[1],du2=c.uv[0]-a.uv[0],dv2=c.uv[1]-a.uv[1],det=du1*dv2-du2*dv1;
  if(std::fabs(det)>1e-8f){float q=1/det;V3 t{(e1[0]*dv2-e2[0]*dv1)*q,(e1[1]*dv2-e2[1]*dv1)*q,(e1[2]*dv2-e2[2]*dv1)*q};V3 bt{(e2[0]*du1-e1[0]*du2)*q,(e2[1]*du1-e1[1]*du2)*q,(e2[2]*du1-e1[2]*du2)*q};for(auto id:{ia,ib,ic})for(int j=0;j<3;j++){tangent[id][j]+=t[j];bitangent[id][j]+=bt[j];}}
 }
 for(std::size_t i=0;i<out.mesh.vertices.size();++i){auto&v=out.mesh.vertices[i];V3 nn{v.normal[0],v.normal[1],v.normal[2]};if(!hasN[i])nn=normal[i];norm(nn);if(dot(nn,nn)<1e-8f)nn={0,1,0};for(int j=0;j<3;j++)v.normal[j]=nn[j];V3 t=tangent[i];float nd=dot(nn,t);for(int j=0;j<3;j++)t[j]-=nn[j]*nd;norm(t);if(dot(t,t)<1e-8f){t=cross(std::fabs(nn[1])<.9f?V3{0,1,0}:V3{1,0,0},nn);norm(t);}float hand=dot(cross(nn,t),bitangent[i])<0?-1.0f:1.0f;for(int j=0;j<3;j++)v.tangent[j]=t[j];v.tangent[3]=hand;}
 out.mesh.calculateBounds();out.success=true;return out;
}
}
