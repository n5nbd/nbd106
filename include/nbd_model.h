#pragma once
#include <Arduino.h>

namespace nbd {

enum class RadioModel : uint8_t { UNKNOWN, G106, G90 };

inline const char* radioModelLabel(RadioModel model) {
  switch (model) {
    case RadioModel::G106: return "G106";
    case RadioModel::G90: return "G90";
    default: return "UNKNOWN";
  }
}

enum class G106Mode : uint8_t {
  LSB,
  USB,
  LSB_D,
  USB_D,
  AM,
  CW,
  CWR,
  NFM
};
enum class RxFrontEnd : uint8_t {
  ATT,
  NONE,
  PRE
};

inline const char* rxFrontEndLabel(RxFrontEnd state) {
  switch (state) {
    case RxFrontEnd::ATT:  return "ATT";
    case RxFrontEnd::NONE: return "NONE";
    case RxFrontEnd::PRE:  return "PRE";
  }
  return "NONE";
}

inline const char* modeLabel(G106Mode mode) {
  switch (mode) {
    case G106Mode::LSB:   return "LSB";
    case G106Mode::USB:   return "USB";
    case G106Mode::LSB_D: return "LSB-D";
    case G106Mode::USB_D: return "USB-D";
    case G106Mode::AM:    return "AM";
    case G106Mode::CW:    return "CW";
    case G106Mode::CWR:   return "CWR";
    case G106Mode::NFM:   return "NFM";
  }
  return "?";
}

inline const char* modeCompactLabel(G106Mode mode) {
  if (mode == G106Mode::LSB_D) return "L-D";
  if (mode == G106Mode::USB_D) return "U-D";
  return modeLabel(mode);
}

struct Memory {
  // Stable record ID lets UI/web clients refer to a memory even if its list
  // position changes later.  Text lives in the record itself so the database
  // can be persisted without pointer ownership problems.
  uint32_t id = 0;
  uint32_t frequencyHz = 0;
  G106Mode mode = G106Mode::USB;
  char name[24] = {0};
  char tags[40] = {0};
  char notes[112] = {0};
  bool favorite = false;
  // Scan-only exclusion. The memory remains visible and manually recallable.
  bool skip = false;
};

struct VfoState {
  uint32_t frequencyHz;
  G106Mode mode;

  VfoState(uint32_t frequencyHz_ = 14074000, G106Mode mode_ = G106Mode::USB_D)
      : frequencyHz(frequencyHz_), mode(mode_) {}
};

struct AppState {
  uint32_t frequencyHz = 14074000;
  G106Mode mode = G106Mode::USB_D;

  // Two independent working VFOs. Memory recall is only a temporary view
  // until the operator changes frequency or mode; that first edit copies the
  // recalled state into whichever VFO was active before the recall.
  VfoState vfo[2] = {
    {14074000, G106Mode::USB_D},
    { 7074000, G106Mode::USB_D}
  };
  uint8_t activeVfo = 0;

  // >=0 means an untouched recalled memory is currently being displayed.
  // -1 means the displayed state belongs to the active VFO.
  int activeMemory = -1;
  int memoryCursor = 0;

  int volume = 50;
  RxFrontEnd rxFrontEnd = RxFrontEnd::NONE;
  bool muted = false;
  bool g106Connected = false;
};

} // namespace nbd
