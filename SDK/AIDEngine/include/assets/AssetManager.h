#pragma once

#include <android/asset_manager.h>
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
#include <utility>

namespace aid2d {

struct ImageRGBA {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> pixels;
    bool valid() const {
        return width > 0 && height > 0 &&
               pixels.size() == static_cast<std::size_t>(width) *
                                static_cast<std::size_t>(height) * 4U;
    }
};

class AssetManager {
public:
    explicit AssetManager(AAssetManager* manager) : manager_(manager) {}
    bool readBytes(const std::string& path, std::vector<std::uint8_t>& output) const;
    void setExternalAssetRoot(std::string root) { externalAssetRoot_ = std::move(root); }
    bool loadPng(const std::string& path, ImageRGBA& output) const;
    bool loadPngFile(const std::string& absolutePath, ImageRGBA& output) const;

private:
    AAssetManager* manager_ = nullptr; // Borrowed from the Java AssetManager for the engine lifetime.
    std::string externalAssetRoot_;
};

} // namespace aid2d
