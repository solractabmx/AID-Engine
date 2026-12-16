#include "AnimationPlayer.h"

#include <algorithm>
#include <cmath>

namespace aid2d {

void AnimationPlayer::reset() {
    clip_ = nullptr;
    frameCursor_ = 0;
    frameTimer_ = 0.0f;
    elapsed_ = 0.0f;
    finished_ = false;
}

void AnimationPlayer::play(const AnimationClip& clip, bool restart) {
    const bool sameClip = clip_ == &clip;
    if (sameClip && !restart && !finished_) return;

    clip_ = &clip;
    frameCursor_ = 0;
    frameTimer_ = 0.0f;
    elapsed_ = 0.0f;
    finished_ = clip.frameCount == 0 || clip.frames == nullptr;
    if (finished_) clip_ = nullptr;
}

void AnimationPlayer::update(float deltaSeconds) {
    if (!playing() || finished_) return;

    const float dt = std::isfinite(deltaSeconds)
        ? std::clamp(deltaSeconds, 0.0f, 0.25f)
        : 0.0f;
    const float frameDuration = std::isfinite(clip_->secondsPerFrame)
        ? std::max(clip_->secondsPerFrame, 0.001f)
        : 0.1f;
    elapsed_ += dt;
    frameTimer_ += dt;

    // Consume every elapsed frame so animation speed remains deterministic
    // when a render frame takes longer than one animation frame.
    while (frameTimer_ >= frameDuration && !finished_) {
        frameTimer_ -= frameDuration;
        if (frameCursor_ + 1 < clip_->frameCount) {
            ++frameCursor_;
        } else if (clip_->looping) {
            frameCursor_ = 0;
        } else {
            frameCursor_ = clip_->frameCount - 1;
            finished_ = true;
            frameTimer_ = 0.0f;
        }
    }
}

std::uint16_t AnimationPlayer::frame() const {
    if (!playing()) return 0;
    const std::size_t safeIndex = std::min(frameCursor_, clip_->frameCount - 1);
    return clip_->frames[safeIndex];
}

} // namespace aid2d
