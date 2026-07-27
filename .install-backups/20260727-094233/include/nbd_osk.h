#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "nbd_theme.h"

namespace nbd {

class OnScreenKeyboard {
public:
  enum class Action : uint8_t { None, Character, Backspace, CursorLeft, CursorRight, Clear, Join };

  struct Result {
    Action action = Action::None;
    char character = 0;
  };

  void reset();
  void draw(TFT_eSPI& tft, const Theme& theme, const String& value, const char* actionLabel = "JOIN") const;
  void drawInputLine(TFT_eSPI& tft, const Theme& theme, const String& value, size_t cursorIndex,
                     int16_t x, int16_t y, int16_t maxWidth,
                     const char* placeholder = nullptr, bool cursorVisible = true) const;
  size_t cursorIndexFromTap(TFT_eSPI& tft, const String& value, size_t cursorIndex,
                            int16_t tapX, int16_t x, int16_t maxWidth) const;
  Result hit(int16_t x, int16_t y);

private:
  enum class Layout : uint8_t { Lower, Upper, Symbols1, Symbols2 };
  Layout layout_ = Layout::Lower;

  void drawKey(TFT_eSPI& tft, const Theme& theme, int16_t x, int16_t y,
               int16_t w, int16_t h, const String& label, bool filled = false) const;
  char rowChar(int row, int col) const;
};

} // namespace nbd
