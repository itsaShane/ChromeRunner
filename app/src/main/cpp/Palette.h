#ifndef CHROMERUNNER_PALETTE_H
#define CHROMERUNNER_PALETTE_H

struct Color {
    float r, g, b, a;
};

// Two-tone palette: everything on screen is the foreground color (optionally
// at reduced alpha) over the background color. Change the look in one place.
namespace Palette {
    // #0E0E10
    inline constexpr Color BG{14.f / 255.f, 14.f / 255.f, 16.f / 255.f, 1.f};
    // #E6E6E6
    inline constexpr Color FG{230.f / 255.f, 230.f / 255.f, 230.f / 255.f, 1.f};

    inline constexpr Color withAlpha(Color c, float alpha) {
        return Color{c.r, c.g, c.b, alpha};
    }
}

#endif //CHROMERUNNER_PALETTE_H
