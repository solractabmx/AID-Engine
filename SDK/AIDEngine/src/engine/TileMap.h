#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>
#include <utility>

namespace aid2d {

class AssetManager;
class SpriteBatch;
class Camera2D;
class TextureManager;

class TileMap {
public:
    bool loadCsv(const AssetManager& assets, const std::string& path, float tileSize);
    void createDemo(int width, int height, float tileSize);

    int width() const { return width_; }
    int height() const { return height_; }
    float tileSize() const { return tileSize_; }
    int tileAt(int x, int y) const;
    void setTile(int x, int y, std::uint8_t tile);
    void eraseTile(int x, int y);
    std::size_t chunkCount() const { return chunks_.size(); }
    std::size_t cellCount() const;

    void draw(SpriteBatch& batch, const TextureManager& textures,
              const Camera2D& camera) const;

private:
    int width_ = 0;
    int height_ = 0;
    float tileSize_ = 48.0f;
    std::vector<std::uint8_t> tiles_;
    static constexpr int kChunkSize = 32;
    struct Chunk { std::unordered_map<std::uint64_t, std::uint8_t> cells; };
    struct ChunkKey { int x; int y; bool operator==(const ChunkKey& o) const { return x==o.x && y==o.y; } };
    struct ChunkHash { std::size_t operator()(const ChunkKey& k) const { return (static_cast<std::size_t>(static_cast<std::uint32_t>(k.x))*0x9E3779B1u) ^ static_cast<std::uint32_t>(k.y); } };
    std::unordered_map<ChunkKey, Chunk, ChunkHash> chunks_;
    bool chunkMode_ = false;
    static std::uint64_t localKey(int x, int y);
};

} // namespace aid2d
