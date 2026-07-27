#pragma once
#include <Arduino.h>

namespace nbd::board {

// ESP32-2432S028R / "CYD" - portrait native layout
static constexpr int SCREEN_WIDTH  = 240;
static constexpr int SCREEN_HEIGHT = 320;
static constexpr uint8_t TFT_ROTATION = 2;

// TFT/backlight
static constexpr int TFT_BACKLIGHT = 21;

// XPT2046 touch controller: dedicated GPIOs using software SPI.
static constexpr int TOUCH_IRQ  = 36;
static constexpr int TOUCH_MOSI = 32;
static constexpr int TOUCH_MISO = 39;
static constexpr int TOUCH_CLK  = 25;
static constexpr int TOUCH_CS   = 33;

// Known-good baseline for this CYD/XPT2046 panel orientation.
// These raw endpoints are treated as the physical display corners:
//   raw (418, 3742) -> logical (0, 0)
//   raw (3722, 243) -> logical (239, 319)
// The logical display is 240x320, so valid coordinates are 0..239 / 0..319.
static constexpr int TOUCH_X_MIN = 418;
static constexpr int TOUCH_X_MAX = 3722;
static constexpr int TOUCH_Y_MIN = 243;
static constexpr int TOUCH_Y_MAX = 3742;

// NBD106 -> Xiegu G106 CAT/COM link on P3.
// GPIO35 is input-only, ideal for radio TX -> NBD RX.
// GPIO22 is NBD TX -> radio RX.
static constexpr int G106_RX = 35;
static constexpr int G106_TX = 22;
static constexpr uint32_t G106_BAUD = 19200;

// Built-in microSD socket on the ESP32-2432S028R / CYD.  The display uses
// HSPI, while the SD socket is wired to the ESP32 VSPI pins.
static constexpr int SD_SCLK = 18;
static constexpr int SD_MISO = 19;
static constexpr int SD_MOSI = 23;
static constexpr int SD_CS   = 5;

// ESP32 BOOT button. Hold during power-up to clear touch calibration.
static constexpr int BOOT_BUTTON = 0;

} // namespace nbd::board
