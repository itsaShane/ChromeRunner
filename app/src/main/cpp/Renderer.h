#ifndef CHROMERUNNER_RENDERER_H
#define CHROMERUNNER_RENDERER_H

#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <chrono>

#include "Game.h"
#include "SpriteBatch.h"

struct android_app;

class Renderer {
public:
    /*!
     * @param pApp the android_app this Renderer belongs to, needed to configure GL
     */
    inline Renderer(android_app *pApp) :
            app_(pApp),
            display_(EGL_NO_DISPLAY),
            surface_(EGL_NO_SURFACE),
            context_(EGL_NO_CONTEXT),
            width_(0),
            height_(0) {
        initRenderer();
    }

    virtual ~Renderer();

    /*!
     * Handles input from the android_app.
     *
     * Note: this will clear the input queue
     */
    void handleInput();

    /*!
     * Advances the game by the elapsed wall-clock time (fixed-step physics)
     * and renders one frame into the pixel buffer.
     */
    void render();

    void setPaused(bool paused);

private:
    void initRenderer();

    /*!
     * @brief we have to check every frame to see if the framebuffer has changed in size. If it has,
     * update the viewport accordingly
     */
    void updateRenderArea();

    void drawWorld(Color ink);
    void drawParallaxLayer(float offset, float spacing, float maxHeight, Color ink, float alpha);
    void drawHud(Color ink);
    void presentPixelBuffer();

    android_app *app_;
    EGLDisplay display_;
    EGLSurface surface_;
    EGLContext context_;
    EGLint width_;
    EGLint height_;

    // Fixed-resolution offscreen buffer the game renders into; upscaled with
    // GL_NEAREST on present so pixels stay crisp.
    GLuint pixelFbo_ = 0;
    GLuint pixelTexture_ = 0;

    Game game_;
    SpriteBatch batch_;

    bool paused_ = false;
    std::chrono::steady_clock::time_point lastFrame_{};
    float accumulator_ = 0.f;
    int frameCount_ = 0;
    std::chrono::steady_clock::time_point fpsWindowStart_{};
};

#endif //CHROMERUNNER_RENDERER_H
