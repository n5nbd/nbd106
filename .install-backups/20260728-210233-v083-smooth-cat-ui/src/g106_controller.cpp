#include "g106_controller.h"
#include "nbd_board.h"

namespace nbd {

namespace {

struct ProbeFraming {
  uint32_t config;
  const char* label;
};

struct ProbeQuery {
  const char* label;
  uint8_t bytes[2];
  uint8_t length;
};

static const ProbeFraming PROBE_FRAMINGS[] = {
  {SERIAL_8N1, "8N1"},
  {SERIAL_8N2, "8N2"},
};

static const uint8_t PROBE_ADDRESSES[] = {
  0x70,
  0x88,
  0xA4,
  0x00,
};

static const ProbeQuery PROBE_QUERIES[] = {
  {"selected-VFO frequency 25 00", {0x25, 0x00}, 2},
  {"selected-VFO mode 26 00",      {0x26, 0x00}, 2},
  {"legacy frequency 03",          {0x03, 0x00}, 1},
  {"legacy mode 04",               {0x04, 0x00}, 1},
};

static constexpr size_t PROBE_FRAMING_COUNT =
  sizeof(PROBE_FRAMINGS) / sizeof(PROBE_FRAMINGS[0]);
static constexpr size_t PROBE_ADDRESS_COUNT =
  sizeof(PROBE_ADDRESSES) / sizeof(PROBE_ADDRESSES[0]);
static constexpr size_t PROBE_QUERY_COUNT =
  sizeof(PROBE_QUERIES) / sizeof(PROBE_QUERIES[0]);
static constexpr size_t PROBE_STEP_COUNT =
  PROBE_FRAMING_COUNT * PROBE_ADDRESS_COUNT * PROBE_QUERY_COUNT;

static constexpr uint32_t PROBE_SETTLE_MS = 100;
static constexpr uint32_t PROBE_REPLY_MS = 500;
static constexpr uint32_t PROBE_RX_LINE_SAMPLE_US = 25000;

struct RxLineSample {
  int initialLevel;
  int finalLevel;
  uint32_t samples;
  uint32_t lowSamples;
  uint32_t transitions;
};

RxLineSample sampleRxLine(uint32_t durationUs) {
  RxLineSample result{};
  result.initialLevel = digitalRead(board::G106_RX);
  result.finalLevel = result.initialLevel;

  int previous = result.initialLevel;
  const uint32_t startedAt = micros();
  do {
    const int level = digitalRead(board::G106_RX);
    ++result.samples;
    if (level == LOW) ++result.lowSamples;
    if (level != previous) {
      ++result.transitions;
      previous = level;
    }
    result.finalLevel = level;
  } while (static_cast<uint32_t>(micros() - startedAt) < durationUs);

  return result;
}

void decodeProbeStep(
  size_t step,
  size_t& framingIndex,
  size_t& addressIndex,
  size_t& queryIndex
) {
  queryIndex = step % PROBE_QUERY_COUNT;
  step /= PROBE_QUERY_COUNT;
  addressIndex = step % PROBE_ADDRESS_COUNT;
  framingIndex = step / PROBE_ADDRESS_COUNT;
}

} // namespace

G106Controller::G106Controller(HardwareSerial& radioSerial)
  : radio_(radioSerial),
    linkEnabled_(false),
    catLog_(true),
    rawLog_(true),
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
    rxLen_(0),
    rawRxBuf_{0},
    rawRxLen_(0),
    rawRxLastByteAt_(0),
    rawRxTotal_(0),
    probeActive_(false),
    probePhase_(ProbePhase::Idle),
    probeStep_(0),
    probeDeadlineAt_(0),
    probeRxStartTotal_(0),
    probeResponseSeen_(false),
    probeResponse_{0},
    probeResponseLen_(0) {}

void G106Controller::begin() {
  rxLen_ = 0;
  rawRxLen_ = 0;
  rawRxTotal_ = 0;
  consoleLine_.reserve(180);
}

void G106Controller::tick() {
  while (radio_.available()) {
    const uint8_t b = static_cast<uint8_t>(radio_.read());
    ++rawRxTotal_;
    appendRawByte(b);
    receiveByte(b);
  }

  const uint32_t now = millis();

  if (rawRxLen_ && now - rawRxLastByteAt_ >= 10) {
    flushRawRx();
  }

  if (probeActive_) {
    tickProbe(now);
  } else if (
    linkEnabled_ &&
    (nextPollAt_ == 0 || static_cast<int32_t>(now - nextPollAt_) >= 0)
  ) {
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

  if (probeActive_) {
    if (catLog_) Serial.println("[G106 TX] blocked while read-only probe is active");
    return;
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
  if (!linkEnabled_ || probeActive_) return;

  requestFrequency();
  requestMode();
  pollModeNext_ = false;
  nextPollAt_ = millis() + POLL_INTERVAL_MS;
}

void G106Controller::setLinkEnabled(bool enabled) {
  if (probeActive_ && !enabled) {
    Stream& console = Serial;
    stopProbe(console, true);
  }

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

void G106Controller::appendRawByte(uint8_t b) {
  rawRxLastByteAt_ = millis();

  if (!rawLog_) return;

  if (rawRxLen_ >= sizeof(rawRxBuf_)) {
    flushRawRx();
  }

  rawRxBuf_[rawRxLen_++] = b;
}

void G106Controller::flushRawRx() {
  if (!rawRxLen_) return;

  if (rawLog_) {
    Serial.print("[G106 RAW RX] ");
    Serial.println(g106civ::frameToHex(rawRxBuf_, rawRxLen_));
  }

  rawRxLen_ = 0;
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
      rxLen_ = 0;
    }
    return;
  }

  if (rxLen_ >= sizeof(rxBuf_)) {
    rxLen_ = 0;
    return;
  }

  rxBuf_[rxLen_++] = b;

  if (b == 0xFD) {
    if (probeActive_) observeProbeFrame(rxBuf_, rxLen_);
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

void G106Controller::configureProbeUart(uint32_t serialConfig) {
  radio_.flush();
  radio_.end();
  delay(20);

  // GPIO35 cannot provide an internal pull-up.  Disable the core's default
  // RX pull request before every reinitialization so the UART attaches cleanly
  // and the G106 remains responsible for the idle-high line level.
  if (!radio_.enableRxInternalPull(false)) {
    Serial.println("[G106 UART] warning: RX pull disable rejected before begin");
  }

  radio_.begin(
    board::G106_BAUD,
    serialConfig,
    board::G106_RX,
    board::G106_TX
  );

  while (radio_.available()) radio_.read();
  rxLen_ = 0;
  rawRxLen_ = 0;
}

void G106Controller::startProbe(Stream& console) {
  if (!linkEnabled_) {
    console.println("[G106 PROBE] link is OFF; use: g106 link on");
    return;
  }

  if (probeActive_) {
    console.println("[G106 PROBE] already active");
    return;
  }

  probeActive_ = true;
  probePhase_ = ProbePhase::Configure;
  probeStep_ = 0;
  probeDeadlineAt_ = 0;
  probeRxStartTotal_ = rawRxTotal_;
  probeResponseSeen_ = false;
  probeResponseLen_ = 0;
  rawLog_ = true;
  nextPollAt_ = 0;
  rxLen_ = 0;
  rawRxLen_ = 0;

  while (radio_.available()) radio_.read();

  console.println();
  console.println("[G106 PROBE] starting bounded READ-ONLY CAT probe");
  console.println("[G106 PROBE] GPIO35 RX / GPIO22 TX; 19200 baud; RX internal pull OFF");
  console.println("[G106 PROBE] testing 8N1/8N2, addresses 70/88/A4/00, commands 25/26/03/04");
  console.println("[G106 PROBE] normal polling and all UI write frames are blocked until the probe ends");
}

void G106Controller::stopProbe(Stream& console, bool restoreBaseline) {
  if (!probeActive_) {
    console.println("[G106 PROBE] not active");
    return;
  }

  probeActive_ = false;
  probePhase_ = ProbePhase::Idle;
  probeResponseSeen_ = false;
  probeResponseLen_ = 0;

  if (restoreBaseline) {
    configureProbeUart(SERIAL_8N1);
    console.println("[G106 PROBE] UART restored to 19200 8N1");
  }

  linkEnabled_ = false;
  nextPollAt_ = 0;
  console.println("[G106 PROBE] stopped; hardware link is OFF");
}

void G106Controller::sendProbeStep() {
  size_t framingIndex = 0;
  size_t addressIndex = 0;
  size_t queryIndex = 0;
  decodeProbeStep(probeStep_, framingIndex, addressIndex, queryIndex);

  const ProbeFraming& framing = PROBE_FRAMINGS[framingIndex];
  const uint8_t address = PROBE_ADDRESSES[addressIndex];
  const ProbeQuery& query = PROBE_QUERIES[queryIndex];

  uint8_t frame[g106civ::MAX_FRAME] = {0};
  frame[0] = 0xFE;
  frame[1] = 0xFE;
  frame[2] = address;
  frame[3] = g106civ::CONTROLLER_ADDR;
  for (size_t i = 0; i < query.length; ++i) frame[4 + i] = query.bytes[i];
  frame[4 + query.length] = 0xFD;
  const size_t frameLength = 5 + query.length;

  Serial.printf(
    "[G106 PROBE %02u/%02u] 19200 %s addr=%02X query=%s\n",
    static_cast<unsigned>(probeStep_ + 1),
    static_cast<unsigned>(PROBE_STEP_COUNT),
    framing.label,
    address,
    query.label
  );
  Serial.print("[G106 PROBE TX] ");
  Serial.println(g106civ::frameToHex(frame, frameLength));

  probeRxStartTotal_ = rawRxTotal_;
  probeResponseSeen_ = false;
  probeResponseLen_ = 0;
  rxLen_ = 0;
  rawRxLen_ = 0;
  while (radio_.available()) radio_.read();

  const int idleBeforeTx = digitalRead(board::G106_RX);
  radio_.write(frame, frameLength);
  radio_.flush();

  // Observe the physical RX pad immediately after TX completes.  UART2 keeps
  // receiving in hardware while this tight sampler runs, so this distinguishes
  // "radio line never moved" from "line moved but UART/parser heard nothing."
  const RxLineSample line = sampleRxLine(PROBE_RX_LINE_SAMPLE_US);
  Serial.printf(
    "[G106 PROBE RX LINE] pre=%s start=%s end=%s low=%lu/%lu transitions=%lu\n",
    idleBeforeTx == HIGH ? "HIGH" : "LOW",
    line.initialLevel == HIGH ? "HIGH" : "LOW",
    line.finalLevel == HIGH ? "HIGH" : "LOW",
    static_cast<unsigned long>(line.lowSamples),
    static_cast<unsigned long>(line.samples),
    static_cast<unsigned long>(line.transitions)
  );
}

void G106Controller::observeProbeFrame(const uint8_t* bytes, size_t length) {
  if (!probeActive_ || !bytes || length < 6) return;
  if (bytes[0] != 0xFE || bytes[1] != 0xFE || bytes[length - 1] != 0xFD) return;

  size_t framingIndex = 0;
  size_t addressIndex = 0;
  size_t queryIndex = 0;
  decodeProbeStep(probeStep_, framingIndex, addressIndex, queryIndex);
  const uint8_t queriedAddress = PROBE_ADDRESSES[addressIndex];

  const bool addressedReply =
    bytes[2] == g106civ::CONTROLLER_ADDR &&
    bytes[3] != g106civ::CONTROLLER_ADDR &&
    (queriedAddress == 0x00 || bytes[3] == queriedAddress);

  if (!addressedReply) return;

  probeResponseSeen_ = true;
  probeResponseLen_ = min(length, sizeof(probeResponse_));
  memcpy(probeResponse_, bytes, probeResponseLen_);
}

void G106Controller::finishProbeSuccess() {
  flushRawRx();

  size_t framingIndex = 0;
  size_t addressIndex = 0;
  size_t queryIndex = 0;
  decodeProbeStep(probeStep_, framingIndex, addressIndex, queryIndex);

  Serial.println();
  Serial.println("[G106 PROBE] *** VALID DIRECTIONAL REPLY FOUND ***");
  Serial.printf("[G106 PROBE] framing: 19200 %s\n", PROBE_FRAMINGS[framingIndex].label);
  Serial.printf("[G106 PROBE] queried address: 0x%02X\n", PROBE_ADDRESSES[addressIndex]);
  Serial.printf("[G106 PROBE] reply source address: 0x%02X\n", probeResponse_[3]);
  Serial.print("[G106 PROBE] query: ");
  Serial.println(PROBE_QUERIES[queryIndex].label);
  Serial.print("[G106 PROBE] reply: ");
  Serial.println(g106civ::frameToHex(probeResponse_, probeResponseLen_));
  Serial.println("[G106 PROBE] copy this entire result block back to ChatGPT");
  Serial.println("[G106 PROBE] hardware link is now OFF; winning UART framing remains selected");
  Serial.println();

  probeActive_ = false;
  probePhase_ = ProbePhase::Idle;
  linkEnabled_ = false;
  nextPollAt_ = 0;
}

void G106Controller::finishProbeFailure() {
  flushRawRx();

  Serial.println();
  Serial.println("[G106 PROBE] finished: no complete directional CI-V reply detected");
  Serial.println("[G106 PROBE] raw-byte lines above are still significant; copy the full probe log");

  probeActive_ = false;
  probePhase_ = ProbePhase::Idle;
  configureProbeUart(SERIAL_8N1);
  linkEnabled_ = false;
  nextPollAt_ = 0;
  Serial.println("[G106 PROBE] UART restored to 19200 8N1; hardware link is OFF");
  Serial.println();
}

void G106Controller::tickProbe(uint32_t now) {
  if (!probeActive_) return;

  if (probeResponseSeen_) {
    finishProbeSuccess();
    return;
  }

  if (probePhase_ == ProbePhase::Configure) {
    if (probeStep_ >= PROBE_STEP_COUNT) {
      finishProbeFailure();
      return;
    }

    size_t framingIndex = 0;
    size_t addressIndex = 0;
    size_t queryIndex = 0;
    decodeProbeStep(probeStep_, framingIndex, addressIndex, queryIndex);
    (void)addressIndex;
    (void)queryIndex;

    configureProbeUart(PROBE_FRAMINGS[framingIndex].config);
    probeDeadlineAt_ = now + PROBE_SETTLE_MS;
    probePhase_ = ProbePhase::Settle;
    return;
  }

  if (probePhase_ == ProbePhase::Settle) {
    if (static_cast<int32_t>(now - probeDeadlineAt_) < 0) return;

    sendProbeStep();
    probeDeadlineAt_ = now + PROBE_REPLY_MS;
    probePhase_ = ProbePhase::WaitReply;
    return;
  }

  if (probePhase_ == ProbePhase::WaitReply) {
    if (static_cast<int32_t>(now - probeDeadlineAt_) < 0) return;

    flushRawRx();
    const uint32_t bytesSeen = rawRxTotal_ - probeRxStartTotal_;
    if (bytesSeen) {
      Serial.printf(
        "[G106 PROBE] candidate produced %lu raw RX byte(s), but no complete directional frame\n",
        static_cast<unsigned long>(bytesSeen)
      );
    }

    ++probeStep_;
    probePhase_ = ProbePhase::Configure;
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

  console.print("rawlog: ");
  console.println(rawLog_ ? "ON" : "OFF");

  console.print("probe: ");
  console.println(probeActive_ ? "ACTIVE" : "idle");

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
  console.println("  g106 rawlog on|off");
  console.println("  g106 probe");
  console.println("  g106 probe stop");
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

  if (args == "probe") {
    startProbe(console);
    return;
  }

  if (args == "probe stop") {
    stopProbe(console, true);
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

  if (args.startsWith("rawlog ")) {
    String value = args.substring(7);
    value.trim();
    value.toLowerCase();

    if (value == "on") {
      setRawLog(true);
    } else if (value == "off") {
      flushRawRx();
      setRawLog(false);
    } else {
      console.println("[G106] use: g106 rawlog on|off");
      return;
    }

    console.print("[G106] rawlog ");
    console.println(rawLog_ ? "ON" : "OFF");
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
