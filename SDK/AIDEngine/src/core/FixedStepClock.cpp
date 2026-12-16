#include "FixedStepClock.h"

#include <algorithm>
#include <cmath>

namespace aid2d {

FixedStepClock::FixedStepClock(float fixedDeltaSeconds,
                               int maxStepsPerFrame,
                               float maxFrameDeltaSeconds)
    : fixedDeltaSeconds_(std::isfinite(fixedDeltaSeconds)
                             ? std::max(fixedDeltaSeconds, 1.0f / 1000.0f)
                             : 1.0f / 60.0f),
      maxFrameDeltaSeconds_(std::isfinite(maxFrameDeltaSeconds)
                                ? std::max(maxFrameDeltaSeconds, fixedDeltaSeconds_)
                                : 0.25f),
      maxStepsPerFrame_(std::max(maxStepsPerFrame, 1)) {}

void FixedStepClock::beginFrame(float frameDeltaSeconds) {
    stepsThisFrame_ = 0;
    const float safeDelta = std::isfinite(frameDeltaSeconds)
                                ? std::max(frameDeltaSeconds, 0.0f)
                                : 0.0f;
    const float acceptedDelta = std::min(safeDelta, maxFrameDeltaSeconds_);
    droppedTimeSeconds_ += safeDelta - acceptedDelta;
    accumulator_ += acceptedDelta;
}

bool FixedStepClock::consumeStep() {
    if (stepsThisFrame_ >= maxStepsPerFrame_ ||
        accumulator_ + 0.0000001f < fixedDeltaSeconds_) {
        return false;
    }

    accumulator_ -= fixedDeltaSeconds_;
    ++stepsThisFrame_;
    return true;
}

void FixedStepClock::finishFrame() {
    // If the update budget was exhausted, discard whole pending steps but
    // preserve the fractional remainder for smooth interpolation.
    if (stepsThisFrame_ >= maxStepsPerFrame_ && accumulator_ >= fixedDeltaSeconds_) {
        const float retained = std::fmod(accumulator_, fixedDeltaSeconds_);
        droppedTimeSeconds_ += accumulator_ - retained;
        accumulator_ = retained;
    }
}

float FixedStepClock::interpolationAlpha() const {
    return std::clamp(accumulator_ / fixedDeltaSeconds_, 0.0f, 1.0f);
}

void FixedStepClock::reset() {
    accumulator_ = 0.0f;
    droppedTimeSeconds_ = 0.0f;
    stepsThisFrame_ = 0;
}

} // namespace aid2d
