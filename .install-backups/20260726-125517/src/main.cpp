#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>

#include "nbd_board.h"
#include "nbd_ui.h"

TFT_eSPI tft = TFT_eSPI();

SPIClass touchSpi(VSPI);
XPT2046_Touchscreen touchscreen(nbd::board::TOUCH_CS, nbd::board::TOUCH_IRQ);

nbd::NbdUi ui(tft, touchscreen);

void setup() {
  Serial.begin(115200);
  delay(250);

  Serial.println();
  Serial.println("NBD106 UI bootstrap v0.0.1");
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
  tft.setRotation(nbd::board::TFT_ROTATION);
  tft.fillScreen(TFT_BLACK);

  touchSpi.begin(
    nbd::board::TOUCH_CLK,
    nbd::board::TOUCH_MISO,
    nbd::board::TOUCH_MOSI,
    nbd::board::TOUCH_CS
  );
  touchscreen.begin(touchSpi);
  touchscreen.setRotation(0);

  // Bring up the G106 CAT UART, but deliberately do not poll or command it yet.
  Serial2.begin(
    nbd::board::G106_BAUD,
    SERIAL_8N1,
    nbd::board::G106_RX,
    nbd::board::G106_TX
  );

  ui.begin();
}

void loop() {
  ui.tick();
  delay(10);
}
