#include "Camera2D.h"

#include <algorithm>
#include <cmath>

namespace aid2d {

void Camera2D::setViewport(float width, float height) {
    viewportWidth_ = std::isfinite(width) ? std::max(width, 1.0f) : 1.0f;
    viewportHeight_ = std::isfinite(height) ? std::max(height, 1.0f) : 1.0f;
}

void Camera2D::setPosition(float x, float y) {
    if (std::isfinite(x)) position_.x = x;
    if (std::isfinite(y)) position_.y = y;
}

void Camera2D::setZoom(float zoom) {
    if (!std::isfinite(zoom)) return;
    zoom_ = std::clamp(zoom, 0.5f, 3.0f);
}

void Camera2D::follow(float targetX, float targetY, float deltaSeconds,
                      float smoothing) {
    if (!std::isfinite(targetX) || !std::isfinite(targetY)) return;
    const float dt = std::clamp(deltaSeconds, 0.0f, 0.1f);
    const float speed = std::isfinite(smoothing) ? std::max(smoothing, 0.0f) : 0.0f;
    const float blend = 1.0f - std::exp(-speed * dt);
    position_.x += (targetX - position_.x) * blend;
    position_.y += (targetY - position_.y) * blend;
}

Vector2 Camera2D::worldToScreen(float worldX, float worldY) const {
    return {
        (worldX - position_.x) * zoom_ + viewportWidth_ * 0.5f,
        (worldY - position_.y) * zoom_ + viewportHeight_ * 0.5f
    };
}

Vector2 Camera2D::screenToWorld(float screenX, float screenY) const {
    const float inverseZoom = 1.0f / zoom_;
    return {
        (screenX - viewportWidth_ * 0.5f) * inverseZoom + position_.x,
        (screenY - viewportHeight_ * 0.5f) * inverseZoom + position_.y
    };
}

RectF Camera2D::visibleWorldBounds() const {
    const float halfWidth = viewportWidth_ * 0.5f / zoom_;
    const float halfHeight = viewportHeight_ * 0.5f / zoom_;
    return {
        position_.x - halfWidth,
        position_.y - halfHeight,
        position_.x + halfWidth,
        position_.y + halfHeight
    };
}

} // namespace aid2d
