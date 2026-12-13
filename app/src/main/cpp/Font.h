#ifndef CHROMERUNNER_FONT_H
#define CHROMERUNNER_FONT_H

#include <cctype>
#include <cstdint>
#include <string>

#include "SpriteBatch.h"

// 3x5 pixel font, one glyph per character. Rendered as quads through the
// sprite batch, so text stays inside the two-tone palette.
namespace Font {

// '0'-'9' then 'A'-'Z'; each glyph is 5 rows of 3 bits, MSB = leftmost pixel.
inline const uint8_t *glyph(char c) {
    static const uint8_t kFont[36][5] = {
            {0b111, 0b101, 0b101, 0b101, 0b111}, // 0
            {0b010, 0b110, 0b010, 0b010, 0b111}, // 1
            {0b111, 0b001, 0b111, 0b100, 0b111}, // 2
            {0b111, 0b001, 0b111, 0b001, 0b111}, // 3
            {0b101, 0b101, 0b111, 0b001, 0b001}, // 4
            {0b111, 0b100, 0b111, 0b001, 0b111}, // 5
            {0b111, 0b100, 0b111, 0b101, 0b111}, // 6
            {0b111, 0b001, 0b001, 0b010, 0b010}, // 7
            {0b111, 0b101, 0b111, 0b101, 0b111}, // 8
            {0b111, 0b101, 0b111, 0b001, 0b111}, // 9
            {0b010, 0b101, 0b111, 0b101, 0b101}, // A
            {0b110, 0b101, 0b110, 0b101, 0b110}, // B
            {0b011, 0b100, 0b100, 0b100, 0b011}, // C
            {0b110, 0b101, 0b101, 0b101, 0b110}, // D
            {0b111, 0b100, 0b110, 0b100, 0b111}, // E
            {0b111, 0b100, 0b110, 0b100, 0b100}, // F
            {0b011, 0b100, 0b101, 0b101, 0b011}, // G
            {0b101, 0b101, 0b111, 0b101, 0b101}, // H
            {0b111, 0b010, 0b010, 0b010, 0b111}, // I
            {0b001, 0b001, 0b001, 0b101, 0b010}, // J
            {0b101, 0b101, 0b110, 0b101, 0b101}, // K
            {0b100, 0b100, 0b100, 0b100, 0b111}, // L
            {0b101, 0b111, 0b111, 0b101, 0b101}, // M
            {0b110, 0b101, 0b101, 0b101, 0b101}, // N
            {0b010, 0b101, 0b101, 0b101, 0b010}, // O
            {0b111, 0b101, 0b111, 0b100, 0b100}, // P
            {0b010, 0b101, 0b101, 0b110, 0b011}, // Q
            {0b111, 0b101, 0b110, 0b101, 0b101}, // R
            {0b011, 0b100, 0b010, 0b001, 0b110}, // S
            {0b111, 0b010, 0b010, 0b010, 0b010}, // T
            {0b101, 0b101, 0b101, 0b101, 0b111}, // U
            {0b101, 0b101, 0b101, 0b101, 0b010}, // V
            {0b101, 0b101, 0b111, 0b111, 0b101}, // W
            {0b101, 0b101, 0b010, 0b101, 0b101}, // X
            {0b101, 0b101, 0b010, 0b010, 0b010}, // Y
            {0b111, 0b001, 0b010, 0b100, 0b111}, // Z
    };
    static const uint8_t kSpace[5] = {0, 0, 0, 0, 0};
    if (c >= '0' && c <= '9') return kFont[c - '0'];
    const char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    if (upper >= 'A' && upper <= 'Z') return kFont[10 + upper - 'A'];
    return kSpace;
}

inline float textWidth(const std::string &text, float scale) {
    return text.empty() ? 0.f : text.size() * 4.f * scale - scale;
}

inline void drawText(SpriteBatch &batch, float x, float y, float scale,
                     const std::string &text, Color color) {
    float cx = x;
    for (char c : text) {
        const uint8_t *g = glyph(c);
        for (int row = 0; row < 5; row++) {
            for (int col = 0; col < 3; col++) {
                if (g[row] & (1 << (2 - col))) {
                    batch.drawQuad(cx + col * scale, y + row * scale, scale, scale, color);
                }
            }
        }
        cx += 4.f * scale;
    }
}

} // namespace Font

#endif //CHROMERUNNER_FONT_H
