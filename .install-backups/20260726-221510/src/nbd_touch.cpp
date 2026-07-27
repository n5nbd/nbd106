#include "nbd_touch.h"

namespace nbd {

namespace {
constexpr uint8_t CMD_X = 0xD0;
constexpr uint8_t CMD_Y = 0x90;

// 1 us per half-cycle is intentionally conservative (~500 kHz clock).  Touch
// bandwidth is tiny and reliability matters more than squeezing microseconds
// out of an XPT2046 read.
inline void clockDelay() {
  delayMicroseconds(1);
}
}

void NbdTouch::begin() {
  pinMode(board::TOUCH_CS, OUTPUT);
  digitalWrite(board::TOUCH_CS, HIGH);

  pinMode(board::TOUCH_CLK, OUTPUT);
  digitalWrite(board::TOUCH_CLK, LOW);
  pinMode(board::TOUCH_MOSI, OUTPUT);
  digitalWrite(board::TOUCH_MOSI, LOW);
  pinMode(board::TOUCH_MISO, INPUT);

  // T_IRQ is active LOW on the XPT2046.
  pinMode(board::TOUCH_IRQ, INPUT);

  Serial.printf("[touch] software SPI pins clk=%d miso=%d mosi=%d cs=%d\n",
                board::TOUCH_CLK, board::TOUCH_MISO,
                board::TOUCH_MOSI, board::TOUCH_CS);
}

bool NbdTouch::touched() const {
  return digitalRead(board::TOUCH_IRQ) == LOW;
}

uint8_t NbdTouch::transferByte(uint8_t out) {
  uint8_t in = 0;
  for (int bit = 7; bit >= 0; --bit) {
    digitalWrite(board::TOUCH_MOSI, (out >> bit) & 0x01);
    clockDelay();
    digitalWrite(board::TOUCH_CLK, HIGH);
    in = static_cast<uint8_t>((in << 1) | (digitalRead(board::TOUCH_MISO) ? 1 : 0));
    clockDelay();
    digitalWrite(board::TOUCH_CLK, LOW);
  }
  return in;
}

uint16_t NbdTouch::readAxis(uint8_t command) {
  transferByte(command);
  const uint16_t hi = transferByte(0x00);
  const uint16_t lo = transferByte(0x00);
  return static_cast<uint16_t>(((hi << 8) | lo) >> 3);
}

bool NbdTouch::readRaw(int16_t& x, int16_t& y) {
  if (!touched()) return false;

  uint32_t sx = 0;
  uint32_t sy = 0;
  constexpr int samples = 5;

  digitalWrite(board::TOUCH_CS, LOW);
  for (int i = 0; i < samples; ++i) {
    sx += readAxis(CMD_X);
    sy += readAxis(CMD_Y);
  }
  digitalWrite(board::TOUCH_CS, HIGH);

  x = static_cast<int16_t>(sx / samples);
  y = static_cast<int16_t>(sy / samples);
  return true;
}

} // namespace nbd
