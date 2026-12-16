#pragma once
#include "../geometry/Mesh.h"
#include <string>
#include <vector>
namespace aid2d::render {struct ObjResult{MeshData mesh;std::vector<std::string>materialNames;std::string error;bool success=false;};ObjResult loadObj(const std::string&source);}
