#include "g106_controller.h"

namespace nbd {

G106Controller::G106Controller(HardwareSerial& radioSerial)
  : radio_(radioSerial),
    linkEnabled_(false),
    catLog_(false),
    haveFrequency_(false),
    haveMode_(false),
    haveDataMode_(false),
    haveAfGain_(false),
    haveAttenuator_(false),
    havePreamp_(false),
    connected_(false),
    radioModel_(RadioModel::UNKNOWN),
    profileModel_(RadioModel::UNKNOWN),
    radioAddress_(g106civ::G106_ADDR),
    nextProbeAddress_(g106civ::G106_ADDR),
    frequencyHz_(0),
    mode_(G106Mode::USB),
    dataModeOn_(false),
    afGain_(50),
    attenuatorOn_(false),
    preampOn_(false),
    stateRevision_(0),
    frequencyRevision_(0),
    modeRevision_(0),
    afGainRevision_(0),
    frontEndRevision_(0),
    lastValidRxAt_(0),
    nextFrequencyPollAt_(0),
    nextModePollAt_(0),
    pendingDataModePoll_(false),
    nextAfGainPollAt_(0),
    nextFrontEndPollAt_(0),
    pollPreampNext_(false),
    lastTxAt_(0),
    pendingVfoWrite_(false),
    pendingVfoIndex_(0),
    pendingFrequencyWrite_(false),
    pendingFrequencyHz_(0),
    pendingModeWrite_(false),
    pendingMode_(G106Mode::USB),
    pendingAfGainWrite_(false),
    pendingAfGain_(50),
    pendingFrontEndWrite_(false),
    pendingFrontEnd_(RxFrontEnd::NONE),
    rxBuf_{0},
    rxLen_(0) {}

void G106Controller::begin() {
  rxLen_ = 0;
  consoleLine_.reserve(180);
}

void G106Controller::scheduleInitialPolls(uint32_t now) {
  nextFrequencyPollAt_ = now;
  nextModePollAt_ = now + MIN_COMMAND_GAP_MS;
  nextAfGainPollAt_ = now + 2 * MIN_COMMAND_GAP_MS;
  nextFrontEndPollAt_ = now + 3 * MIN_COMMAND_GAP_MS;
}

void G106Controller::tick() {
  while (radio_.available()) {
    receiveByte(static_cast<uint8_t>(radio_.read()));
  }

  const uint32_t now = millis();

  if (linkEnabled_ && static_cast<uint32_t>(now - lastTxAt_) >= MIN_COMMAND_GAP_MS) {
    if (!servicePendingWrites(now)) {
      if (pendingDataModePoll_) {
        pendingDataModePoll_ = false;
        requestDataMode();
        return;
      }

      const bool frequencyDue =
        nextFrequencyPollAt_ == 0 || static_cast<int32_t>(now - nextFrequencyPollAt_) >= 0;
      const bool modeDue =
        nextModePollAt_ == 0 || static_cast<int32_t>(now - nextModePollAt_) >= 0;
      const bool afGainDue =
        nextAfGainPollAt_ == 0 || static_cast<int32_t>(now - nextAfGainPollAt_) >= 0;
      const bool frontEndDue =
        nextFrontEndPollAt_ == 0 || static_cast<int32_t>(now - nextFrontEndPollAt_) >= 0;

      if (frequencyDue) {
        requestFrequency();
        nextFrequencyPollAt_ = now + FREQUENCY_POLL_INTERVAL_MS;
      } else if (modeDue) {
        requestMode();
        nextModePollAt_ = now + MODE_POLL_INTERVAL_MS;
      } else if (afGainDue) {
        requestAfGain();
        nextAfGainPollAt_ = now + AF_GAIN_POLL_INTERVAL_MS;
      } else if (frontEndDue) {
        if (pollPreampNext_) requestPreamp();
        else requestAttenuator();
        pollPreampNext_ = !pollPreampNext_;
        nextFrontEndPollAt_ = now + FRONT_END_POLL_INTERVAL_MS;
      }
    }
  }

  if (connected_ && lastValidRxAt_ != 0 &&
      static_cast<uint32_t>(now - lastValidRxAt_) > CONNECTION_TIMEOUT_MS) {
    connected_ = false;
    radioModel_ = RadioModel::UNKNOWN;
    radioAddress_ = profileModel_ == RadioModel::G90 ? g106civ::G90_ADDR : g106civ::G106_ADDR;
    nextProbeAddress_ = radioAddress_;
    ++stateRevision_;
  }
}

void G106Controller::sendFrame(const g106civ::Frame& frame) {
  if (frame.length == 0) return;

  if (catLog_) {
    Serial.print("[G106 TX] ");
    Serial.println(g106civ::frameToHex(frame.bytes, frame.length));
  }

  if (!linkEnabled_) {
    if (catLog_) Serial.println("[G106 TX] link disabled; frame not written to radio");
    return;
  }

  radio_.write(frame.bytes, frame.length);
  radio_.flush();
  lastTxAt_ = millis();
}

bool G106Controller::servicePendingWrites(uint32_t now) {
  if (!linkEnabled_) return false;

  if (pendingVfoWrite_) {
    pendingVfoWrite_ = false;
    sendFrame(g106civ::selectVfo(pendingVfoIndex_, commandAddress()));
    nextFrequencyPollAt_ = now + WRITE_CONFIRM_DELAY_MS;
    nextModePollAt_ = now + WRITE_CONFIRM_DELAY_MS + MIN_COMMAND_GAP_MS;
    return true;
  }

  if (pendingFrequencyWrite_) {
    const uint32_t hz = pendingFrequencyHz_;
    pendingFrequencyWrite_ = false;
    sendFrame(g106civ::setFrequency(hz, commandAddress()));
    nextFrequencyPollAt_ = now + WRITE_CONFIRM_DELAY_MS;
    return true;
  }

  if (pendingModeWrite_) {
    const G106Mode mode = pendingMode_;
    pendingModeWrite_ = false;
    pendingDataModePoll_ = false;
    sendFrame(g106civ::setMode(mode, commandAddress()));
    nextModePollAt_ = now + WRITE_CONFIRM_DELAY_MS;
    return true;
  }

  if (pendingAfGainWrite_) {
    const uint8_t percent = pendingAfGain_;
    pendingAfGainWrite_ = false;
    sendFrame(g106civ::setAfGain(percent, commandAddress()));
    nextAfGainPollAt_ = now + WRITE_CONFIRM_DELAY_MS;
    return true;
  }

  if (pendingFrontEndWrite_) {
    if (!haveAttenuator_) {
      requestAttenuator();
      nextFrontEndPollAt_ = now + WRITE_CONFIRM_DELAY_MS;
      return true;
    }
    if (!havePreamp_) {
      requestPreamp();
      nextFrontEndPollAt_ = now + WRITE_CONFIRM_DELAY_MS;
      return true;
    }

    const bool oldKnown = true;
    const RxFrontEnd oldState = frontEnd();

    if (pendingFrontEnd_ == RxFrontEnd::PRE) {
      if (attenuatorOn_) {
        sendFrame(g106civ::toggleAttenuator(commandAddress()));
        attenuatorOn_ = false;
        noteFrontEndStateChange(oldKnown, oldState);
        nextFrontEndPollAt_ = now + WRITE_CONFIRM_DELAY_MS;
        return true;
      }
      if (!preampOn_) {
        sendFrame(g106civ::setPreamp(true, commandAddress()));
        preampOn_ = true;
        pendingFrontEndWrite_ = false;
        noteFrontEndStateChange(oldKnown, oldState);
        nextFrontEndPollAt_ = now + WRITE_CONFIRM_DELAY_MS;
        return true;
      }
    } else if (pendingFrontEnd_ == RxFrontEnd::ATT) {
      if (preampOn_) {
        sendFrame(g106civ::setPreamp(false, commandAddress()));
        preampOn_ = false;
        noteFrontEndStateChange(oldKnown, oldState);
        nextFrontEndPollAt_ = now + WRITE_CONFIRM_DELAY_MS;
        return true;
      }
      if (!attenuatorOn_) {
        sendFrame(g106civ::toggleAttenuator(commandAddress()));
        attenuatorOn_ = true;
        pendingFrontEndWrite_ = false;
        noteFrontEndStateChange(oldKnown, oldState);
        nextFrontEndPollAt_ = now + WRITE_CONFIRM_DELAY_MS;
        return true;
      }
    } else {
      if (preampOn_) {
        sendFrame(g106civ::setPreamp(false, commandAddress()));
        preampOn_ = false;
        noteFrontEndStateChange(oldKnown, oldState);
        nextFrontEndPollAt_ = now + WRITE_CONFIRM_DELAY_MS;
        return true;
      }
      if (attenuatorOn_) {
        sendFrame(g106civ::toggleAttenuator(commandAddress()));
        attenuatorOn_ = false;
        pendingFrontEndWrite_ = false;
        noteFrontEndStateChange(oldKnown, oldState);
        nextFrontEndPollAt_ = now + WRITE_CONFIRM_DELAY_MS;
        return true;
      }
    }

    pendingFrontEndWrite_ = false;
  }

  return false;
}

void G106Controller::selectVfo(uint8_t index) {
  if (!linkEnabled_) {
    if (catLog_) Serial.println("[G106 TX] link disabled; VFO write dropped");
    return;
  }
  pendingVfoIndex_ = index ? 1 : 0;
  pendingVfoWrite_ = true;
}

void G106Controller::requestFrequency() {
  sendFrame(g106civ::getFrequency(commandAddress()));
}

void G106Controller::setFrequency(uint32_t hz) {
  if (!frequencySupported(hz)) {
    Serial.printf("[G106 TX] rejected out-of-range frequency %lu Hz (HF range %lu-%lu Hz)\n",
                  static_cast<unsigned long>(hz),
                  static_cast<unsigned long>(HF_RX_MIN_HZ),
                  static_cast<unsigned long>(HF_RX_MAX_HZ));
    return;
  }
  if (!linkEnabled_) {
    if (catLog_) Serial.println("[G106 TX] link disabled; frequency write dropped");
    return;
  }
  pendingFrequencyHz_ = hz;
  pendingFrequencyWrite_ = true;
}

void G106Controller::requestMode() {
  sendFrame(g106civ::getMode(commandAddress()));
  // Follow the base-mode query with the G90/G106 data-mode query. 0x04
  // alone cannot distinguish USB from USB-D or LSB from LSB-D.
  pendingDataModePoll_ = true;
}

void G106Controller::requestDataMode() {
  sendFrame(g106civ::getDataMode(commandAddress()));
}

void G106Controller::setMode(G106Mode mode) {
  if (!linkEnabled_) {
    if (catLog_) Serial.println("[G106 TX] link disabled; mode write dropped");
    return;
  }
  pendingMode_ = mode;
  pendingModeWrite_ = true;
}

void G106Controller::requestAfGain() {
  sendFrame(g106civ::getAfGain(commandAddress()));
}

void G106Controller::setAfGain(uint8_t percent) {
  if (!linkEnabled_) {
    if (catLog_) Serial.println("[G106 TX] link disabled; AF gain write dropped");
    return;
  }
  pendingAfGain_ = percent > 100 ? 100 : percent;
  pendingAfGainWrite_ = true;
}

void G106Controller::requestAttenuator() {
  sendFrame(g106civ::getAttenuator(commandAddress()));
}

void G106Controller::requestPreamp() {
  sendFrame(g106civ::getPreamp(commandAddress()));
}


void G106Controller::requestFrontEnd() {
  haveAttenuator_ = false;
  havePreamp_ = false;
  nextFrontEndPollAt_ = millis();
  pollPreampNext_ = false;
}

void G106Controller::setFrontEnd(RxFrontEnd state) {
  if (!linkEnabled_) {
    if (catLog_) Serial.println("[G106 TX] link disabled; RX front-end write dropped");
    return;
  }
  pendingFrontEnd_ = state;
  pendingFrontEndWrite_ = true;
}

void G106Controller::noteFrontEndStateChange(bool oldKnown, RxFrontEnd oldState) {
  const bool newKnown = haveAttenuator_ && havePreamp_;
  if (newKnown && (!oldKnown || oldState != frontEnd())) {
    ++frontEndRevision_;
    ++stateRevision_;
  }
}

void G106Controller::syncNow() {
  if (!linkEnabled_) return;
  const uint32_t now = millis();
  nextFrequencyPollAt_ = now;
  nextModePollAt_ = now + MIN_COMMAND_GAP_MS;
  nextAfGainPollAt_ = now + 2 * MIN_COMMAND_GAP_MS;
  nextFrontEndPollAt_ = now + 3 * MIN_COMMAND_GAP_MS;
}

void G106Controller::setLinkEnabled(bool enabled) {
  if (linkEnabled_ == enabled) return;

  linkEnabled_ = enabled;

  if (linkEnabled_) {
    scheduleInitialPolls(millis());
    Serial.println("[G106] hardware link enabled; frequency/mode/audio/front-end sync active");
  } else {
    nextFrequencyPollAt_ = 0;
    nextModePollAt_ = 0;
    nextAfGainPollAt_ = 0;
    nextFrontEndPollAt_ = 0;
    pendingVfoWrite_ = false;
    pendingFrequencyWrite_ = false;
    pendingModeWrite_ = false;
    pendingDataModePoll_ = false;
    pendingAfGainWrite_ = false;
    pendingFrontEndWrite_ = false;
    lastValidRxAt_ = 0;
    radioModel_ = profileModel_;
    radioAddress_ = profileModel_ == RadioModel::G90 ? g106civ::G90_ADDR : g106civ::G106_ADDR;
    nextProbeAddress_ = radioAddress_;
    if (connected_) {
      connected_ = false;
      ++stateRevision_;
    }
    Serial.println("[G106] hardware link disabled");
  }
}

void G106Controller::receiveByte(uint8_t b) {
  if (rxLen_ == 0) {
    if (b == 0xFE) rxBuf_[rxLen_++] = b;
    return;
  }

  if (rxLen_ == 1) {
    if (b == 0xFE) rxBuf_[rxLen_++] = b;
    else rxLen_ = 0;
    return;
  }

  if (rxLen_ >= sizeof(rxBuf_)) {
    rxLen_ = 0;
    return;
  }

  rxBuf_[rxLen_++] = b;

  if (b == 0xFD) {
    handleFrame(rxBuf_, rxLen_, false, nullptr);
    rxLen_ = 0;
  }
}

uint8_t G106Controller::commandAddress() {
  if (profileModel_ == RadioModel::G106) return g106civ::G106_ADDR;
  if (profileModel_ == RadioModel::G90) return g106civ::G90_ADDR;
  if (connected_) return radioAddress_;
  const uint8_t address = nextProbeAddress_;
  nextProbeAddress_ = (nextProbeAddress_ == g106civ::G106_ADDR) ? g106civ::G90_ADDR : g106civ::G106_ADDR;
  return address;
}

void G106Controller::setRadioProfile(RadioModel model) {
  if (model != RadioModel::UNKNOWN && model != RadioModel::G106 && model != RadioModel::G90) model = RadioModel::UNKNOWN;
  if (profileModel_ == model) return;
  profileModel_ = model;
  radioModel_ = model;
  connected_ = false;
  haveFrequency_ = haveMode_ = haveDataMode_ = false;
  radioAddress_ = model == RadioModel::G90 ? g106civ::G90_ADDR : g106civ::G106_ADDR;
  nextProbeAddress_ = radioAddress_;
  scheduleInitialPolls(millis());
  ++stateRevision_;
  Serial.printf("[XIEGU] radio profile=%s%s\n", model == RadioModel::UNKNOWN ? "AUTO" : radioModelLabel(model), model == RadioModel::UNKNOWN ? " (common modes)" : "");
}

void G106Controller::handleFrame(
  const uint8_t* bytes,
  size_t length,
  bool injected,
  Stream* console
) {
  Stream& out = console ? *console : Serial;

  if (catLog_ || injected) {
    out.print(injected ? "[G106 INJECT] " : "[G106 RX] ");
    out.println(g106civ::frameToHex(bytes, length));
  }

  g106civ::Parsed parsed;
  if (!g106civ::parseFrame(bytes, length, parsed)) {
    if (injected) out.println("[G106] frame not recognized by G106 parser");
    return;
  }

  radioAddress_ = parsed.radioAddress;
  const bool connectionChanged = !connected_;
  connected_ = true;
  lastValidRxAt_ = millis();
  radioModel_ = profileModel_;
  if (connectionChanged) {
    ++stateRevision_;
    Serial.printf("[XIEGU] connected at CI-V address 0x%02X profile=%s\n", radioAddress_, profileModel_ == RadioModel::UNKNOWN ? "AUTO" : radioModelLabel(profileModel_));
  }

  if (parsed.isTuner) return;

  if (parsed.isFrequency) {
    const bool valueChanged = !haveFrequency_ || frequencyHz_ != parsed.frequencyHz;
    frequencyHz_ = parsed.frequencyHz;
    haveFrequency_ = true;

    if (valueChanged) {
      ++frequencyRevision_;
      ++stateRevision_;
    } else if (connectionChanged) {
      ++stateRevision_;
    }

    if (catLog_ || injected) {
      out.print("[G106] confirmed frequency ");
      out.print(frequencyHz_);
      out.println(" Hz");
    }
    return;
  }

  if (parsed.isMode) {
    applyCombinedMode(parsed.mode, haveDataMode_, dataModeOn_, (catLog_ || injected) ? &out : nullptr);
    if (connectionChanged) ++stateRevision_;
    return;
  }

  if (parsed.isDataMode) {
    haveDataMode_ = true;
    dataModeOn_ = parsed.dataModeOn;

    G106Mode baseMode = mode_;
    if (baseMode == G106Mode::LSB_D) baseMode = G106Mode::LSB;
    else if (baseMode == G106Mode::USB_D) baseMode = G106Mode::USB;

    applyCombinedMode(baseMode, true, dataModeOn_, (catLog_ || injected) ? &out : nullptr);
    if (connectionChanged) ++stateRevision_;
    return;
  }

  if (parsed.isAfGain) {
    const bool valueChanged = !haveAfGain_ || afGain_ != parsed.levelPercent;
    afGain_ = parsed.levelPercent;
    haveAfGain_ = true;
    if (valueChanged) {
      ++afGainRevision_;
      ++stateRevision_;
    } else if (connectionChanged) {
      ++stateRevision_;
    }
    if (catLog_ || injected) {
      out.print("[G106] confirmed AF gain ");
      out.print(afGain_);
      out.println('%');
    }
    return;
  }

  if (parsed.isAttenuator) {
    const bool oldKnown = haveAttenuator_ && havePreamp_;
    const RxFrontEnd oldState = frontEnd();
    attenuatorOn_ = parsed.switchOn;
    haveAttenuator_ = true;
    noteFrontEndStateChange(oldKnown, oldState);
    if (connectionChanged) ++stateRevision_;
    if (catLog_ || injected) {
      out.print("[G106] confirmed ATT ");
      out.println(attenuatorOn_ ? "ON" : "OFF");
    }
    return;
  }

  if (parsed.isPreamp) {
    const bool oldKnown = haveAttenuator_ && havePreamp_;
    const RxFrontEnd oldState = frontEnd();
    preampOn_ = parsed.switchOn;
    havePreamp_ = true;
    noteFrontEndStateChange(oldKnown, oldState);
    if (connectionChanged) ++stateRevision_;
    if (catLog_ || injected) {
      out.print("[G106] confirmed PRE ");
      out.println(preampOn_ ? "ON" : "OFF");
    }
    return;
  }

  if (connectionChanged) ++stateRevision_;

  if (catLog_ || injected) {
    if (parsed.isAck) out.println("[G106] ACK");
    else if (parsed.isNak) out.println("[G106] NAK");
  }
}

void G106Controller::applyCombinedMode(
  G106Mode baseMode,
  bool dataModeKnown,
  bool dataModeOn,
  Stream* log
) {
  G106Mode combined = baseMode;
  if (dataModeKnown && dataModeOn) {
    if (baseMode == G106Mode::LSB) combined = G106Mode::LSB_D;
    else if (baseMode == G106Mode::USB) combined = G106Mode::USB_D;
  }

  const bool valueChanged = !haveMode_ || mode_ != combined;
  mode_ = combined;
  haveMode_ = true;

  if (valueChanged) {
    ++modeRevision_;
    ++stateRevision_;
  }

  if (log) {
    log->print("[G106] confirmed mode ");
    log->println(modeLabel(mode_));
  }
}

bool G106Controller::parseModeName(String s, G106Mode& mode) {
  s.trim();
  s.toLowerCase();

  if (s == "lsb") { mode = G106Mode::LSB; return true; }
  if (s == "lsb-d" || s == "l-d") { mode = G106Mode::LSB_D; return true; }
  if (s == "usb") { mode = G106Mode::USB; return true; }
  if (s == "usb-d" || s == "u-d") { mode = G106Mode::USB_D; return true; }
  if (s == "am") { mode = G106Mode::AM; return true; }
  if (s == "cw") { mode = G106Mode::CW; return true; }
  if (s == "cwr" || s == "cw-r") { mode = G106Mode::CWR; return true; }
  if (s == "nfm" || s == "fm") { mode = G106Mode::NFM; return true; }

  return false;
}

size_t G106Controller::parseHexBytes(
  const String& hex,
  uint8_t* out,
  size_t maxLen
) {
  if (!out || maxLen == 0) return 0;

  size_t count = 0;
  int i = 0;

  while (i < static_cast<int>(hex.length()) && count < maxLen) {
    while (i < static_cast<int>(hex.length()) &&
           isspace(static_cast<unsigned char>(hex[i]))) ++i;
    if (i >= static_cast<int>(hex.length())) break;

    const int start = i;
    while (i < static_cast<int>(hex.length()) &&
           !isspace(static_cast<unsigned char>(hex[i]))) ++i;

    String token = hex.substring(start, i);
    if (token.startsWith("0x") || token.startsWith("0X")) token = token.substring(2);
    if (token.length() == 0 || token.length() > 2) return 0;

    char* end = nullptr;
    long v = strtol(token.c_str(), &end, 16);
    if (!end || *end != '\0' || v < 0 || v > 255) return 0;
    out[count++] = static_cast<uint8_t>(v);
  }

  return count;
}

bool G106Controller::injectHex(const String& hex, Stream& console) {
  uint8_t bytes[g106civ::MAX_FRAME];
  const size_t n = parseHexBytes(hex, bytes, sizeof(bytes));

  if (n == 0) {
    console.println("[G106] rxhex parse error");
    return false;
  }

  handleFrame(bytes, n, true, &console);
  return true;
}

bool G106Controller::sendRawHex(const String& hex, Stream& console) {
  uint8_t bytes[g106civ::MAX_FRAME];
  const size_t n = parseHexBytes(hex, bytes, sizeof(bytes));

  if (n == 0) {
    console.println("[G106] txhex parse error");
    return false;
  }

  console.print("[G106 RAW TX] ");
  console.println(g106civ::frameToHex(bytes, n));

  if (linkEnabled_) {
    radio_.write(bytes, n);
    radio_.flush();
    lastTxAt_ = millis();
  } else {
    console.println("[G106 RAW TX] link disabled; bytes not written to radio");
  }

  return true;
}

void G106Controller::printState(Stream& console) const {
  console.println("--- G106 state ---");

  console.print("link: ");
  console.println(linkEnabled_ ? "ON" : "OFF");

  console.print("catlog: ");
  console.println(catLog_ ? "ON" : "OFF");

  console.print("connected: ");
  console.println(connected_ ? "YES" : "NO");
  console.print("radio: ");
  console.print(radioModelLabel(radioModel_));
  console.print(" / 0x");
  console.println(radioAddress_, HEX);

  console.print("sync: frequency ");
  console.print(FREQUENCY_POLL_INTERVAL_MS);
  console.print("ms / mode ");
  console.print(MODE_POLL_INTERVAL_MS);
  console.println("ms");

  console.print("frequency: ");
  if (haveFrequency_) {
    console.print(frequencyHz_);
    console.println(" Hz");
  } else {
    console.println("unconfirmed");
  }

  console.print("mode: ");
  console.println(haveMode_ ? modeLabel(mode_) : "unconfirmed");

  console.print("AF gain: ");
  if (haveAfGain_) { console.print(afGain_); console.println('%'); }
  else console.println("unconfirmed");

  console.print("RX front end: ");
  if (hasFrontEnd()) console.println(rxFrontEndLabel(frontEnd()));
  else console.println("unconfirmed");
}

void G106Controller::printHelp(Stream& console) const {
  console.println();
  console.println("MemPuck G-Series console");
  console.println("  g106 help");
  console.println("  g106 state");
  console.println("  g106 link on|off");
  console.println("  g106 catlog on|off");
  console.println("  g106 getfreq");
  console.println("  g106 setfreq <Hz>");
  console.println("  g106 getmode");
  console.println("  g106 setmode lsb|lsb-d|usb|usb-d|am|cw|cwr|nfm");
  console.println("  g106 getaf");
  console.println("  g106 setaf <0-100>");
  console.println("  g106 getfe");
  console.println("  g106 setfe att|none|pre");
  console.println("  g106 sync");
  console.println("  g106 rxhex <FE FE ... FD>");
  console.println("  g106 txhex <FE FE ... FD>");
  console.println();
}

void G106Controller::processConsoleLine(String line, Stream& console) {
  line.trim();
  if (line.length() == 0) return;

  if (line == "?" || line == "help" || line == "g106" || line == "g106 help") {
    printHelp(console);
    return;
  }

  if (!line.startsWith("g106 ")) {
    console.println("Unknown command. Type: g106 help");
    return;
  }

  String args = line.substring(5);
  args.trim();

  if (args == "state") {
    printState(console);
    return;
  }

  if (args == "getfreq") {
    requestFrequency();
    return;
  }

  if (args.startsWith("setfreq ")) {
    String value = args.substring(8);
    value.trim();
    const uint32_t hz = static_cast<uint32_t>(strtoul(value.c_str(), nullptr, 10));
    if (hz == 0) {
      console.println("[G106] invalid frequency");
      return;
    }
    setFrequency(hz);
    return;
  }

  if (args == "getmode") {
    requestMode();
    return;
  }

  if (args == "getaf") {
    requestAfGain();
    return;
  }

  if (args.startsWith("setaf ")) {
    const int value = args.substring(6).toInt();
    if (value < 0 || value > 100) {
      console.println("[G106] AF gain must be 0-100");
      return;
    }
    setAfGain(static_cast<uint8_t>(value));
    return;
  }

  if (args == "getfe") {
    requestFrontEnd();
    return;
  }

  if (args.startsWith("setfe ")) {
    String value = args.substring(6);
    value.trim();
    value.toLowerCase();
    if (value == "att") setFrontEnd(RxFrontEnd::ATT);
    else if (value == "none" || value == "off") setFrontEnd(RxFrontEnd::NONE);
    else if (value == "pre") setFrontEnd(RxFrontEnd::PRE);
    else {
      console.println("[G106] RX front end must be att|none|pre");
      return;
    }
    return;
  }

  if (args == "sync") {
    if (!linkEnabled_) {
      console.println("[G106] link is OFF; use: g106 link on");
      return;
    }
    syncNow();
    return;
  }

  if (args.startsWith("setmode ")) {
    G106Mode mode;
    String value = args.substring(8);
    if (!parseModeName(value, mode)) {
      console.println("[G106] invalid mode");
      return;
    }
    setMode(mode);
    return;
  }

  if (args.startsWith("link ")) {
    String value = args.substring(5);
    value.trim();
    value.toLowerCase();

    if (value == "on") setLinkEnabled(true);
    else if (value == "off") setLinkEnabled(false);
    else {
      console.println("[G106] use: g106 link on|off");
      return;
    }

    console.print("[G106] link ");
    console.println(linkEnabled_ ? "ON" : "OFF");
    return;
  }

  if (args.startsWith("catlog ")) {
    String value = args.substring(7);
    value.trim();
    value.toLowerCase();

    if (value == "on") setCatLog(true);
    else if (value == "off") setCatLog(false);
    else {
      console.println("[G106] use: g106 catlog on|off");
      return;
    }

    console.print("[G106] catlog ");
    console.println(catLog_ ? "ON" : "OFF");
    return;
  }

  if (args.startsWith("rxhex ")) {
    injectHex(args.substring(6), console);
    return;
  }

  if (args.startsWith("txhex ")) {
    sendRawHex(args.substring(6), console);
    return;
  }

  console.println("Unknown G106 command. Type: g106 help");
}

void G106Controller::consoleTick(Stream& console) {
  while (console.available()) {
    const char c = static_cast<char>(console.read());

    if (c == '\r' || c == '\n') {
      if (consoleLine_.length()) {
        String line = consoleLine_;
        consoleLine_ = "";
        processConsoleLine(line, console);
      }
      continue;
    }

    if (c == 8 || c == 127) {
      if (consoleLine_.length()) consoleLine_.remove(consoleLine_.length() - 1);
      continue;
    }

    if (consoleLine_.length() < 180) consoleLine_ += c;
  }
}

} // namespace nbd
