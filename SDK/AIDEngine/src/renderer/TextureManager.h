#pragma once
#include "SpriteBatch.h"
#include "../assets/AssetManager.h"
#include <GLES3/gl3.h>
#include <string>
#include <unordered_map>

namespace aid2d {
class TextureManager {
public:
    bool loadPng(const AssetManager& assets, const std::string& path);
    GLuint get(const std::string& path) const;
    void clear();
private:
    std::unordered_map<std::string, GLuint> textures_;
};
} // namespace aid2d
