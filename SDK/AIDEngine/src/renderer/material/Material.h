#pragma once
#include <array>
#include <string>
#include <unordered_map>
#include <cstdint>
namespace aid2d::render {
enum class TextureSlot:std::uint8_t{BaseColor,Normal,MetallicRoughness,Occlusion,Emissive};
struct Material {std::string name;std::array<float,4> baseColor{1,1,1,1};std::array<float,3> emissive{0,0,0};float metallic=0,roughness=1,occlusion=1,alphaCutoff=.5f;bool transparent=false,doubleSided=false,unlit=false;std::unordered_map<TextureSlot,std::string> textures;};
}
