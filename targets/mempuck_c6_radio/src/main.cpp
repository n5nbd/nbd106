#include <Arduino.h>

#include "g106_controller.h"
#include "nbd_model.h"
#include "nbd_version.h"

// This target deliberately compiles the exact production MemPuck G-Series
// CAT implementation from the repository. Nothing from the TFT/touch/UI,
// storage, Wi-Fi, or web stack is present in this first hardware slice.
#include "../../../src/g106_civ.cpp"
#include "../../../src/g106_controller.cpp"

namespace {

constexpr uint32_t USB_BAUD = 115200;
constexpr uint32_t RADIO_BAUD = 19200;

// Recovered/proven G106 cable wiring:
//   G106 TX (red/ring)   -> XIAO D7 RX
//   XIAO D6 TX           -> G106 RX (white/tip)
//   sleeve/shield        -> GND
constexpr int RADIO_RX_PIN = D7;
constexpr int RADIO_TX_PIN = D6;

constexpr uint32_t BOOT_CAT_TRACE_MS = 5000;
constexpr uint32_t NO_RESPONSE_NOTICE_MS = 2500;
constexpr uint32_t QUIET_STATUS_INTERVAL_MS = 5000;

nbd::G106Controller radio(Serial1);

uint32_t bootAt = 0;
uint32_t lastStatusAt = 0;
uint32_t lastRevision = 0;
bool traceDisabled = false;
bool noResponseNoticePrinted = false;

void printState(const char* reason) {
  Serial.printf("[state] %s connected=%s radio=%s addr=0x%02X",
                reason,
                radio.connected() ? "YES" : "NO",
                nbd::radioModelLabel(radio.radioModel()),
                radio.radioAddress());

  if (radio.hasFrequency()) {
    Serial.printf(" freq=%luHz", static_cast<unsigned long>(radio.frequencyHz()));
  } else {
    Serial.print(" freq=?");
  }

  if (radio.hasMode()) {
    Serial.printf(" mode=%s", nbd::modeLabel(radio.mode()));
  } else {
    Serial.print(" mode=?");
  }

  if (radio.hasAfGain()) {
    Serial.printf(" af=%u%%", static_cast<unsigned>(radio.afGain()));
  } else {
    Serial.print(" af=?");
  }

  if (radio.hasFrontEnd()) {
    Serial.printf(" front=%s", nbd::rxFrontEndLabel(radio.frontEnd()));
  } else {
    Serial.print(" front=?");
  }

  Serial.println();
}

void printBanner() {
  Serial.println();
  Serial.println("============================================================");
  Serial.println("MemPuck G-Series C6 radio-first v001");
  Serial.printf("Production CAT core: v%s (%s)\n",
                NBD106_VERSION, NBD106_VERSION_NOTE);
  Serial.println("Target: Seeed Studio XIAO ESP32-C6");
  Serial.println("Radio profile: XIEGU G106 (FIXED)");
  Serial.println("TFT/touch/SD/Wi-Fi/web: NOT COMPILED");
  Serial.printf("G106 UART: RX=D7 GPIO%d, TX=D6 GPIO%d, %lu 8N1\n",
                RADIO_RX_PIN, RADIO_TX_PIN,
                static_cast<unsigned long>(RADIO_BAUD));
  Serial.println("Cable: red/ring -> D7 RX; white/tip -> D6 TX; shield -> GND");
  Serial.println("Raw CAT TX/RX logging is ON for the first 5 seconds.");
  Serial.println("Console remains live at 115200. Type: g106 help");
  Serial.println("============================================================");
}

} // namespace

void setup() {
  Serial.begin(USB_BAUD);
  delay(350);

  printBanner();

  Serial1.begin(RADIO_BAUD, SERIAL_8N1, RADIO_RX_PIN, RADIO_TX_PIN);
  radio.begin();

  // This firmware is a G106 device, period. Do not probe or auto-detect
  // alternate Xiegu models. A future G90 product gets its own target/firmware.
  radio.setRadioProfile(nbd::RadioModel::G106);

  // Start with raw logging enabled. This proves immediately whether the C6
  // is transmitting and whether any valid bytes return from the radio.
  radio.setCatLog(true);
  radio.setLinkEnabled(true);

  bootAt = millis();
  lastStatusAt = bootAt;
  lastRevision = radio.stateRevision();

  Serial.println("[test] production G106 controller started");
  Serial.println("[test] waiting for CAT response...");
}

void loop() {
  radio.tick();
  radio.consoleTick(Serial);

  const uint32_t now = millis();
  const uint32_t revision = radio.stateRevision();

  if (revision != lastRevision) {
    lastRevision = revision;
    lastStatusAt = now;
    printState("changed");
  }

  if (!noResponseNoticePrinted &&
      !radio.connected() &&
      static_cast<uint32_t>(now - bootAt) >= NO_RESPONSE_NOTICE_MS) {
    noResponseNoticePrinted = true;
    Serial.println("[test] no valid CAT response yet; inspect the raw TX/RX lines above");
  }

  if (!traceDisabled &&
      static_cast<uint32_t>(now - bootAt) >= BOOT_CAT_TRACE_MS) {
    traceDisabled = true;
    radio.setCatLog(false);
    Serial.println("[test] automatic raw CAT trace OFF; use 'g106 catlog on' to re-enable it");
    printState("5-second checkpoint");
  }

  if (traceDisabled &&
      static_cast<uint32_t>(now - lastStatusAt) >= QUIET_STATUS_INTERVAL_MS) {
    lastStatusAt = now;
    printState("heartbeat");
  }

  delay(2);
}
