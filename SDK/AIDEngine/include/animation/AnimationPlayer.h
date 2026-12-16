#pragma once

#include <cstddef>
#include <cstdint>

namespace aid2d {

// A reusable animation clip. Frame indices address columns in a sprite sheet;
// the caller chooses the row (for example, the character's facing direction).
struct AnimationClip {
    const std::uint16_t* frames = nullptr;
    std::size_t frameCount = 0;
    float secondsPerFrame = 0.1f;
    bool looping = true;
};

class AnimationPlayer {
public:
    void reset();
    void play(const AnimationClip& clip, bool restart = false);
    void update(float deltaSeconds);

    std::uint16_t frame() const;
    bool finished() const { return finished_; }
    bool playing() const { return clip_ != nullptr && clip_->frameCount > 0 && clip_->frames != nullptr; }
    float elapsed() const { return elapsed_; }

private:
    const AnimationClip* clip_ = nullptr;
    std::size_t frameCursor_ = 0;
    float frameTimer_ = 0.0f;
    float elapsed_ = 0.0f;
    bool finished_ = false;
};

} // namespace aid2d
