
#include "SpriteBatch.h"

#include <android/log.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace aid2d {

namespace {

constexpr const char* LOG_TAG = "AID2D";

// ============================================================
// SHADER COMPILATION
// ============================================================

GLuint compileShader(GLenum type, const char* source) {
    if (source == nullptr) {
        return 0;
    }

    const GLuint shader = glCreateShader(type);

    if (shader == 0) {
        return 0;
    }

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);

    if (compiled != GL_TRUE) {
        GLint logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);

        if (logLength > 1) {
            char log[1024] = {};

            glGetShaderInfoLog(
                shader,
                static_cast<GLsizei>(sizeof(log)),
                nullptr,
                log
            );

            __android_log_print(
                ANDROID_LOG_ERROR,
                LOG_TAG,
                "Shader compilation failed: %s",
                log
            );
        }

        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

} // namespace

// ============================================================
// SHADER PROGRAM
// ============================================================

bool SpriteBatch::createProgram() {

    static const char* vertexSource = R"(
        #version 300 es

        precision highp float;

        layout(location = 0) in vec2 aPosition;
        layout(location = 1) in vec2 aUV;
        layout(location = 2) in vec4 aColor;

        uniform vec2 uViewport;
        uniform vec2 uCameraPosition;
        uniform float uCameraZoom;

        out vec2 vUV;
        out vec4 vColor;

        void main() {
            vec2 safeViewport = max(uViewport, vec2(1.0));
            float safeZoom = max(uCameraZoom, 0.001);

            vec2 screen =
                (aPosition - uCameraPosition) * safeZoom
                + safeViewport * 0.5;

            vec2 clip = vec2(
                (screen.x / safeViewport.x) * 2.0 - 1.0,
                1.0 - (screen.y / safeViewport.y) * 2.0
            );

            gl_Position = vec4(clip, 0.0, 1.0);

            vUV = aUV;
            vColor = aColor;
        }
    )";

    static const char* fragmentSource = R"(
        #version 300 es

        precision mediump float;

        in vec2 vUV;
        in vec4 vColor;

        uniform sampler2D uTexture;

        out vec4 outColor;

        void main() {
            outColor = texture(uTexture, vUV) * vColor;
        }
    )";

    const GLuint vertexShader =
        compileShader(GL_VERTEX_SHADER, vertexSource);

    const GLuint fragmentShader =
        compileShader(GL_FRAGMENT_SHADER, fragmentSource);

    if (vertexShader == 0 || fragmentShader == 0) {
        if (vertexShader != 0) {
            glDeleteShader(vertexShader);
        }

        if (fragmentShader != 0) {
            glDeleteShader(fragmentShader);
        }

        return false;
    }

    program_ = glCreateProgram();

    if (program_ == 0) {
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return false;
    }

    glAttachShader(program_, vertexShader);
    glAttachShader(program_, fragmentShader);

    glLinkProgram(program_);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint linked = GL_FALSE;

    glGetProgramiv(
        program_,
        GL_LINK_STATUS,
        &linked
    );

    if (linked != GL_TRUE) {
        GLint logLength = 0;

        glGetProgramiv(
            program_,
            GL_INFO_LOG_LENGTH,
            &logLength
        );

        if (logLength > 1) {
            char log[1024] = {};

            glGetProgramInfoLog(
                program_,
                static_cast<GLsizei>(sizeof(log)),
                nullptr,
                log
            );

            __android_log_print(
                ANDROID_LOG_ERROR,
                LOG_TAG,
                "Program linking failed: %s",
                log
            );
        }

        glDeleteProgram(program_);
        program_ = 0;

        return false;
    }

    viewportLocation_ =
        glGetUniformLocation(program_, "uViewport");

    samplerLocation_ =
        glGetUniformLocation(program_, "uTexture");

    cameraPositionLocation_ =
        glGetUniformLocation(program_, "uCameraPosition");

    cameraZoomLocation_ =
        glGetUniformLocation(program_, "uCameraZoom");

    if (viewportLocation_ < 0 ||
        samplerLocation_ < 0 ||
        cameraPositionLocation_ < 0 ||
        cameraZoomLocation_ < 0) {

        __android_log_print(
            ANDROID_LOG_ERROR,
            LOG_TAG,
            "Required shader uniform not found."
        );

        glDeleteProgram(program_);
        program_ = 0;

        return false;
    }

    return true;
}

