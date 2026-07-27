#include "nbd_touch.h"

namespace nbd {

namespace {
constexpr uint32_t TOUCH_SPI_HZ = 2000000;
constexpr uint8_t CMD_X = 0xD0;
constexpr uint8_t CMD_Y = 0x90;
}

NbdTouch::NbdTouch()
  : spi_(VSPI) {}

void NbdTouch::begin() {
  pinMode(board::TOUCH_CS, OUTPUT);
  digitalWrite(board::TOUCH_CS, HIGH);

  // T_IRQ is active LOW on the XPT2046.
  pinMode(board::TOUCH_IRQ, INPUT);

  spi_.begin(
    board::TOUCH_CLK,
    board::TOUCH_MISO,
    board::TOUCH_MOSI,
    board::TOUCH_CS
  );
}

bool NbdTouch::touched() const {
  return digitalRead(board::TOUCH_IRQ) == LOW;
}

uint16_t NbdTouch::readAxis(uint8_t command) {
  spi_.transfer(command);
  uint16_t hi = spi_.transfer(0x00);
  uint16_t lo = spi_.transfer(0x00);
  return static_cast<uint16_t>(((hi << 8) | lo) >> 3);
}

bool NbdTouch::readRaw(int16_t& x, int16_t& y) {
  if (!touched()) return false;

  // Average a few readings. Resistive panels are noisy, and this is cheap.
  uint32_t sx = 0;
  uint32_t sy = 0;
  constexpr int samples = 5;

  spi_.beginTransaction(SPISettings(TOUCH_SPI_HZ, MSBFIRST, SPI_MODE0));
  digitalWrite(board::TOUCH_CS, LOW);

  for (int i = 0; i < samples; ++i) {
    sx += readAxis(CMD_X);
    sy += readAxis(CMD_Y);
  }

  digitalWrite(board::TOUCH_CS, HIGH);
  spi_.endTransaction();

  x = static_cast<int16_t>(sx / samples);
  y = static_cast<int16_t>(sy / samples);
  return true;
}

} // namespace nbd
