#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "nbd_frequency_font.h"
#include "nbd_theme.h"

namespace nbd {

// One reusable decade tuning control. Every Operate-screen wheel is the same
// control; only its x position, digit index, and step size differ.
class FrequencyWheel {
public:
  FrequencyWheel() = default;
  FrequencyWheel(int16_t x, uint8_t digitIndex, uint32_t stepHz)
    : x_(x), digitIndex_(digitIndex), stepHz_(stepHz) {}

  uint8_t digitIndex() const { return digitIndex_; }
  uint32_t stepHz() const { return stepHz_; }
  int16_t x() const { return x_; }

  // Returns +1 for the upper arrow, -1 for the lower arrow, 0 otherwise.
  int8_t hitDirection(int16_t px, int16_t py) const;

  void draw(TFT_eSPI& tft,
            const Theme& theme,
            char digit,
            bool pressed,
            uint16_t idleAccent) const;

private:
  int16_t x_ = 0;
  uint8_t digitIndex_ = 0;
  uint32_t stepHz_ = 1;
};

} // namespace nbd
