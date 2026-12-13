#ifndef CHROMERUNNER_SPRITEBATCH_H
#define CHROMERUNNER_SPRITEBATCH_H

#include <GLES3/gl3.h>
#include <cstdint>
#include <vector>

#include "Palette.h"

// One dynamic draw call for every 2D quad in the game. Quads are tinted
// per-vertex through a 1x1 white texture, so the whole game renders in the
// two palette colors. A sprite atlas can reuse this path later by drawing
// sub-rect UVs instead of the full texture.
class SpriteBatch {
public:
    static constexpr int kMaxQuads = 1024;

    SpriteBatch() = default;
    ~SpriteBatch();

    // Must be called with a current GLES3 context.
    void init();
    void destroy();

    // Starts a pass. projW/projH define the pixel coordinate space (y grows
    // downward); offset shifts every quad (used for screen shake).
    void begin(float projW, float projH, float offsetX = 0.f, float offsetY = 0.f);
    void drawQuad(float x, float y, float w, float h, Color color);
    void end();

private:
    struct Vertex {
        float x, y, u, v, r, g, b, a;
    };

    GLuint program_ = 0;
    GLuint vao_ = 0, vbo_ = 0, ibo_ = 0;
    GLuint whiteTexture_ = 0;
    GLint locProjection_ = -1;
    GLint locTexture_ = -1;
    GLint locPosition_ = 0;
    GLint locUV_ = 0;
    GLint locColor_ = 0;

    std::vector<Vertex> vertices_;
    std::vector<uint16_t> indices_;
    float offsetX_ = 0.f, offsetY_ = 0.f;
};

#endif //CHROMERUNNER_SPRITEBATCH_H
