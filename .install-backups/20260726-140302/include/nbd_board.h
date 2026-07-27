#pragma once
#include <Arduino.h>

namespace nbd::board {

// ESP32-2432S028R / "CYD" - portrait native layout
static constexpr int SCREEN_WIDTH  = 240;
static constexpr int SCREEN_HEIGHT = 320;
static constexpr uint8_t TFT_ROTATION = 2;

// TFT/backlight
static constexpr int TFT_BACKLIGHT = 21;

// XPT2046 touch controller: dedicated SPI bus on the CYD.
static constexpr int TOUCH_IRQ  = 36;
static constexpr int TOUCH_MOSI = 32;
static constexpr int TOUCH_MISO = 39;
static constexpr int TOUCH_CLK  = 25;
static constexpr int TOUCH_CS   = 33;

// Common CYD calibration baseline. We log raw + mapped coordinates on Serial
// so a board-specific calibration can be packaged later without manual editing.
static constexpr int TOUCH_X_MIN = 200;
static constexpr int TOUCH_X_MAX = 3700;
static constexpr int TOUCH_Y_MIN = 240;
static constexpr int TOUCH_Y_MAX = 3800;

// NBD106 -> Xiegu G106 CAT/COM link on P3.
// GPIO35 is input-only, ideal for radio TX -> NBD RX.
// GPIO22 is NBD TX -> radio RX.
static constexpr int G106_RX = 35;
static constexpr int G106_TX = 22;
static constexpr uint32_t G106_BAUD = 19200;

// ESP32 BOOT button. Hold during power-up to clear touch calibration.
static constexpr int BOOT_BUTTON = 0;

} // namespace nbd::board
