#pragma once

#include <Arduino.h>
#include "g106_civ.h"

namespace nbd {

class G106Controller {
public:
  explicit G106Controller(HardwareSerial& radioSerial);

  void begin();
  void tick();

  static constexpr uint32_t HF_RX_MIN_HZ = 550000UL;
  static constexpr uint32_t HF_RX_MAX_HZ = 30000000UL;
  static bool frequencySupported(uint32_t hz) {
    return hz >= HF_RX_MIN_HZ && hz <= HF_RX_MAX_HZ;
  }

  void selectVfo(uint8_t index);
  void requestFrequency();
  void setFrequency(uint32_t hz);
  void requestMode();
  void setMode(G106Mode mode);
  void requestAfGain();
  void setAfGain(uint8_t percent);
  void requestFrontEnd();
  void setFrontEnd(RxFrontEnd state);
  void syncNow();

  void consoleTick(Stream& console);

  bool hasFrequency() const { return haveFrequency_; }
  bool hasMode() const { return haveMode_; }
  bool hasAfGain() const { return haveAfGain_; }
  bool hasFrontEnd() const { return haveAttenuator_ && havePreamp_; }
  uint32_t frequencyHz() const { return frequencyHz_; }
  G106Mode mode() const { return mode_; }
  uint8_t afGain() const { return afGain_; }
  RxFrontEnd frontEnd() const {
    if (attenuatorOn_) return RxFrontEnd::ATT;
    if (preampOn_) return RxFrontEnd::PRE;
    return RxFrontEnd::NONE;
  }
  bool connected() const { return connected_; }
  RadioModel radioModel() const { return profileModel_; }
  RadioModel radioProfile() const { return profileModel_; }
  void setRadioProfile(RadioModel model);
  uint8_t radioAddress() const { return radioAddress_; }

  uint32_t stateRevision() const { return stateRevision_; }
  uint32_t frequencyRevision() const { return frequencyRevision_; }
  uint32_t modeRevision() const { return modeRevision_; }
  uint32_t afGainRevision() const { return afGainRevision_; }
  uint32_t frontEndRevision() const { return frontEndRevision_; }

  // A memory/source scan must not advance while the current tune is still
  // waiting to leave the coalescing CAT queue, or a later memory can replace
  // an unsent frequency/mode command at very short dwell values.
  bool tuneWritePending() const { return pendingFrequencyWrite_ || pendingModeWrite_; }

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
  bool haveDataMode_;
  bool haveAfGain_;
  bool haveAttenuator_;
  bool havePreamp_;
  bool connected_;
  RadioModel radioModel_;
  RadioModel profileModel_;
  uint8_t radioAddress_;
  uint8_t nextProbeAddress_;

  uint32_t frequencyHz_;
  G106Mode mode_;
  bool dataModeOn_;
  uint8_t afGain_;
  bool attenuatorOn_;
  bool preampOn_;

  uint32_t stateRevision_;
  uint32_t frequencyRevision_;
  uint32_t modeRevision_;
  uint32_t afGainRevision_;
  uint32_t frontEndRevision_;
  uint32_t lastValidRxAt_;
  uint32_t nextFrequencyPollAt_;
  uint32_t nextModePollAt_;
  bool pendingDataModePoll_;
  uint32_t nextAfGainPollAt_;
  uint32_t nextFrontEndPollAt_;
  bool pollPreampNext_;
  uint32_t lastTxAt_;

  // Coalesced operator writes. Rapid controls replace older pending values
  // instead of building a stale CAT backlog.
  bool pendingVfoWrite_;
  uint8_t pendingVfoIndex_;
  bool pendingFrequencyWrite_;
  uint32_t pendingFrequencyHz_;
  bool pendingModeWrite_;
  G106Mode pendingMode_;
  bool pendingAfGainWrite_;
  uint8_t pendingAfGain_;
  bool pendingFrontEndWrite_;
  RxFrontEnd pendingFrontEnd_;

  static constexpr uint32_t FREQUENCY_POLL_INTERVAL_MS = 250;
  static constexpr uint32_t MODE_POLL_INTERVAL_MS = 750;
  static constexpr uint32_t AF_GAIN_POLL_INTERVAL_MS = 1800;
  static constexpr uint32_t FRONT_END_POLL_INTERVAL_MS = 1200;
  static constexpr uint32_t MIN_COMMAND_GAP_MS = 35;
  static constexpr uint32_t WRITE_CONFIRM_DELAY_MS = 80;
  static constexpr uint32_t CONNECTION_TIMEOUT_MS = 1800;

  uint8_t rxBuf_[g106civ::MAX_FRAME];
  size_t rxLen_;

  String consoleLine_;

  void sendFrame(const g106civ::Frame& frame);
  bool servicePendingWrites(uint32_t now);
  void receiveByte(uint8_t b);
  void handleFrame(const uint8_t* bytes, size_t length, bool injected, Stream* console);
  void scheduleInitialPolls(uint32_t now);
  void requestDataMode();
  void requestAttenuator();
  void requestPreamp();
  void noteFrontEndStateChange(bool oldKnown, RxFrontEnd oldState);
  uint8_t commandAddress();
  void applyCombinedMode(G106Mode baseMode, bool dataModeKnown, bool dataModeOn, Stream* log);

  void processConsoleLine(String line, Stream& console);
  void printState(Stream& console) const;
  void printHelp(Stream& console) const;

  bool injectHex(const String& hex, Stream& console);
  bool sendRawHex(const String& hex, Stream& console);

  static bool parseModeName(String s, G106Mode& mode);
  static size_t parseHexBytes(const String& hex, uint8_t* out, size_t maxLen);
};

} // namespace nbd
