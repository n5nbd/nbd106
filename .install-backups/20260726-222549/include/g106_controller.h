#pragma once

#include <Arduino.h>
#include "g106_civ.h"

namespace nbd {

class G106Controller {
public:
  explicit G106Controller(HardwareSerial& radioSerial);

  void begin();
  void tick();

  void selectVfo(uint8_t index);
  void requestFrequency();
  void setFrequency(uint32_t hz);
  void requestMode();
  void setMode(G106Mode mode);
  void syncNow();

  void consoleTick(Stream& console);

  bool hasFrequency() const { return haveFrequency_; }
  bool hasMode() const { return haveMode_; }
  uint32_t frequencyHz() const { return frequencyHz_; }
  G106Mode mode() const { return mode_; }
  bool connected() const { return connected_; }

  uint32_t stateRevision() const { return stateRevision_; }
  uint32_t frequencyRevision() const { return frequencyRevision_; }
  uint32_t modeRevision() const { return modeRevision_; }

  void setLinkEnabled(bool enabled);
  bool linkEnabled() const { return linkEnabled_; }

  void setCatLog(bool enabled) { catLog_ = enabled; }
  bool catLog() const { return catLog_; }

private:
  HardwareSerial& radio_;

  bool linkEnabled_;
  bool catLog_;

  bool haveFrequency_;
  bool haveMode_;
  bool connected_;

  uint32_t frequencyHz_;
  G106Mode mode_;

  uint32_t stateRevision_;
  uint32_t frequencyRevision_;
  uint32_t modeRevision_;
  uint32_t lastValidRxAt_;
  uint32_t nextPollAt_;
  bool pollModeNext_;

  static constexpr uint32_t POLL_INTERVAL_MS = 1200;

  uint8_t rxBuf_[g106civ::MAX_FRAME];
  size_t rxLen_;

  String consoleLine_;

  void sendFrame(const g106civ::Frame& frame);
  void receiveByte(uint8_t b);
  void handleFrame(const uint8_t* bytes, size_t length, bool injected, Stream* console);

  void processConsoleLine(String line, Stream& console);
  void printState(Stream& console) const;
  void printHelp(Stream& console) const;

  bool injectHex(const String& hex, Stream& console);
  bool sendRawHex(const String& hex, Stream& console);

  static bool parseModeName(String s, G106Mode& mode);
  static size_t parseHexBytes(const String& hex, uint8_t* out, size_t maxLen);
};

} // namespace nbd
