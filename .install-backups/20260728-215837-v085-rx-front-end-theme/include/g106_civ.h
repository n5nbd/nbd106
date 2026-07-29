#pragma once

#include <Arduino.h>
#include "nbd_model.h"

namespace nbd {
namespace g106civ {

// G106-specific CI-V constants. Intentionally not generic.
static constexpr uint8_t RADIO_ADDR = 0x70;
static constexpr uint8_t CONTROLLER_ADDR = 0xE0;

static constexpr uint8_t CMD_SELECT_VFO = 0x07;
static constexpr uint8_t CMD_LEVEL = 0x14;
static constexpr uint8_t CMD_VFO = 0x25;
static constexpr uint8_t CMD_MODE_DATA = 0x26;
static constexpr uint8_t SELECTED_VFO = 0x00;
static constexpr uint8_t LEVEL_AF_GAIN = 0x01;
static constexpr uint8_t LEVEL_RF_GAIN = 0x02;

static constexpr size_t MAX_FRAME = 24;

struct Frame {
  uint8_t bytes[MAX_FRAME];
  size_t length;

  Frame() : bytes{0}, length(0) {}
};

struct Parsed {
  bool valid;
  bool isFrequency;
  bool isMode;
  bool isAfGain;
  bool isRfGain;
  bool isAck;
  bool isNak;
  uint32_t frequencyHz;
  G106Mode mode;
  uint8_t levelPercent;

  Parsed()
    : valid(false),
      isFrequency(false),
      isMode(false),
      isAfGain(false),
      isRfGain(false),
      isAck(false),
      isNak(false),
      frequencyHz(0),
      mode(G106Mode::USB),
      levelPercent(0) {}
};

Frame selectVfo(uint8_t index);
Frame getFrequency();
Frame setFrequency(uint32_t hz);
Frame getMode();
Frame setMode(G106Mode mode);
Frame getAfGain();
Frame setAfGain(uint8_t percent);
Frame getRfGain();
Frame setRfGain(uint8_t percent);

bool parseFrame(const uint8_t* bytes, size_t length, Parsed& out);

bool decodeFrequency(const uint8_t bcd[5], uint32_t& hz);
void encodeFrequency(uint32_t hz, uint8_t bcd[5]);

bool modeToWire(G106Mode mode, uint8_t& modeByte, uint8_t& dataByte);
bool wireToMode(uint8_t modeByte, uint8_t dataByte, G106Mode& mode);

// Xiegu level values use decimal BCD 0000..0255, mapped to 0..100%.
void encodeLevelPercent(uint8_t percent, uint8_t bcd[2]);
bool decodeLevelPercent(const uint8_t bcd[2], uint8_t& percent);

String frameToHex(const uint8_t* bytes, size_t length);

} // namespace g106civ
} // namespace nbd
