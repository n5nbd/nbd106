#pragma once

#include <Arduino.h>
#include "nbd_board.h"

namespace nbd {

// Direct XPT2046 driver for the ESP32-2432S028R/CYD.
//
// Touch intentionally uses a tiny software-SPI implementation.  The CYD's
// built-in microSD socket owns the ESP32 VSPI peripheral, while TFT_eSPI owns
// HSPI.  Keeping XPT2046 traffic on its dedicated GPIOs avoids either hardware
// SPI peripheral being reconfigured behind another device's back.
class NbdTouch {
public:
  NbdTouch() = default;

  void begin();
  bool touched() const;
  bool readRaw(int16_t& x, int16_t& y);

private:
  uint8_t transferByte(uint8_t out);
  uint16_t readAxis(uint8_t command);
};

} // namespace nbd
