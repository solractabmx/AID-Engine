#pragma once
#include <array>
#include <cstddef>

namespace aid2d::ai {
enum class BTStatus : unsigned char { Success, Failure, Running };
class BTNode {
public:
    virtual ~BTNode() = default;
    virtual BTStatus tick(float dt) = 0;
    virtual void reset() = 0;
};
class BTAction final : public BTNode {
public:
    using Callback = BTStatus(*)(void*,float);
    BTAction(Callback callback, void* context) : callback_(callback), context_(context) {}
    BTStatus tick(float dt) override { return callback_?callback_(context_,dt):BTStatus::Failure; }
    void reset() override {}
private:
    Callback callback_ = nullptr;
    void* context_ = nullptr;
};
class BTSequence final : public BTNode {
public:
    static constexpr std::size_t MaxChildren=16;
    bool add(BTNode* node) {
        if(!node || count_>=MaxChildren) return false;
        children_[count_++]=node; return true;
    }
    BTStatus tick(float dt) override {
        while(cursor_<count_) {
            const BTStatus s=children_[cursor_]->tick(dt);
            if(s==BTStatus::Running) return s;
            if(s==BTStatus::Failure) { reset(); return s; }
            ++cursor_;
        }
        reset(); return BTStatus::Success;
    }
    void reset() override { for(std::size_t i=0;i<count_;++i) children_[i]->reset(); cursor_=0; }
private:
    std::array<BTNode*,MaxChildren> children_{};
    std::size_t count_=0,cursor_=0;
};
class BTSelector final : public BTNode {
public:
    static constexpr std::size_t MaxChildren=16;
    bool add(BTNode* node) {
        if(!node || count_>=MaxChildren) return false;
        children_[count_++]=node; return true;
    }
    BTStatus tick(float dt) override {
        while(cursor_<count_) {
            const BTStatus s=children_[cursor_]->tick(dt);
            if(s==BTStatus::Running) return s;
            if(s==BTStatus::Success) { reset(); return s; }
            ++cursor_;
        }
        reset(); return BTStatus::Failure;
    }
    void reset() override { for(std::size_t i=0;i<count_;++i) children_[i]->reset(); cursor_=0; }
private:
    std::array<BTNode*,MaxChildren> children_{};
    std::size_t count_=0,cursor_=0;
};
}
