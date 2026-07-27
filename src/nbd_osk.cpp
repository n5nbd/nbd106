#include "nbd_osk.h"

namespace nbd {

namespace {
constexpr int16_t KEY_Y0 = 88;
constexpr int16_t KEY_H = 35;

struct VisibleWindow {
  size_t start = 0;
  size_t end = 0;
};

VisibleWindow visibleWindow(TFT_eSPI& tft, const String& value, size_t cursorIndex, int16_t maxWidth) {
  VisibleWindow w;
  const size_t len = value.length();
  if (cursorIndex > len) cursorIndex = len;
  const int16_t available = (maxWidth - 3 > 8) ? (maxWidth - 3) : 8;

  // Keep the insertion point visible by advancing the left edge only as far
  // as necessary, then use any remaining room to show text to its right.
  while (w.start < cursorIndex &&
         tft.textWidth(value.substring(w.start, cursorIndex)) > available) {
    ++w.start;
  }

  w.end = cursorIndex;
  while (w.end < len) {
    String candidate = value.substring(w.start, w.end + 1);
    if (tft.textWidth(candidate) > available) break;
    ++w.end;
  }

  // If there is room to reveal more context on the left, do so.
  while (w.start > 0) {
    String candidate = value.substring(w.start - 1, w.end);
    if (tft.textWidth(candidate) > available) break;
    --w.start;
  }
  return w;
}
}

void OnScreenKeyboard::reset() {
  layout_ = Layout::Lower;
}

void OnScreenKeyboard::drawKey(TFT_eSPI& tft, const Theme& theme,
                               int16_t x, int16_t y, int16_t w, int16_t h,
                               const String& label, bool filled) const {
  const uint16_t fill = filled ? theme.colors.primary : theme.colors.background;
  const uint16_t fg = filled ? theme.colors.inverseText : theme.colors.primary;
  tft.fillRect(x, y, w, h, fill);
  tft.drawRect(x, y, w, h, theme.colors.border);
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(theme.fonts.small);
  tft.setTextColor(fg, fill);
  tft.drawString(label, x + w / 2, y + h / 2);
}

char OnScreenKeyboard::rowChar(int row, int col) const {
  static const char* lower[3] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
  static const char* upper[3] = {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
  static const char* sym1[3] = {"1234567890", "!@#$%^&*()", "-_+=[]{}"};
  static const char* sym2[3] = {"`~\\|;:'\"", ",.<>/?", "_"};

  const char* s = nullptr;
  switch (layout_) {
    case Layout::Lower:    s = lower[row]; break;
    case Layout::Upper:    s = upper[row]; break;
    case Layout::Symbols1: s = sym1[row]; break;
    case Layout::Symbols2: s = sym2[row]; break;
  }
  if (!s) return 0;
  const int len = strlen(s);
  return (col >= 0 && col < len) ? s[col] : 0;
}

void OnScreenKeyboard::drawInputLine(TFT_eSPI& tft, const Theme& theme, const String& value,
                                     size_t cursorIndex, int16_t x, int16_t y, int16_t maxWidth,
                                     const char* placeholder, bool cursorVisible) const {
  tft.setTextFont(theme.fonts.small);
  tft.setTextDatum(ML_DATUM);

  if (cursorIndex > value.length()) cursorIndex = value.length();
  const VisibleWindow win = visibleWindow(tft, value, cursorIndex, maxWidth);
  const bool hasValue = value.length() > 0;
  const String shown = hasValue ? value.substring(win.start, win.end)
                                : String(placeholder ? placeholder : "");
  const uint16_t fg = hasValue ? theme.colors.primary : theme.colors.textDim;
  tft.setTextColor(fg, theme.colors.background);
  if (shown.length()) tft.drawString(shown, x, y);

  if (cursorVisible) {
    int16_t cursorX = x;
    if (hasValue && cursorIndex >= win.start) {
      cursorX += tft.textWidth(value.substring(win.start, cursorIndex));
    }
    if (cursorX > x + maxWidth - 2) cursorX = x + maxWidth - 2;
    tft.fillRect(cursorX, y - 9, 2, 18, theme.colors.primary);
  }
}

size_t OnScreenKeyboard::cursorIndexFromTap(TFT_eSPI& tft, const String& value, size_t cursorIndex,
                                            int16_t tapX, int16_t x, int16_t maxWidth) const {
  if (cursorIndex > value.length()) cursorIndex = value.length();
  const VisibleWindow win = visibleWindow(tft, value, cursorIndex, maxWidth);
  if (tapX <= x) return win.start;

  int16_t prevX = x;
  for (size_t i = win.start; i < win.end; ++i) {
    const int16_t nextX = x + tft.textWidth(value.substring(win.start, i + 1));
    const int16_t midpoint = prevX + (nextX - prevX) / 2;
    if (tapX < midpoint) return i;
    prevX = nextX;
  }
  return win.end;
}

void OnScreenKeyboard::draw(TFT_eSPI& tft, const Theme& theme, const String& value, const char* actionLabel) const {
  for (int c = 0; c < 10; ++c) {
    char ch = rowChar(0, c);
    if (!ch) continue;
    drawKey(tft, theme, c * 24 + 1, KEY_Y0, 22, KEY_H, String(ch));
  }

  int row1Count = 0;
  while (rowChar(1, row1Count)) ++row1Count;
  if (row1Count > 0) {
    const int16_t keyW = 24;
    const int16_t startX = (240 - row1Count * keyW) / 2;
    for (int c = 0; c < row1Count; ++c) {
      drawKey(tft, theme, startX + c * keyW + 1, KEY_Y0 + 38, keyW - 2, KEY_H,
              String(rowChar(1, c)));
    }
  }

  const int16_t y2 = KEY_Y0 + 76;
  String modeLabel;
  switch (layout_) {
    case Layout::Lower: modeLabel = "SHIFT"; break;
    case Layout::Upper: modeLabel = "lower"; break;
    case Layout::Symbols1: modeLabel = "MORE"; break;
    case Layout::Symbols2: modeLabel = "ABC"; break;
  }
  drawKey(tft, theme, 1, y2, 38, KEY_H, modeLabel);

  int row2Count = 0;
  while (rowChar(2, row2Count)) ++row2Count;
  if (row2Count > 0) {
    const int16_t usable = 160;
    const int16_t keyW = usable / row2Count;
    for (int c = 0; c < row2Count; ++c) {
      drawKey(tft, theme, 40 + c * keyW + 1, y2, keyW - 2, KEY_H,
              String(rowChar(2, c)));
    }
  }
  drawKey(tft, theme, 201, y2, 38, KEY_H, "<-");

  // Bottom row adds explicit cursor movement without sacrificing SPACE/CLEAR.
  const int16_t y3 = KEY_Y0 + 114;
  const bool alpha = layout_ == Layout::Lower || layout_ == Layout::Upper;
  drawKey(tft, theme,   1, y3, 38, 38, alpha ? "123" : "ABC");
  drawKey(tft, theme,  41, y3, 28, 38, "<");
  drawKey(tft, theme,  71, y3, 62, 38, "SPACE");
  drawKey(tft, theme, 135, y3, 28, 38, ">");
  drawKey(tft, theme, 165, y3, 32, 38, "CLR");
  drawKey(tft, theme, 199, y3, 40, 38, actionLabel ? actionLabel : "OK", true);
}

OnScreenKeyboard::Result OnScreenKeyboard::hit(int16_t x, int16_t y) {
  Result out;
  if (y < KEY_Y0 || y >= KEY_Y0 + 152) return out;

  const int row = (y - KEY_Y0) / 38;
  if (row == 0) {
    const int col = x / 24;
    char ch = rowChar(0, col);
    if (ch) { out.action = Action::Character; out.character = ch; }
    return out;
  }

  if (row == 1) {
    int count = 0;
    while (rowChar(1, count)) ++count;
    if (!count) return out;
    const int keyW = 24;
    const int startX = (240 - count * keyW) / 2;
    if (x < startX || x >= startX + count * keyW) return out;
    const int col = (x - startX) / keyW;
    char ch = rowChar(1, col);
    if (ch) { out.action = Action::Character; out.character = ch; }
    return out;
  }

  if (row == 2) {
    if (x < 40) {
      switch (layout_) {
        case Layout::Lower: layout_ = Layout::Upper; break;
        case Layout::Upper: layout_ = Layout::Lower; break;
        case Layout::Symbols1: layout_ = Layout::Symbols2; break;
        case Layout::Symbols2: layout_ = Layout::Lower; break;
      }
      return out;
    }
    if (x >= 200) { out.action = Action::Backspace; return out; }
    int count = 0;
    while (rowChar(2, count)) ++count;
    if (!count) return out;
    const int keyW = 160 / count;
    const int col = (x - 40) / keyW;
    char ch = rowChar(2, col);
    if (ch) { out.action = Action::Character; out.character = ch; }
    return out;
  }

  if (x < 40) {
    layout_ = (layout_ == Layout::Lower || layout_ == Layout::Upper)
                ? Layout::Symbols1 : Layout::Lower;
  } else if (x < 70) {
    out.action = Action::CursorLeft;
  } else if (x < 134) {
    out.action = Action::Character;
    out.character = ' ';
  } else if (x < 164) {
    out.action = Action::CursorRight;
  } else if (x < 198) {
    out.action = Action::Clear;
  } else {
    out.action = Action::Join;
  }
  return out;
}

} // namespace nbd
