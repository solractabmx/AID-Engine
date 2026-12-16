
#pragma once

#include <GLES3/gl3.h>

#include <cstddef>
#include <vector>

namespace aid2d {

class SpriteBatch {
public:

    // Initialization and cleanup
    bool initialize();
    void shutdown();

    // Viewport configuration
    void setViewport(float width, float height);

    // Camera configuration
    void setCamera(float x, float y, float zoom);

    // Texture management
    bool uploadTextureAtlas(
        int width,
        int height,
        const unsigned char* rgbaPixels
    );

    void setTexture(GLuint textureId);

    // Batch rendering
    void begin();

    void drawRect(
        float x,
        float y,
        float width,
        float height,
        float r,
        float g,
        float b,
        float a
    );

    void drawTexturedQuad(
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
    );

    void flush();

private:

    // Vertex structure
    struct Vertex {
        float x;
        float y;

        float u;
        float v;

        float r;
        float g;
        float b;
        float a;
    };

    // Internal creation
    bool createProgram();
    bool createWhiteTexture();

    // Quad generation
    void appendQuad(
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
    );

    // OpenGL resources
    GLuint program_ = 0;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;

    GLuint texture_ = 0;
    GLuint activeTexture_ = 0;

    // Shader uniform locations
    GLint viewportLocation_ = -1;
    GLint samplerLocation_ = -1;

    GLint cameraPositionLocation_ = -1;
    GLint cameraZoomLocation_ = -1;

    // Camera state
    float cameraX_ = 0.0f;
    float cameraY_ = 0.0f;
    float cameraZoom_ = 1.0f;

    // Viewport state
    float viewportWidth_ = 1.0f;
    float viewportHeight_ = 1.0f;

    // Vertex buffer
    std::vector<Vertex> vertices_;

    // Maximum batch capacity
    static constexpr std::size_t kMaxQuads = 2048;
};

} // namespace aid2d
