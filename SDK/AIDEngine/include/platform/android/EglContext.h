#pragma once

#include <EGL/egl.h>
#include <android/native_window.h>

namespace aid2d {

class EglContext {
public:
    EglContext() = default;
    ~EglContext();

    bool create(ANativeWindow* window);
    void destroy();
    bool makeCurrent() const;
    bool swapBuffers() const;
    bool valid() const { return display_ != EGL_NO_DISPLAY && surface_ != EGL_NO_SURFACE; }

    int width() const { return width_; }
    int height() const { return height_; }
    int depthBits() const { return depthBits_; }

private:
    EGLDisplay display_ = EGL_NO_DISPLAY;
    EGLConfig config_ = nullptr;
    EGLSurface surface_ = EGL_NO_SURFACE;
    EGLContext context_ = EGL_NO_CONTEXT;
    int width_ = 0;
    int height_ = 0;
    int depthBits_ = 0;
};

} // namespace aid2d
