#pragma once

#include "EglContext.h"
#include <android/native_window.h>
#include <utility>

namespace aid2d {

class AndroidPlatform {
public:
    bool attach(void* nativeWindow);
    void detach();
    bool present() const;
    std::pair<int, int> surfaceSize() const;

private:
    ANativeWindow* window_ = nullptr;
    EglContext egl_;
};

} // namespace aid2d
