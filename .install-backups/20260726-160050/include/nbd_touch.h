#pragma once

#include <Arduino.h>
#include <SPI.h>
#include "nbd_board.h"

namespace nbd {

// Direct XPT2046 driver for the ESP32-2432S028R/CYD.
//
// The CYD wires its LCD to HSPI and its touch controller to a completely
// separate SPI pin set. This intentionally avoids TFT_eSPI's touch support
// and avoids depending on XPT2046 library variants with incompatible APIs.
class NbdTouch {
public:
  NbdTouch();

  void begin();
  bool touched() const;
  bool readRaw(int16_t& x, int16_t& y);

private:
  SPIClass spi_;

  uint16_t readAxis(uint8_t command);
};

} // namespace nbd
