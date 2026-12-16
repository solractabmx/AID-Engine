#pragma once
#include <cstdint>

namespace aid2d::ai {
enum class State : unsigned char { Idle, Patrol, Investigate, Alert, Chase, Attack, Search, Retreat, Dead };
struct Vec2 { float x=0.0f, z=0.0f; };
struct Config {
    float walkSpeed=0.9f, runSpeed=1.6f, viewRange=16.0f, viewHalfAngle=0.85f;
    float attackRange=3.0f, loseSightSeconds=4.0f, searchSeconds=3.5f;
    float hearingRange=8.0f, alertness=1.0f;
};
struct Input {
    Vec2 position{}, facing{0.0f,-1.0f}, player{};
    Vec2 lastKnownPlayer{};
    bool hasLastKnownPlayer=false;
    float dt=1.0f/60.0f, illumination=1.0f, playerNoise=0.0f;
    bool lineOfSight=false, alive=true, damaged=false;
};
struct Output {
    State state=State::Idle;
    Vec2 move{};
    Vec2 lookAt{};
    bool canAttack=false, sawPlayer=false, heardPlayer=false;
    float confidence=0.0f;
};
class Controller {
public:
    explicit Controller(Config config={}) : config_(config) {}
    Output update(const Input& input);
    void reset();
    State state() const { return state_; }
private:
    Config config_{};
    State state_=State::Idle;
    Vec2 lastKnown_{};
    float lostSight_=0.0f, searchTimer_=0.0f, alertTimer_=0.0f;
    bool hasLastKnown_=false;
};
}
