#include "Renderer.h"

#include <game-activity/native_app_glue/android_native_app_glue.h>
#include <GLES3/gl3.h>
#include <android/keycodes.h>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include "AndroidOut.h"
#include "Font.h"
#include "Palette.h"

//! executes glGetString and outputs the result to logcat
#define PRINT_GL_STRING(s) {aout << #s": "<< glGetString(s) << std::endl;}

namespace {
constexpr float kFixedStep = 1.f / 120.f;
constexpr int kFpsLogInterval = 120;
}

Renderer::~Renderer() {
    if (display_ != EGL_NO_DISPLAY) {
        eglMakeCurrent(display_, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        batch_.destroy();
        if (pixelFbo_) glDeleteFramebuffers(1, &pixelFbo_);
        if (pixelTexture_) glDeleteTextures(1, &pixelTexture_);
        if (context_ != EGL_NO_CONTEXT) {
            eglDestroyContext(display_, context_);
            context_ = EGL_NO_CONTEXT;
        }
        if (surface_ != EGL_NO_SURFACE) {
            eglDestroySurface(display_, surface_);
            surface_ = EGL_NO_SURFACE;
        }
        eglTerminate(display_);
        display_ = EGL_NO_DISPLAY;
    }
}

void Renderer::setPaused(bool paused) {
    paused_ = paused;
    lastFrame_ = std::chrono::steady_clock::now();
    accumulator_ = 0.f;
}

void Renderer::render() {
    if (display_ == EGL_NO_DISPLAY || surface_ == EGL_NO_SURFACE) return;

    // Check to see if the surface has changed size. This is _necessary_ to do every frame when
    // using immersive mode as you'll get no other notification that your renderable area has
    // changed.
    updateRenderArea();

    // Fixed-step simulation driven by wall-clock dt, clamped so a stall (e.g.
    // coming back from recents) can't explode the physics.
    const auto now = std::chrono::steady_clock::now();
    float dt = std::chrono::duration<float>(now - lastFrame_).count();
    lastFrame_ = now;
    if (paused_) dt = 0.f;
    dt = std::min(dt, 0.25f);

    accumulator_ += dt;
    while (accumulator_ >= kFixedStep) {
        game_.update(kFixedStep);
        accumulator_ -= kFixedStep;
    }

    // Draw the game into the fixed 320x180 pixel buffer. On death the palette
    // inverts for a few frames.
    const bool invert = game_.flashActive();
    const Color paper = invert ? Palette::FG : Palette::BG;
    const Color ink = invert ? Palette::BG : Palette::FG;

    glBindFramebuffer(GL_FRAMEBUFFER, pixelFbo_);
    glViewport(0, 0, int(Game::kWorldW), int(Game::kWorldH));
    glClearColor(paper.r, paper.g, paper.b, paper.a);
    glClear(GL_COLOR_BUFFER_BIT);

    float shakeX = 0.f, shakeY = 0.f;
    if (game_.shakeTime() > 0.f) {
        shakeX = float(std::rand() % 5) - 2.f;
        shakeY = float(std::rand() % 5) - 2.f;
    }
    batch_.begin(Game::kWorldW, Game::kWorldH, shakeX, shakeY);
    drawWorld(ink);
    batch_.end();

    batch_.begin(Game::kWorldW, Game::kWorldH);
    drawHud(ink);
    batch_.end();

    // Present: integer-scale the pixel buffer onto the window, letterboxed.
    presentPixelBuffer();

    // Present the rendered image. This is an implicit glFlush.
    const auto swapResult = eglSwapBuffers(display_, surface_);
    if (swapResult != EGL_TRUE) {
        aout << "eglSwapBuffers failed" << std::endl;
    }

    frameCount_++;
    const float window = std::chrono::duration<float>(std::chrono::steady_clock::now() - fpsWindowStart_).count();
    if (window >= 2.f) {
        aout << "fps: " << (frameCount_ / window) << " speed: " << game_.speed()
             << " score: " << game_.score() << std::endl;
        frameCount_ = 0;
        fpsWindowStart_ = std::chrono::steady_clock::now();
    }
}

void Renderer::drawWorld(Color ink) {
    const float dist = game_.distance();

    // Parallax skyline silhouettes, two layers drifting at different speeds.
    drawParallaxLayer(dist * 0.15f, 46.f, 34.f, ink, 0.16f);
    drawParallaxLayer(dist * 0.4f, 28.f, 22.f, ink, 0.35f);

    // Ground line with scrolling tick marks.
    batch_.drawQuad(0.f, Game::kGroundY, Game::kWorldW, 2.f, ink);
    const float tickOffset = std::fmod(dist, 16.f);
    for (float x = -tickOffset; x < Game::kWorldW; x += 16.f) {
        batch_.drawQuad(x, Game::kGroundY + 6.f, 2.f, 5.f, Palette::withAlpha(ink, 0.4f));
    }

    // Obstacles.
    for (const auto &o : game_.obstacles()) {
        batch_.drawQuad(o.x, Game::kGroundY - o.h, o.w, o.h, ink);
    }

    // Player: squashes on landing, two-frame leg swap while running.
    const Rect &p = game_.player();
    const float squash = game_.squash();
    const float w = p.w * (1.f + squash);
    const float h = p.h * (1.f - squash * 0.8f);
    const float x = p.x + (p.w - w) * 0.5f;
    const float bottom = p.y + p.h;
    const float y = bottom - h;
    batch_.drawQuad(x, y, w, h - 4.f, ink);
    constexpr float kLegW = 4.f, kLegH = 4.f;
    float legA = 0.f, legB = 2.f;
    if (!game_.onGround()) {
        legA = legB = 1.f; // tucked while airborne
    } else if (static_cast<int>(game_.animTime() * 12.f) % 2 == 0) {
        legA = 2.f;
        legB = 0.f;
    }
    batch_.drawQuad(x + legA, bottom - kLegH, kLegW, kLegH, ink);
    batch_.drawQuad(x + w - kLegW - legB, bottom - kLegH, kLegW, kLegH, ink);
}

void Renderer::drawParallaxLayer(float offset, float spacing, float maxHeight, Color ink, float alpha) {
    const float shifted = std::fmod(offset, spacing);
    const Color c = Palette::withAlpha(ink, alpha);
    for (int i = -1; i * spacing - shifted < Game::kWorldW; i++) {
        const float x = i * spacing - shifted;
        const uint32_t hash = static_cast<uint32_t>(i) * 2654435761u;
        const float h = 8.f + float(hash % 5u) * (maxHeight - 8.f) / 4.f;
        batch_.drawQuad(x + 4.f, Game::kGroundY - h, spacing - 10.f, h, c);
    }
}

void Renderer::drawHud(Color ink) {
    Font::drawText(batch_, 8.f, 8.f, 2.f, "BEST " + std::to_string(game_.best()), ink);
    const std::string score = std::to_string(game_.score());
    Font::drawText(batch_, Game::kWorldW - 8.f - Font::textWidth(score, 2.f), 8.f, 2.f, score, ink);

    const float blink = 0.55f + 0.45f * std::sin(game_.time() * 4.f);
    const Color blinkInk = Palette::withAlpha(ink, blink);
    switch (game_.state()) {
        case GameState::Ready: {
            const std::string msg = "TAP TO START";
            Font::drawText(batch_, (Game::kWorldW - Font::textWidth(msg, 2.f)) * 0.5f, 64.f,
                           2.f, msg, blinkInk);
            break;
        }
        case GameState::Dead: {
            const std::string over = "GAME OVER";
            Font::drawText(batch_, (Game::kWorldW - Font::textWidth(over, 2.f)) * 0.5f, 52.f,
                           2.f, over, ink);
            const std::string scoreLine = "SCORE " + std::to_string(game_.score());
            Font::drawText(batch_, (Game::kWorldW - Font::textWidth(scoreLine, 2.f)) * 0.5f, 72.f,
                           2.f, scoreLine, ink);
            const std::string again = "TAP TO RESTART";
            Font::drawText(batch_, (Game::kWorldW - Font::textWidth(again, 2.f)) * 0.5f, 92.f,
                           2.f, again, blinkInk);
            break;
        }
        case GameState::Running:
            break;
    }
}

void Renderer::presentPixelBuffer() {
    // Read from the pixel buffer, draw to the window: binding GL_FRAMEBUFFER
    // to 0 would redirect both and the blit would copy the window onto itself.
    glBindFramebuffer(GL_READ_FRAMEBUFFER, pixelFbo_);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glViewport(0, 0, width_, height_);
    glClearColor(Palette::BG.r, Palette::BG.g, Palette::BG.b, Palette::BG.a);
    glClear(GL_COLOR_BUFFER_BIT);

    const int scale = std::max(1, int(std::min(float(width_) / Game::kWorldW,
                                               float(height_) / Game::kWorldH)));
    const int dw = int(Game::kWorldW) * scale;
    const int dh = int(Game::kWorldH) * scale;
    const int dx = (width_ - dw) / 2;
    const int dy = (height_ - dh) / 2;
    glBlitFramebuffer(0, 0, int(Game::kWorldW), int(Game::kWorldH),
                      dx, dy, dx + dw, dy + dh, GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

void Renderer::initRenderer() {
    // Choose your render attributes
    constexpr EGLint attribs[] = {
            EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
            EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
            EGL_BLUE_SIZE, 8,
            EGL_GREEN_SIZE, 8,
            EGL_RED_SIZE, 8,
            EGL_DEPTH_SIZE, 24,
            EGL_NONE
    };

    // The default display is probably what you want on Android
    auto display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    eglInitialize(display, nullptr, nullptr);

    // figure out how many configs there are
    EGLint numConfigs;
    eglChooseConfig(display, attribs, nullptr, 0, &numConfigs);

    // get the list of configurations
    std::unique_ptr<EGLConfig[]> supportedConfigs(new EGLConfig[numConfigs]);
    eglChooseConfig(display, attribs, supportedConfigs.get(), numConfigs, &numConfigs);

    // Find a config we like.
    auto config = *std::find_if(
            supportedConfigs.get(),
            supportedConfigs.get() + numConfigs,
            [&display](const EGLConfig &config) {
                EGLint red, green, blue, depth;
                if (eglGetConfigAttrib(display, config, EGL_RED_SIZE, &red)
                    && eglGetConfigAttrib(display, config, EGL_GREEN_SIZE, &green)
                    && eglGetConfigAttrib(display, config, EGL_BLUE_SIZE, &blue)
                    && eglGetConfigAttrib(display, config, EGL_DEPTH_SIZE, &depth)) {

                    aout << "Found config with " << red << ", " << green << ", " << blue << ", "
                         << depth << std::endl;
                    return red == 8 && green == 8 && blue == 8 && depth == 24;
                }
                return false;
            });

    aout << "Found " << numConfigs << " configs" << std::endl;
    aout << "Chose " << config << std::endl;

    // create the proper window surface
    EGLint format;
    eglGetConfigAttrib(display, config, EGL_NATIVE_VISUAL_ID, &format);
    EGLSurface surface = eglCreateWindowSurface(display, config, app_->window, nullptr);

    // Create a GLES 3 context
    EGLint contextAttribs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    EGLContext context = eglCreateContext(display, config, nullptr, contextAttribs);

    // get some window metrics
    auto madeCurrent = eglMakeCurrent(display, surface, surface, context);
    assert(madeCurrent);

    display_ = display;
    surface_ = surface;
    context_ = context;

    // make width and height invalid so it gets updated the first frame in @a updateRenderArea()
    width_ = -1;
    height_ = -1;

    PRINT_GL_STRING(GL_VENDOR);
    PRINT_GL_STRING(GL_RENDERER);
    PRINT_GL_STRING(GL_VERSION);

    // Fixed-resolution offscreen buffer: the game renders at 320x180 and the
    // buffer is upscaled with GL_NEAREST, which is what makes the art read as
    // pixel art instead of a blurry quad.
    glGenFramebuffers(1, &pixelFbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, pixelFbo_);
    glGenTextures(1, &pixelTexture_);
    glBindTexture(GL_TEXTURE_2D, pixelTexture_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, int(Game::kWorldW), int(Game::kWorldH), 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pixelTexture_, 0);
    assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    batch_.init();

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(Palette::BG.r, Palette::BG.g, Palette::BG.b, Palette::BG.a);

    lastFrame_ = std::chrono::steady_clock::now();
    fpsWindowStart_ = lastFrame_;
}

void Renderer::updateRenderArea() {
    EGLint width;
    eglQuerySurface(display_, surface_, EGL_WIDTH, &width);

    EGLint height;
    eglQuerySurface(display_, surface_, EGL_HEIGHT, &height);

    if (width != width_ || height != height_) {
        width_ = width;
        height_ = height;
        glViewport(0, 0, width, height);
    }
}

void Renderer::handleInput() {
    // handle all queued inputs
    auto *inputBuffer = android_app_swap_input_buffers(app_);
    if (!inputBuffer) {
        // no inputs yet.
        return;
    }

    // handle motion events (motionEventsCounts can be 0).
    for (auto i = 0; i < inputBuffer->motionEventsCount; i++) {
        auto &motionEvent = inputBuffer->motionEvents[i];
        const auto action = motionEvent.action & AMOTION_EVENT_ACTION_MASK;

        // Any touch down is a jump (or start/restart, depending on state).
        if (action == AMOTION_EVENT_ACTION_DOWN || action == AMOTION_EVENT_ACTION_POINTER_DOWN) {
            game_.onJumpPressed();
        } else if (action == AMOTION_EVENT_ACTION_UP || action == AMOTION_EVENT_ACTION_POINTER_UP
                   || action == AMOTION_EVENT_ACTION_CANCEL) {
            game_.onJumpReleased();
        }
    }
    // clear the motion input count in this buffer for main thread to re-use.
    android_app_clear_motion_events(inputBuffer);

    // handle input key events (useful for emulator testing and gamepads).
    for (auto i = 0; i < inputBuffer->keyEventsCount; i++) {
        auto &keyEvent = inputBuffer->keyEvents[i];
        switch (keyEvent.keyCode) {
            case AKEYCODE_SPACE:
            case AKEYCODE_DPAD_CENTER:
            case AKEYCODE_ENTER:
            case AKEYCODE_BUTTON_A:
                if (keyEvent.action == AKEY_EVENT_ACTION_DOWN) {
                    game_.onJumpPressed();
                } else if (keyEvent.action == AKEY_EVENT_ACTION_UP) {
                    game_.onJumpReleased();
                }
                break;
            default:
                break;
        }
    }
    // clear the key input count too.
    android_app_clear_key_events(inputBuffer);
}
