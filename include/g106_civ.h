#pragma once

#include <Arduino.h>
#include "nbd_model.h"

namespace nbd {
namespace g106civ {

// G106-specific CI-V constants. Intentionally not generic.
static constexpr uint8_t G106_ADDR = 0x70;
static constexpr uint8_t G90_ADDR = 0xA4;
static constexpr uint8_t RADIO_ADDR = G106_ADDR;
static constexpr uint8_t CONTROLLER_ADDR = 0xE0;

static constexpr uint8_t CMD_READ_FREQUENCY = 0x03;
static constexpr uint8_t CMD_READ_MODE = 0x04;
static constexpr uint8_t CMD_SELECT_VFO = 0x07;
static constexpr uint8_t CMD_ATT = 0x11;
static constexpr uint8_t CMD_LEVEL = 0x14;
static constexpr uint8_t CMD_FUNCTION = 0x16;
static constexpr uint8_t CMD_EXTENDED = 0x1A;
static constexpr uint8_t CMD_VFO = 0x25;
static constexpr uint8_t CMD_MODE_DATA = 0x26;
static constexpr uint8_t CMD_TUNER = 0x1C;
static constexpr uint8_t SELECTED_VFO = 0x00;
static constexpr uint8_t LEVEL_AF_GAIN = 0x01;
static constexpr uint8_t FUNCTION_PREAMP = 0x02;
static constexpr uint8_t EXTENDED_DATA_MODE = 0x06;
static constexpr uint8_t TUNER_SUBCOMMAND = 0x01;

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
  bool isDataMode;
  bool isAfGain;
  bool isAttenuator;
  bool isPreamp;
  bool isTuner;
  bool isAck;
  bool isNak;
  uint32_t frequencyHz;
  G106Mode mode;
  bool dataModeOn;
  uint8_t levelPercent;
  bool switchOn;
  uint8_t radioAddress;

  Parsed()
    : valid(false),
      isFrequency(false),
      isMode(false),
      isDataMode(false),
      isAfGain(false),
      isAttenuator(false),
      isPreamp(false),
      isTuner(false),
      isAck(false),
      isNak(false),
      frequencyHz(0),
      mode(G106Mode::USB),
      dataModeOn(false),
      levelPercent(0),
      switchOn(false),
      radioAddress(0) {}
};

Frame selectVfo(uint8_t index, uint8_t radioAddress = RADIO_ADDR);
Frame getFrequency(uint8_t radioAddress = RADIO_ADDR);
Frame setFrequency(uint32_t hz, uint8_t radioAddress = RADIO_ADDR);
Frame getMode(uint8_t radioAddress = RADIO_ADDR);
Frame getDataMode(uint8_t radioAddress = RADIO_ADDR);
Frame setMode(G106Mode mode, uint8_t radioAddress = RADIO_ADDR);
Frame getAfGain(uint8_t radioAddress = RADIO_ADDR);
Frame setAfGain(uint8_t percent, uint8_t radioAddress = RADIO_ADDR);
Frame getAttenuator(uint8_t radioAddress = RADIO_ADDR);
Frame toggleAttenuator(uint8_t radioAddress = RADIO_ADDR);
Frame getPreamp(uint8_t radioAddress = RADIO_ADDR);
Frame setPreamp(bool enabled, uint8_t radioAddress = RADIO_ADDR);
Frame getTunerState(uint8_t radioAddress = RADIO_ADDR);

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
