#include "g106_civ.h"

namespace nbd {
namespace g106civ {

namespace {

Frame makeFrame(const uint8_t* payload, size_t payloadLen) {
  Frame f;
  if (!payload || payloadLen + 5 > MAX_FRAME) return f;

  f.bytes[0] = 0xFE;
  f.bytes[1] = 0xFE;
  f.bytes[2] = RADIO_ADDR;
  f.bytes[3] = CONTROLLER_ADDR;

  for (size_t i = 0; i < payloadLen; ++i) {
    f.bytes[4 + i] = payload[i];
  }

  f.bytes[4 + payloadLen] = 0xFD;
  f.length = payloadLen + 5;
  return f;
}

uint8_t bcdPair(uint8_t tens, uint8_t ones) {
  return static_cast<uint8_t>(((tens & 0x0F) << 4) | (ones & 0x0F));
}

bool validBcd(uint8_t b) {
  return ((b >> 4) <= 9) && ((b & 0x0F) <= 9);
}

Frame getLevel(uint8_t subCommand) {
  const uint8_t payload[] = {CMD_LEVEL, subCommand};
  return makeFrame(payload, sizeof(payload));
}

Frame setLevel(uint8_t subCommand, uint8_t percent) {
  uint8_t bcd[2] = {0, 0};
  encodeLevelPercent(percent, bcd);
  const uint8_t payload[] = {CMD_LEVEL, subCommand, bcd[0], bcd[1]};
  return makeFrame(payload, sizeof(payload));
}

} // namespace

void encodeFrequency(uint32_t hz, uint8_t bcd[5]) {
  uint8_t d[10] = {0};
  uint32_t value = hz;

  for (int i = 0; i < 10; ++i) {
    d[i] = static_cast<uint8_t>(value % 10);
    value /= 10;
  }

  // G106 table 2-1:
  // B0 10Hz/1Hz, B1 1kHz/100Hz, B2 100kHz/10kHz,
  // B3 10MHz/1MHz, B4 1GHz/100MHz.
  bcd[0] = bcdPair(d[1], d[0]);
  bcd[1] = bcdPair(d[3], d[2]);
  bcd[2] = bcdPair(d[5], d[4]);
  bcd[3] = bcdPair(d[7], d[6]);
  bcd[4] = bcdPair(d[9], d[8]);
}

bool decodeFrequency(const uint8_t bcd[5], uint32_t& hz) {
  if (!bcd) return false;

  for (int i = 0; i < 5; ++i) {
    if (!validBcd(bcd[i])) return false;
  }

  uint64_t value = 0;
  uint64_t place = 1;

  for (int i = 0; i < 5; ++i) {
    const uint8_t ones = bcd[i] & 0x0F;
    const uint8_t tens = (bcd[i] >> 4) & 0x0F;

    value += static_cast<uint64_t>(ones) * place;
    place *= 10;
    value += static_cast<uint64_t>(tens) * place;
    place *= 10;
  }

  if (value > 0xFFFFFFFFULL) return false;
  hz = static_cast<uint32_t>(value);
  return true;
}

void encodeLevelPercent(uint8_t percent, uint8_t bcd[2]) {
  if (!bcd) return;
  if (percent > 100) percent = 100;

  // Round percentage to the documented raw range 0..255.
  const uint16_t raw = static_cast<uint16_t>((static_cast<uint32_t>(percent) * 255U + 50U) / 100U);
  const uint8_t hundreds = static_cast<uint8_t>(raw / 100U);
  const uint8_t tens = static_cast<uint8_t>((raw / 10U) % 10U);
  const uint8_t ones = static_cast<uint8_t>(raw % 10U);

  bcd[0] = bcdPair(0, hundreds);
  bcd[1] = bcdPair(tens, ones);
}

bool decodeLevelPercent(const uint8_t bcd[2], uint8_t& percent) {
  if (!bcd || !validBcd(bcd[0]) || !validBcd(bcd[1])) return false;

  const uint16_t raw = static_cast<uint16_t>(
    (bcd[0] & 0x0F) * 100U +
    ((bcd[1] >> 4) & 0x0F) * 10U +
    (bcd[1] & 0x0F)
  );
  if ((bcd[0] >> 4) != 0 || raw > 255U) return false;

  percent = static_cast<uint8_t>((raw * 100U + 127U) / 255U);
  return true;
}

bool modeToWire(G106Mode mode, uint8_t& modeByte, uint8_t& dataByte) {
  switch (mode) {
    case G106Mode::LSB:   modeByte = 0x00; dataByte = 0x00; return true;
    case G106Mode::LSB_D: modeByte = 0x00; dataByte = 0x01; return true;
    case G106Mode::USB:   modeByte = 0x01; dataByte = 0x00; return true;
    case G106Mode::USB_D: modeByte = 0x01; dataByte = 0x01; return true;
    case G106Mode::AM:    modeByte = 0x02; dataByte = 0x00; return true;
    case G106Mode::CW:    modeByte = 0x03; dataByte = 0x00; return true;
  }
  return false;
}

bool wireToMode(uint8_t modeByte, uint8_t dataByte, G106Mode& mode) {
  if (modeByte == 0x00 && dataByte == 0x00) { mode = G106Mode::LSB; return true; }
  if (modeByte == 0x00 && dataByte == 0x01) { mode = G106Mode::LSB_D; return true; }
  if (modeByte == 0x01 && dataByte == 0x00) { mode = G106Mode::USB; return true; }
  if (modeByte == 0x01 && dataByte == 0x01) { mode = G106Mode::USB_D; return true; }
  if (modeByte == 0x02 && dataByte == 0x00) { mode = G106Mode::AM; return true; }
  if (modeByte == 0x03 && dataByte == 0x00) { mode = G106Mode::CW; return true; }
  return false;
}

Frame selectVfo(uint8_t index) {
  const uint8_t payload[] = {CMD_SELECT_VFO, static_cast<uint8_t>(index ? 0x01 : 0x00)};
  return makeFrame(payload, sizeof(payload));
}

Frame getFrequency() {
  const uint8_t payload[] = {CMD_VFO, SELECTED_VFO};
  return makeFrame(payload, sizeof(payload));
}

Frame setFrequency(uint32_t hz) {
  uint8_t bcd[5];
  encodeFrequency(hz, bcd);

  uint8_t payload[7] = {CMD_VFO, SELECTED_VFO, 0, 0, 0, 0, 0};
  memcpy(payload + 2, bcd, 5);
  return makeFrame(payload, sizeof(payload));
}

Frame getMode() {
  const uint8_t payload[] = {CMD_MODE_DATA, SELECTED_VFO};
  return makeFrame(payload, sizeof(payload));
}

Frame setMode(G106Mode mode) {
  uint8_t modeByte = 0;
  uint8_t dataByte = 0;
  if (!modeToWire(mode, modeByte, dataByte)) return Frame();

  const uint8_t payload[] = {
    CMD_MODE_DATA,
    SELECTED_VFO,
    modeByte,
    dataByte,
    0x01
  };
  return makeFrame(payload, sizeof(payload));
}

Frame getAfGain() { return getLevel(LEVEL_AF_GAIN); }
Frame setAfGain(uint8_t percent) { return setLevel(LEVEL_AF_GAIN, percent); }
Frame getAttenuator() {
  const uint8_t payload[] = {CMD_ATT};
  return makeFrame(payload, sizeof(payload));
}

Frame toggleAttenuator() {
  // Xiegu documents CMD 0x11 with one don't-care byte as ATT toggle.
  const uint8_t payload[] = {CMD_ATT, 0x00};
  return makeFrame(payload, sizeof(payload));
}

Frame getPreamp() {
  const uint8_t payload[] = {CMD_FUNCTION, FUNCTION_PREAMP};
  return makeFrame(payload, sizeof(payload));
}

Frame setPreamp(bool enabled) {
  const uint8_t payload[] = {CMD_FUNCTION, FUNCTION_PREAMP, static_cast<uint8_t>(enabled ? 0x01 : 0x00)};
  return makeFrame(payload, sizeof(payload));
}

bool parseFrame(const uint8_t* bytes, size_t length, Parsed& out) {
  out = Parsed();

  if (!bytes || length < 6) return false;
  if (bytes[0] != 0xFE || bytes[1] != 0xFE) return false;
  if (bytes[length - 1] != 0xFD) return false;

  // Parse only directional radio replies. Xiegu serial adapters and some
  // direct interfaces echo the controller's outgoing frame first.
  if (bytes[2] != CONTROLLER_ADDR || bytes[3] != RADIO_ADDR) return false;

  const uint8_t* p = bytes + 4;
  const size_t n = length - 5;

  if (n == 1 && p[0] == 0xFB) {
    out.valid = true;
    out.isAck = true;
    return true;
  }

  if (n == 1 && p[0] == 0xFA) {
    out.valid = true;
    out.isNak = true;
    return true;
  }

  if (n >= 7 && p[0] == CMD_VFO && p[1] == SELECTED_VFO) {
    uint32_t hz = 0;
    if (!decodeFrequency(p + 2, hz)) return false;

    out.valid = true;
    out.isFrequency = true;
    out.frequencyHz = hz;
    return true;
  }

  if (n >= 5 && p[0] == CMD_MODE_DATA && p[1] == SELECTED_VFO) {
    G106Mode mode;
    if (!wireToMode(p[2], p[3], mode)) return false;

    out.valid = true;
    out.isMode = true;
    out.mode = mode;
    return true;
  }

  if (n >= 4 && p[0] == CMD_LEVEL && p[1] == LEVEL_AF_GAIN) {
    uint8_t percent = 0;
    if (!decodeLevelPercent(p + 2, percent)) return false;

    out.valid = true;
    out.isAfGain = true;
    out.levelPercent = percent;
    return true;
  }

  if (n >= 2 && p[0] == CMD_ATT) {
    out.valid = true;
    out.isAttenuator = true;
    out.switchOn = p[1] != 0x00;
    return true;
  }

  if (n >= 3 && p[0] == CMD_FUNCTION && p[1] == FUNCTION_PREAMP) {
    out.valid = true;
    out.isPreamp = true;
    out.switchOn = p[2] != 0x00;
    return true;
  }

  return false;
}

String frameToHex(const uint8_t* bytes, size_t length) {
  String s;

  for (size_t i = 0; i < length; ++i) {
    if (i) s += ' ';
    if (bytes[i] < 0x10) s += '0';
    s += String(bytes[i], HEX);
  }

  s.toUpperCase();
  return s;
}

} // namespace g106civ
} // namespace nbd
