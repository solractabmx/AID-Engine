#pragma once

namespace aid2d {

// Platform-independent fixed-step accumulator for deterministic game updates.
class FixedStepClock {
public:
    explicit FixedStepClock(float fixedDeltaSeconds = 1.0f / 60.0f,
                            int maxStepsPerFrame = 5,
                            float maxFrameDeltaSeconds = 0.25f);

    // Adds a measured frame duration. Excessive stalls are clamped to avoid a spiral of death.
    void beginFrame(float frameDeltaSeconds);

    // Returns true while a fixed update can be consumed.
    bool consumeStep();
    void finishFrame();

    float fixedDeltaSeconds() const { return fixedDeltaSeconds_; }
    float interpolationAlpha() const;
    float droppedTimeSeconds() const { return droppedTimeSeconds_; }
    int stepsThisFrame() const { return stepsThisFrame_; }
    void reset();

private:
    float fixedDeltaSeconds_;
    float maxFrameDeltaSeconds_;
    float accumulator_ = 0.0f;
    float droppedTimeSeconds_ = 0.0f;
    int maxStepsPerFrame_;
    int stepsThisFrame_ = 0;
};

} // namespace aid2d
