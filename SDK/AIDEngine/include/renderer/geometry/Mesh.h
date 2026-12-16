#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <GLES3/gl3.h>
namespace aid2d::render {
struct Vertex {float position[3]{};float normal[3]{};float uv[2]{};float tangent[4]{1,0,0,1};};
struct Bounds {float min[3]{},max[3]{},center[3]{},radius=0;};
struct SubMesh {std::uint32_t firstIndex=0,indexCount=0,materialIndex=0;};
struct MeshData {std::vector<Vertex> vertices;std::vector<std::uint32_t> indices;std::vector<SubMesh> subMeshes;Bounds bounds{};bool valid()const{return !vertices.empty()&&indices.size()>=3; } void calculateBounds();};
class GpuMesh {public:GpuMesh()=default;~GpuMesh();GpuMesh(const GpuMesh&)=delete;GpuMesh&operator=(const GpuMesh&)=delete;GpuMesh(GpuMesh&&)noexcept;GpuMesh&operator=(GpuMesh&&)noexcept;bool upload(const MeshData&);void release();void draw()const;bool valid()const{return vao_!=0;}std::size_t gpuBytes()const{return gpuBytes_;} GLsizei indexCount()const{return indexCount_;}private:GLuint vao_=0,vbo_=0,ibo_=0;GLsizei indexCount_=0;std::size_t gpuBytes_=0;};
MeshData makeCube();MeshData makePlane();MeshData makeSphere(unsigned rings=12,unsigned sectors=16);MeshData makeCylinder(unsigned segments=16);
}
