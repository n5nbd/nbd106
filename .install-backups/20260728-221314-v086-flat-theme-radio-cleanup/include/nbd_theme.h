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

// Default NBD106 visual identity.
// Rich amber on black, dim amber secondary text, red only for real errors.
static const Theme NBD_AMBER = {
  "NBD Amber",
  {
    0x0000, // background: #000000
    0x1880, // surface:    #1A1200
    0xFD80, // primary:    #FFB000
    0xF300, // primaryDim: orange-amber; same panel-compensated family as dim text
    0x8AE0, // selection: softer amber fill
    0xFD80, // text
    0xF300, // textDim: orange-amber; deliberately red-shifted to cancel CYD green cast
    0x0000, // inverseText
    0xFD80, // border
    0xE1C6  // error:      #E53935
  },
  {
    0, // frequency uses FreeMonoBold18pt7b
    2, // title
    4, // heading
    2, // body
    2, // button
    2  // small
  },
  {
    2, // borderWidth
    6, // cornerRadius
    6, // spacing
    42 // touchMinimum
  }
};


// Maximum-contrast monochrome theme for bright environments and small controls.
static const Theme NBD_HIGH_CONTRAST = {
  "Dark",
  {
    0x0000, // background: black
    0x2104, // surface: dark gray
    0xFFFF, // primary: white
    0xBDF7, // primaryDim: light gray
    0x73AE, // selection: medium gray, not glaring white
    0xFFFF, // text: white
    0xBDF7, // textDim: light gray
    0x0000, // inverseText: black
    0xFFFF, // border: white
    0xFFFF  // error: white (keep this theme strictly monochrome)
  },
  {
    0, 2, 4, 2, 2, 2
  },
  {
    2, 6, 6, 42
  }
};

// Inverted maximum-contrast theme: white field with black controls/text.
static const Theme NBD_HIGH_CONTRAST_INVERTED = {
  "Light",
  {
    0xFFFF, // background: white
    0xDEFB, // surface: light gray
    0x0000, // primary: black
    0x4208, // primaryDim: dark gray
    0x73AE, // selection: medium gray
    0x0000, // text: black
    0x4208, // textDim: dark gray
    0xFFFF, // inverseText: white
    0x0000, // border: black
    0x0000  // error: black (keep this theme strictly monochrome)
  },
  {
    0, 2, 4, 2, 2, 2
  },
  {
    2, 6, 6, 42
  }
};


// Red on black.
static const Theme NBD_RED = {
  "Red",
  {
    0x0000, // background: black
    0x1800, // surface: very dark red
    0xF800, // primary: red
    0xA800, // primaryDim: dim red
    0xA945, // selection: softer red fill
    0xF800, // text
    0xA800, // textDim
    0x0000, // inverseText: black
    0xF800, // border
    0xFFFF  // error: white for separation from normal red UI
  },
  { 0, 2, 4, 2, 2, 2 },
  { 2, 6, 6, 42 }
};

// Blue on black.
static const Theme NBD_BLUE = {
  "Blue",
  {
    0x0000, // background: black
    0x0010, // surface: very dark blue
    0x001F, // primary: blue
    0x0014, // primaryDim: dim blue
    0x22F6, // selection: softer blue fill
    0x001F, // text
    0x0014, // textDim
    0xFFFF, // inverseText: white
    0x001F, // border
    0xF800  // error: red
  },
  { 0, 2, 4, 2, 2, 2 },
  { 2, 6, 6, 42 }
};

// Green on black.
static const Theme NBD_GREEN = {
  "Green",
  {
    0x0000, // background: black
    0x0200, // surface: very dark green
    0x07E0, // primary: green
    0x04A0, // primaryDim: dim green
    0x1467, // selection: softer green fill
    0x07E0, // text
    0x04A0, // textDim
    0x0000, // inverseText: black
    0x07E0, // border
    0xF800  // error: red
  },
  { 0, 2, 4, 2, 2, 2 },
  { 2, 6, 6, 42 }
};

} // namespace nbd
