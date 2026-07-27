#include "nbd_frequency_wheel.h"

namespace nbd {
namespace {
constexpr int16_t DIGIT_ADVANCE = 26;
constexpr int16_t GLYPH_TOP = 51;
constexpr int16_t BOX_TOP = 34;
constexpr int16_t BOX_HEIGHT = 69;

constexpr int16_t ARROW_UP_Y = 43;
constexpr int16_t ARROW_DOWN_Y = 91;
constexpr int16_t ARROW_HALF_W = 5;
constexpr int16_t ARROW_HALF_H = 4;

constexpr int16_t TOUCH_HALF_W = 13;
constexpr int16_t UP_TOP = BOX_TOP;
constexpr int16_t UP_BOTTOM = 64;
constexpr int16_t DOWN_TOP = 73;
constexpr int16_t DOWN_BOTTOM = BOX_TOP + BOX_HEIGHT - 1;
}

int8_t FrequencyWheel::hitDirection(int16_t px, int16_t py) const {
  const int16_t cx = x_ + DIGIT_ADVANCE / 2;
  if (px < cx - TOUCH_HALF_W || px > cx + TOUCH_HALF_W) return 0;

  if (py >= UP_TOP && py <= UP_BOTTOM) return +1;
  if (py >= DOWN_TOP && py <= DOWN_BOTTOM) return -1;
  return 0;
}

void FrequencyWheel::draw(TFT_eSPI& tft,
                          const Theme& theme,
                          char digit,
                          bool pressed,
                          uint16_t idleAccent) const {
  const int16_t cx = x_ + DIGIT_ADVANCE / 2;
  const uint16_t border = pressed ? theme.colors.primary : idleAccent;
  const uint16_t fg = pressed ? theme.colors.inverseText : theme.colors.primary;
  const uint16_t bg = pressed ? theme.colors.primary : theme.colors.background;

  if (pressed) {
    tft.fillRoundRect(x_ + 1, BOX_TOP,
                      DIGIT_ADVANCE - 2, BOX_HEIGHT,
                      4, theme.colors.primary);
  } else {
    tft.drawRoundRect(x_ + 1, BOX_TOP,
                      DIGIT_ADVANCE - 2, BOX_HEIGHT,
                      4, border);
  }

  FrequencyGlyph g = frequencyGlyph(digit);
  if (g.bitmap && g.width && g.height) {
    const int16_t gx = x_ + (DIGIT_ADVANCE - g.width) / 2;
    const int16_t gy = GLYPH_TOP + (30 - g.height) / 2;

    for (uint8_t row = 0; row < g.height; ++row) {
      for (uint8_t col = 0; col < g.width; ++col) {
        const uint8_t packed = pgm_read_byte(g.bitmap + row * g.bytesPerRow + (col / 8));
        const bool on = (packed & (0x80 >> (col % 8))) != 0;
        if (on) tft.drawPixel(gx + col, gy + row, fg);
        else if (bg != theme.colors.background) tft.drawPixel(gx + col, gy + row, bg);
      }
    }
  }

  const uint16_t arrow = pressed ? theme.colors.inverseText : idleAccent;
  tft.fillTriangle(
    cx, ARROW_UP_Y - ARROW_HALF_H,
    cx - ARROW_HALF_W, ARROW_UP_Y + ARROW_HALF_H,
    cx + ARROW_HALF_W, ARROW_UP_Y + ARROW_HALF_H,
    arrow);

  tft.fillTriangle(
    cx, ARROW_DOWN_Y + ARROW_HALF_H,
    cx - ARROW_HALF_W, ARROW_DOWN_Y - ARROW_HALF_H,
    cx + ARROW_HALF_W, ARROW_DOWN_Y - ARROW_HALF_H,
    arrow);
}

} // namespace nbd
