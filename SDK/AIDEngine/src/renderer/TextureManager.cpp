#include "TextureManager.h"
namespace aid2d {
bool TextureManager::loadPng(const AssetManager& assets, const std::string& path) {
    ImageRGBA image;
    if (!assets.loadPng(path,image) || !image.valid()) return false;
    GLuint texture=0;
    glGenTextures(1,&texture);
    if (!texture) return false;
    glBindTexture(GL_TEXTURE_2D,texture);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,image.width,image.height,0,
                 GL_RGBA,GL_UNSIGNED_BYTE,image.pixels.data());
    const GLenum error=glGetError();
    glBindTexture(GL_TEXTURE_2D,0);
    if (error!=GL_NO_ERROR) { glDeleteTextures(1,&texture); return false; }
    const auto old=textures_.find(path);
    if (old!=textures_.end()) glDeleteTextures(1,&old->second);
    textures_[path]=texture;
    return true;
}
GLuint TextureManager::get(const std::string& path) const {
    const auto it=textures_.find(path);
    return it==textures_.end()?0:it->second;
}
void TextureManager::clear() {
    for (const auto& item:textures_) if (item.second) glDeleteTextures(1,&item.second);
    textures_.clear();
}
} // namespace aid2d
