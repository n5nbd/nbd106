#include <Arduino.h>
#include <TFT_eSPI.h>

#include "nbd_board.h"
#include "nbd_ui.h"
#include "nbd_touch.h"

TFT_eSPI tft = TFT_eSPI();

nbd::NbdTouch touchscreen;
nbd::NbdUi ui(tft, touchscreen);

void setup() {
  Serial.begin(115200);
  delay(250);

  Serial.println();
  Serial.println("NBD106 UI bootstrap v0.0.3");
  Serial.println("Target: ESP32-2432S028R / CYD");
  Serial.println("Native UI: 240x320 portrait");
  Serial.println("Theme: NBD Amber");
  Serial.printf("G106 UART: RX=%d TX=%d %lu 8N1\n",
                nbd::board::G106_RX,
                nbd::board::G106_TX,
                static_cast<unsigned long>(nbd::board::G106_BAUD));

  pinMode(nbd::board::TFT_BACKLIGHT, OUTPUT);
  digitalWrite(nbd::board::TFT_BACKLIGHT, HIGH);

  tft.init();

  // v003 display diagnostic:
  // Sweep rotations 0..3 with a full-screen clear and visible label.
  // This lets us identify the correct physical portrait orientation for
  // this exact CYD without changing source files on the target machine.
  for (uint8_t r = 0; r < 4; ++r) {
    tft.setRotation(r);
    tft.fillScreen(TFT_BLACK);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.setTextFont(4);
    String label = String("ROTATION ") + String(r);
    tft.drawString(label, tft.width() / 2, tft.height() / 2 - 12);
    tft.setTextFont(2);
    String dims = String(tft.width()) + "x" + String(tft.height());
    tft.drawString(dims, tft.width() / 2, tft.height() / 2 + 18);

    Serial.printf("[display] rotation=%u width=%d height=%d\n",
                  r, tft.width(), tft.height());
    delay(1300);
  }

  // Land on the current candidate portrait orientation after the sweep.
  tft.setRotation(nbd::board::TFT_ROTATION);
  tft.fillScreen(TFT_BLACK);
  delay(100);

  touchscreen.begin();

  // Bring up the G106 CAT UART, but deliberately do not poll or command it yet.
  Serial2.begin(
    nbd::board::G106_BAUD,
    SERIAL_8N1,
    nbd::board::G106_RX,
    nbd::board::G106_TX
  );

  Serial.printf("[display] final rotation=%u width=%d height=%d\n",
                nbd::board::TFT_ROTATION, tft.width(), tft.height());

  ui.begin();
}

void loop() {
  ui.tick();
  delay(10);
}
