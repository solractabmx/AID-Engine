#include "AndroidPlatform.h"

namespace aid2d {

bool AndroidPlatform::attach(void* nativeWindow) {
    auto* window = static_cast<ANativeWindow*>(nativeWindow);
    if (!window) return false;
    window_ = window;
    if (!egl_.create(window_)) {
        window_ = nullptr;
        return false;
    }
    return true;
}

void AndroidPlatform::detach() {
    egl_.destroy();
    window_ = nullptr;
}

bool AndroidPlatform::present() const {
    return egl_.swapBuffers();
}

std::pair<int, int> AndroidPlatform::surfaceSize() const {
    return {egl_.width(), egl_.height()};
}

} // namespace aid2d
