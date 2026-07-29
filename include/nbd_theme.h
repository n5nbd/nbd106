#pragma once
#include <Arduino.h>

namespace nbd {

struct ThemeColors {
  uint16_t background;
  uint16_t surface;
  uint16_t primary;
  uint16_t primaryDim;
  uint16_t selection;
  uint16_t text;
  uint16_t textDim;
  uint16_t inverseText;
  uint16_t border;
  uint16_t error;
};

struct ThemeFonts {
  uint8_t frequency;
  uint8_t title;
  uint8_t heading;
  uint8_t body;
  uint8_t button;
  uint8_t small;
};

struct ThemeMetrics {
  uint8_t borderWidth;
  uint8_t cornerRadius;
  uint8_t spacing;
  uint8_t touchMinimum;
};

struct Theme {
  const char* name;
  ThemeColors colors;
  ThemeFonts fonts;
  ThemeMetrics metrics;
};

// NBD106 themes are intentionally flat and strictly two-color. Every visual
// token resolves to either the theme background or its primary foreground.
// Selected controls invert those two colors instead of introducing a shade.
#define NBD_FLAT_THEME(themeName, bg, fg) \
  { themeName, \
    { bg, bg, fg, fg, fg, fg, fg, bg, fg, fg }, \
    { 0, 2, 4, 2, 2, 2 }, \
    { 2, 6, 6, 42 } }

static const Theme NBD_AMBER =
  NBD_FLAT_THEME("MemPuck Amber", 0x0000, 0xFD80);

static const Theme NBD_HIGH_CONTRAST =
  NBD_FLAT_THEME("Dark", 0x0000, 0xFFFF);

static const Theme NBD_HIGH_CONTRAST_INVERTED =
  NBD_FLAT_THEME("Light", 0xFFFF, 0x0000);

static const Theme NBD_RED =
  NBD_FLAT_THEME("Red", 0x0000, 0xF800);

static const Theme NBD_BLUE =
  NBD_FLAT_THEME("Blue", 0x0000, 0x001F);

static const Theme NBD_GREEN =
  NBD_FLAT_THEME("Green", 0x0000, 0x07E0);

#undef NBD_FLAT_THEME

} // namespace nbd
