#pragma once

namespace aid2d {

struct Vector2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct RectF {
    float left = 0.0f;
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;
};

class Camera2D {
public:
    void setViewport(float width, float height);
    void setPosition(float x, float y);
    void setZoom(float zoom);
    void follow(float targetX, float targetY, float deltaSeconds,
                float smoothing = 10.0f);

    Vector2 worldToScreen(float worldX, float worldY) const;
    Vector2 screenToWorld(float screenX, float screenY) const;
    RectF visibleWorldBounds() const;

    float x() const { return position_.x; }
    float y() const { return position_.y; }
    float zoom() const { return zoom_; }
    float viewportWidth() const { return viewportWidth_; }
    float viewportHeight() const { return viewportHeight_; }

private:
    Vector2 position_{0.0f, 0.0f};
    float viewportWidth_ = 1.0f;
    float viewportHeight_ = 1.0f;
    float zoom_ = 1.0f;
};

} // namespace aid2d
