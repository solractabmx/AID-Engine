#include "TileMap.h"

#include "../assets/AssetManager.h"
#include "../renderer/Camera2D.h"
#include "../renderer/SpriteBatch.h"
#include "../renderer/TextureManager.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cmath>
#include <string>
#include <vector>

namespace aid2d {

bool TileMap::loadCsv(const AssetManager& assets, const std::string& path,
                      float tileSize) {
    std::vector<std::uint8_t> bytes;
    if (!assets.readBytes(path, bytes) || !std::isfinite(tileSize) || tileSize <= 0.0f) return false;

    const std::string text(bytes.begin(), bytes.end());
    std::vector<std::uint8_t> parsed;
    int rowWidth = -1;
    int rowCount = 0;
    std::size_t cursor = 0;

    while (cursor < text.size()) {
        const std::size_t lineEnd = text.find('\n', cursor);
        const std::size_t end = lineEnd == std::string::npos ? text.size() : lineEnd;
        std::string line = text.substr(cursor, end - cursor);
        if (!line.empty() && line.back() == '\r') line.pop_back();

        if (!line.empty()) {
            int currentWidth = 0;
            std::size_t tokenStart = 0;
            while (tokenStart <= line.size()) {
                const std::size_t comma = line.find(',', tokenStart);
                const std::size_t tokenEnd = comma == std::string::npos ? line.size() : comma;
                std::string token = line.substr(tokenStart, tokenEnd - tokenStart);
                const auto first = token.find_first_not_of(" \t");
                const auto last = token.find_last_not_of(" \t");
                if (first == std::string::npos) return false;
                token = token.substr(first, last - first + 1);
                char* parseEnd = nullptr;
                const long value = std::strtol(token.c_str(), &parseEnd, 10);
                if (!parseEnd || *parseEnd != '\0' || value < 0 || value > 255) return false;
                if (currentWidth >= 512 || parsed.size() >= 512U * 512U) return false;
                parsed.push_back(static_cast<std::uint8_t>(value));
                ++currentWidth;
                if (comma == std::string::npos) break;
                tokenStart = comma + 1;
            }

            if (rowWidth < 0) rowWidth = currentWidth;
            if (currentWidth != rowWidth || rowWidth <= 0) return false;
            ++rowCount;
            if (rowCount > 512 || currentWidth > 512 || parsed.size() > 512U * 512U) return false;
        }

        if (lineEnd == std::string::npos) break;
        cursor = lineEnd + 1;
    }

    if (rowWidth <= 0 || rowCount <= 0 ||
        parsed.size() != static_cast<std::size_t>(rowWidth) * rowCount) return false;

    width_ = rowWidth;
    height_ = rowCount;
    tileSize_ = tileSize;
    chunks_.clear(); chunkMode_ = false;
    tiles_.swap(parsed);
    return true;
}

void TileMap::createDemo(int width, int height, float tileSize) {
    width_ = std::clamp(width, 1, 512);
    height_ = std::clamp(height, 1, 512);
    tileSize_ = std::isfinite(tileSize) && tileSize > 0.0f ? std::max(tileSize, 1.0f) : 1.0f;
    chunks_.clear(); chunkMode_ = false;
    tiles_.assign(static_cast<std::size_t>(width_) * height_, 1);

    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            if (x == 0 || y == 0 || x == width_ - 1 || y == height_ - 1)
                tiles_[static_cast<std::size_t>(y) * width_ + x] = 2;
        }
    }
}

std::uint64_t TileMap::localKey(int x, int y) {
    const auto lx = static_cast<std::uint32_t>(x);
    const auto ly = static_cast<std::uint32_t>(y);
    return (static_cast<std::uint64_t>(ly) << 32u) | lx;
}

void TileMap::setTile(int x, int y, std::uint8_t tile) {
    if (tile == 0) { eraseTile(x, y); return; }
    chunkMode_ = true;
    const ChunkKey key{static_cast<int>(std::floor(static_cast<double>(x) / kChunkSize)),
                       static_cast<int>(std::floor(static_cast<double>(y) / kChunkSize))};
    chunks_[key].cells[localKey(x, y)] = tile;
}

void TileMap::eraseTile(int x, int y) {
    const ChunkKey key{static_cast<int>(std::floor(static_cast<double>(x) / kChunkSize)),
                       static_cast<int>(std::floor(static_cast<double>(y) / kChunkSize))};
    const auto it = chunks_.find(key);
    if (it == chunks_.end()) return;
    it->second.cells.erase(localKey(x, y));
    if (it->second.cells.empty()) chunks_.erase(it);
}

std::size_t TileMap::cellCount() const {
    if (!chunkMode_) return tiles_.size();
    std::size_t total=0; for (const auto& entry : chunks_) total += entry.second.cells.size(); return total;
}

int TileMap::tileAt(int x, int y) const {
    if (chunkMode_) {
        const ChunkKey key{static_cast<int>(std::floor(static_cast<double>(x) / kChunkSize)),
                           static_cast<int>(std::floor(static_cast<double>(y) / kChunkSize))};
        const auto chunk=chunks_.find(key); if(chunk==chunks_.end()) return 0;
        const auto cell=chunk->second.cells.find(localKey(x,y));
        return cell==chunk->second.cells.end()?0:static_cast<int>(cell->second);
    }
    if (x < 0 || y < 0 || x >= width_ || y >= height_) return 0;
    return tiles_[static_cast<std::size_t>(y) * width_ + x];
}

void TileMap::draw(SpriteBatch& batch, const TextureManager& textures,
                   const Camera2D& camera) const {
    if (tileSize_ <= 0.0f) return;
    const RectF visible = camera.visibleWorldBounds();
    const int firstX = static_cast<int>(std::floor(visible.left / tileSize_));
    const int firstY = static_cast<int>(std::floor(visible.top / tileSize_));
    const int lastX = static_cast<int>(std::floor(visible.right / tileSize_));
    const int lastY = static_cast<int>(std::floor(visible.bottom / tileSize_));
    // Bound a single frame's work even if a corrupted camera produces an enormous viewport.
    if (static_cast<long long>(lastX)-firstX > 2048 || static_cast<long long>(lastY)-firstY > 2048) return;
    const GLuint floorTexture = textures.get("textures/demo_tile.png");
    for (int y = firstY; y <= lastY; ++y) {
        for (int x = firstX; x <= lastX; ++x) {
            const int id = tileAt(x, y);
            if (id == 0) continue;
            const float px = static_cast<float>(x) * tileSize_;
            const float py = static_cast<float>(y) * tileSize_;
            if (id == 1) {
                batch.setTexture(floorTexture);
                batch.drawTexturedQuad(px, py, tileSize_, tileSize_,
                    0.0f, 0.0f, 1.0f, 1.0f, 0.92f, 0.96f, 0.94f, 1.0f);
            } else {
                batch.setTexture(0);
                batch.drawRect(px, py, tileSize_, tileSize_, 0.30f, 0.25f, 0.20f, 1.0f);
            }
        }
    }
    batch.setTexture(0);
}

} // namespace aid2d
