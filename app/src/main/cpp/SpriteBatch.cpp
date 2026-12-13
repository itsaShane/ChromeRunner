#include "SpriteBatch.h"

#include <cassert>
#include <cstddef>

namespace {

const char *kVertexShader = R"glsl(#version 300 es
in vec2 inPosition;
in vec2 inUV;
in vec4 inColor;
uniform mat4 uProjection;
out vec2 vUV;
out vec4 vColor;
void main() {
    vUV = inUV;
    vColor = inColor;
    gl_Position = uProjection * vec4(inPosition, 0.0, 1.0);
}
)glsl";

const char *kFragmentShader = R"glsl(#version 300 es
precision mediump float;
in vec2 vUV;
in vec4 vColor;
uniform sampler2D uTexture;
out vec4 outColor;
void main() {
    outColor = texture(uTexture, vUV) * vColor;
}
)glsl";

GLuint compileShader(GLenum type, const char *source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    assert(compiled == GL_TRUE);
    return shader;
}

} // namespace

SpriteBatch::~SpriteBatch() {
    destroy();
}

void SpriteBatch::init() {
    GLuint vs = compileShader(GL_VERTEX_SHADER, kVertexShader);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, kFragmentShader);
    program_ = glCreateProgram();
    glAttachShader(program_, vs);
    glAttachShader(program_, fs);
    glLinkProgram(program_);
    GLint linked = GL_FALSE;
    glGetProgramiv(program_, GL_LINK_STATUS, &linked);
    assert(linked == GL_TRUE);
    glDeleteShader(vs);
    glDeleteShader(fs);

    locProjection_ = glGetUniformLocation(program_, "uProjection");
    locTexture_ = glGetUniformLocation(program_, "uTexture");
    locPosition_ = glGetAttribLocation(program_, "inPosition");
    locUV_ = glGetAttribLocation(program_, "inUV");
    locColor_ = glGetAttribLocation(program_, "inColor");

    // 1x1 white texture: the quad color comes entirely from the vertex color.
    const unsigned char white[4] = {255, 255, 255, 255};
    glGenTextures(1, &whiteTexture_);
    glBindTexture(GL_TEXTURE_2D, whiteTexture_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenVertexArrays(1, &vao_);
    glBindVertexArray(vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ibo_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, kMaxQuads * 4 * sizeof(Vertex), nullptr, GL_STREAM_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_);
    std::vector<uint16_t> pattern;
    pattern.reserve(kMaxQuads * 6);
    for (uint32_t i = 0; i < static_cast<uint32_t>(kMaxQuads) * 4; i += 4) {
        const uint16_t b = static_cast<uint16_t>(i);
        pattern.insert(pattern.end(), {b, uint16_t(b + 1), uint16_t(b + 2),
                                       b, uint16_t(b + 2), uint16_t(b + 3)});
    }
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, pattern.size() * sizeof(uint16_t),
                 pattern.data(), GL_STATIC_DRAW);

    constexpr GLsizei kStride = sizeof(Vertex);
    glEnableVertexAttribArray(locPosition_);
    glVertexAttribPointer(locPosition_, 2, GL_FLOAT, GL_FALSE, kStride,
                          reinterpret_cast<void *>(offsetof(Vertex, x)));
    glEnableVertexAttribArray(locUV_);
    glVertexAttribPointer(locUV_, 2, GL_FLOAT, GL_FALSE, kStride,
                          reinterpret_cast<void *>(offsetof(Vertex, u)));
    glEnableVertexAttribArray(locColor_);
    glVertexAttribPointer(locColor_, 4, GL_FLOAT, GL_FALSE, kStride,
                          reinterpret_cast<void *>(offsetof(Vertex, r)));
    glBindVertexArray(0);
}

void SpriteBatch::destroy() {
    if (program_) glDeleteProgram(program_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (ibo_) glDeleteBuffers(1, &ibo_);
    if (whiteTexture_) glDeleteTextures(1, &whiteTexture_);
    program_ = vao_ = vbo_ = ibo_ = whiteTexture_ = 0;
}

void SpriteBatch::begin(float projW, float projH, float offsetX, float offsetY) {
    offsetX_ = offsetX;
    offsetY_ = offsetY;
    vertices_.clear();
    indices_.clear();

    glUseProgram(program_);
    // Orthographic pixel projection, y down: (0,0) -> top-left, (w,h) -> bottom-right.
    const float m[16] = {
            2.f / projW, 0,          0, 0,
            0,           -2.f / projH, 0, 0,
            0,           0,          -1.f, 0,
            -1.f,        1.f,        0, 1.f,
    };
    glUniformMatrix4fv(locProjection_, 1, GL_FALSE, m);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, whiteTexture_);
    glUniform1i(locTexture_, 0);
    glBindVertexArray(vao_);
}

void SpriteBatch::drawQuad(float x, float y, float w, float h, Color color) {
    if (vertices_.size() / 4 >= static_cast<size_t>(kMaxQuads)) return;
    const uint16_t base = static_cast<uint16_t>(vertices_.size());
    const float x0 = x + offsetX_;
    const float y0 = y + offsetY_;
    vertices_.push_back({x0,         y0,         0.f, 0.f, color.r, color.g, color.b, color.a});
    vertices_.push_back({x0 + w,     y0,         1.f, 0.f, color.r, color.g, color.b, color.a});
    vertices_.push_back({x0 + w,     y0 + h,     1.f, 1.f, color.r, color.g, color.b, color.a});
    vertices_.push_back({x0,         y0 + h,     0.f, 1.f, color.r, color.g, color.b, color.a});
    indices_.insert(indices_.end(), {base, uint16_t(base + 1), uint16_t(base + 2),
                                     base, uint16_t(base + 2), uint16_t(base + 3)});
}

void SpriteBatch::end() {
    if (!indices_.empty()) {
        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        glBufferData(GL_ARRAY_BUFFER, vertices_.size() * sizeof(Vertex),
                     vertices_.data(), GL_STREAM_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices_.size() * sizeof(uint16_t),
                     indices_.data(), GL_STREAM_DRAW);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices_.size()),
                       GL_UNSIGNED_SHORT, nullptr);
    }
    glBindVertexArray(0);
}
