#include "g106_controller.h"

namespace nbd {

G106Controller::G106Controller(HardwareSerial& radioSerial)
  : radio_(radioSerial),
    linkEnabled_(false),
    catLog_(true),
    haveFrequency_(false),
    haveMode_(false),
    connected_(false),
    frequencyHz_(0),
    mode_(G106Mode::USB),
    stateRevision_(0),
    frequencyRevision_(0),
    modeRevision_(0),
    lastValidRxAt_(0),
    nextPollAt_(0),
    pollModeNext_(false),
    rxBuf_{0},
    rxLen_(0) {}

void G106Controller::begin() {
  rxLen_ = 0;
  consoleLine_.reserve(180);
}

void G106Controller::tick() {
  while (radio_.available()) {
    receiveByte(static_cast<uint8_t>(radio_.read()));
  }

  const uint32_t now = millis();

  // While the CAT link is enabled, gently alternate selected-VFO frequency
  // and mode queries. This keeps NBD106 synchronized with front-panel radio
  // changes without introducing continuous S-meter polling.
  if (linkEnabled_ && (nextPollAt_ == 0 || static_cast<int32_t>(now - nextPollAt_) >= 0)) {
    if (pollModeNext_) requestMode();
    else requestFrequency();

    pollModeNext_ = !pollModeNext_;
    nextPollAt_ = now + POLL_INTERVAL_MS;
  }

  if (connected_ && lastValidRxAt_ != 0 && now - lastValidRxAt_ > 3600) {
    connected_ = false;
    ++stateRevision_;
  }
}

void G106Controller::sendFrame(const g106civ::Frame& frame) {
  if (frame.length == 0) return;

  if (catLog_) {
    Serial.print("[G106 TX] ");
    Serial.println(g106civ::frameToHex(frame.bytes, frame.length));
  }

  if (linkEnabled_) {
    radio_.write(frame.bytes, frame.length);
    radio_.flush();
  } else if (catLog_) {
    Serial.println("[G106 TX] link disabled; frame not written to radio");
  }
}

void G106Controller::selectVfo(uint8_t index) {
  sendFrame(g106civ::selectVfo(index));
}

void G106Controller::requestFrequency() {
  sendFrame(g106civ::getFrequency());
}

void G106Controller::setFrequency(uint32_t hz) {
  sendFrame(g106civ::setFrequency(hz));
}

void G106Controller::requestMode() {
  sendFrame(g106civ::getMode());
}

void G106Controller::setMode(G106Mode mode) {
  sendFrame(g106civ::setMode(mode));
}

void G106Controller::syncNow() {
  if (!linkEnabled_) return;

  // A manual sync asks for both authoritative values immediately. The
  // periodic alternating poll then resumes at its normal low rate.
  requestFrequency();
  requestMode();
  pollModeNext_ = false;
  nextPollAt_ = millis() + POLL_INTERVAL_MS;
}

void G106Controller::setLinkEnabled(bool enabled) {
  if (linkEnabled_ == enabled) return;

  linkEnabled_ = enabled;

  if (linkEnabled_) {
    pollModeNext_ = false;
    nextPollAt_ = 0;
    Serial.println("[G106] hardware link enabled; automatic frequency/mode sync active");
  } else {
    nextPollAt_ = 0;
    lastValidRxAt_ = 0;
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
    if (b == 0xFE) {
      rxBuf_[rxLen_++] = b;
    } else {
      rxLen_ = (b == 0xFE) ? 1 : 0;
    }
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

void G106Controller::handleFrame(
  const uint8_t* bytes,
  size_t length,
  bool injected,
  Stream* console
) {
  Stream& out = console ? *console : Serial;

  if (catLog_) {
    out.print(injected ? "[G106 INJECT] " : "[G106 RX] ");
    out.println(g106civ::frameToHex(bytes, length));
  }

  g106civ::Parsed parsed;
  if (!g106civ::parseFrame(bytes, length, parsed)) {
    if (injected) out.println("[G106] frame not recognized by G106 parser");
    return;
  }

  connected_ = true;
  lastValidRxAt_ = millis();

  if (parsed.isFrequency) {
    frequencyHz_ = parsed.frequencyHz;
    haveFrequency_ = true;
    ++frequencyRevision_;
    ++stateRevision_;

    out.print("[G106] confirmed frequency ");
    out.print(frequencyHz_);
    out.println(" Hz");
    return;
  }

  if (parsed.isMode) {
    mode_ = parsed.mode;
    haveMode_ = true;
    ++modeRevision_;
    ++stateRevision_;

    out.print("[G106] confirmed mode ");
    out.println(modeLabel(mode_));
    return;
  }

  if (parsed.isAck) {
    out.println("[G106] ACK");
    return;
  }

  if (parsed.isNak) {
    out.println("[G106] NAK");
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
    while (
      i < static_cast<int>(hex.length()) &&
      isspace(static_cast<unsigned char>(hex[i]))
    ) {
      ++i;
    }

    if (i >= static_cast<int>(hex.length())) break;

    const int start = i;

    while (
      i < static_cast<int>(hex.length()) &&
      !isspace(static_cast<unsigned char>(hex[i]))
    ) {
      ++i;
    }

    String token = hex.substring(start, i);
    if (token.startsWith("0x") || token.startsWith("0X")) {
      token = token.substring(2);
    }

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

  console.print("sync: ");
  console.println(linkEnabled_ ? "AUTO frequency/mode" : "OFF");

  console.print("frequency: ");
  if (haveFrequency_) {
    console.print(frequencyHz_);
    console.println(" Hz");
  } else {
    console.println("unconfirmed");
  }

  console.print("mode: ");
  console.println(haveMode_ ? modeLabel(mode_) : "unconfirmed");
}

void G106Controller::printHelp(Stream& console) const {
  console.println();
  console.println("NBD106 G106 diagnostic console");
  console.println("  g106 help");
  console.println("  g106 state");
  console.println("  g106 link on|off");
  console.println("  g106 catlog on|off");
  console.println("  g106 getfreq");
  console.println("  g106 setfreq <Hz>");
  console.println("  g106 getmode");
  console.println("  g106 setmode lsb|lsb-d|usb|usb-d|am|cw");
  console.println("  g106 sync");
  console.println("  g106 rxhex <FE FE ... FD>");
  console.println("  g106 txhex <FE FE ... FD>");
  console.println();
}

void G106Controller::processConsoleLine(String line, Stream& console) {
  line.trim();
  if (line.length() == 0) return;

  if (
    line == "?" ||
    line == "help" ||
    line == "g106" ||
    line == "g106 help"
  ) {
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

    const uint32_t hz =
      static_cast<uint32_t>(strtoul(value.c_str(), nullptr, 10));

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

    if (value == "on") {
      setLinkEnabled(true);
    } else if (value == "off") {
      setLinkEnabled(false);
    } else {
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

    if (value == "on") {
      setCatLog(true);
    } else if (value == "off") {
      setCatLog(false);
    } else {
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

    // Process either CR or LF. Empty lines are ignored, so CRLF is safe.
    if (c == '\r' || c == '\n') {
      if (consoleLine_.length()) {
        String line = consoleLine_;
        consoleLine_ = "";
        processConsoleLine(line, console);
      }
      continue;
    }

    if (c == 8 || c == 127) {
      if (consoleLine_.length()) {
        consoleLine_.remove(consoleLine_.length() - 1);
      }
      continue;
    }

    if (consoleLine_.length() < 180) {
      consoleLine_ += c;
    }
  }
}

} // namespace nbd
