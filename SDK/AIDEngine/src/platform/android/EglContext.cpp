#include "EglContext.h"

#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <android/log.h>

namespace aid2d {
namespace {
constexpr const char* kLogTag = "DoomEngineEGL";
#define EGL_LOGI(...) __android_log_print(ANDROID_LOG_INFO, kLogTag, __VA_ARGS__)
#define EGL_LOGE(...) __android_log_print(ANDROID_LOG_ERROR, kLogTag, __VA_ARGS__)

void logEglFailure(const char* stage) {
    const EGLint error = eglGetError();
    EGL_LOGE("%s failed: EGL error 0x%04x", stage, error);
}

bool chooseDepthConfig(EGLDisplay display, EGLConfig* selected, EGLint requestedDepth,
                       EGLint* actualDepth) {
    const EGLint attributes[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, requestedDepth,
        EGL_STENCIL_SIZE, 0,
        EGL_NONE
    };

    EGLint count = 0;
    EGLConfig candidate = nullptr;
    if (eglChooseConfig(display, attributes, &candidate, 1, &count) != EGL_TRUE || count < 1) {
        return false;
    }

    EGLint depthBits = 0;
    if (eglGetConfigAttrib(display, candidate, EGL_DEPTH_SIZE, &depthBits) != EGL_TRUE ||
        depthBits < 16) {
        return false;
    }

    *selected = candidate;
    *actualDepth = depthBits;
    return true;
}
} // namespace

EglContext::~EglContext() {
    destroy();
}

bool EglContext::create(ANativeWindow* window) {
    destroy();
    if (!window) return false;

    display_ = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display_ == EGL_NO_DISPLAY) { logEglFailure("eglGetDisplay"); return false; }
    if (eglInitialize(display_, nullptr, nullptr) != EGL_TRUE) {
        logEglFailure("eglInitialize"); destroy(); return false;
    }

    // A depth buffer is mandatory for a 3D FPS scene. Request 24-bit first,
    // then fall back to 16-bit on GPUs that do not expose a 24-bit window config.
    if (!chooseDepthConfig(display_, &config_, 24, &depthBits_) &&
        !chooseDepthConfig(display_, &config_, 16, &depthBits_)) {
        EGL_LOGE("No EGL window config with a usable depth buffer (need >=16 bits)");
        destroy();
        return false;
    }
    EGL_LOGI("Selected EGL config with %d-bit depth buffer", depthBits_);

    const EGLint contextAttributes[] = {
        EGL_CONTEXT_CLIENT_VERSION, 3,
        EGL_NONE
    };
    context_ = eglCreateContext(display_, config_, EGL_NO_CONTEXT, contextAttributes);
    if (context_ == EGL_NO_CONTEXT) { logEglFailure("eglCreateContext (OpenGL ES 3)"); destroy(); return false; }

    surface_ = eglCreateWindowSurface(display_, config_, window, nullptr);
    if (surface_ == EGL_NO_SURFACE) { logEglFailure("eglCreateWindowSurface"); destroy(); return false; }

    if (!makeCurrent()) { logEglFailure("eglMakeCurrent"); destroy(); return false; }

    if (eglQuerySurface(display_, surface_, EGL_WIDTH, &width_) != EGL_TRUE ||
        eglQuerySurface(display_, surface_, EGL_HEIGHT, &height_) != EGL_TRUE || width_ <= 0 || height_ <= 0) {
        logEglFailure("eglQuerySurface"); destroy(); return false;
    }
    const char* vendor = reinterpret_cast<const char*>(glGetString(GL_VENDOR));
    const char* renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    const char* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    EGL_LOGI("OpenGL initialized: vendor=%s renderer=%s version=%s size=%dx%d",
             vendor ? vendor : "unknown", renderer ? renderer : "unknown",
             version ? version : "unknown", width_, height_);
    return true;
}

void EglContext::destroy() {
    if (display_ != EGL_NO_DISPLAY) {
        eglMakeCurrent(display_, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (surface_ != EGL_NO_SURFACE) eglDestroySurface(display_, surface_);
        if (context_ != EGL_NO_CONTEXT) eglDestroyContext(display_, context_);
        eglTerminate(display_);
    }
    display_ = EGL_NO_DISPLAY;
    surface_ = EGL_NO_SURFACE;
    context_ = EGL_NO_CONTEXT;
    config_ = nullptr;
    width_ = height_ = 0;
    depthBits_ = 0;
}

bool EglContext::makeCurrent() const {
    return valid() && eglMakeCurrent(display_, surface_, surface_, context_) == EGL_TRUE;
}

bool EglContext::swapBuffers() const {
    if (!valid()) return false;
    if (eglSwapBuffers(display_, surface_) == EGL_TRUE) return true;
    logEglFailure("eglSwapBuffers");
    return false;
}

} // namespace aid2d
