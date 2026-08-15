#include <Arduino.h>
#include <Preferences.h>
#include <TFT_eSPI.h>

#include "nbd_board.h"
#include "nbd_ui.h"
#include "nbd_touch.h"
#include "nbd_touch_cal.h"
#include "g106_controller.h"
#include "nbd_web.h"
#include "nbd_version.h"

TFT_eSPI tft = TFT_eSPI();

nbd::NbdTouch touchscreen;
#if defined(NBD_HEADLESS_S3)
nbd::G106Controller g106(Serial1);
#else
nbd::G106Controller g106(Serial2);
#endif
nbd::NbdUi ui(tft, touchscreen, g106);
nbd::NbdWeb web(ui, g106);

void setup() {
  Serial.begin(115200);
  delay(250);

#if defined(NBD_HEADLESS_S3)
  Serial.println();
  Serial.printf("MemPuck headless bootstrap v%s\n", NBD106_VERSION);
  Serial.println("Target: Seeed Studio XIAO ESP32-S3");
  Serial.println("Hardware: headless + SPI SD + Xiegu CAT");
  Serial.printf("G106 UART: RX=D7(%d) TX=D6(%d) %lu 8N1\n",
                nbd::board::G106_RX,
                nbd::board::G106_TX,
                static_cast<unsigned long>(nbd::board::G106_BAUD));
  Serial.printf("SD SPI: CS=D3(%d) SCK=D8(%d) MISO=D9(%d) MOSI=D10(%d)\n",
                nbd::board::SD_CS, nbd::board::SD_SCLK,
                nbd::board::SD_MISO, nbd::board::SD_MOSI);

  Serial1.begin(
    nbd::board::G106_BAUD,
    SERIAL_8N1,
    nbd::board::G106_RX,
    nbd::board::G106_TX
  );
  g106.begin();
  g106.setLinkEnabled(true);
  Serial.println("[G106] CAT baseline: address 0x70, 19200 8N1");

  ui.begin();
  // This hardware build is for the G106; establish that profile on fresh NVS
  // while retaining the production browser/profile controls unchanged.
  ui.setRadioProfile(nbd::RadioModel::G106);
  web.begin();

  Serial.println("[headless] MemPuck services started");
#else
  Serial.println();
  Serial.printf("NBD106 UI bootstrap v%s\n", NBD106_VERSION);
  Serial.println("Target: ESP32-2432S028R / CYD");
  Serial.println("Native UI: 240x320 portrait");
  Serial.println("Theme: NBD Amber");

  pinMode(nbd::board::BOOT_BUTTON, INPUT_PULLUP);

  // v009 recovery: forcibly clear v008 calibration once after install.
  // NVS survives normal firmware uploads, so this is required to escape a
  // bad calibration without asking the user to erase flash manually.
  {
    Preferences prefs;
    if (prefs.begin("nbd106", false)) {
      bool recovered = prefs.getBool("v009_touch_recovered", false);
      if (!recovered) {
        prefs.remove("tc_valid");
        prefs.remove("tc_swap");
        prefs.remove("tc_invx");
        prefs.remove("tc_invy");
        prefs.remove("tc_xmin");
        prefs.remove("tc_xmax");
        prefs.remove("tc_ymin");
        prefs.remove("tc_ymax");
        prefs.putBool("v009_touch_recovered", true);
        Serial.println("[touch-cal] v009 recovery clear performed");
      }
      prefs.end();
    }
  }


  // v023 touch baseline migration: replace any calibration saved by the old
  // inset-target-as-corners solver exactly once. After this migration, the
  // Settings calibration wizard is free to save a new persistent calibration.
  {
    Preferences prefs;
    if (prefs.begin("nbd106", false)) {
      bool migrated = prefs.getBool("v023_touch_base", false);
      if (!migrated) {
        prefs.putBool("tc_valid", true);
        prefs.putBool("tc_swap", false);
        prefs.putBool("tc_invx", false);
        prefs.putBool("tc_invy", true);
        prefs.putShort("tc_xmin", nbd::board::TOUCH_X_MIN);
        prefs.putShort("tc_xmax", nbd::board::TOUCH_X_MAX);
        prefs.putShort("tc_ymin", nbd::board::TOUCH_Y_MIN);
        prefs.putShort("tc_ymax", nbd::board::TOUCH_Y_MAX);
        prefs.putBool("v023_touch_base", true);
        Serial.printf("[touch-cal] v023 baseline installed: x=%d..%d y=%d..%d invY=1\n",
                      nbd::board::TOUCH_X_MIN, nbd::board::TOUCH_X_MAX,
                      nbd::board::TOUCH_Y_MIN, nbd::board::TOUCH_Y_MAX);
      }
      prefs.end();
    }
  }

  // Permanent escape hatch: hold BOOT while powering/resetting NBD106.
  if (digitalRead(nbd::board::BOOT_BUTTON) == LOW) {
    nbd::TouchCalStore store;
    store.clear();
    Serial.println("[touch-cal] BOOT held: saved calibration cleared");
    delay(750);
  }

  Serial.printf("G106 UART: RX=%d TX=%d %lu 8N1\n",
                nbd::board::G106_RX,
                nbd::board::G106_TX,
                static_cast<unsigned long>(nbd::board::G106_BAUD));

  pinMode(nbd::board::TFT_BACKLIGHT, OUTPUT);
  digitalWrite(nbd::board::TFT_BACKLIGHT, HIGH);

  tft.init();

  tft.setRotation(nbd::board::TFT_ROTATION);
  tft.fillScreen(TFT_BLACK);
  delay(100);

  Serial.printf("[display] ILI9341_2 rotation=%u logical=%dx%d\n",
                nbd::board::TFT_ROTATION, tft.width(), tft.height());

  touchscreen.begin();

  // G106 CAT UART. The diagnostic controller is SAFE/OFF by default:
  // frames are encoded/logged, but are not written to the radio until
  // `g106 link on` is entered on the USB serial console.
  // GPIO35 is input-only and has no internal pull resistor.  The G106
  // actively establishes the idle-high level, so disable the Arduino core's
  // default RX pull request before attaching the UART.
  if (Serial2.enableRxInternalPull(false)) {
    Serial.println("[G106 UART] GPIO35 internal RX pull disabled");
  } else {
    Serial.println("[G106 UART] warning: could not disable RX pull before begin");
  }
  Serial2.begin(
    nbd::board::G106_BAUD,
    SERIAL_8N1,
    nbd::board::G106_RX,
    nbd::board::G106_TX
  );
  g106.begin();
  g106.setLinkEnabled(true);
  Serial.println("[G106] CAT baseline: address 0x70, 19200 8N1");

  Serial.println();
  Serial.println("G106 CAT link starts automatically; offline operation remains available.");
  Serial.println("Type: g106 help");
  Serial.println();

  Serial.printf("[display] final rotation=%u width=%d height=%d\n",
                nbd::board::TFT_ROTATION, tft.width(), tft.height());

  ui.begin();
  web.begin();
#endif
}

void loop() {
  ui.tick();
  web.tick();
  delay(10);
}