// ============================================================
// WHITE TEXTURE
// ============================================================

bool SpriteBatch::createWhiteTexture() {

    const unsigned char pixel[4] = {
        255, 255, 255, 255
    };

    glGenTextures(1, &texture_);

    if (texture_ == 0) {
        return false;
    }

    glBindTexture(GL_TEXTURE_2D, texture_);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_NEAREST
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_NEAREST
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_CLAMP_TO_EDGE
    );

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        1,
        1,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        pixel
    );

    glBindTexture(GL_TEXTURE_2D, 0);

    activeTexture_ = texture_;

    return glGetError() == GL_NO_ERROR;
}

// ============================================================
// INITIALIZATION
// ============================================================

bool SpriteBatch::initialize() {

    vertices_.clear();
    vertices_.reserve(kMaxQuads * 6);

    if (!createProgram()) {
        return false;
    }

    if (!createWhiteTexture()) {
        shutdown();
        return false;
    }

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);

    if (vao_ == 0 || vbo_ == 0) {
        shutdown();
        return false;
    }

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);

    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(
            kMaxQuads * 6 * sizeof(Vertex)
        ),
        nullptr,
        GL_DYNAMIC_DRAW
    );

    // Position
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        0,
        2,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(offsetof(Vertex, x))
    );

    // Texture coordinates
    glEnableVertexAttribArray(1);

    glVertexAttribPointer(
        1,
        2,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(offsetof(Vertex, u))
    );

    // Vertex color
    glEnableVertexAttribArray(2);

    glVertexAttribPointer(
        2,
        4,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(offsetof(Vertex, r))
    );

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    if (glGetError() != GL_NO_ERROR) {
        shutdown();
        return false;
    }

    return true;
}

// ============================================================
// SHUTDOWN
// ============================================================

void SpriteBatch::shutdown() {

    vertices_.clear();

    if (vbo_ != 0) {
        glDeleteBuffers(1, &vbo_);
    }

    if (vao_ != 0) {
        glDeleteVertexArrays(1, &vao_);
    }

    if (texture_ != 0) {
        glDeleteTextures(1, &texture_);
    }

    if (program_ != 0) {
        glDeleteProgram(program_);
    }

    vbo_ = 0;
    vao_ = 0;
    texture_ = 0;
    program_ = 0;
    activeTexture_ = 0;

    viewportLocation_ = -1;
    samplerLocation_ = -1;
    cameraPositionLocation_ = -1;
    cameraZoomLocation_ = -1;
}

// ============================================================
// VIEWPORT
// ============================================================

void SpriteBatch::setViewport(float width, float height) {

    viewportWidth_ =
        std::isfinite(width) && width > 0.0f
            ? width
            : 1.0f;

    viewportHeight_ =
        std::isfinite(height) && height > 0.0f
            ? height
            : 1.0f;
}

// ============================================================
// CAMERA
// ============================================================

void SpriteBatch::setCamera(
    float x,
    float y,
    float zoom
) {

    if (std::isfinite(x)) {
        cameraX_ = x;
    }

    if (std::isfinite(y)) {
        cameraY_ = y;
    }

    if (std::isfinite(zoom)) {
        cameraZoom_ = std::clamp(
            zoom,
            0.1f,
            10.0f
        );
    }
}

// ============================================================
// TEXTURE ATLAS
// ============================================================

bool SpriteBatch::uploadTextureAtlas(
    int width,
    int height,
    const unsigned char* rgbaPixels
) {

    if (width <= 0 ||
        height <= 0 ||
        rgbaPixels == nullptr ||
        texture_ == 0) {
        return false;
    }

    GLint maxTextureSize = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTextureSize);
    if (maxTextureSize > 0 && (width > maxTextureSize || height > maxTextureSize)) {
        return false;
    }

    // Upload only to the batch-owned atlas texture. activeTexture_ may refer
    // to an external texture selected for drawing and must never be overwritten.
    glBindTexture(GL_TEXTURE_2D, texture_);

    glPixelStorei(
        GL_UNPACK_ALIGNMENT,
        1
    );

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        width,
        height,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        rgbaPixels
    );

    glBindTexture(GL_TEXTURE_2D, 0);

    return glGetError() == GL_NO_ERROR;
}

