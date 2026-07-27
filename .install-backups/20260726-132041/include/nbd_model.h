#pragma once
#include <Arduino.h>

namespace nbd {

enum class G106Mode : uint8_t {
  LSB,
  USB,
  LSB_D,
  USB_D,
  AM,
  CW
};

inline const char* modeLabel(G106Mode mode) {
  switch (mode) {
    case G106Mode::LSB:   return "LSB";
    case G106Mode::USB:   return "USB";
    case G106Mode::LSB_D: return "LSB-D";
    case G106Mode::USB_D: return "USB-D";
    case G106Mode::AM:    return "AM";
    case G106Mode::CW:    return "CW";
  }
  return "?";
}

struct Memory {
  uint32_t frequencyHz;
  G106Mode mode;
  const char* name;
  const char* tags;
  const char* notes;
  bool favorite;
};

struct AppState {
  uint32_t frequencyHz = 14074000;
  G106Mode mode = G106Mode::USB_D;
  int activeMemory = 0;
  int volume = 50;
  int rfGain = 75;
  int squelch = 10;
  bool muted = false;
  bool g106Connected = false;
};

} // namespace nbd
