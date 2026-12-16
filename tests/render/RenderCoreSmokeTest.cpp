#include "renderer/camera/Camera3D.h"
#include "renderer/pipeline/Visibility.h"
#include "renderer/geometry/Mesh.h"
#include "renderer/assets/ObjLoader.h"
#include <cassert>
#include <cmath>
int main(){using namespace aid2d::render;Camera3D c;c.setPerspective(70,1.5f,.1f,100);c.setPosition({0,0,0});c.setRotation(0,0);auto vp=c.viewProjection();Frustum f;f.extract(vp);assert(f.intersectsSphere({0,0,-5},1));assert(!f.intersectsSphere({100,0,-5},1));assert(selectLod(1,{5,10,20})==LodLevel::Lod0);auto cube=makeCube();assert(cube.valid()&&cube.vertices.size()==24&&cube.indices.size()==36);auto sphere=makeSphere(8,12);assert(sphere.valid());auto cyl=makeCylinder(12);assert(cyl.valid());auto obj=loadObj("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");assert(obj.success&&obj.mesh.indices.size()==3);assert(obj.mesh.vertices[0].normal[2]>0.9f);assert(obj.mesh.vertices[0].tangent[0]>0.9f);auto multi=loadObj("v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nusemtl stone\nf 1 2 3 4\nusemtl metal\nf -4 -2 -1\n");assert(multi.success&&multi.mesh.subMeshes.size()==2&&multi.mesh.subMeshes[0].indexCount==6);auto bad=loadObj("v 0 0 0\nf 1 2 3\n");assert(!bad.success);}