// ============================================================
// TEXTURE SELECTION
// ============================================================

void SpriteBatch::setTexture(GLuint textureId) {

    const GLuint nextTexture =
        textureId != 0
            ? textureId
            : texture_;

    if (nextTexture == activeTexture_) {
        return;
    }

    flush();

    activeTexture_ = nextTexture;
}

// ============================================================
// BEGIN BATCH
// ============================================================

void SpriteBatch::begin() {
    if (!vertices_.empty()) flush();
    vertices_.clear();
}

// ============================================================
// APPEND QUAD
// ============================================================

void SpriteBatch::appendQuad(
    float x,
    float y,
    float width,
    float height,
    float u0,
    float v0,
    float u1,
    float v1,
    float r,
    float g,
    float b,
    float a
) {

    if (!std::isfinite(x) ||
        !std::isfinite(y) ||
        !std::isfinite(width) ||
        !std::isfinite(height) ||
        !std::isfinite(u0) || !std::isfinite(v0) ||
        !std::isfinite(u1) || !std::isfinite(v1) ||
        !std::isfinite(r) || !std::isfinite(g) ||
        !std::isfinite(b) || !std::isfinite(a) ||
        width <= 0.0f ||
        height <= 0.0f) {

        return;
    }

    if (vertices_.size() + 6 > kMaxQuads * 6) {
        flush();
    }

    const Vertex topLeft = {
        x, y,
        u0, v0,
        r, g, b, a
    };

    const Vertex topRight = {
        x + width, y,
        u1, v0,
        r, g, b, a
    };

    const Vertex bottomRight = {
        x + width, y + height,
        u1, v1,
        r, g, b, a
    };

    const Vertex bottomLeft = {
        x, y + height,
        u0, v1,
        r, g, b, a
    };

    vertices_.insert(
        vertices_.end(),
        {
            topLeft,
            topRight,
            bottomRight,
            topLeft,
            bottomRight,
            bottomLeft
        }
    );
}

// ============================================================
// DRAW RECTANGLE
// ============================================================

void SpriteBatch::drawRect(
    float x,
    float y,
    float width,
    float height,
    float r,
    float g,
    float b,
    float a
) {

    appendQuad(
        x,
        y,
        width,
        height,
        0.0f,
        0.0f,
        1.0f,
        1.0f,
        r,
        g,
        b,
        a
    );
}

// ============================================================
// DRAW TEXTURED QUAD
// ============================================================

void SpriteBatch::drawTexturedQuad(
    float x,
    float y,
    float width,
    float height,
    float u0,
    float v0,
    float u1,
    float v1,
    float r,
    float g,
    float b,
    float a
) {

    appendQuad(
        x,
        y,
        width,
        height,
        u0,
        v0,
        u1,
        v1,
        r,
        g,
        b,
        a
    );
}

// ============================================================
// FLUSH
// ============================================================

void SpriteBatch::flush() {

    if (vertices_.empty() ||
        program_ == 0 ||
        vao_ == 0 ||
        vbo_ == 0) {

        return;
    }

    glUseProgram(program_);

    // Viewport
    glUniform2f(
        viewportLocation_,
        viewportWidth_,
        viewportHeight_
    );

    // Texture sampler
    glUniform1i(
        samplerLocation_,
        0
    );

    // Camera position
    glUniform2f(
        cameraPositionLocation_,
        cameraX_,
        cameraY_
    );

    // Camera zoom
    glUniform1f(
        cameraZoomLocation_,
        cameraZoom_
    );

    // Texture unit
    glActiveTexture(GL_TEXTURE0);

    glBindTexture(
        GL_TEXTURE_2D,
        activeTexture_ != 0
            ? activeTexture_
            : texture_
    );

    // Vertex buffer
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);

    glBufferSubData(
        GL_ARRAY_BUFFER,
        0,
        static_cast<GLsizeiptr>(
            vertices_.size() * sizeof(Vertex)
        ),
        vertices_.data()
    );

    // Draw
    glDrawArrays(
        GL_TRIANGLES,
        0,
        static_cast<GLsizei>(vertices_.size())
    );

    // Cleanup
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);

    vertices_.clear();
}

} // namespace aid2d
