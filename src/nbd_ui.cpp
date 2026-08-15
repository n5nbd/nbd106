#include "nbd_ui.h"
#include <ESPmDNS.h>
#include "nbd_version.h"
#include <Preferences.h>
#include <ArduinoJson.h>
#include <SD.h>
#include <algorithm>

namespace nbd {

namespace {
constexpr int16_t W = board::SCREEN_WIDTH;
constexpr int16_t H = board::SCREEN_HEIGHT;

constexpr NbdUi::Rect BACK_RECT{0, 0, 42, 32};
constexpr NbdUi::Rect OPERATE_FREQ{0, 30, W, 74};
constexpr NbdUi::Rect OPERATE_MODE{0, 104, W, 34};
constexpr NbdUi::Rect OPERATE_MEMORY{0, 138, W, 46};
constexpr NbdUi::Rect OPERATE_PREV{6, 191, 64, 44};
constexpr NbdUi::Rect OPERATE_VFO{76, 191, 88, 44};
constexpr NbdUi::Rect OPERATE_NEXT{170, 191, 64, 44};
constexpr NbdUi::Rect OPERATE_MEM_BTN{6, 244, 72, 68};
constexpr NbdUi::Rect OPERATE_AUDIO_BTN{84, 244, 72, 68};
constexpr NbdUi::Rect OPERATE_SETTINGS_BTN{162, 244, 72, 68};

constexpr int MEM_TOP = 70;
constexpr int MEM_ROW_H = 61;

constexpr int MODE_TOP = 58;
constexpr int MODE_W = 106;
constexpr int MODE_H = 66;
constexpr int MODE_GAP_X = 10;
constexpr int MODE_GAP_Y = 12;

constexpr int KEYPAD_TOP = 94;
constexpr int KEY_H = 48;

constexpr uint32_t MIN_TUNE_HZ = 1;
constexpr uint8_t BACKLIGHT_PWM_CHANNEL = 7;
constexpr uint32_t BACKLIGHT_PWM_HZ = 5000;
constexpr uint8_t BACKLIGHT_PWM_BITS = 8;

// Calibration targets are intentionally inset so they can be tapped accurately.
// The solver below must account for these real screen coordinates; the old code
// incorrectly treated raw samples taken here as if they were the screen corners.
constexpr int16_t CAL_TARGET_X[4] = {22, 217, 217, 22};
constexpr int16_t CAL_TARGET_Y[4] = {78, 78, 292, 292};

// Frequency bank geometry. Each numeric column is an independent reusable
// FrequencyWheel; separators are drawn by the bank itself.
constexpr int16_t SPINNER_DIGIT_ADVANCE = 26;
constexpr int16_t SPINNER_SEPARATOR_ADVANCE = 14;
constexpr int16_t SPINNER_BANK_WIDTH = 236;
constexpr int16_t SPINNER_BANK_LEFT = (W - SPINNER_BANK_WIDTH) / 2;
constexpr int16_t SPINNER_GLYPH_TOP = 51;

constexpr int16_t MODE_STRIP_Y = 106;
constexpr int16_t MODE_STRIP_H = 28;
constexpr int16_t MODE_STRIP_GAP = 2;
constexpr G106Mode G106_MODES[6] = {G106Mode::LSB, G106Mode::LSB_D, G106Mode::USB, G106Mode::USB_D, G106Mode::CW, G106Mode::AM};
constexpr int16_t G106_MODE_WIDTHS[6] = {36, 48, 36, 48, 34, 28};
constexpr G106Mode G90_MODES[8] = {G106Mode::LSB, G106Mode::LSB_D, G106Mode::USB, G106Mode::USB_D, G106Mode::CW, G106Mode::CWR, G106Mode::AM, G106Mode::NFM};
constexpr int16_t G90_MODE_WIDTHS[8] = {28, 28, 28, 28, 25, 28, 24, 35};

constexpr const char* POTA_BANDS[] = {"160M", "80M", "60M", "40M", "30M", "20M", "17M", "15M", "12M", "10M"};
constexpr const char* POTA_MODES[] = {"SSB", "CW", "AM"};
constexpr const char* POTA_REGIONS[] = {"US", "CANADA", "EUROPE", "ASIA", "OCEANIA", "LATAM", "AFRICA", "OTHER"};
constexpr uint16_t POTA_REFRESH_OPTIONS[] = {0, 5, 10, 15, 30, 60};
constexpr const char* SOTA_BANDS[] = {"160M", "80M", "60M", "40M", "30M", "20M", "17M", "15M", "12M", "10M"};
constexpr const char* SOTA_MODES[] = {"SSB", "CW", "AM"};
constexpr const char* SOTA_REGIONS[] = {"US", "CANADA", "EUROPE", "ASIA", "OCEANIA", "LATAM", "AFRICA", "OTHER"};

bool csvSelected(const String& csv, const char* token) {
  if (!token || !*token || csv.length() == 0 || csv.equalsIgnoreCase("ALL")) return false;
  String wanted(token); wanted.toUpperCase();
  int start = 0;
  while (start < static_cast<int>(csv.length())) {
    int end = csv.indexOf(',', start);
    if (end < 0) end = csv.length();
    String part = csv.substring(start, end); part.trim(); part.toUpperCase();
    if (part == wanted) return true;
    start = end + 1;
  }
  return false;
}

String toggleCsvToken(const String& csv, const char* token) {
  std::vector<String> items;
  String wanted(token); wanted.toUpperCase();
  bool removed = false;
  if (csv.length() && !csv.equalsIgnoreCase("ALL")) {
    int start = 0;
    while (start < static_cast<int>(csv.length())) {
      int end = csv.indexOf(',', start);
      if (end < 0) end = csv.length();
      String part = csv.substring(start, end); part.trim(); part.toUpperCase();
      if (part.length()) {
        if (part == wanted) removed = true;
        else items.push_back(part);
      }
      start = end + 1;
    }
  }
  if (!removed) items.push_back(wanted);
  if (items.empty()) return "ALL";
  String out;
  for (size_t i = 0; i < items.size(); ++i) { if (i) out += ','; out += items[i]; }
  return out;
}

const char* refreshLabel(uint16_t minutes) {
  switch (minutes) {
    case 0: return "MANUAL";
    case 5: return "5 MIN";
    case 10: return "10 MIN";
    case 15: return "15 MIN";
    case 30: return "30 MIN";
    case 60: return "60 MIN";
    default: return "5 MIN";
  }
}

}

NbdUi::NbdUi(TFT_eSPI& display, NbdTouch& touch, G106Controller& g106)
  : tft_(display), touch_(touch), g106_(g106) {}

void NbdUi::begin() {
  {
    Preferences prefs;
    if (prefs.begin("nbd-ui", true)) {
      // Preserve any existing selection. On a genuinely fresh install, use
      // Dark until the operator explicitly cycles to another theme.
      themeIndex_ = prefs.isKey("theme") ? prefs.getUChar("theme", 1) : 1;
      prefs.end();
    }
    if (themeIndex_ > 5) themeIndex_ = 1;
    applyThemeIndex();
    Serial.printf("[ui] theme=%s\n", theme_.name);
  }

  {
    Preferences prefs;
    if (prefs.begin("nbd-ui", true)) {
      brightnessPercent_ = prefs.getUChar("bright", 100);
      prefs.end();
    }
    if (brightnessPercent_ < 10 || brightnessPercent_ > 100) brightnessPercent_ = 100;
    brightnessPercent_ = static_cast<uint8_t>(((brightnessPercent_ + 5) / 10) * 10);
    if (brightnessPercent_ > 100) brightnessPercent_ = 100;
    applyBrightness();
  }

  {
    Preferences prefs;
    if (prefs.begin("nbd-ui", true)) {
      if (prefs.isKey("scan_dwell_ms")) {
        scanDwellMs_ = prefs.getUShort("scan_dwell_ms", 2000);
      } else {
        // Migrate the original whole-second setting without changing its default.
        scanDwellMs_ = static_cast<uint16_t>(prefs.getUChar("scan_dwell", 2)) * 1000U;
      }
      prefs.end();
    }
    bool migratedFastDwell = false;
    if (scanDwellMs_ == 100) {
      scanDwellMs_ = 250;
      migratedFastDwell = true;
    }
    if (scanDwellMs_ != 250 && scanDwellMs_ != 500 && scanDwellMs_ != 1000 &&
        scanDwellMs_ != 2000 && scanDwellMs_ != 5000 && scanDwellMs_ != 10000) {
      scanDwellMs_ = 2000;
    }
    if (migratedFastDwell) {
      Preferences writePrefs;
      if (writePrefs.begin("nbd-ui", false)) {
        writePrefs.putUShort("scan_dwell_ms", scanDwellMs_);
        writePrefs.end();
      }
      Serial.println("[scan] migrated unsupported 100ms dwell to 250ms");
    }
    Serial.printf("[scan] dwell=%ums\n", static_cast<unsigned>(scanDwellMs_));
  }

  {
    Preferences prefs;
    uint8_t stored = 0;
    if (prefs.begin("nbd-ui", true)) { stored = prefs.getUChar("radio_prof", 0); prefs.end(); }
    RadioModel profile = stored == 1 ? RadioModel::G106 : (stored == 2 ? RadioModel::G90 : RadioModel::UNKNOWN);
    g106_.setRadioProfile(profile);
  }

  {
    Preferences prefs;
    if (prefs.begin("nbd-ui", false)) {
      // v0.1.24 changes both online-source defaults from five minutes to
      // Manual. Apply that default once to upgraded devices as well.
      if (!prefs.getBool("refman_v1", false)) {
        prefs.putUShort("pota_refresh", 0);
        prefs.putUShort("sota_refresh", 0);
        prefs.putBool("refman_v1", true);
      }
      potaRefreshMinutes_ = prefs.getUShort("pota_refresh", 0);
      sotaRefreshMinutes_ = prefs.getUShort("sota_refresh", 0);
      prefs.end();
    }
    if (potaRefreshMinutes_ != 0 && potaRefreshMinutes_ != 5 &&
        potaRefreshMinutes_ != 10 && potaRefreshMinutes_ != 15 &&
        potaRefreshMinutes_ != 30 && potaRefreshMinutes_ != 60) {
      potaRefreshMinutes_ = 0;
    }
    if (sotaRefreshMinutes_ != 0 && sotaRefreshMinutes_ != 5 &&
        sotaRefreshMinutes_ != 10 && sotaRefreshMinutes_ != 15 &&
        sotaRefreshMinutes_ != 30 && sotaRefreshMinutes_ != 60) {
      sotaRefreshMinutes_ = 0;
    }
  }

#if !defined(NBD_HEADLESS_S3)
  // Four-second product splash: same content as About, minus its header row.
  drawBootSplash();
  delay(4000);

  if (!touchCalStore_.load(touchCal_)) {
    // v023+: calibration is optional. Start from the known-good CYD baseline.
    touchCal_ = TouchCalibration{};
    Serial.println("[touch-cal] using built-in CYD baseline");
  }

  Serial.printf("[touch-cal] loaded swap=%d invX=%d invY=%d x=%d..%d y=%d..%d\n",
                touchCal_.swapAxes, touchCal_.invertX, touchCal_.invertY,
                touchCal_.rawXMin, touchCal_.rawXMax,
                touchCal_.rawYMin, touchCal_.rawYMax);
#else
  Serial.println("[ui] headless target: TFT/touch startup skipped");
#endif

  memoryStore_.begin();
  rebuildKnownTags();
  rebuildWorkingMemories();
  if (state_.memoryCursor >= memoryStore_.count()) state_.memoryCursor = 0;

  beginWiFi();
  draw();
}

void NbdUi::tick() {
  g106_.tick();
  g106_.consoleTick(Serial);
  wifiTick();

  if (potaRefreshMinutes_ > 0 && potaSource_.cacheValid() &&
      potaNextRefreshAt_ != 0 && static_cast<int32_t>(millis() - potaNextRefreshAt_) >= 0 &&
      WiFi.status() == WL_CONNECTED) {
    Serial.println("[pota] scheduled refresh");
    const bool refreshed = potaSource_.refresh();
    potaSource_.applyFilters(potaBandsWeb_, potaModesWeb_, potaRegionsWeb_);
    potaNextRefreshAt_ = millis() + static_cast<uint32_t>(potaRefreshMinutes_) * 60000UL;
    if (refreshed && workingSource_ == WorkingSource::Pota &&
        potaCursor_ >= static_cast<int>(potaSource_.spots().size())) potaCursor_ = 0;
  }

  if (sotaRefreshMinutes_ > 0 && sotaSource_.cacheValid() &&
      sotaNextRefreshAt_ != 0 && static_cast<int32_t>(millis() - sotaNextRefreshAt_) >= 0 &&
      WiFi.status() == WL_CONNECTED) {
    Serial.println("[sota] scheduled refresh");
    const bool refreshed = sotaSource_.refresh();
    sotaSource_.applyFilters(sotaBandsWeb_, sotaModesWeb_, sotaRegionsWeb_);
    sotaNextRefreshAt_ = millis() + static_cast<uint32_t>(sotaRefreshMinutes_) * 60000UL;
    if (refreshed && workingSource_ == WorkingSource::Sota &&
        sotaCursor_ >= static_cast<int>(sotaSource_.spots().size())) sotaCursor_ = 0;
  }

  if ((screen_ == Screen::MemoryTextEdit || screen_ == Screen::WiFiPassword) &&
      millis() >= textCursorToggleAt_) {
    textCursorVisible_ = !textCursorVisible_;
    textCursorToggleAt_ = millis() + 500;
    if (screen_ == Screen::MemoryTextEdit) drawMemoryTextInputLine();
    else drawWiFiPasswordInputLine();
  }

  bool frequencyChanged = false;
  bool modeChanged = false;
  bool afGainChanged = false;
  bool frontEndChanged = false;
  bool contextChanged = false;
  bool connectionChanged = false;

  // Commanded state is authoritative only for a finite confirmation window.
  // Expire guards independently of CAT revision changes so a rejected or lost
  // command can never leave the browser state pinned to an impossible target.
  const uint32_t reconcileNow = millis();
  if (rigFrequencyGuardActive_ &&
      static_cast<int32_t>(reconcileNow - rigFrequencyGuardUntil_) >= 0) {
    rigFrequencyGuardActive_ = false;
    if (g106_.hasFrequency() && g106_.frequencyHz() != state_.frequencyHz) {
      const uint32_t actual = g106_.frequencyHz();
      Serial.printf("[rig] frequency reconcile timeout; actual=%lu Hz target=%lu Hz\n",
                    static_cast<unsigned long>(actual),
                    static_cast<unsigned long>(rigFrequencyTargetHz_));
      setDisplayedFrequency(actual, false);
      frequencyChanged = true;
    }
  }
  if (rigModeGuardActive_ &&
      static_cast<int32_t>(reconcileNow - rigModeGuardUntil_) >= 0) {
    rigModeGuardActive_ = false;
    if (g106_.hasMode() && g106_.mode() != state_.mode) {
      const G106Mode actual = g106_.mode();
      Serial.printf("[rig] mode reconcile timeout; actual=%s target=%s\n",
                    modeLabel(actual), modeLabel(rigModeTarget_));
      setDisplayedMode(actual, false);
      modeChanged = true;
    }
  }

  const uint32_t frequencyRevision = g106_.frequencyRevision();
  if (frequencyRevision != g106FrequencyRevisionSeen_) {
    g106FrequencyRevisionSeen_ = frequencyRevision;
    if (g106_.hasFrequency()) {
      const uint32_t incoming = g106_.frequencyHz();
      const uint32_t now = millis();

      if (rigFrequencyGuardActive_ &&
          static_cast<int32_t>(rigFrequencyGuardUntil_ - now) <= 0) {
        rigFrequencyGuardActive_ = false;
      }

      const bool laggingRigCommand =
        rigFrequencyGuardActive_ && incoming != rigFrequencyTargetHz_;

      const bool hadListContext =
        state_.activeMemory >= 0 || activePotaIndex_ >= 0 || activeSotaIndex_ >= 0;
      const bool recallGuardActive =
        hadListContext && static_cast<int32_t>(workingRecallGuardUntil_ - now) > 0;
      const bool laggingRecall = recallGuardActive && incoming != state_.frequencyHz;

      if (laggingRigCommand) {
        // The web/RIG command has already made the requested frequency the
        // authoritative application state.  Do not publish an older CAT poll
        // reply and make the client visibly bounce backward while the G106
        // catches up.
        Serial.printf("[rig] ignoring lagging frequency readback %lu Hz; target=%lu Hz\n",
                      static_cast<unsigned long>(incoming),
                      static_cast<unsigned long>(rigFrequencyTargetHz_));
      } else if (laggingRecall) {
        // A fast memory/source scan can issue the next CAT tune before an older
        // frequency poll reply arrives.  That stale reply is not an operator
        // edit and must not throw us back into the underlying VFO context.
        Serial.printf("[scan] ignoring lagging frequency readback %lu Hz; target=%lu Hz\n",
                      static_cast<unsigned long>(incoming),
                      static_cast<unsigned long>(state_.frequencyHz));
      } else {
        if (rigFrequencyGuardActive_ && incoming == rigFrequencyTargetHz_) {
          rigFrequencyGuardActive_ = false;
        }
        const bool operatorEdit = hadListContext && incoming != state_.frequencyHz;
        setDisplayedFrequency(incoming, operatorEdit);
        frequencyChanged = true;
        contextChanged = contextChanged || operatorEdit;
      }
    }
  }

  const uint32_t modeRevision = g106_.modeRevision();
  if (modeRevision != g106ModeRevisionSeen_) {
    g106ModeRevisionSeen_ = modeRevision;
    if (g106_.hasMode()) {
      const G106Mode incoming = g106_.mode();
      const uint32_t now = millis();

      if (rigModeGuardActive_ &&
          static_cast<int32_t>(rigModeGuardUntil_ - now) <= 0) {
        rigModeGuardActive_ = false;
      }

      const bool laggingRigCommand =
        rigModeGuardActive_ && incoming != rigModeTarget_;

      const bool hadListContext =
        state_.activeMemory >= 0 || activePotaIndex_ >= 0 || activeSotaIndex_ >= 0;
      const bool recallGuardActive =
        hadListContext && static_cast<int32_t>(workingRecallGuardUntil_ - now) > 0;
      const bool laggingRecall = recallGuardActive && incoming != state_.mode;

      if (laggingRigCommand) {
        Serial.printf("[rig] ignoring lagging mode readback %s; target=%s\n",
                      modeLabel(incoming), modeLabel(rigModeTarget_));
      } else if (laggingRecall) {
        Serial.printf("[scan] ignoring lagging mode readback %s; target=%s\n",
                      modeLabel(incoming), modeLabel(state_.mode));
      } else {
        if (rigModeGuardActive_ && incoming == rigModeTarget_) {
          rigModeGuardActive_ = false;
        }
        const bool operatorEdit = hadListContext && incoming != state_.mode;
        setDisplayedMode(incoming, operatorEdit);
        modeChanged = true;
        contextChanged = contextChanged || operatorEdit;
      }
    }
  }

  const uint32_t afGainRevision = g106_.afGainRevision();
  if (afGainRevision != g106AfGainRevisionSeen_) {
    g106AfGainRevisionSeen_ = afGainRevision;
    if (g106_.hasAfGain()) {
      const int incoming = g106_.afGain();
      if (incoming == 0) {
        state_.muted = true;
      } else {
        state_.volume = incoming;
        state_.muted = false;
      }
      afGainChanged = true;
    }
  }

  const uint32_t frontEndRevision = g106_.frontEndRevision();
  if (frontEndRevision != g106FrontEndRevisionSeen_) {
    g106FrontEndRevisionSeen_ = frontEndRevision;
    if (g106_.hasFrontEnd()) {
      state_.rxFrontEnd = g106_.frontEnd();
      frontEndChanged = true;
    }
  }

  const uint32_t revision = g106_.stateRevision();
  if (revision != g106RevisionSeen_) {
    g106RevisionSeen_ = revision;
    const bool connected = g106_.connected();
    connectionChanged = state_.g106Connected != connected;
    state_.g106Connected = connected;
  }

  if (screen_ == Screen::Operate && (frequencyChanged || modeChanged || contextChanged || connectionChanged)) {
    refreshOperateDynamic(frequencyChanged, modeChanged, contextChanged);
  }

  if (screen_ == Screen::G106Connection &&
      (frequencyChanged || modeChanged || connectionChanged)) {
    drawG106Connection();
  }

  if (screen_ == Screen::Audio && (afGainChanged || frontEndChanged)) {
    drawAudio();
  }

  if (scanActive_ && millis() >= scanNextAt_) {
    // At very short dwell values the controller's intentional write
    // coalescing can otherwise replace a memory's unsent frequency/mode with
    // the next memory.  Do not advance the scan until the current tune has
    // actually drained from the CAT write queue.
    if (!g106_.tuneWritePending()) {
      if (!stepWorkingMemoryForScan(scanDirection_)) {
        stopScan();
      } else {
        scanNextAt_ = millis() + static_cast<uint32_t>(scanDwellMs_);
      }
    }
  }

#if defined(NBD_HEADLESS_S3)
  return;
#endif

  pollTouch();

  if (spinnerFlashDigit_ >= 0 && millis() >= spinnerFlashUntil_) {
    spinnerFlashDigit_ = -1;
    spinnerFlashDirection_ = 0;
    if (screen_ == Screen::Operate) drawOperateFrequency(false);
  }

  if (calibrating_ && !calArmed_ && !touch_.touched() && millis() >= calArmAt_) {
    calArmed_ = true;
    Serial.printf("[touch-cal] armed for point %d\n", calStep_ + 1);
  }

  handlePendingSingleTap();
}

void NbdUi::pollTouch() {
  bool nowTouched = touch_.touched();

  if (nowTouched) {
    int16_t rx = 0;
    int16_t ry = 0;
    if (!touch_.readRaw(rx, ry)) return;

    rawX_ = rx;
    rawY_ = ry;

    if (touchCal_.valid) {
      mapTouch(rawX_, rawY_, touchX_, touchY_);
    } else {
      touchX_ = 0;
      touchY_ = 0;
    }

    if (!wasTouched_) {
      wasTouched_ = true;
      touchStartedAt_ = millis();
    }
    return;
  }

  if (wasTouched_) {
    uint32_t heldMs = millis() - touchStartedAt_;
    wasTouched_ = false;

    Serial.printf("[touch] raw=(%d,%d) screen=(%d,%d) held=%lums\n",
                  rawX_, rawY_, touchX_, touchY_,
                  static_cast<unsigned long>(heldMs));

    if (calibrating_) {
      if (calArmed_) {
        calArmed_ = false;
        recordCalibrationPoint(rawX_, rawY_);
      }
    } else {
      handleTap(touchX_, touchY_, heldMs);
    }
  }
}

void NbdUi::handlePendingSingleTap() {
  if (pendingMemory_ < 0) return;
  if (millis() - pendingMemoryAt_ < DOUBLE_TAP_MS) return;

  int index = pendingMemory_;
  pendingMemory_ = -1;
  openMemory(index);
}

void NbdUi::handleTap(int16_t x, int16_t y, uint32_t heldMs) {
  if (noticeModalVisible_) {
    noticeModalVisible_ = false;
    draw();
    return;
  }

  if (scanActive_) {
    stopScan();
    return;
  }

  if (screen_ != Screen::Operate && BACK_RECT.contains(x, y)) {
    pendingMemory_ = -1;
    goBack();
    return;
  }

  switch (screen_) {
    case Screen::Operate:
      if (handleFrequencySpinnerTap(x, y)) {
        // handled by per-digit up/down spinner
      } else if (handleModeStripTap(x, y)) {
        // handled by direct mode strip
      } else if (OPERATE_MEMORY.contains(x, y)) {
        // The information panel edits only an actively recalled SD memory.
        // VFO/POTA/SOTA contexts may retain a stale memory index, so gate on
        // the working source as well as the selected record.
        if (workingSource_ == WorkingSource::Memories && state_.activeMemory >= 0) {
          openMemory(state_.activeMemory);
        }
      } else if (OPERATE_PREV.contains(x, y)) {
        if (heldMs >= LONG_PRESS_MS) startScan(-1);
        else stepWorkingMemory(-1);
      } else if (OPERATE_VFO.contains(x, y)) {
        vfoButtonPressed();
      } else if (OPERATE_NEXT.contains(x, y)) {
        if (heldMs >= LONG_PRESS_MS) startScan(+1);
        else stepWorkingMemory(+1);
      } else if (OPERATE_MEM_BTN.contains(x, y)) {
        if (heldMs >= LONG_PRESS_MS) {
          openMemoryEditorForCurrent();
        } else if (workingSource_ == WorkingSource::Pota &&
                   !potaSource_.spots().empty() && !potaSource_.overflow()) {
          const int active = activePotaIndex_ >= 0 ? activePotaIndex_ : potaCursor_;
          potaPage_ = active >= 0 ? active / 4 : 0;
          go(Screen::PotaSpots);
        } else if (workingSource_ == WorkingSource::Sota &&
                   !sotaSource_.spots().empty() && !sotaSource_.overflow()) {
          const int active = activeSotaIndex_ >= 0 ? activeSotaIndex_ : sotaCursor_;
          sotaPage_ = active >= 0 ? active / 4 : 0;
          go(Screen::SotaSpots);
        } else {
          workingSource_ = WorkingSource::Memories;
          go(Screen::Memories);
        }
      } else if (OPERATE_AUDIO_BTN.contains(x, y)) {
        freqEntry_ = "";
        freqEntryStarted_ = false;
        entryError_ = false;
        go(Screen::Frequency);
      } else if (OPERATE_SETTINGS_BTN.contains(x, y)) {
        go(Screen::Settings);
      }
      break;

    case Screen::Frequency: {
      if (y >= KEYPAD_TOP && y < KEYPAD_TOP + KEY_H * 4) {
        int col = x / 80;
        int rowIndex = (y - KEYPAD_TOP) / KEY_H;
        const char* keys[4][3] = {
          {"1","2","3"},
          {"4","5","6"},
          {"7","8","9"},
          {"<","0","."}
        };
        String k = keys[rowIndex][col];

        if (k == "<") {
          if (!freqEntryStarted_ || heldMs >= 650) {
            // First edit always clears the previewed current frequency.
            freqEntry_ = "";
            freqEntryStarted_ = true;
          } else if (freqEntry_.length()) {
            freqEntry_.remove(freqEntry_.length() - 1);
          }
        } else if (k == ".") {
          if (!freqEntryStarted_) {
            freqEntry_ = "0.";
            freqEntryStarted_ = true;
          } else if (freqEntry_.length() > 0 &&
                     freqEntry_[freqEntry_.length() - 1] != '.') {
            const int firstDot = freqEntry_.indexOf('.');
            if (firstDot < 0) {
              // The first group is MHz, so only one or two digits may precede it.
              if (freqEntry_.length() <= 2) freqEntry_ += '.';
            } else if (freqEntry_.indexOf('.', firstDot + 1) < 0) {
              // A second separator may follow up to three kHz digits.
              const int digitsAfterFirstDot = freqEntry_.length() - firstDot - 1;
              if (digitsAfterFirstDot <= 3 && freqEntry_.length() < 10) freqEntry_ += '.';
            }
          }
        } else {
          if (!freqEntryStarted_) {
            freqEntry_ = "";
            freqEntryStarted_ = true;
          }
          const bool dotted = freqEntry_.indexOf('.') >= 0;
          const unsigned int maxLength = dotted ? 10U : 8U;
          if (freqEntry_.length() < maxLength) {
            freqEntry_ += k;
          }
        }
        entryError_ = false;
        drawFrequency();
      } else if (y >= 286) {
        if (x < 150) {
          go(Screen::Operate);
        } else {
          uint32_t hz = parseEntryHz();
          if (hz >= MIN_TUNE_HZ) {
            setDisplayedFrequency(hz, true);
            g106_.setFrequency(hz);
            go(Screen::Operate);
          } else {
            entryError_ = true;
            drawFrequency();
          }
        }
      }
      break;
    }

    case Screen::Memories: {
      if (y < 32 && x >= 158) {
        go(Screen::Sources);
      } else if (y >= 38 && y < 66) {
        if (x < 58) {
          activeTags_.clear();
          memoryPage_ = 0;
          rebuildWorkingMemories();
          drawMemories();
        } else if (x < 102) {
          if (memoryPage_ > 0) --memoryPage_;
          drawMemories();
        } else if (x < 182) {
          rebuildKnownTags();
          tagPage_ = 0;
          go(Screen::TagFilter);
        } else {
          const int pages = workingOverflow_ ? 1 : max(1, (static_cast<int>(workingMemories_.size()) + 3) / 4);
          if (memoryPage_ + 1 < pages) ++memoryPage_;
          drawMemories();
        }
      } else {
        int index = memoryRowAt(y);
        if (index >= 0) memoryRowTap(index);
      }
      break;
    }

    case Screen::MemoryDetail:
      if (y >= 270) {
        if (x < 118) loadMemory(detailMemory_);
        else openMemoryEditor(detailMemory_);
      }
      break;

    case Screen::MemoryEdit:
      if (y >= 112 && y < 154) {
        memoryTextField_ = MemoryTextField::Name;
        memoryTextEntry_ = editMemory_.name;
        memoryTextCursor_ = memoryTextEntry_.length();
        osk_.reset();
        go(Screen::MemoryTextEdit);
      } else if (y >= 160 && y < 202) {
        memoryTextField_ = MemoryTextField::Tags;
        memoryTextEntry_ = editMemory_.tags;
        memoryTextCursor_ = memoryTextEntry_.length();
        osk_.reset();
        go(Screen::MemoryTextEdit);
      } else if (y >= 208 && y < 250) {
        cycleEditMode();
        drawMemoryEdit();
      } else if (y >= 274) {
        if (x < 76) deleteMemoryEditor();
        else if (x >= 158) saveMemoryEditor();
        else go(detailReturn_);
      }
      break;

    case Screen::MemoryTextEdit: {
      if (y >= 38 && y < 79) {
        memoryTextCursor_ = osk_.cursorIndexFromTap(tft_, memoryTextEntry_, memoryTextCursor_, x, 6, W - 12);
        textCursorVisible_ = true;
        textCursorToggleAt_ = millis() + 500;
        drawMemoryTextInputLine();
        break;
      }

      OnScreenKeyboard::Result r = osk_.hit(x, y);
      if (r.action == OnScreenKeyboard::Action::Character) {
        const size_t maxLen = memoryTextField_ == MemoryTextField::Name ? sizeof(editMemory_.name) - 1 : sizeof(editMemory_.tags) - 1;
        if (memoryTextEntry_.length() < maxLen) {
          memoryTextEntry_ = memoryTextEntry_.substring(0, memoryTextCursor_) + String(r.character) + memoryTextEntry_.substring(memoryTextCursor_);
          ++memoryTextCursor_;
        }
      } else if (r.action == OnScreenKeyboard::Action::Backspace) {
        if (memoryTextCursor_ > 0 && memoryTextEntry_.length()) {
          memoryTextEntry_.remove(memoryTextCursor_ - 1, 1);
          --memoryTextCursor_;
        }
      } else if (r.action == OnScreenKeyboard::Action::CursorLeft) {
        if (memoryTextCursor_ > 0) --memoryTextCursor_;
      } else if (r.action == OnScreenKeyboard::Action::CursorRight) {
        if (memoryTextCursor_ < memoryTextEntry_.length()) ++memoryTextCursor_;
      } else if (r.action == OnScreenKeyboard::Action::Clear) {
        memoryTextEntry_ = "";
        memoryTextCursor_ = 0;
      } else if (r.action == OnScreenKeyboard::Action::Join) {
        commitMemoryTextEntry();
        go(Screen::MemoryEdit);
        break;
      }
      textCursorVisible_ = true;
      textCursorToggleAt_ = millis() + 500;
      drawMemoryTextEdit();
      break;
    }

    case Screen::TagFilter: {
      std::vector<TagChip> chips;
      const int pages = buildTagPageLayout(tagPage_, chips);

      // Filter semantics lives in the header opposite the standard back button.
      if (y < 32 && x >= 184) {
        tagFilterOr_ = !tagFilterOr_;
        rebuildWorkingMemories();
        drawTagFilter();
      } else if (y >= 38 && y < 66) {
        if (pages > 1) {
          if (x < 58) {
            activeTags_.clear();
            rebuildWorkingMemories();
            drawTagFilter();
          } else if (x >= 62 && x < 94) {
            if (tagPage_ > 0) --tagPage_;
            drawTagFilter();
          } else if (x >= 98 && x < 174) {
            rebuildWorkingMemories();
            memoryPage_ = 0;
            go(Screen::Memories);
          } else if (x >= 178) {
            if (tagPage_ + 1 < pages) ++tagPage_;
            drawTagFilter();
          }
        } else {
          if (x < 68) {
            activeTags_.clear();
            rebuildWorkingMemories();
            drawTagFilter();
          } else if (x >= 74) {
            rebuildWorkingMemories();
            memoryPage_ = 0;
            go(Screen::Memories);
          }
        }
      } else {
        const int idx = tagAt(x, y);
        if (idx >= 0 && idx < static_cast<int>(knownTags_.size())) {
          toggleFilterTag(knownTags_[idx]);
          rebuildWorkingMemories();
          drawTagFilter();
        }
      }
      break;
    }

    case Screen::Mode: {
      int index = modeAt(x, y);
      if (index >= 0) {
        static const G106Mode modes[6] = {
          G106Mode::LSB, G106Mode::USB,
          G106Mode::LSB_D, G106Mode::USB_D,
          G106Mode::CW, G106Mode::AM
        };
        setDisplayedMode(modes[index], true);
        g106_.setMode(state_.mode);
        go(Screen::Operate);
      }
      break;
    }

    case Screen::Audio:
      if (y >= 62 && y < 112) {
        if (x < 60) state_.volume = max(0, state_.volume - 5);
        else if (x > 180) state_.volume = min(100, state_.volume + 5);
        state_.muted = false;
        g106_.setAfGain(static_cast<uint8_t>(state_.volume));
      } else if (y >= 118 && y < 162) {
        state_.muted = !state_.muted;
        g106_.setAfGain(static_cast<uint8_t>(state_.muted ? 0 : state_.volume));
      } else if (y >= 170 && y < 230) {
        if (x < 80) state_.rxFrontEnd = RxFrontEnd::ATT;
        else if (x < 160) state_.rxFrontEnd = RxFrontEnd::NONE;
        else state_.rxFrontEnd = RxFrontEnd::PRE;
        g106_.setFrontEnd(state_.rxFrontEnd);
      } else if (y >= 244) {
        go(Screen::Operate);
        return;
      }
      drawAudio();
      break;

    case Screen::Settings: {
      constexpr int SETTINGS_TOP = 42;
      constexpr int SETTINGS_ROW_H = 30;
      if (y < SETTINGS_TOP) break;
      int rowIndex = (y - SETTINGS_TOP) / SETTINGS_ROW_H;
      if (rowIndex == 0) {
        cycleTheme();
        drawSettings();
      } else if (rowIndex == 1) {
        go(Screen::Brightness);
      } else if (rowIndex == 2) {
        go(Screen::WiFiSettings);
      } else if (rowIndex == 3) {
        go(Screen::ScanDwell);
      } else if (rowIndex == 4) {
        go(Screen::Audio);
      } else if (rowIndex == 5) {
        go(Screen::G106Connection);
      } else if (rowIndex == 6) {
        beginTouchCalibration();
      } else if (rowIndex == 7) {
        go(Screen::About);
      }
      break;
    }

    case Screen::ScanDwell:
      if (y >= 100 && y < 154) {
        if (x < 63) setScanDwellSeconds(1);
        else if (x < 121) setScanDwellSeconds(2);
        else if (x < 179) setScanDwellSeconds(5);
        else setScanDwellSeconds(10);
        drawScanDwell();
      }
      break;

    case Screen::Brightness:
      if (y >= 98 && y < 160) {
        if (x < 92) setBrightness(max(10, static_cast<int>(brightnessPercent_) - 10));
        else if (x > 148) setBrightness(min(100, static_cast<int>(brightnessPercent_) + 10));
        drawBrightness();
      }
      break;

    case Screen::WiFiSettings:
      if (y >= 72 && y < 112) {
        if (wifiApRunning_) stopAccessPoint(); else startAccessPoint();
        drawWiFiSettings();
      } else if (y >= 116 && y < 156) {
        scanWiFiNetworks();
        go(Screen::WiFiScan);
      } else if (y >= 160 && y < 202) {
        webServerEnabled_ = !webServerEnabled_;
        Serial.printf("[web] server requested %s from CYD\n", webServerEnabled_ ? "ON" : "OFF");
        drawWiFiSettings();
      } else if (y >= 244 && y < 282) {
        forgetWiFiCredentials();
        drawWiFiSettings();
      }
      break;

    case Screen::WiFiScan:
      if (y >= 48 && y < 48 + WIFI_SCAN_PAGE_SIZE * 48) {
        int row = (y - 48) / 48;
        int idx = wifiScanPage_ * WIFI_SCAN_PAGE_SIZE + row;
        if (idx >= 0 && idx < wifiScanCount_) selectWiFiNetwork(idx);
      } else if (y >= 254) {
        if (x < 78) {
          if (wifiScanPage_ > 0) --wifiScanPage_;
          drawWiFiScan();
        } else if (x < 162) {
          scanWiFiNetworks();
          drawWiFiScan();
        } else {
          int maxPage = wifiScanCount_ > 0 ? (wifiScanCount_ - 1) / WIFI_SCAN_PAGE_SIZE : 0;
          if (wifiScanPage_ < maxPage) ++wifiScanPage_;
          drawWiFiScan();
        }
      }
      break;

    case Screen::WiFiPassword: {
      if (y >= 51 && y < 80) {
        wifiPasswordCursor_ = osk_.cursorIndexFromTap(tft_, wifiPasswordEntry_, wifiPasswordCursor_, x, 8, W - 16);
        textCursorVisible_ = true;
        textCursorToggleAt_ = millis() + 500;
        drawWiFiPasswordInputLine();
        break;
      }

      auto result = osk_.hit(x, y);
      switch (result.action) {
        case OnScreenKeyboard::Action::Character:
          if (wifiPasswordEntry_.length() < 63) {
            wifiPasswordEntry_ = wifiPasswordEntry_.substring(0, wifiPasswordCursor_) + String(result.character) + wifiPasswordEntry_.substring(wifiPasswordCursor_);
            ++wifiPasswordCursor_;
          }
          break;
        case OnScreenKeyboard::Action::Backspace:
          if (wifiPasswordCursor_ > 0 && wifiPasswordEntry_.length()) {
            wifiPasswordEntry_.remove(wifiPasswordCursor_ - 1, 1);
            --wifiPasswordCursor_;
          }
          break;
        case OnScreenKeyboard::Action::CursorLeft:
          if (wifiPasswordCursor_ > 0) --wifiPasswordCursor_;
          break;
        case OnScreenKeyboard::Action::CursorRight:
          if (wifiPasswordCursor_ < wifiPasswordEntry_.length()) ++wifiPasswordCursor_;
          break;
        case OnScreenKeyboard::Action::Clear:
          wifiPasswordEntry_ = "";
          wifiPasswordCursor_ = 0;
          break;
        case OnScreenKeyboard::Action::Join:
          connectSelectedWiFi();
          go(Screen::WiFiSettings);
          return;
        case OnScreenKeyboard::Action::None:
          break;
      }
      textCursorVisible_ = true;
      textCursorToggleAt_ = millis() + 500;
      drawWiFiPassword();
      break;
    }

    case Screen::Sources:
      if (y >= 58 && y < 104) {
        // Explicitly restore the persistent SD-backed memory database as the
        // active working source.  Preserve the operator's existing tag filter
        // and leave any fetched POTA list cached for a later source switch.
        workingSource_ = WorkingSource::Memories;
        activePotaIndex_ = -1;
        rebuildKnownTags();
        rebuildWorkingMemories();
        const int active = state_.activeMemory >= 0 ? state_.activeMemory : state_.memoryCursor;
        const int pos = workingPositionForDbIndex(active);
        memoryPage_ = pos >= 0 ? pos / 4 : 0;
        Serial.printf("[source] SD MEMORIES active working-set=%u filters=%u\n",
                      static_cast<unsigned>(workingMemories_.size()),
                      static_cast<unsigned>(activeTags_.size()));
        go(Screen::Memories);
      } else if (y >= 110 && y < 156) {
        go(Screen::PotaSource);
      } else if (y >= 214 && y < 260) {
        go(Screen::SotaSource);
      }
      break;

    case Screen::PotaSource: {
      if (y >= 45 && y < 111) {
        const int col = (x - 4) / 59;
        const int row = (y - 45) / 22;
        const int idx = row * 4 + col;
        if (col >= 0 && col < 4 && row >= 0 && row < 3 && idx >= 0 && idx < 10) {
          potaBandsWeb_ = toggleCsvToken(potaBandsWeb_, POTA_BANDS[idx]);
          webSetPotaFilters(potaBandsWeb_, potaModesWeb_, potaRegionsWeb_);
          drawPotaSource();
        }
      } else if (y >= 118 && y < 140) {
        const int idx = (x - 4) / 59;
        if (idx >= 0 && idx < 3) {
          potaModesWeb_ = toggleCsvToken(potaModesWeb_, POTA_MODES[idx]);
          webSetPotaFilters(potaBandsWeb_, potaModesWeb_, potaRegionsWeb_);
          drawPotaSource();
        }
      } else if (y >= 153 && y < 197) {
        const int col = (x - 4) / 59;
        const int row = (y - 153) / 22;
        const int idx = row * 4 + col;
        if (idx >= 0 && idx < 8) {
          potaRegionsWeb_ = toggleCsvToken(potaRegionsWeb_, POTA_REGIONS[idx]);
          webSetPotaFilters(potaBandsWeb_, potaModesWeb_, potaRegionsWeb_);
          drawPotaSource();
        }
      } else if (y >= 205 && y < 234 && x < 118) {
        int option = 0;
        for (int i = 0; i < 6; ++i) if (POTA_REFRESH_OPTIONS[i] == potaRefreshMinutes_) option = i;
        webSetPotaRefreshMinutes(POTA_REFRESH_OPTIONS[(option + 1) % 6]);
        drawPotaSource();
      } else if (y >= 272 && x < 120) {
        const bool retainedCache = potaSource_.cacheValid();
        const uint32_t previousRefresh = potaSource_.lastRefreshMillis();
        drawWaiting("Refreshing POTA spots...");
        webRefreshPota();
        const bool refreshed = potaSource_.lastRefreshMillis() != previousRefresh ||
                               (!retainedCache && potaSource_.cacheValid());
        drawPotaSource();
        if (!refreshed) showPotaFailureModal(retainedCache);
      } else if (y >= 272 && x >= 120 && !potaSource_.spots().empty() && !potaSource_.overflow()) {
        workingSource_ = WorkingSource::Pota;
        activePotaIndex_ = -1;
        activeSotaIndex_ = -1;
        potaPage_ = 0;
        loadPotaSpot(0);
        go(Screen::Operate);
      }
      break;
    }

    case Screen::PotaSpots: {
      if (y < 32 && x >= 158) {
        go(Screen::Sources);
      } else if (y >= 50 && y < 282) {
        int row = (y - 50) / 58;
        int idx = potaPage_ * 4 + row;
        if (row >= 0 && row < 4 && idx >= 0 && idx < static_cast<int>(potaSource_.spots().size())) {
          loadPotaSpot(idx);
          go(Screen::Operate);
        }
      } else if (y >= 286) {
        const int pages = max(1, (static_cast<int>(potaSource_.spots().size()) + 3) / 4);
        if (x < 90 && potaPage_ > 0) --potaPage_;
        else if (x >= 150 && potaPage_ + 1 < pages) ++potaPage_;
        drawPotaSpots();
      }
      break;
    }

    case Screen::SotaSource: {
      if (y >= 45 && y < 111) {
        const int col = (x - 4) / 59, row = (y - 45) / 22, idx = row * 4 + col;
        if (idx >= 0 && idx < 10) {
          sotaBandsWeb_ = toggleCsvToken(sotaBandsWeb_, SOTA_BANDS[idx]);
          webSetSotaFilters(sotaBandsWeb_, sotaModesWeb_, sotaRegionsWeb_);
          drawSotaSource();
        }
      } else if (y >= 118 && y < 140) {
        const int idx = (x - 4) / 78;
        if (idx >= 0 && idx < 3) {
          sotaModesWeb_ = toggleCsvToken(sotaModesWeb_, SOTA_MODES[idx]);
          webSetSotaFilters(sotaBandsWeb_, sotaModesWeb_, sotaRegionsWeb_);
          drawSotaSource();
        }
      } else if (y >= 153 && y < 197) {
        const int col = (x - 4) / 59, row = (y - 153) / 22, idx = row * 4 + col;
        if (idx >= 0 && idx < 8) {
          sotaRegionsWeb_ = toggleCsvToken(sotaRegionsWeb_, SOTA_REGIONS[idx]);
          webSetSotaFilters(sotaBandsWeb_, sotaModesWeb_, sotaRegionsWeb_);
          drawSotaSource();
        }
      } else if (y >= 205 && y < 234) {
        int option = 0;
        for (int i = 0; i < 6; ++i) if (POTA_REFRESH_OPTIONS[i] == sotaRefreshMinutes_) option = i;
        webSetSotaRefreshMinutes(POTA_REFRESH_OPTIONS[(option + 1) % 6]);
        drawSotaSource();
      } else if (y >= 272 && x < 120) {
        drawWaiting("Refreshing SOTA spots...");
        webRefreshSota();
        drawSotaSource();
      } else if (y >= 272 && x >= 120 && !sotaSource_.spots().empty() && !sotaSource_.overflow()) {
        workingSource_ = WorkingSource::Sota;
        activePotaIndex_ = -1;
        activeSotaIndex_ = -1;
        sotaPage_ = 0;
        loadSotaSpot(0);
        go(Screen::Operate);
      }
      break;
    }

    case Screen::SotaSpots: {
      if (y < 32 && x >= 158) {
        go(Screen::Sources);
      } else if (y >= 50 && y < 282) {
        int row = (y - 50) / 58;
        int idx = sotaPage_ * 4 + row;
        if (row >= 0 && row < 4 && idx >= 0 && idx < static_cast<int>(sotaSource_.spots().size())) {
          loadSotaSpot(idx);
          go(Screen::Operate);
        }
      } else if (y >= 286) {
        const int pages = max(1, (static_cast<int>(sotaSource_.spots().size()) + 3) / 4);
        if (x < 90 && sotaPage_ > 0) --sotaPage_;
        else if (x >= 150 && sotaPage_ + 1 < pages) ++sotaPage_;
        drawSotaSpots();
      }
      break;
    }

    case Screen::G106Connection:
      if (y >= 58 && y < 98) {
        if (x < 80) setRadioProfile(RadioModel::UNKNOWN);
        else if (x < 160) setRadioProfile(RadioModel::G106);
        else setRadioProfile(RadioModel::G90);
        drawG106Connection();
      } else if (y >= 112 && y < 150) {
        g106_.setLinkEnabled(!g106_.linkEnabled());
        if (g106_.linkEnabled()) g106_.syncNow();
        drawG106Connection();
      } else if (y >= 164 && y < 202) {
        if (g106_.linkEnabled()) g106_.syncNow();
        drawG106Connection();
      } else if (y >= 216 && y < 254) {
        g106_.setCatLog(!g106_.catLog());
        drawG106Connection();
      }
      break;

    case Screen::About:
      break;

    case Screen::Placeholder:
      break;
  }
}

void NbdUi::applyThemeIndex() {
  switch (themeIndex_) {
    case 0:
      theme_ = NBD_AMBER;
      break;
    case 1:
      theme_ = NBD_HIGH_CONTRAST;          // Dark
      break;
    case 2:
      theme_ = NBD_HIGH_CONTRAST_INVERTED; // Light
      break;
    case 3:
      theme_ = NBD_RED;
      break;
    case 4:
      theme_ = NBD_BLUE;
      break;
    case 5:
      theme_ = NBD_GREEN;
      break;
    default:
      themeIndex_ = 1;
      theme_ = NBD_HIGH_CONTRAST;
      break;
  }
}

void NbdUi::webSetThemeIndex(uint8_t index) {
  if (index > 5) return;
  themeIndex_ = index;
  applyThemeIndex();

  Preferences prefs;
  if (prefs.begin("nbd-ui", false)) {
    prefs.putUChar("theme", themeIndex_);
    prefs.end();
  }

  Serial.printf("[web-ui] theme=%s index=%u\n", theme_.name, themeIndex_);
  draw();
}

void NbdUi::cycleTheme() {
  themeIndex_ = (themeIndex_ + 1) % 6;
  applyThemeIndex();

  Preferences prefs;
  if (prefs.begin("nbd-ui", false)) {
    prefs.putUChar("theme", themeIndex_);
    prefs.end();
  }

  Serial.printf("[ui] theme=%s\n", theme_.name);
}

void NbdUi::webSetBrightness(uint8_t percent) {
  setBrightness(percent, true);
  if (screen_ == Screen::Brightness || screen_ == Screen::Settings) draw();
}

void NbdUi::webSetAccessPoint(bool enabled) {
  if (enabled) {
    if (!wifiApRunning_) startAccessPoint();
  } else {
    if (wifiApRunning_) stopAccessPoint();
  }
  if (screen_ == Screen::WiFiSettings || screen_ == Screen::Settings) draw();
}

void NbdUi::webForgetWiFi() {
  forgetWiFiCredentials();
  if (screen_ == Screen::WiFiSettings || screen_ == Screen::Settings) draw();
}

bool NbdUi::webSetWiFiCredentials(const String& ssid, const String& password) {
  String cleanSsid = ssid;
  cleanSsid.trim();
  if (!cleanSsid.length() || cleanSsid.length() > 32) return false;

  saveWiFiCredentials(cleanSsid, password);
  WiFi.mode(wifiApRunning_ ? WIFI_AP_STA : WIFI_STA);
  WiFi.disconnect(false, false);
  delay(50);
  WiFi.begin(wifiSavedSsid_.c_str(), wifiSavedPassword_.c_str());
  wifiConnectStartedAt_ = millis();
  wifiLastRetryAt_ = wifiConnectStartedAt_;
  wifiFallbackReason_ = "Connecting to saved network";
  Serial.printf("[wifi] web connect requested: %s\n", wifiSavedSsid_.c_str());
  return true;
}

bool NbdUi::webSetHostName(const String& hostName, String& error) {
  const String clean = sanitizeHostName(hostName);
  if (!clean.length()) {
    error = "Hostname must contain letters or numbers";
    return false;
  }

  wifiHostName_ = clean;
  wifiApSsid_ = clean;
  Preferences prefs;
  if (!prefs.begin("nbd-wifi", false)) {
    error = "Could not open Wi-Fi settings";
    return false;
  }
  prefs.putString("host", wifiHostName_);
  prefs.end();

  WiFi.setHostname(wifiHostName_.c_str());
  stopMdns();
  startMdns();

  if (wifiApRunning_) {
    // Let the HTTP response finish before the browser loses the old AP SSID.
    wifiApRestartAt_ = millis() + 1000;
  }

  Serial.printf("[wifi] hostname=%s mdns=%s.local ap=%s\n",
                wifiHostName_.c_str(), wifiHostName_.c_str(), wifiApSsid_.c_str());
  return true;
}

void NbdUi::webSetAudio(int volume, bool muted, RxFrontEnd frontEnd) {
  state_.volume = constrain(volume, 0, 100);
  state_.muted = muted;
  state_.rxFrontEnd = frontEnd;
  g106_.setAfGain(static_cast<uint8_t>(state_.muted ? 0 : state_.volume));
  g106_.setFrontEnd(state_.rxFrontEnd);
  if (screen_ == Screen::Audio || screen_ == Screen::Settings) draw();
}

void NbdUi::webSetScanDwellSeconds(float seconds) {
  const uint16_t milliseconds = static_cast<uint16_t>(seconds * 1000.0f + 0.5f);
  setScanDwellMilliseconds(milliseconds, true);
  if (screen_ == Screen::ScanDwell || screen_ == Screen::Settings) draw();
}

void NbdUi::setScanDwellSeconds(uint8_t seconds, bool persist) {
  setScanDwellMilliseconds(static_cast<uint16_t>(seconds) * 1000U, persist);
}

void NbdUi::setScanDwellMilliseconds(uint16_t milliseconds, bool persist) {
  if (milliseconds != 250 && milliseconds != 500 && milliseconds != 1000 &&
      milliseconds != 2000 && milliseconds != 5000 && milliseconds != 10000) return;
  scanDwellMs_ = milliseconds;

  if (persist) {
    Preferences prefs;
    if (prefs.begin("nbd-ui", false)) {
      prefs.putUShort("scan_dwell_ms", scanDwellMs_);
      prefs.end();
    }
  }

  Serial.printf("[scan] dwell=%ums\n", static_cast<unsigned>(scanDwellMs_));
}

void NbdUi::applyBrightness() {
#if defined(NBD_HEADLESS_S3)
  Serial.printf("[display] headless brightness setting=%u%% (no physical display)\n",
                brightnessPercent_);
  return;
#else
  static bool pwmReady = false;
  if (!pwmReady) {
    // Arduino-ESP32 3.x merged ledcSetup() and ledcAttachPin() into ledcAttach().
    ledcAttach(board::TFT_BACKLIGHT, BACKLIGHT_PWM_HZ, BACKLIGHT_PWM_BITS);
    pwmReady = true;
  }
  const uint32_t duty = (static_cast<uint32_t>(brightnessPercent_) * 255UL) / 100UL;
  ledcWrite(board::TFT_BACKLIGHT, duty);
  Serial.printf("[display] brightness=%u%% duty=%lu\n",
                brightnessPercent_, static_cast<unsigned long>(duty));
#endif
}

void NbdUi::setBrightness(uint8_t percent, bool persist) {
  if (percent < 10) percent = 10;
  if (percent > 100) percent = 100;
  percent = static_cast<uint8_t>(((percent + 5) / 10) * 10);
  if (percent > 100) percent = 100;
  brightnessPercent_ = percent;
  applyBrightness();

  if (persist) {
    Preferences prefs;
    if (prefs.begin("nbd-ui", false)) {
      prefs.putUChar("bright", brightnessPercent_);
      prefs.end();
    }
  }
}

void NbdUi::goBack() {
  if (screen_ == Screen::MemoryDetail || screen_ == Screen::MemoryEdit) {
    go(detailReturn_);
  } else if (screen_ == Screen::MemoryTextEdit) {
    // Text entry is an editor field, not a modal transaction of its own.
    // Commit what is visible before returning so the normal Back affordance
    // cannot silently discard a name/tag edit.
    commitMemoryTextEntry();
    go(Screen::MemoryEdit);
  } else if (screen_ == Screen::TagFilter) {
    go(Screen::Memories);
  } else if (screen_ == Screen::About || screen_ == Screen::Placeholder ||
             screen_ == Screen::Brightness || screen_ == Screen::ScanDwell || screen_ == Screen::G106Connection || screen_ == Screen::WiFiSettings ||
             screen_ == Screen::WebInterface ||
             screen_ == Screen::Sources) {
    go(Screen::Settings);
  } else if (screen_ == Screen::PotaSource) {
    go(Screen::Sources);
  } else if (screen_ == Screen::PotaSpots) {
    go(Screen::PotaSource);
  } else if (screen_ == Screen::SotaSource) {
    go(Screen::Sources);
  } else if (screen_ == Screen::SotaSpots) {
    go(Screen::SotaSource);
  } else if (screen_ == Screen::WiFiScan) {
    go(Screen::WiFiSettings);
  } else if (screen_ == Screen::WiFiPassword) {
    go(Screen::WiFiScan);
  } else {
    go(Screen::Operate);
  }
}

void NbdUi::go(Screen screen) {
  screen_ = screen;
  draw();
}

void NbdUi::commitDisplayedToActiveVfo() {
  VfoState& v = state_.vfo[state_.activeVfo];
  v.frequencyHz = state_.frequencyHz;
  v.mode = state_.mode;
  state_.activeMemory = -1;
  activePotaIndex_ = -1;
  activeSotaIndex_ = -1;
}

void NbdUi::setDisplayedFrequency(uint32_t hz, bool operatorEdit) {
  state_.frequencyHz = hz;
  if ((state_.activeMemory < 0 && activePotaIndex_ < 0 && activeSotaIndex_ < 0) || operatorEdit) {
    commitDisplayedToActiveVfo();
  }
}

void NbdUi::setDisplayedMode(G106Mode mode, bool operatorEdit) {
  state_.mode = mode;
  if ((state_.activeMemory < 0 && activePotaIndex_ < 0 && activeSotaIndex_ < 0) || operatorEdit) {
    commitDisplayedToActiveVfo();
  }
}

void NbdUi::restoreActiveVfo() {
  const VfoState& v = state_.vfo[state_.activeVfo];
  state_.frequencyHz = v.frequencyHz;
  state_.mode = v.mode;
  state_.activeMemory = -1;
  activePotaIndex_ = -1;
  activeSotaIndex_ = -1;

  rigFrequencyTargetHz_ = state_.frequencyHz;
  rigFrequencyGuardUntil_ = millis() + RIG_FREQUENCY_GUARD_MS;
  rigFrequencyGuardActive_ = true;
  rigModeTarget_ = state_.mode;
  rigModeGuardUntil_ = millis() + RIG_MODE_GUARD_MS;
  rigModeGuardActive_ = true;

  g106_.setFrequency(state_.frequencyHz);
  g106_.setMode(state_.mode);
}

void NbdUi::vfoButtonPressed() {
  // While browsing an untouched memory, the VFO button returns to whichever
  // VFO was active before the recall. Once already in VFO context, the same
  // button toggles A <-> B.
  if (state_.activeMemory >= 0 || activePotaIndex_ >= 0 || activeSotaIndex_ >= 0) {
    restoreActiveVfo();
    Serial.printf("[vfo] return=%c %lu Hz %s\n",
                  state_.activeVfo == 0 ? 'A' : 'B',
                  static_cast<unsigned long>(state_.frequencyHz),
                  modeLabel(state_.mode));
    refreshOperateDynamic(true, true, true);
    return;
  }

  toggleVfo();
}

void NbdUi::toggleVfo() {
  state_.activeVfo = (state_.activeVfo == 0) ? 1 : 0;
  g106_.selectVfo(state_.activeVfo);
  restoreActiveVfo();

  Serial.printf("[vfo] active=%c %lu Hz %s\n",
                state_.activeVfo == 0 ? 'A' : 'B',
                static_cast<unsigned long>(state_.frequencyHz),
                modeLabel(state_.mode));
  refreshOperateDynamic(true, true, true);
}

void NbdUi::loadMemory(int index) {
  if (index < 0 || index >= memoryStore_.count()) return;
  const bool alreadyOperate = screen_ == Screen::Operate;
  // Explicit persistent-memory recall makes the SD database the working list.
  workingSource_ = WorkingSource::Memories;
  const Memory* memory = memoryStore_.get(static_cast<size_t>(index));
  if (!memory) return;
  const Memory& m = *memory;
  state_.frequencyHz = m.frequencyHz;
  state_.mode = m.mode;
  state_.activeMemory = index;
  activePotaIndex_ = -1;
  activeSotaIndex_ = -1;
  state_.memoryCursor = index;
  pendingMemory_ = -1;
  workingRecallGuardUntil_ = millis() + WORKING_RECALL_GUARD_MS;

  g106_.setFrequency(m.frequencyHz);
  g106_.setMode(m.mode);

  Serial.printf("[memory] LOAD %d: %s %s %lu Hz\n",
                index, m.name, modeLabel(m.mode),
                static_cast<unsigned long>(m.frequencyHz));
  if (alreadyOperate) refreshOperateDynamic(true, true, true);
  else go(Screen::Operate);
}

void NbdUi::openMemory(int index) {
  if (index < 0 || index >= memoryStore_.count()) return;
  detailMemory_ = index;
  detailReturn_ = (screen_ == Screen::Memories) ? Screen::Memories : Screen::Operate;
  go(Screen::MemoryDetail);
}

void NbdUi::memoryRowTap(int index) {
  uint32_t now = millis();

  if (pendingMemory_ == index && now - pendingMemoryAt_ <= DOUBLE_TAP_MS) {
    pendingMemory_ = -1;
    loadMemory(index);
    return;
  }

  pendingMemory_ = index;
  pendingMemoryAt_ = now;
}


bool NbdUi::memoryHasTag(const Memory& memory, const String& wanted) const {
  String target = wanted;
  target.trim();
  if (target.startsWith("#")) target.remove(0, 1);
  target.toUpperCase();
  if (!target.length()) return false;

  String source = memory.tags;
  source.replace(',', ' ');
  source.replace(';', ' ');
  int start = 0;
  while (start < static_cast<int>(source.length())) {
    while (start < static_cast<int>(source.length()) && source[start] == ' ') ++start;
    if (start >= static_cast<int>(source.length())) break;
    int end = source.indexOf(' ', start);
    if (end < 0) end = source.length();
    String token = source.substring(start, end);
    token.trim();
    if (token.startsWith("#")) token.remove(0, 1);
    token.toUpperCase();
    if (token == target) return true;
    start = end + 1;
  }
  return false;
}

bool NbdUi::memoryMatchesFilters(const Memory& memory) const {
  if (favoriteOnly_ && !memory.favorite) return false;
  if (activeTags_.empty()) return true;

  if (tagFilterOr_) {
    for (const String& tag : activeTags_) {
      if (memoryHasTag(memory, tag)) return true;
    }
    return false;
  }

  for (const String& tag : activeTags_) {
    if (!memoryHasTag(memory, tag)) return false;
  }
  return true;
}

void NbdUi::rebuildWorkingMemories() {
  workingMemories_.clear();
  workingOverflow_ = false;
  for (size_t i = 0; i < memoryStore_.count(); ++i) {
    const Memory* memory = memoryStore_.get(i);
    if (!memory || !memoryMatchesFilters(*memory)) continue;
    if (workingMemories_.size() >= MAX_WORKING_MEMORIES) {
      workingMemories_.clear();
      workingOverflow_ = true;
      Serial.printf("[memory] working-set overflow filters=%u limit=%u\n",
                    static_cast<unsigned>(activeTags_.size()),
                    static_cast<unsigned>(MAX_WORKING_MEMORIES));
      return;
    }
    workingMemories_.push_back(static_cast<int>(i));
  }

  // The operator-facing memory list is always frequency ordered, regardless
  // of SD record order or the active tag filter. PREV/NEXT and the browser
  // therefore share the same deterministic low-to-high traversal.
  std::sort(workingMemories_.begin(), workingMemories_.end(),
            [this](int left, int right) {
              const Memory* a = memoryStore_.get(static_cast<size_t>(left));
              const Memory* b = memoryStore_.get(static_cast<size_t>(right));
              if (!a) return false;
              if (!b) return true;
              return a->frequencyHz < b->frequencyHz;
            });

  const int pages = max(1, (static_cast<int>(workingMemories_.size()) + 3) / 4);
  if (memoryPage_ >= pages) memoryPage_ = pages - 1;
  Serial.printf("[memory] working-set=%u filters=%u\n",
                static_cast<unsigned>(workingMemories_.size()),
                static_cast<unsigned>(activeTags_.size()));
}

void NbdUi::rebuildKnownTags() {
  knownTags_.clear();
  for (size_t i = 0; i < memoryStore_.count(); ++i) {
    const Memory* memory = memoryStore_.get(i);
    if (!memory) continue;
    String source = memory->tags;
    source.replace(',', ' ');
    source.replace(';', ' ');
    int start = 0;
    while (start < static_cast<int>(source.length())) {
      while (start < static_cast<int>(source.length()) && source[start] == ' ') ++start;
      if (start >= static_cast<int>(source.length())) break;
      int end = source.indexOf(' ', start);
      if (end < 0) end = source.length();
      String token = source.substring(start, end);
      token.trim();
      if (token.startsWith("#")) token.remove(0, 1);
      token.toUpperCase();
      if (token.length()) {
        bool exists = false;
        for (const String& known : knownTags_) {
          if (known == token) { exists = true; break; }
        }
        if (!exists) knownTags_.push_back(token);
      }
      start = end + 1;
    }
  }

  // Natural tag order: tags beginning with a number are grouped first and
  // sorted by that leading number (20M before 60M), then all other tags sort
  // alphabetically. This keeps band tags together at the front of the picker.
  std::sort(knownTags_.begin(), knownTags_.end(), [](const String& a, const String& b) {
    auto leadingNumber = [](const String& value, long& number) -> bool {
      int i = 0;
      while (i < static_cast<int>(value.length()) && value[i] >= '0' && value[i] <= '9') ++i;
      if (i == 0) return false;
      number = value.substring(0, i).toInt();
      return true;
    };

    long an = 0, bn = 0;
    const bool aNumeric = leadingNumber(a, an);
    const bool bNumeric = leadingNumber(b, bn);
    if (aNumeric != bNumeric) return aNumeric;
    if (aNumeric && an != bn) return an < bn;
    return a.compareTo(b) < 0;
  });
}

bool NbdUi::filterTagActive(const String& tag) const {
  for (const String& active : activeTags_) if (active == tag) return true;
  return false;
}

void NbdUi::toggleFilterTag(const String& tag) {
  for (size_t i = 0; i < activeTags_.size(); ++i) {
    if (activeTags_[i] == tag) {
      activeTags_.erase(activeTags_.begin() + i);
      return;
    }
  }
  activeTags_.push_back(tag);
}

int NbdUi::buildTagPageLayout(int wantedPage, std::vector<TagChip>& chips) {
  chips.clear();

  static constexpr int16_t LEFT = 8;
  static constexpr int16_t RIGHT = 232;
  static constexpr int16_t TOP = 76;
  static constexpr int16_t BOTTOM = 286;
  static constexpr int16_t CHIP_H = 28;
  static constexpr int16_t GAP_X = 6;
  static constexpr int16_t GAP_Y = 6;

  int page = 0;
  int16_t x = LEFT;
  int16_t y = TOP;
  tft_.setTextFont(theme_.fonts.button);

  for (int i = 0; i < static_cast<int>(knownTags_.size()); ++i) {
    String label = String("#") + knownTags_[i];
    int16_t width = static_cast<int16_t>(tft_.textWidth(label) + 16);
    if (width < 42) width = 42;
    if (width > RIGHT - LEFT) width = RIGHT - LEFT;

    if (x + width > RIGHT) {
      x = LEFT;
      y += CHIP_H + GAP_Y;
    }
    if (y + CHIP_H > BOTTOM) {
      ++page;
      x = LEFT;
      y = TOP;
    }

    if (page == wantedPage) {
      TagChip chip;
      chip.index = i;
      chip.rect = Rect{x, y, width, CHIP_H};
      chips.push_back(chip);
    }
    x += width + GAP_X;
  }

  const int pages = max(1, page + 1);
  if (tagPage_ >= pages) tagPage_ = pages - 1;
  return pages;
}

int NbdUi::tagAt(int16_t x, int16_t y) {
  std::vector<TagChip> chips;
  buildTagPageLayout(tagPage_, chips);
  for (const TagChip& chip : chips) {
    if (chip.rect.contains(x, y)) return chip.index;
  }
  return -1;
}

int NbdUi::workingPositionForDbIndex(int dbIndex) const {
  for (size_t i = 0; i < workingMemories_.size(); ++i) {
    if (workingMemories_[i] == dbIndex) return static_cast<int>(i);
  }
  return -1;
}

void NbdUi::startScan(int direction) {
  if (direction == 0) return;

  if (workingSource_ == WorkingSource::Pota) {
    if (potaSource_.overflow() || potaSource_.spots().empty()) return;
  } else if (workingSource_ == WorkingSource::Sota) {
    if (sotaSource_.overflow() || sotaSource_.spots().empty()) return;
  } else {
    if (workingOverflow_ || workingMemories_.empty()) return;
  }

  scanDirection_ = direction > 0 ? 1 : -1;
  if (!stepWorkingMemoryForScan(scanDirection_)) {
    scanDirection_ = 0;
    Serial.println("[scan] START ignored: no scan-eligible entries");
    return;
  }
  scanActive_ = true;
  scanNextAt_ = millis() + static_cast<uint32_t>(scanDwellMs_);

  Serial.printf("[scan] START %s source=%s dwell=%lums\n",
                scanDirection_ > 0 ? "NEXT" : "PREV",
                workingSourceName().c_str(),
                static_cast<unsigned long>(scanDwellMs_));

  if (screen_ == Screen::Operate) drawOperateSourceStatus();
}

void NbdUi::stopScan() {
  if (!scanActive_) return;
  scanActive_ = false;
  scanDirection_ = 0;
  scanNextAt_ = 0;
  Serial.println("[scan] STOP");
  if (screen_ == Screen::Operate) drawOperateSourceStatus();
}

void NbdUi::stepWorkingMemory(int direction) {
  if (workingSource_ == WorkingSource::Pota) {
    stepPotaSpot(direction);
    return;
  }
  if (workingSource_ == WorkingSource::Sota) {
    stepSotaSpot(direction);
    return;
  }
  if (workingOverflow_ || workingMemories_.empty()) return;
  int pos = workingPositionForDbIndex(state_.activeMemory >= 0 ? state_.activeMemory : state_.memoryCursor);
  if (pos < 0) pos = direction > 0 ? -1 : 0;
  const int count = static_cast<int>(workingMemories_.size());
  pos = (pos + direction + count) % count;
  loadMemory(workingMemories_[pos]);
}

bool NbdUi::stepWorkingMemoryForScan(int direction) {
  if (workingSource_ == WorkingSource::Pota) {
    stepPotaSpot(direction);
    return true;
  }
  if (workingSource_ == WorkingSource::Sota) {
    stepSotaSpot(direction);
    return true;
  }
  if (workingOverflow_ || workingMemories_.empty()) return false;

  int pos = workingPositionForDbIndex(state_.activeMemory >= 0 ? state_.activeMemory : state_.memoryCursor);
  if (pos < 0) pos = direction > 0 ? -1 : 0;
  const int count = static_cast<int>(workingMemories_.size());
  for (int checked = 0; checked < count; ++checked) {
    pos = (pos + direction + count) % count;
    const int dbIndex = workingMemories_[pos];
    if (dbIndex < 0) continue;
    const Memory* memory = memoryStore_.get(static_cast<size_t>(dbIndex));
    if (!memory || memory->skip) continue;
    loadMemory(dbIndex);
    return true;
  }
  return false;
}

void NbdUi::openMemoryEditorForCurrent() {
  const int existing = memoryStore_.findByFrequency(state_.frequencyHz);
  if (existing >= 0) {
    openMemoryEditor(existing);
    return;
  }

  editMemory_ = Memory{};
  editMemory_.frequencyHz = state_.frequencyHz;
  editMemory_.mode = state_.mode;
  if (activePotaIndex_ >= 0 && activePotaIndex_ < static_cast<int>(potaSource_.spots().size())) {
    const PotaSpot& p = potaSource_.spots()[activePotaIndex_];
    String label = String(p.activator) + " " + p.reference;
    strlcpy(editMemory_.name, label.c_str(), sizeof(editMemory_.name));
    strlcpy(editMemory_.tags, p.tags, sizeof(editMemory_.tags));
    strlcpy(editMemory_.notes, p.notes, sizeof(editMemory_.notes));
  } else if (activeSotaIndex_ >= 0 && activeSotaIndex_ < static_cast<int>(sotaSource_.spots().size())) {
    const SotaSpot& p = sotaSource_.spots()[activeSotaIndex_];
    String label = String(p.activator) + " " + p.reference;
    strlcpy(editMemory_.name, label.c_str(), sizeof(editMemory_.name));
    strlcpy(editMemory_.tags, p.tags, sizeof(editMemory_.tags));
    strlcpy(editMemory_.notes, p.notes, sizeof(editMemory_.notes));
  } else {
    strlcpy(editMemory_.name, "NEW MEMORY", sizeof(editMemory_.name));
  }
  editMemoryIndex_ = -1;
  editMemoryIsNew_ = true;
  detailReturn_ = Screen::Operate;
  go(Screen::MemoryEdit);
}

void NbdUi::openMemoryEditor(int dbIndex) {
  const Memory* memory = memoryStore_.get(static_cast<size_t>(dbIndex));
  if (!memory) return;
  editMemory_ = *memory;
  editMemoryIndex_ = dbIndex;
  editMemoryIsNew_ = false;
  if (screen_ == Screen::Memories) detailReturn_ = Screen::Memories;
  else if (screen_ != Screen::MemoryDetail) detailReturn_ = Screen::Operate;
  go(Screen::MemoryEdit);
}


void NbdUi::commitMemoryTextEntry() {
  if (memoryTextField_ == MemoryTextField::Name) {
    strlcpy(editMemory_.name, memoryTextEntry_.c_str(), sizeof(editMemory_.name));
    Serial.printf("[memory-edit] name=\"%s\"\n", editMemory_.name);
  } else {
    strlcpy(editMemory_.tags, memoryTextEntry_.c_str(), sizeof(editMemory_.tags));
    Serial.printf("[memory-edit] tags=\"%s\"\n", editMemory_.tags);
  }
}

void NbdUi::saveMemoryEditor() {
  bool ok = false;
  if (editMemoryIsNew_) ok = memoryStore_.append(editMemory_);
  else if (editMemoryIndex_ >= 0) ok = memoryStore_.update(static_cast<size_t>(editMemoryIndex_), editMemory_);

  if (!ok) {
    Serial.printf("[memory] save failed freq=%lu duplicate-or-storage-error\n",
                  static_cast<unsigned long>(editMemory_.frequencyHz));
    return;
  }

  editMemoryIndex_ = memoryStore_.findByFrequency(editMemory_.frequencyHz);
  editMemoryIsNew_ = false;
  rebuildKnownTags();
  rebuildWorkingMemories();
  Serial.printf("[memory] saved freq=%lu index=%d name=\"%s\" tags=\"%s\" mode=%s\n",
                static_cast<unsigned long>(editMemory_.frequencyHz), editMemoryIndex_,
                editMemory_.name, editMemory_.tags, modeLabel(editMemory_.mode));
  go(detailReturn_);
}

void NbdUi::deleteMemoryEditor() {
  if (editMemoryIsNew_) {
    go(detailReturn_);
    return;
  }
  if (editMemoryIndex_ < 0) return;
  const int deleting = editMemoryIndex_;
  if (!memoryStore_.erase(static_cast<size_t>(deleting))) return;
  if (state_.activeMemory == deleting) state_.activeMemory = -1;
  else if (state_.activeMemory > deleting) --state_.activeMemory;
  if (state_.memoryCursor > deleting) --state_.memoryCursor;
  rebuildKnownTags();
  rebuildWorkingMemories();
  go(detailReturn_);
}

void NbdUi::cycleEditMode() {
  static const G106Mode modes[6] = {
    G106Mode::LSB, G106Mode::LSB_D, G106Mode::USB,
    G106Mode::USB_D, G106Mode::CW, G106Mode::AM
  };
  int index = 0;
  for (int i = 0; i < 6; ++i) if (modes[i] == editMemory_.mode) { index = i; break; }
  editMemory_.mode = modes[(index + 1) % 6];
}

void NbdUi::draw() {
#if defined(NBD_HEADLESS_S3)
  return;
#else
  switch (screen_) {
    case Screen::Operate:      drawOperate(); break;
    case Screen::Frequency:    drawFrequency(); break;
    case Screen::Memories:     drawMemories(); break;
    case Screen::MemoryDetail: drawMemoryDetail(); break;
    case Screen::MemoryEdit:   drawMemoryEdit(); break;
    case Screen::MemoryTextEdit: drawMemoryTextEdit(); break;
    case Screen::TagFilter:    drawTagFilter(); break;
    case Screen::Mode:         drawMode(); break;
    case Screen::Audio:        drawAudio(); break;
    case Screen::Brightness:   drawBrightness(); break;
    case Screen::Settings:     drawSettings(); break;
    case Screen::G106Connection: drawG106Connection(); break;
    case Screen::WiFiSettings: drawWiFiSettings(); break;
    case Screen::WiFiScan:     drawWiFiScan(); break;
    case Screen::WiFiPassword: drawWiFiPassword(); break;
    case Screen::WebInterface: drawWebInterface(); break;
    case Screen::Sources:      drawSources(); break;
    case Screen::PotaSource:   drawPotaSource(); break;
    case Screen::PotaSpots:    drawPotaSpots(); break;
    case Screen::SotaSource:   drawSotaSource(); break;
    case Screen::SotaSpots:    drawSotaSpots(); break;
    case Screen::About:        drawAbout(); break;
    case Screen::Placeholder:  drawPlaceholder(); break;
    case Screen::TouchCalibration: drawTouchCalibration(); break;
  }
  if (noticeModalVisible_) drawNoticeModal();
#endif
}

void NbdUi::clear() {
  tft_.fillScreen(theme_.colors.background);
}

void NbdUi::text(const String& s, int16_t x, int16_t y, uint8_t font, uint16_t color, uint8_t datum) {
  tft_.setTextDatum(datum);
  tft_.setTextFont(font);
  tft_.setTextColor(color, theme_.colors.background);
  tft_.drawString(s, x, y);
}

void NbdUi::frequencyText(const String& s, int16_t x, int16_t y, uint16_t color, uint8_t datum) {
  tft_.setTextDatum(datum);
  tft_.setTextColor(color, theme_.colors.background);
  tft_.setFreeFont(&FreeMonoBold18pt7b);
  tft_.drawString(s, x, y);
  tft_.setFreeFont(nullptr);
  tft_.setTextFont(1);
}

void NbdUi::drawFrequencyGlyph(char c, int16_t x, int16_t y, uint16_t color, uint16_t bg) {
  FrequencyGlyph g = frequencyGlyph(c);
  if (!g.bitmap || g.width == 0 || g.height == 0) return;

  for (uint8_t row = 0; row < g.height; ++row) {
    for (uint8_t col = 0; col < g.width; ++col) {
      uint8_t packed = pgm_read_byte(g.bitmap + row * g.bytesPerRow + (col / 8));
      bool on = (packed & (0x80 >> (col % 8))) != 0;
      if (on) tft_.drawPixel(x + col, y + row, color);
      else if (bg != theme_.colors.background) tft_.drawPixel(x + col, y + row, bg);
    }
  }
}

void NbdUi::drawFrequencySpinner(uint32_t hz) {
  String s = formatHzFixed(hz);

  int16_t cursorX = SPINNER_BANK_LEFT;
  int wheelIndex = 0;

  for (int i = 0; i < s.length(); ++i) {
    const char ch = s[i];

    if (ch >= '0' && ch <= '9' && wheelIndex < 8) {
      const FrequencyWheel& wheel = frequencyWheels_[wheelIndex];
      wheel.draw(tft_, theme_, ch,
                 wheel.digitIndex() == spinnerFlashDigit_,
                 theme_.colors.primaryDim);
      ++wheelIndex;
      cursorX += SPINNER_DIGIT_ADVANCE;
    } else {
      // Separators are visual only; every actual tuning column is a wheel.
      FrequencyGlyph g = frequencyGlyph('.');
      int16_t gx = cursorX + (SPINNER_SEPARATOR_ADVANCE - g.width) / 2;
      int16_t gy = SPINNER_GLYPH_TOP + (30 - g.height) / 2;
      drawFrequencyGlyph('.', gx, gy, theme_.colors.primary, theme_.colors.background);
      cursorX += SPINNER_SEPARATOR_ADVANCE;
    }
  }
}

void NbdUi::drawModeStrip() {
  const bool g90 = g106_.radioProfile() == RadioModel::G90;
  const G106Mode* modes = g90 ? G90_MODES : G106_MODES;
  const int16_t* widths = g90 ? G90_MODE_WIDTHS : G106_MODE_WIDTHS;
  const int count = g90 ? 8 : 6;
  int16_t x = 0;
  for (int i = 0; i < count; ++i) {
    const int16_t w = widths[i];
    const bool active = state_.mode == modes[i];
    const uint16_t border = active ? theme_.colors.primary : theme_.colors.primaryDim;
    const uint16_t bg = active ? theme_.colors.selection : theme_.colors.background;
    const uint16_t fg = active ? theme_.colors.inverseText : theme_.colors.primary;
    tft_.drawRoundRect(x, MODE_STRIP_Y, w, MODE_STRIP_H, 4, border);
    if (active) tft_.fillRoundRect(x + 1, MODE_STRIP_Y + 1, w - 2, MODE_STRIP_H - 2, 3, bg);
    tft_.setTextDatum(MC_DATUM);
    tft_.setTextFont(2);
    tft_.setTextColor(fg, bg);
    tft_.drawString(modeCompactLabel(modes[i]), x + w / 2, MODE_STRIP_Y + MODE_STRIP_H / 2);
    x += w + MODE_STRIP_GAP;
  }
}

bool NbdUi::handleModeStripTap(int16_t x, int16_t y) {
  if (y < MODE_STRIP_Y || y >= MODE_STRIP_Y + MODE_STRIP_H) return false;
  const bool g90 = g106_.radioProfile() == RadioModel::G90;
  const G106Mode* modes = g90 ? G90_MODES : G106_MODES;
  const int16_t* widths = g90 ? G90_MODE_WIDTHS : G106_MODE_WIDTHS;
  const int count = g90 ? 8 : 6;
  int16_t cursor = 0;
  for (int i = 0; i < count; ++i) {
    const int16_t w = widths[i];
    if (x >= cursor && x < cursor + w) {
      const bool hadListContext = state_.activeMemory >= 0 || activePotaIndex_ >= 0 || activeSotaIndex_ >= 0;
      setDisplayedMode(modes[i], true);
      g106_.setMode(state_.mode);
      Serial.printf("[mode-ui] %s -> VFO %c\n",
                    modeLabel(state_.mode), state_.activeVfo == 0 ? 'A' : 'B');
      refreshOperateDynamic(false, true, hadListContext);
      return true;
    }
    cursor += w + MODE_STRIP_GAP;
  }
  return false;
}

bool NbdUi::handleFrequencySpinnerTap(int16_t x, int16_t y) {
  for (const FrequencyWheel& wheel : frequencyWheels_) {
    const int8_t direction = wheel.hitDirection(x, y);
    if (direction != 0) {
      nudgeFrequencyDigit(wheel.digitIndex(), direction);
      return true;
    }
  }
  return false;
}

void NbdUi::nudgeFrequencyDigit(int digitIndex, int direction) {
  if (digitIndex < 0 || digitIndex >= 8 || direction == 0) return;

  const FrequencyWheel& wheel = frequencyWheels_[digitIndex];
  uint32_t step = wheel.stepHz();
  uint32_t before = state_.frequencyHz;
  uint32_t after = before;

  if (direction > 0) {
    if (UINT32_MAX - before >= step) after = before + step;
  } else {
    after = (before >= step) ? before - step : 0;
  }

  const bool hadListContext =
    state_.activeMemory >= 0 || activePotaIndex_ >= 0 || activeSotaIndex_ >= 0;
  setDisplayedFrequency(after, true);

  // Immediate UI preview; confirmed radio reply later becomes authoritative.
  g106_.setFrequency(after);

  spinnerFlashDigit_ = digitIndex;
  spinnerFlashDirection_ = direction;
  spinnerFlashUntil_ = millis() + 130;

  Serial.printf("[tune-ui] digit=%d step=%lu dir=%+d %lu -> %lu Hz\n",
                digitIndex,
                static_cast<unsigned long>(step),
                direction,
                static_cast<unsigned long>(before),
                static_cast<unsigned long>(after));

  refreshOperateDynamic(true, false, hadListContext);
}

void NbdUi::header(const char* title, bool back) {
  if (back) backButton();
  text(title, W / 2, 16, theme_.fonts.title, theme_.colors.primary, MC_DATUM);
  separator(32);
}

void NbdUi::backButton() {
  // These header controls dismiss the current submenu or panel rather than
  // representing browser-style history navigation.
  button(Rect{4, 3, 36, 26}, "X", false);
}

void NbdUi::drawWaiting(const String& detail) {
  const int16_t x = 24;
  const int16_t y = 116;
  const int16_t w = W - 48;
  const int16_t h = 88;

  tft_.fillRect(x, y, w, h, theme_.colors.background);
  tft_.drawRect(x, y, w, h, theme_.colors.primary);
  tft_.drawRect(x + 2, y + 2, w - 4, h - 4, theme_.colors.primaryDim);

  text("PLEASE WAIT", W / 2, y + 25,
       theme_.fonts.heading, theme_.colors.primary, MC_DATUM);
  text(detail, W / 2, y + 57,
       theme_.fonts.small, theme_.colors.textDim, MC_DATUM);

  // TFT writes are synchronous, but yield briefly so the operator actually
  // sees the overlay before a blocking Wi-Fi/TLS operation begins.
  delay(20);
}

void NbdUi::showPotaFailureModal(bool retainedCache) {
  noticeModalTitle_ = "POTA REFRESH FAILED";
  noticeModalLine1_ = "Snapshot could not be refreshed";
  noticeModalLine2_ = retainedCache ? "Last good snapshot retained" : "No snapshot was loaded";
  noticeModalVisible_ = true;
  drawNoticeModal();
}

void NbdUi::drawNoticeModal() {
  const int16_t x = 12;
  const int16_t y = 78;
  const int16_t w = W - 24;
  const int16_t h = 166;

  tft_.fillRect(x, y, w, h, theme_.colors.background);
  tft_.drawRect(x, y, w, h, theme_.colors.error);
  tft_.drawRect(x + 2, y + 2, w - 4, h - 4, theme_.colors.error);

  text(noticeModalTitle_, W / 2, y + 27,
       theme_.fonts.heading, theme_.colors.error, MC_DATUM);
  text(noticeModalLine1_, W / 2, y + 68,
       theme_.fonts.small, theme_.colors.primary, MC_DATUM);
  text(noticeModalLine2_, W / 2, y + 88,
       theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
  button(Rect{54, static_cast<int16_t>(y + 119), 132, 34}, "DISMISS", true, true);
}

void NbdUi::separator(int16_t y) {
  tft_.drawFastHLine(0, y, W, theme_.colors.primaryDim);
}

void NbdUi::button(const Rect& r, const char* label, bool filled, bool error) {
  uint16_t accent = error ? theme_.colors.error : theme_.colors.primary;
  uint16_t bg = filled ? (error ? theme_.colors.error : theme_.colors.selection) : theme_.colors.background;
  uint16_t fg = filled ? theme_.colors.inverseText : accent;

  if (filled) {
    tft_.fillRoundRect(r.x, r.y, r.w, r.h, theme_.metrics.cornerRadius, bg);
  } else {
    tft_.drawRoundRect(r.x, r.y, r.w, r.h, theme_.metrics.cornerRadius, accent);
    if (theme_.metrics.borderWidth > 1) {
      tft_.drawRoundRect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, max(1, theme_.metrics.cornerRadius - 1), accent);
    }
  }

  tft_.setTextDatum(MC_DATUM);
  tft_.setTextFont(theme_.fonts.button);
  tft_.setTextColor(fg, bg);
  tft_.drawString(label, r.x + r.w / 2, r.y + r.h / 2);
}

void NbdUi::row(const Rect& r, const char* label, const char* value) {
  tft_.drawFastHLine(r.x, r.y + r.h - 1, r.w, theme_.colors.primaryDim);
  text(label, r.x + 8, r.y + r.h / 2, theme_.fonts.body, theme_.colors.primary, ML_DATUM);
  if (value) {
    text(value, r.x + r.w - 8, r.y + r.h / 2, theme_.fonts.small, theme_.colors.textDim, MR_DATUM);
  }
}

String NbdUi::formatHz(uint32_t hz) const {
  String s = String(hz);
  for (int i = s.length() - 3; i > 0; i -= 3) {
    s = s.substring(0, i) + "." + s.substring(i);
  }
  return s;
}

String NbdUi::formatHzFixed(uint32_t hz) const {
  // G106 HF coverage fits within two MHz digits. Keep the readout physically
  // fixed as 00.000.000 so the thumbwheel columns never move.
  hz = min<uint32_t>(hz, 99999999UL);

  char buf[11];
  uint32_t mhz = hz / 1000000UL;
  uint32_t khz = (hz / 1000UL) % 1000UL;
  uint32_t rem = hz % 1000UL;

  snprintf(buf, sizeof(buf), "%02lu.%03lu.%03lu",
           static_cast<unsigned long>(mhz),
           static_cast<unsigned long>(khz),
           static_cast<unsigned long>(rem));
  return String(buf);
}

String NbdUi::formatEntry() const {
  // Opening the keypad previews the current frequency, but the first key starts
  // a fresh entry. This keeps SET-without-edit harmless while avoiding append.
  if (!freqEntryStarted_) return formatHzFixed(state_.frequencyHz);
  if (freqEntry_.length() == 0) return "__.___.___";

  // Explicit separators are displayed exactly as entered. Examples:
  //   7.074       -> 7.074 MHz
  //   7.074.000   -> 7.074 MHz
  if (freqEntry_.indexOf('.') >= 0) return freqEntry_;

  // Undelimited entry is positional from the 10 MHz decade. Right-side
  // positions not entered yet are shown as underscores and become zero on SET.
  // Example: 07074 -> 07.074.___ -> 7,074,000 Hz.
  String padded = freqEntry_;
  if (padded.length() > 8) padded.remove(8);
  while (padded.length() < 8) padded += '_';
  return padded.substring(0, 2) + "." +
         padded.substring(2, 5) + "." +
         padded.substring(5, 8);
}

uint32_t NbdUi::parseEntryHz() const {
  if (!freqEntryStarted_) return state_.frequencyHz;
  if (freqEntry_.length() == 0) return 0;

  const int firstDot = freqEntry_.indexOf('.');
  if (firstDot >= 0) {
    const int secondDot = freqEntry_.indexOf('.', firstDot + 1);
    if (freqEntry_.indexOf('.', secondDot >= 0 ? secondDot + 1 : firstDot + 1) >= 0) return 0;

    String mhzPart = freqEntry_.substring(0, firstDot);
    String khzPart = secondDot >= 0
                       ? freqEntry_.substring(firstDot + 1, secondDot)
                       : freqEntry_.substring(firstDot + 1);
    String hzPart = secondDot >= 0 ? freqEntry_.substring(secondDot + 1) : String("");

    if (mhzPart.length() == 0 || mhzPart.length() > 2 ||
        khzPart.length() > 3 || hzPart.length() > 3) return 0;

    // Decimal/grouped notation is interpreted as MHz.kHz.Hz. Partial 3-digit
    // groups are right-padded, so 7.07 means 7.070 MHz.
    while (khzPart.length() < 3) khzPart += '0';
    while (hzPart.length() < 3) hzPart += '0';

    const uint32_t mhz = static_cast<uint32_t>(strtoul(mhzPart.c_str(), nullptr, 10));
    const uint32_t khz = khzPart.length() ? static_cast<uint32_t>(strtoul(khzPart.c_str(), nullptr, 10)) : 0;
    const uint32_t hz = hzPart.length() ? static_cast<uint32_t>(strtoul(hzPart.c_str(), nullptr, 10)) : 0;
    return mhz * 1000000UL + khz * 1000UL + hz;
  }

  // No decimal/group separators: fill 00.000.000 from the left starting at
  // the 10 MHz decade, then assume zero for all unentered lower decades.
  if (freqEntry_.length() > 8) return 0;
  String digits = freqEntry_;
  while (digits.length() < 8) digits += '0';
  return static_cast<uint32_t>(strtoul(digits.c_str(), nullptr, 10));
}

void NbdUi::invalidateOperateCache() {
  operateCacheValid_ = false;
  operateSpinnerFlashDrawn_ = -1;
}

void NbdUi::drawOperateFrequency(bool force) {
  if (screen_ != Screen::Operate) return;

  const String current = formatHzFixed(state_.frequencyHz);

  if (force || !operateCacheValid_) {
    tft_.fillRect(OPERATE_FREQ.x, OPERATE_FREQ.y,
                  OPERATE_FREQ.w, OPERATE_FREQ.h,
                  theme_.colors.background);
    drawFrequencySpinner(state_.frequencyHz);
  } else {
    const String previous = formatHzFixed(operateFrequencyDrawn_);
    int wheelIndex = 0;

    for (int i = 0; i < current.length() && wheelIndex < 8; ++i) {
      const char nowDigit = current[i];
      if (nowDigit < '0' || nowDigit > '9') continue;

      char oldDigit = nowDigit;
      if (i < previous.length() && previous[i] >= '0' && previous[i] <= '9') {
        oldDigit = previous[i];
      }

      const bool changed = oldDigit != nowDigit;
      const bool flashChanged =
        wheelIndex == spinnerFlashDigit_ || wheelIndex == operateSpinnerFlashDrawn_;

      if (changed || flashChanged) {
        const FrequencyWheel& wheel = frequencyWheels_[wheelIndex];
        tft_.fillRect(wheel.x(), OPERATE_FREQ.y, 26, OPERATE_FREQ.h,
                      theme_.colors.background);
        wheel.draw(tft_, theme_, nowDigit,
                   wheelIndex == spinnerFlashDigit_,
                   theme_.colors.primaryDim);
      }

      ++wheelIndex;
    }
  }

  operateFrequencyDrawn_ = state_.frequencyHz;
  operateSpinnerFlashDrawn_ = spinnerFlashDigit_;
  operateCacheValid_ = true;
}

void NbdUi::drawOperateMode(bool force) {
  if (screen_ != Screen::Operate) return;
  if (!force && operateCacheValid_ && operateModeDrawn_ == state_.mode) return;

  tft_.fillRect(OPERATE_MODE.x, OPERATE_MODE.y,
                OPERATE_MODE.w, OPERATE_MODE.h,
                theme_.colors.background);
  drawModeStrip();
  operateModeDrawn_ = state_.mode;
  operateCacheValid_ = true;
}

void NbdUi::drawOperateSourceStatus() {
  if (screen_ != Screen::Operate) return;

  tft_.fillRect(78, 0, W - 78, 28, theme_.colors.background);

  int listCount = 0;
  const int listPos = workingPosition();
  if (workingSource_ == WorkingSource::Pota) {
    if (!potaSource_.overflow()) listCount = static_cast<int>(potaSource_.spots().size());
  } else if (workingSource_ == WorkingSource::Sota) {
    if (!sotaSource_.overflow()) listCount = static_cast<int>(sotaSource_.spots().size());
  } else if (!workingOverflow_) {
    listCount = static_cast<int>(workingMemories_.size());
  }

  String listStatus = listCount > 0
    ? String(listPos >= 0 ? listPos + 1 : 0) + "/" + String(listCount)
    : String("0/0");

  if (scanActive_) {
    listStatus = String(scanDirection_ > 0 ? ">> " : "<< ") + listStatus;
  }

  String sourceLabel;
  if (workingSource_ == WorkingSource::Pota) sourceLabel = "POTA";
  else if (workingSource_ == WorkingSource::Sota) sourceLabel = "SOTA";
  else sourceLabel = "SD CARD";

  text(sourceLabel + "  " + listStatus, W - 8, 14,
       theme_.fonts.small, theme_.colors.primary, MR_DATUM);
}

void NbdUi::drawOperateIdentityAndNav() {
  if (screen_ != Screen::Operate) return;

  tft_.fillRect(0, 138, W, 101, theme_.colors.background);
  separator(138);

  if (activePotaIndex_ >= 0 && activePotaIndex_ < static_cast<int>(potaSource_.spots().size())) {
    const PotaSpot& p = potaSource_.spots()[activePotaIndex_];
    text(String(p.activator) + " @ " + p.reference, 10, 151,
         theme_.fonts.body, theme_.colors.primary, ML_DATUM);
    text(p.tags, 10, 174, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);
  } else if (activeSotaIndex_ >= 0 && activeSotaIndex_ < static_cast<int>(sotaSource_.spots().size())) {
    const SotaSpot& p = sotaSource_.spots()[activeSotaIndex_];
    text(String(p.activator) + " @ " + p.reference, 10, 151,
         theme_.fonts.body, theme_.colors.primary, ML_DATUM);
    text(p.tags, 10, 174, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);
  } else if (state_.activeMemory >= 0 && state_.activeMemory < memoryStore_.count()) {
    const Memory* memory = memoryStore_.get(static_cast<size_t>(state_.activeMemory));
    if (memory) {
      text(memory->name, 10, 151, theme_.fonts.body, theme_.colors.primary, ML_DATUM);
      text(memory->tags, 10, 174, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);
      if (memory->favorite) {
        text("*", W - 18, 160, theme_.fonts.heading, theme_.colors.primary, MC_DATUM);
      }
    }
  } else {
    const String vfoLabel = String("VFO ") + (state_.activeVfo == 0 ? "A" : "B");
    text(vfoLabel, 10, 151, theme_.fonts.body, theme_.colors.primary, ML_DATUM);
    text("Working frequency", 10, 174, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);
  }

  button(OPERATE_PREV, "<", false);
  button(OPERATE_VFO,
         state_.activeVfo == 0 ? "VFO A" : "VFO B",
         state_.activeMemory < 0 && activePotaIndex_ < 0 && activeSotaIndex_ < 0);
  button(OPERATE_NEXT, ">", false);
}

void NbdUi::refreshOperateDynamic(bool frequency, bool mode, bool context) {
#if defined(NBD_HEADLESS_S3)
  (void)frequency;
  (void)mode;
  (void)context;
  return;
#else
  if (screen_ != Screen::Operate) return;
  if (context) {
    drawOperateSourceStatus();
    drawOperateIdentityAndNav();
  }
  if (frequency) drawOperateFrequency(false);
  if (mode) drawOperateMode(false);
#endif
}

void NbdUi::drawOperate() {
  clear();
  invalidateOperateCache();

  text("MemPuck", 8, 14, theme_.fonts.title, theme_.colors.primary, ML_DATUM);
  drawOperateSourceStatus();
  separator(28);

  drawOperateFrequency(true);
  drawOperateMode(true);
  drawOperateIdentityAndNav();

  button(OPERATE_MEM_BTN, "LIST", false);
  button(OPERATE_AUDIO_BTN, "KEY", false);
  button(OPERATE_SETTINGS_BTN, "CFG", false);
}

void NbdUi::drawFrequency() {
  clear();
  header("FREQUENCY");

  uint16_t entryColor = entryError_ ? theme_.colors.error : theme_.colors.primary;
  frequencyText(formatEntry(), W / 2, 65, entryColor, MC_DATUM);

  const char* keys[4][3] = {
    {"1","2","3"},
    {"4","5","6"},
    {"7","8","9"},
    {"<","0","."}
  };

  for (int r = 0; r < 4; ++r) {
    for (int c = 0; c < 3; ++c) {
      Rect key{static_cast<int16_t>(c * 80 + 2),
               static_cast<int16_t>(KEYPAD_TOP + r * KEY_H + 2),
               76, 44};
      button(key, keys[r][c], false);
    }
  }

  button(Rect{4, 288, 142, 28}, "CANCEL", false);
  button(Rect{150, 288, 86, 28}, "SET", true, entryError_);
}

int NbdUi::memoryRowAt(int16_t y) const {
  if (workingOverflow_ || y < MEM_TOP) return -1;
  const int row = (y - MEM_TOP) / MEM_ROW_H;
  if (row < 0 || row >= 4) return -1;
  const int pos = memoryPage_ * 4 + row;
  if (pos < 0 || pos >= static_cast<int>(workingMemories_.size())) return -1;
  return workingMemories_[pos];
}

void NbdUi::drawMemories() {
  clear();
  backButton();
  text("SD CARD", 48, 16, theme_.fonts.title, theme_.colors.primary, ML_DATUM);
  button(Rect{162, 3, 74, 26}, "SOURCE", false);
  separator(32);

  button(Rect{6, 38, 48, 26}, "ALL", activeTags_.empty());
  button(Rect{60, 38, 38, 26}, "<", false);
  button(Rect{104, 38, 72, 26}, activeTags_.empty() ? "TAGS" : "FILTER", !activeTags_.empty());
  button(Rect{182, 38, 52, 26}, ">", false);

  if (workingOverflow_) {
    text("MEM LIMIT REACHED", W / 2, 132, theme_.fonts.heading, theme_.colors.error, MC_DATUM);
    text("APPLY TAGS", W / 2, 164, theme_.fonts.heading, theme_.colors.error, MC_DATUM);
    text(String("Limit: ") + static_cast<unsigned>(MAX_WORKING_MEMORIES) + " matches", W / 2, 202, theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
    return;
  }

  if (workingMemories_.empty()) {
    text("NO MEMORIES MATCH", W / 2, 150, theme_.fonts.body, theme_.colors.textDim, MC_DATUM);
    return;
  }

  const int start = memoryPage_ * 4;
  const int visibleCount = min(4, static_cast<int>(workingMemories_.size()) - start);
  for (int rowIndex = 0; rowIndex < visibleCount; ++rowIndex) {
    const int dbIndex = workingMemories_[start + rowIndex];
    const int y = MEM_TOP + rowIndex * MEM_ROW_H;
    const Memory* memory = memoryStore_.get(static_cast<size_t>(dbIndex));
    if (!memory) continue;
    const Memory& m = *memory;
    bool active = (state_.activeMemory == dbIndex);

    if (active) tft_.fillRect(0, y, W, MEM_ROW_H - 1, theme_.colors.selection);

    uint16_t primary = active ? theme_.colors.inverseText : theme_.colors.primary;
    uint16_t dim = active ? theme_.colors.inverseText : theme_.colors.textDim;
    uint16_t bg = active ? theme_.colors.selection : theme_.colors.background;

    tft_.setTextColor(primary, bg);
    tft_.setTextFont(theme_.fonts.body);
    tft_.setTextDatum(TL_DATUM);
    tft_.drawString(formatHz(m.frequencyHz), 8, y + 6);
    tft_.setTextDatum(TR_DATUM);
    tft_.drawString(modeLabel(m.mode), W - 8, y + 6);
    tft_.setTextDatum(TL_DATUM);
    tft_.drawString(m.name, 8, y + 27);
    tft_.setTextFont(theme_.fonts.small);
    tft_.setTextColor(dim, bg);
    tft_.drawString(m.tags, 8, y + 45);
    if (!active) tft_.drawFastHLine(0, y + MEM_ROW_H - 1, W, theme_.colors.primaryDim);
  }

  const int pages = max(1, (static_cast<int>(workingMemories_.size()) + 3) / 4);
  text(String(memoryPage_ + 1) + "/" + pages, W - 5, 316, theme_.fonts.small, theme_.colors.textDim, BR_DATUM);
}

void NbdUi::drawMemoryDetail() {
  clear();
  header("MEMORY DETAIL");

  const Memory* memory = memoryStore_.get(static_cast<size_t>(detailMemory_));
  if (!memory) {
    text("MEMORY NOT FOUND", W / 2, 150, theme_.fonts.body, theme_.colors.error, MC_DATUM);
    return;
  }
  const Memory& m = *memory;

  frequencyText(formatHz(m.frequencyHz), W / 2, 66,
                theme_.colors.primary, MC_DATUM);
  text(modeLabel(m.mode), W / 2, 105, theme_.fonts.body, theme_.colors.primary, MC_DATUM);

  text(m.name, 10, 132, theme_.fonts.heading, theme_.colors.primary, ML_DATUM);
  text(m.tags, 10, 160, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);

  text("NOTES", 10, 190, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);

  // Simple manual wrapping for the bootstrap screen.
  String notes = m.notes;
  int line = 0;
  while (notes.length() && line < 3) {
    int cut = min(30, static_cast<int>(notes.length()));
    if (cut < static_cast<int>(notes.length())) {
      int space = notes.lastIndexOf(' ', cut);
      if (space > 10) cut = space;
    }
    String part = notes.substring(0, cut);
    notes = notes.substring(cut);
    notes.trim();
    text(part, 10, 211 + line * 19, theme_.fonts.small, theme_.colors.primary, ML_DATUM);
    ++line;
  }

  button(Rect{4, 274, 112, 38}, "RECALL", true);
  button(Rect{124, 274, 112, 38}, "EDIT", false);
}

void NbdUi::drawMemoryEdit() {
  clear();
  header(editMemoryIsNew_ ? "NEW MEMORY" : "EDIT MEMORY");

  frequencyText(formatHz(editMemory_.frequencyHz), W / 2, 68, theme_.colors.primary, MC_DATUM);
  row(Rect{6, 112, 228, 42}, "NAME", editMemory_.name);
  row(Rect{6, 160, 228, 42}, "TAGS", editMemory_.tags[0] ? editMemory_.tags : "(none)");
  row(Rect{6, 208, 228, 42}, "MODE", modeLabel(editMemory_.mode));

  button(Rect{4, 274, 68, 42}, editMemoryIsNew_ ? "CANCEL" : "DELETE", false, !editMemoryIsNew_);
  button(Rect{82, 274, 72, 42}, "BACK", false);
  button(Rect{162, 274, 74, 42}, "SAVE", true);
}

void NbdUi::drawMemoryTextInputLine() {
  tft_.fillRect(0, 38, W, 39, theme_.colors.background);
  osk_.drawInputLine(tft_, theme_, memoryTextEntry_, memoryTextCursor_, 6, 55, W - 12, nullptr, textCursorVisible_);
  separator(78);
}

void NbdUi::drawMemoryTextEdit() {
  clear();
  header(memoryTextField_ == MemoryTextField::Name ? "EDIT NAME" : "EDIT TAGS");
  textCursorVisible_ = true;
  textCursorToggleAt_ = millis() + 500;
  drawMemoryTextInputLine();
  osk_.draw(tft_, theme_, memoryTextEntry_, "OK");
}

void NbdUi::drawTagFilter() {
  clear();
  header("TAG FILTER");

  std::vector<TagChip> chips;
  const int pages = buildTagPageLayout(tagPage_, chips);

  // AND/OR is a header-level control, opposite BACK.
  button(Rect{184, 3, 52, 26}, tagFilterOr_ ? "OR" : "AND", true);

  if (pages > 1) {
    button(Rect{6, 38, 52, 26}, "CLEAR", activeTags_.empty());
    button(Rect{62, 38, 32, 26}, "<", false);
    button(Rect{98, 38, 76, 26}, "APPLY", true);
    button(Rect{178, 38, 56, 26}, ">", false);
  } else {
    button(Rect{6, 38, 62, 26}, "CLEAR", activeTags_.empty());
    button(Rect{74, 38, 160, 26}, "APPLY", true);
  }

  for (const TagChip& chip : chips) {
    String label = String("#") + knownTags_[chip.index];
    button(chip.rect, label.c_str(), filterTagActive(knownTags_[chip.index]));
  }

  if (knownTags_.empty()) {
    text("NO TAGS YET", W / 2, 150, theme_.fonts.body, theme_.colors.textDim, MC_DATUM);
  }

  if (workingOverflow_) {
    text("MEM LIMIT REACHED - APPLY TAGS", W / 2, 302, theme_.fonts.small, theme_.colors.error, MC_DATUM);
  } else {
    text(String(static_cast<unsigned>(workingMemories_.size())) + " MATCH", W / 2, 302, theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
  }

  if (pages > 1) {
    text(String(tagPage_ + 1) + "/" + pages, W - 5, 316, theme_.fonts.small, theme_.colors.textDim, BR_DATUM);
  }
}

int NbdUi::modeAt(int16_t x, int16_t y) const {
  if (y < MODE_TOP) return -1;
  for (int r = 0; r < 3; ++r) {
    for (int c = 0; c < 2; ++c) {
      Rect rect{
        static_cast<int16_t>(9 + c * (MODE_W + MODE_GAP_X)),
        static_cast<int16_t>(MODE_TOP + r * (MODE_H + MODE_GAP_Y)),
        MODE_W,
        MODE_H
      };
      if (rect.contains(x, y)) return r * 2 + c;
    }
  }
  return -1;
}

void NbdUi::drawMode() {
  clear();
  header("MODE");

  const G106Mode modes[6] = {
    G106Mode::LSB, G106Mode::USB,
    G106Mode::LSB_D, G106Mode::USB_D,
    G106Mode::CW, G106Mode::AM
  };

  for (int r = 0; r < 3; ++r) {
    for (int c = 0; c < 2; ++c) {
      int idx = r * 2 + c;
      Rect rect{
        static_cast<int16_t>(9 + c * (MODE_W + MODE_GAP_X)),
        static_cast<int16_t>(MODE_TOP + r * (MODE_H + MODE_GAP_Y)),
        MODE_W,
        MODE_H
      };
      button(rect, modeLabel(modes[idx]), state_.mode == modes[idx]);
    }
  }
}

void NbdUi::drawAudio() {
  clear();
  header("AUDIO / RF");

  text("AF GAIN", 12, 50, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);
  button(Rect{8, 64, 44, 42}, "-", false);
  text(String(state_.volume), W / 2, 85, theme_.fonts.heading, theme_.colors.primary, MC_DATUM);
  button(Rect{188, 64, 44, 42}, "+", false);

  button(Rect{50, 120, 140, 38}, state_.muted ? "MUTED" : "MUTE", state_.muted);

  text("RX FRONT END", 12, 174, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);
  button(Rect{8, 184, 68, 40}, "ATT", state_.rxFrontEnd == RxFrontEnd::ATT);
  button(Rect{86, 184, 68, 40}, "NONE", state_.rxFrontEnd == RxFrontEnd::NONE);
  button(Rect{164, 184, 68, 40}, "PRE", state_.rxFrontEnd == RxFrontEnd::PRE);

  button(Rect{10, 250, 220, 44}, "DONE", true);
}


void NbdUi::beginWiFi() {
  Preferences prefs;
  if (prefs.begin("nbd-wifi", true)) {
    wifiSavedSsid_ = prefs.getString("ssid", "");
    wifiSavedPassword_ = prefs.getString("pass", "");
    prefs.end();
  }

  // NVS remains the fast primary store, but the SD card carries a durable
  // backup so a firmware flash cannot force the operator to retype a Wi-Fi
  // password on the tiny keyboard.  If NVS is empty, restore from SD.  If
  // NVS has credentials, make sure the SD mirror is present and current.
  String sdSsid;
  String sdPassword;
  const bool haveSdCredentials = loadWiFiCredentialsFromSd(sdSsid, sdPassword);
  if (!wifiSavedSsid_.length() && haveSdCredentials) {
    wifiSavedSsid_ = sdSsid;
    wifiSavedPassword_ = sdPassword;
    Preferences restorePrefs;
    if (restorePrefs.begin("nbd-wifi", false)) {
      restorePrefs.putString("ssid", wifiSavedSsid_);
      restorePrefs.putString("pass", wifiSavedPassword_);
      restorePrefs.end();
      Serial.printf("[wifi] restored saved network from SD: %s\n", wifiSavedSsid_.c_str());
    } else {
      Serial.printf("[wifi] SD credentials loaded for %s, but NVS restore failed\n",
                    wifiSavedSsid_.c_str());
    }
  } else if (wifiSavedSsid_.length() &&
             (!haveSdCredentials || sdSsid != wifiSavedSsid_ || sdPassword != wifiSavedPassword_)) {
    if (saveWiFiCredentialsToSd(wifiSavedSsid_, wifiSavedPassword_)) {
      Serial.printf("[wifi] mirrored saved network to SD: %s\n", wifiSavedSsid_.c_str());
    }
  }

  char defaultHost[32];
#if defined(NBD_HEADLESS_S3)
  strlcpy(defaultHost, "mempuck", sizeof(defaultHost));
#else
  const uint64_t chip = ESP.getEfuseMac();
  snprintf(defaultHost, sizeof(defaultHost), "mempuck-%06lx",
           static_cast<unsigned long>(chip & 0xFFFFFFULL));
#endif
  Preferences hostPrefs;
  if (hostPrefs.begin("nbd-wifi", true)) {
    wifiHostName_ = sanitizeHostName(hostPrefs.getString("host", defaultHost));
    hostPrefs.end();
  }
  if (!wifiHostName_.length()) wifiHostName_ = defaultHost;
  wifiApSsid_ = wifiHostName_;

  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.setHostname(wifiHostName_.c_str());
  WiFi.mode(WIFI_STA);
  Serial.printf("[wifi] hostname=%s mdns=%s.local ap=%s\n",
                wifiHostName_.c_str(), wifiHostName_.c_str(), wifiApSsid_.c_str());

  if (wifiSavedSsid_.length()) {
    Serial.printf("[wifi] reconnecting to saved network: %s\n", wifiSavedSsid_.c_str());
    WiFi.begin(wifiSavedSsid_.c_str(), wifiSavedPassword_.c_str());
    wifiConnectStartedAt_ = millis();
    wifiLastRetryAt_ = wifiConnectStartedAt_;
    wifiFallbackReason_ = "Connecting to saved network";
  } else {
    Serial.println("[wifi] no saved station network; starting setup AP");
    wifiFallbackReason_ = "No saved network";
    startAccessPoint();
  }
  wifiStatusSeen_ = WiFi.status();
}

void NbdUi::wifiTick() {
  const uint32_t ms = millis();
  const wl_status_t now = WiFi.status();
  bool redraw = false;

  if (wifiApRestartAt_ != 0 && static_cast<int32_t>(ms - wifiApRestartAt_) >= 0) {
    wifiApRestartAt_ = 0;
    WiFi.softAPdisconnect(true);
    wifiApRunning_ = false;
    startAccessPoint();
    redraw = true;
  }

  if (now != wifiStatusSeen_) {
    wifiStatusSeen_ = now;
    redraw = true;
    if (now == WL_CONNECTED) {
      wifiFallbackReason_ = "";
      Serial.printf("[wifi] connected: %s ip=%s rssi=%d\n",
                    WiFi.SSID().c_str(), WiFi.localIP().toString().c_str(), WiFi.RSSI());
      startMdns();
      if (wifiApRunning_) stopAccessPoint();
    } else {
      Serial.printf("[wifi] station status=%d\n", static_cast<int>(now));
    }
  }

  if (now != WL_CONNECTED && wifiSavedSsid_.length() && !wifiApRunning_ &&
      wifiConnectStartedAt_ != 0 && static_cast<uint32_t>(ms - wifiConnectStartedAt_) >= WIFI_CONNECT_TIMEOUT_MS) {
    wifiFallbackReason_ = "Saved network unavailable";
    Serial.println("[wifi] saved network timeout; starting setup AP");
    startAccessPoint();
    redraw = true;
  }

  if (now != WL_CONNECTED && wifiSavedSsid_.length() && wifiApRunning_ &&
      static_cast<uint32_t>(ms - wifiLastRetryAt_) >= WIFI_RETRY_INTERVAL_MS) {
    wifiLastRetryAt_ = ms;
    Serial.printf("[wifi] background retry: %s\n", wifiSavedSsid_.c_str());
    WiFi.begin(wifiSavedSsid_.c_str(), wifiSavedPassword_.c_str());
  }

  if (redraw) {
    if (screen_ == Screen::WiFiSettings) drawWiFiSettings();
    else if (screen_ == Screen::Settings) drawSettings();
  }
}

String NbdUi::wifiStatusText() const {
  if (WiFi.status() == WL_CONNECTED) return wifiApRunning_ ? "STA + AP" : "Connected";
  if (wifiApRunning_) return "AP active";
  if (wifiSavedSsid_.length()) return "Saved";
  return "Off";
}

String NbdUi::wifiDetailText() const {
  if (WiFi.status() == WL_CONNECTED) {
    return WiFi.SSID() + "  " + WiFi.localIP().toString();
  }
  if (wifiApRunning_) {
    String detail = wifiApSsid_ + "  " + WiFi.softAPIP().toString();
    if (wifiFallbackReason_.length()) detail += "  " + wifiFallbackReason_;
    return detail;
  }
  if (wifiSavedSsid_.length()) return String("Trying: ") + wifiSavedSsid_;
  return "No saved network";
}

void NbdUi::startAccessPoint() {
  WiFi.mode(WIFI_AP_STA);
  const IPAddress apIp(10, 10, 10, 10);
  const IPAddress apGateway(10, 10, 10, 10);
  const IPAddress apSubnet(255, 255, 255, 0);
  WiFi.softAPConfig(apIp, apGateway, apSubnet);
  WiFi.softAPsetHostname(wifiHostName_.c_str());
  if (WiFi.softAP(wifiApSsid_.c_str())) {
    wifiApRunning_ = true;
    startMdns();
    wifiLastRetryAt_ = millis();
    Serial.printf("[wifi] AP started: %s ip=%s OPEN\n",
                  wifiApSsid_.c_str(), WiFi.softAPIP().toString().c_str());
  } else {
    Serial.println("[wifi] AP start failed");
  }
}

void NbdUi::stopAccessPoint() {
  WiFi.softAPdisconnect(true);
  wifiApRunning_ = false;
  WiFi.mode(WIFI_STA);
  Serial.println("[wifi] AP stopped");
  if (wifiSavedSsid_.length() && WiFi.status() != WL_CONNECTED) {
    WiFi.begin(wifiSavedSsid_.c_str(), wifiSavedPassword_.c_str());
  }
}

String NbdUi::sanitizeHostName(const String& input) {
  String out;
  out.reserve(31);
  for (size_t i = 0; i < input.length() && out.length() < 31; ++i) {
    char c = static_cast<char>(tolower(static_cast<unsigned char>(input[i])));
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) out += c;
    else if ((c == '-' || c == '_' || c == ' ') && out.length() && out[out.length() - 1] != '-') out += '-';
  }
  while (out.endsWith("-")) out.remove(out.length() - 1);
  return out;
}

void NbdUi::stopMdns() {
  if (!mdnsRunning_) return;
  MDNS.end();
  mdnsRunning_ = false;
}

void NbdUi::startMdns() {
  if (!wifiHostName_.length()) return;
  if (WiFi.status() != WL_CONNECTED && !wifiApRunning_) return;
  stopMdns();
  if (MDNS.begin(wifiHostName_.c_str())) {
    MDNS.addService("http", "tcp", 80);
    mdnsRunning_ = true;
    Serial.printf("[mdns] http://%s.local/\n", wifiHostName_.c_str());
  } else {
    Serial.printf("[mdns] failed to start for %s.local\n", wifiHostName_.c_str());
  }
}

void NbdUi::scanWiFiNetworks() {
  drawWaiting("Scanning Wi-Fi networks...");
  WiFi.mode(wifiApRunning_ ? WIFI_AP_STA : WIFI_STA);
  Serial.println("[wifi] scanning...");
  const int found = WiFi.scanNetworks(false, true);
  wifiScanCount_ = 0;
  wifiScanPage_ = 0;

  if (found > 0) {
    for (int i = 0; i < found && wifiScanCount_ < WIFI_SCAN_MAX; ++i) {
      const String ssid = WiFi.SSID(i);
      if (!ssid.length()) continue;
      wifiScanSsid_[wifiScanCount_] = ssid;
      wifiScanRssi_[wifiScanCount_] = WiFi.RSSI(i);
      wifiScanOpen_[wifiScanCount_] = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);
      ++wifiScanCount_;
    }
  }
  WiFi.scanDelete();
  Serial.printf("[wifi] scan complete: %d network(s) shown\n", wifiScanCount_);
}

void NbdUi::selectWiFiNetwork(int index) {
  if (index < 0 || index >= wifiScanCount_) return;
  wifiSelectedSsid_ = wifiScanSsid_[index];
  wifiSelectedOpen_ = wifiScanOpen_[index];
  wifiPasswordEntry_ = "";
  wifiPasswordCursor_ = 0;
  osk_.reset();

  Serial.printf("[wifi] selected: %s security=%s\n",
                wifiSelectedSsid_.c_str(), wifiSelectedOpen_ ? "open" : "secured");

  if (wifiSelectedOpen_) {
    connectSelectedWiFi();
    go(Screen::WiFiSettings);
  } else {
    go(Screen::WiFiPassword);
  }
}

bool NbdUi::loadWiFiCredentialsFromSd(String& ssid, String& password) {
  static constexpr const char* WIFI_PATH = "/nbd106/wifi.json";
  static constexpr const char* BAK_PATH = "/nbd106/wifi.bak";
  if (!memoryStore_.storageReady()) return false;

  auto loadPath = [&](const char* path) -> bool {
    if (!SD.exists(path)) return false;
    File file = SD.open(path, FILE_READ);
    if (!file) {
      Serial.printf("[wifi] could not open SD credential file: %s\n", path);
      return false;
    }

    JsonDocument doc;
    const DeserializationError err = deserializeJson(doc, file);
    file.close();
    if (err) {
      Serial.printf("[wifi] SD credential parse failed %s: %s\n", path, err.c_str());
      return false;
    }

    const int schema = doc["schema"] | 0;
    const char* storedSsid = doc["ssid"] | "";
    const char* storedPassword = doc["password"] | "";
    if (schema != 1 || !storedSsid || !storedSsid[0]) {
      Serial.printf("[wifi] SD credential file invalid: %s\n", path);
      return false;
    }

    ssid = storedSsid;
    password = storedPassword ? storedPassword : "";
    return true;
  };

  if (loadPath(WIFI_PATH)) return true;
  if (loadPath(BAK_PATH)) {
    Serial.println("[wifi] recovered credentials from SD backup");
    return true;
  }
  return false;
}

bool NbdUi::saveWiFiCredentialsToSd(const String& ssid, const String& password) {
  static constexpr const char* DIR = "/nbd106";
  static constexpr const char* WIFI_PATH = "/nbd106/wifi.json";
  static constexpr const char* TMP_PATH = "/nbd106/wifi.tmp";
  static constexpr const char* BAK_PATH = "/nbd106/wifi.bak";

  if (!memoryStore_.storageReady() || !ssid.length()) return false;
  if (!SD.exists(DIR) && !SD.mkdir(DIR)) {
    Serial.println("[wifi] could not create SD settings directory");
    return false;
  }

  if (SD.exists(TMP_PATH)) SD.remove(TMP_PATH);
  File file = SD.open(TMP_PATH, FILE_WRITE);
  if (!file) {
    Serial.println("[wifi] could not create SD credential temp file");
    return false;
  }

  JsonDocument doc;
  doc["schema"] = 1;
  doc["ssid"] = ssid;
  doc["password"] = password;
  const size_t written = serializeJsonPretty(doc, file);
  file.flush();
  file.close();
  if (!written) {
    SD.remove(TMP_PATH);
    Serial.println("[wifi] failed writing SD credential backup");
    return false;
  }

  if (SD.exists(BAK_PATH)) SD.remove(BAK_PATH);
  if (SD.exists(WIFI_PATH) && !SD.rename(WIFI_PATH, BAK_PATH)) {
    SD.remove(TMP_PATH);
    Serial.println("[wifi] could not rotate SD credential backup");
    return false;
  }

  if (!SD.rename(TMP_PATH, WIFI_PATH)) {
    if (SD.exists(BAK_PATH) && !SD.exists(WIFI_PATH)) SD.rename(BAK_PATH, WIFI_PATH);
    Serial.println("[wifi] could not install SD credential backup");
    return false;
  }

  return true;
}

void NbdUi::removeWiFiCredentialsFromSd() {
  if (!memoryStore_.storageReady()) return;
  static constexpr const char* PATHS[] = {
    "/nbd106/wifi.json",
    "/nbd106/wifi.tmp",
    "/nbd106/wifi.bak"
  };
  for (const char* path : PATHS) {
    if (SD.exists(path)) SD.remove(path);
  }
}

void NbdUi::saveWiFiCredentials(const String& ssid, const String& password) {
  Preferences prefs;
  if (prefs.begin("nbd-wifi", false)) {
    prefs.putString("ssid", ssid);
    prefs.putString("pass", password);
    prefs.end();
  }
  wifiSavedSsid_ = ssid;
  wifiSavedPassword_ = password;

  if (!saveWiFiCredentialsToSd(ssid, password)) {
    Serial.println("[wifi] warning: credentials saved to NVS but SD backup was not updated");
  } else {
    Serial.printf("[wifi] credentials saved to NVS + SD: %s\n", ssid.c_str());
  }
}

void NbdUi::connectSelectedWiFi() {
  if (!wifiSelectedSsid_.length()) return;

  saveWiFiCredentials(wifiSelectedSsid_, wifiSelectedOpen_ ? String("") : wifiPasswordEntry_);
  WiFi.mode(wifiApRunning_ ? WIFI_AP_STA : WIFI_STA);
  WiFi.disconnect(false, false);
  delay(50);
  WiFi.begin(wifiSavedSsid_.c_str(), wifiSavedPassword_.c_str());
  wifiConnectStartedAt_ = millis();
  wifiLastRetryAt_ = wifiConnectStartedAt_;
  wifiFallbackReason_ = "Connecting to saved network";
  wifiStatusSeen_ = WiFi.status();
  Serial.printf("[wifi] connecting to %s\n", wifiSavedSsid_.c_str());
}

void NbdUi::forgetWiFiCredentials() {
  Preferences prefs;
  if (prefs.begin("nbd-wifi", false)) {
    prefs.remove("ssid");
    prefs.remove("pass");
    prefs.end();
  }
  wifiSavedSsid_ = "";
  wifiSavedPassword_ = "";
  wifiSelectedSsid_ = "";
  wifiPasswordEntry_ = "";
  wifiPasswordCursor_ = 0;
  removeWiFiCredentialsFromSd();
  WiFi.disconnect(true, false);
  wifiFallbackReason_ = "No saved network";
  if (!wifiApRunning_) startAccessPoint();
  else WiFi.mode(WIFI_AP_STA);
  Serial.println("[wifi] saved station credentials forgotten from NVS + SD; setup AP active");
}

void NbdUi::drawWiFiSettings() {
  clear();
  header("WI-FI");

  text("STATION", 12, 46, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);
  String detail = wifiDetailText();
  if (detail.length() > 32) detail = detail.substring(0, 29) + "...";
  text(detail, 12, 62, theme_.fonts.small, theme_.colors.primary, ML_DATUM);

  button(Rect{12, 74, 216, 36}, wifiApRunning_ ? "STOP ACCESS POINT" : "START ACCESS POINT", wifiApRunning_);
  button(Rect{12, 118, 216, 36}, "JOIN NETWORK", false);
  button(Rect{12, 162, 216, 36},
         webServerEnabled_ ? "STOP WEB SERVER" : "START WEB SERVER",
         webServerEnabled_);

  if (wifiApRunning_) {
    text("ACCESS POINT - OPEN", 12, 212, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);
    String apLine = wifiApSsid_ + "  " + WiFi.softAPIP().toString();
    text(apLine, 12, 228, theme_.fonts.small, theme_.colors.primary, ML_DATUM);
  } else {
    text("ACCESS POINT", 12, 212, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);
    text("Stopped", 12, 228, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);
  }

  button(Rect{12, 246, 216, 34}, "FORGET SAVED NETWORK", false);

  String status = wifiStatusText();
  text(status, W / 2, 294, theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
  if (WiFi.status() == WL_CONNECTED) {
    text(String(WiFi.RSSI()) + " dBm", W / 2, 309, theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
  }
}

void NbdUi::drawWiFiScan() {
  clear();
  header("WI-FI NETWORKS");

  if (wifiScanCount_ == 0) {
    text("No networks found", W / 2, 118, theme_.fonts.body, theme_.colors.textDim, MC_DATUM);
  }

  const int first = wifiScanPage_ * WIFI_SCAN_PAGE_SIZE;
  for (int rowIndex = 0; rowIndex < WIFI_SCAN_PAGE_SIZE; ++rowIndex) {
    const int idx = first + rowIndex;
    const int16_t y = 48 + rowIndex * 48;
    if (idx >= wifiScanCount_) break;

    tft_.drawFastHLine(0, y + 47, W, theme_.colors.primaryDim);
    String ssid = wifiScanSsid_[idx];
    if (ssid.length() > 23) ssid = ssid.substring(0, 20) + "...";
    text(ssid, 8, y + 13, theme_.fonts.body, theme_.colors.primary, ML_DATUM);
    String info = String(wifiScanRssi_[idx]) + " dBm  " + (wifiScanOpen_[idx] ? "OPEN" : "LOCK");
    text(info, W - 8, y + 34, theme_.fonts.small, theme_.colors.textDim, MR_DATUM);
  }

  button(Rect{4, 260, 70, 44}, "<", wifiScanPage_ > 0);
  button(Rect{82, 260, 76, 44}, "SCAN", false);
  const int maxPage = wifiScanCount_ > 0 ? (wifiScanCount_ - 1) / WIFI_SCAN_PAGE_SIZE : 0;
  button(Rect{166, 260, 70, 44}, ">", wifiScanPage_ < maxPage);

  char page[24];
  snprintf(page, sizeof(page), "%d network%s", wifiScanCount_, wifiScanCount_ == 1 ? "" : "s");
  text(page, W / 2, 248, theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
}

void NbdUi::drawWiFiPasswordInputLine() {
  tft_.fillRect(0, 51, W, 28, theme_.colors.background);
  osk_.drawInputLine(tft_, theme_, wifiPasswordEntry_, wifiPasswordCursor_, 8, 65, W - 16, "Password", textCursorVisible_);
}

void NbdUi::drawWiFiPassword() {
  clear();
  header("WI-FI PASSWORD");

  String ssid = wifiSelectedSsid_;
  if (ssid.length() > 27) ssid = ssid.substring(0, 24) + "...";
  text(ssid, 8, 42, theme_.fonts.small, theme_.colors.primary, ML_DATUM);

  textCursorVisible_ = true;
  textCursorToggleAt_ = millis() + 500;
  drawWiFiPasswordInputLine();

  osk_.draw(tft_, theme_, wifiPasswordEntry_);
  text("Back arrow cancels", W / 2, 258, theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
}

void NbdUi::drawSources() {
  clear();
  header("SOURCES");

  row(Rect{0, 58, W, 46}, "SD MEMORIES",
      workingSource_ == WorkingSource::Memories ? "ACTIVE >" : "LOAD >");
  row(Rect{0, 110, W, 46}, "POTA",
      workingSource_ == WorkingSource::Pota ? "ACTIVE >" :
      (!potaSource_.spots().empty() && !potaSource_.overflow() ? "CACHED >" : "LIVE SPOTS >"));
  row(Rect{0, 162, W, 46}, "DX CLUSTER", "PLANNED");
  row(Rect{0, 214, W, 46}, "SOTA",
      workingSource_ == WorkingSource::Sota ? "ACTIVE >" :
      (!sotaSource_.spots().empty() && !sotaSource_.overflow() ? "CACHED >" : "LIVE SPOTS >"));

  text("Choose what feeds the working list.", W / 2, 282,
       theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
}

void NbdUi::drawPotaSource() {
  clear();
  header("POTA");

  auto chip = [&](const Rect& r, const char* label, bool selected) {
    const uint16_t fg = selected ? theme_.colors.background : theme_.colors.primary;
    const uint16_t bg = selected ? theme_.colors.primary : theme_.colors.background;
    tft_.fillRect(r.x, r.y, r.w, r.h, bg);
    tft_.drawRect(r.x, r.y, r.w, r.h, theme_.colors.primary);
    text(label, r.x + r.w / 2, r.y + r.h / 2 + 1, theme_.fonts.small, fg, MC_DATUM);
  };

  text("BAND", 4, 39, theme_.fonts.small, theme_.colors.primary, ML_DATUM);
  for (int i = 0; i < 10; ++i) {
    const int row = i / 4, col = i % 4;
    chip(Rect{static_cast<int16_t>(4 + col * 59), static_cast<int16_t>(45 + row * 22), 55, 20},
         POTA_BANDS[i], csvSelected(potaBandsWeb_, POTA_BANDS[i]));
  }

  text("MODE", 4, 113, theme_.fonts.small, theme_.colors.primary, ML_DATUM);
  for (int i = 0; i < 3; ++i)
    chip(Rect{static_cast<int16_t>(4 + i * 78), 118, 74, 20}, POTA_MODES[i],
         csvSelected(potaModesWeb_, POTA_MODES[i]));

  text("REGION", 4, 148, theme_.fonts.small, theme_.colors.primary, ML_DATUM);
  for (int i = 0; i < 8; ++i) {
    const int row = i / 4, col = i % 4;
    chip(Rect{static_cast<int16_t>(4 + col * 59), static_cast<int16_t>(153 + row * 22), 55, 20},
         POTA_REGIONS[i], csvSelected(potaRegionsWeb_, POTA_REGIONS[i]));
  }

  String refresh = String("REFRESH ") + refreshLabel(potaRefreshMinutes_);
  button(Rect{4, 205, 232, 29}, refresh.c_str(), false);

  String counts;
  String timing;
  if (!potaSource_.cacheValid()) {
    counts = "NO SNAPSHOT";
    timing = "REFRESH NOW TO LOAD SPOTS";
  } else {
    counts = String(potaSource_.spots().size()) + " MATCHES OF " +
             String(potaSource_.cachedCount()) + " CACHED";
    const uint32_t ageMinutes = potaLastRefreshAgeSeconds() / 60;
    timing = String("AGE ") + ageMinutes + "m";
    if (potaRefreshMinutes_ == 0 || potaNextRefreshAt_ == 0) {
      timing += "  NEXT MANUAL";
    } else {
      const int32_t remainingMs = static_cast<int32_t>(potaNextRefreshAt_ - millis());
      const uint32_t nextMinutes = remainingMs > 0
          ? (static_cast<uint32_t>(remainingMs) + 59999UL) / 60000UL : 0;
      timing += String("  NEXT ") + nextMinutes + "m";
    }
  }
  text(counts, W / 2, 245, theme_.fonts.small, theme_.colors.primary, MC_DATUM);
  text(timing, W / 2, 260, theme_.fonts.small, theme_.colors.primary, MC_DATUM);

  button(Rect{4, 272, 112, 42}, "REFRESH NOW", false);
  button(Rect{124, 272, 112, 42}, "LOAD MATCHES", false,
         potaSource_.spots().empty() || potaSource_.overflow());
}

void NbdUi::drawPotaSpots() {
  clear();
  backButton();
  text("POTA", 48, 16, theme_.fonts.title, theme_.colors.primary, ML_DATUM);
  button(Rect{162, 3, 74, 26}, "SOURCE", false);
  separator(32);

  const auto& spots = potaSource_.spots();
  if (spots.empty()) {
    text("NO POTA SPOTS", W / 2, 150, theme_.fonts.body, theme_.colors.textDim, MC_DATUM);
    return;
  }

  const int start = potaPage_ * 4;
  const int visible = min(4, static_cast<int>(spots.size()) - start);
  for (int r = 0; r < visible; ++r) {
    const PotaSpot& p = spots[start + r];
    const int y = 50 + r * 58;
    tft_.setTextColor(theme_.colors.primary, theme_.colors.background);
    tft_.setTextFont(theme_.fonts.body);
    tft_.setTextDatum(TL_DATUM);
    tft_.drawString(formatHz(p.frequencyHz), 7, y + 4);
    tft_.setTextDatum(TR_DATUM);
    tft_.drawString(modeLabel(p.mode), W - 7, y + 4);
    tft_.setTextDatum(TL_DATUM);
    tft_.drawString(String(p.activator) + " @ " + p.reference, 7, y + 25);
    tft_.setTextFont(theme_.fonts.small);
    tft_.setTextColor(theme_.colors.textDim, theme_.colors.background);
    tft_.drawString(p.tags, 7, y + 43);
    tft_.drawFastHLine(0, y + 57, W, theme_.colors.primaryDim);
  }

  const int pages = max(1, (static_cast<int>(spots.size()) + 3) / 4);
  if (pages > 1) {
    button(Rect{6, 286, 72, 30}, "< PREV", false);
    text(String(potaPage_ + 1) + "/" + pages, W / 2, 301,
         theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
    button(Rect{162, 286, 72, 30}, "NEXT >", false);
  }
}

void NbdUi::fetchPotaSpots() {
  static const char* BANDS[] = {"ALL", "160M", "80M", "60M", "40M", "30M", "20M", "17M", "15M", "12M", "10M"};
  static const char* MODES[] = {"ALL", "SSB", "CW", "AM"};
  const bool retainedCache = potaSource_.cacheValid();
  const uint32_t previousRefresh = potaSource_.lastRefreshMillis();
  drawWaiting("Fetching POTA spots...");
  const bool ok = potaSource_.fetch(BANDS[potaBandIndex_], MODES[potaModeIndex_], "ALL");
  const bool refreshed = potaSource_.lastRefreshMillis() != previousRefresh ||
                         (!retainedCache && potaSource_.cacheValid());
  potaPage_ = 0;
  if (ok) {
    workingSource_ = WorkingSource::Pota;
    activePotaIndex_ = -1;
    activeSotaIndex_ = -1;
    potaCursor_ = 0;
    go(Screen::PotaSpots);
  } else {
    drawPotaSource();
    if (!refreshed) showPotaFailureModal(retainedCache);
  }
}

void NbdUi::loadPotaSpot(int index) {
  const auto& spots = potaSource_.spots();
  if (index < 0 || index >= static_cast<int>(spots.size())) return;
  workingSource_ = WorkingSource::Pota;
  const PotaSpot& p = spots[index];
  activePotaIndex_ = index;
  potaCursor_ = index;
  state_.activeMemory = -1;
  state_.frequencyHz = p.frequencyHz;
  state_.mode = p.mode;
  workingRecallGuardUntil_ = millis() + WORKING_RECALL_GUARD_MS;
  g106_.setFrequency(state_.frequencyHz);
  g106_.setMode(state_.mode);
  Serial.printf("[pota] LOAD %d: %s %s %lu Hz %s tags=\"%s\"\n",
                index, p.activator, p.reference,
                static_cast<unsigned long>(p.frequencyHz), modeLabel(p.mode), p.tags);
}

void NbdUi::stepPotaSpot(int direction) {
  const auto& spots = potaSource_.spots();
  if (spots.empty()) return;
  int pos = activePotaIndex_ >= 0 ? activePotaIndex_ : potaCursor_;
  if (pos < 0 || pos >= static_cast<int>(spots.size())) pos = direction > 0 ? -1 : 0;
  const int count = static_cast<int>(spots.size());
  pos = (pos + direction + count) % count;
  loadPotaSpot(pos);
  // Update only the live Operate regions; avoid a full-screen flash.
  refreshOperateDynamic(true, true, true);
}

void NbdUi::fetchSotaSpots() {
  drawWaiting("Refreshing SOTA spots...");
  webRefreshSota();
  drawSotaSource();
}

void NbdUi::loadSotaSpot(int index) {
  const auto& spots = sotaSource_.spots();
  if (index < 0 || index >= static_cast<int>(spots.size())) return;
  workingSource_ = WorkingSource::Sota;
  const SotaSpot& p = spots[index];
  activeSotaIndex_ = index;
  activePotaIndex_ = -1;
  sotaCursor_ = index;
  state_.activeMemory = -1;
  state_.frequencyHz = p.frequencyHz;
  state_.mode = p.mode;
  workingRecallGuardUntil_ = millis() + WORKING_RECALL_GUARD_MS;
  g106_.setFrequency(state_.frequencyHz);
  g106_.setMode(state_.mode);
  Serial.printf("[sota] LOAD %d: %s %s %lu Hz %s tags=\"%s\"\n",
                index, p.activator, p.reference,
                static_cast<unsigned long>(p.frequencyHz), modeLabel(p.mode), p.tags);
}

void NbdUi::stepSotaSpot(int direction) {
  const auto& spots = sotaSource_.spots();
  if (spots.empty()) return;
  int pos = activeSotaIndex_ >= 0 ? activeSotaIndex_ : sotaCursor_;
  if (pos < 0 || pos >= static_cast<int>(spots.size())) pos = direction > 0 ? -1 : 0;
  const int count = static_cast<int>(spots.size());
  pos = (pos + direction + count) % count;
  loadSotaSpot(pos);
  refreshOperateDynamic(true, true, true);
}

void NbdUi::drawSotaSource() {
  clear();
  header("SOTA");
  auto chip = [&](const Rect& r, const char* label, bool selected) {
    const uint16_t fg = selected ? theme_.colors.background : theme_.colors.primary;
    const uint16_t bg = selected ? theme_.colors.primary : theme_.colors.background;
    tft_.fillRect(r.x, r.y, r.w, r.h, bg);
    tft_.drawRect(r.x, r.y, r.w, r.h, theme_.colors.primary);
    text(label, r.x + r.w / 2, r.y + r.h / 2 + 1, theme_.fonts.small, fg, MC_DATUM);
  };
  text("BAND", 4, 39, theme_.fonts.small, theme_.colors.primary, ML_DATUM);
  for (int i = 0; i < 10; ++i) {
    const int row = i / 4, col = i % 4;
    chip(Rect{static_cast<int16_t>(4 + col * 59), static_cast<int16_t>(45 + row * 22), 55, 20},
         SOTA_BANDS[i], csvSelected(sotaBandsWeb_, SOTA_BANDS[i]));
  }
  text("MODE", 4, 113, theme_.fonts.small, theme_.colors.primary, ML_DATUM);
  for (int i = 0; i < 3; ++i)
    chip(Rect{static_cast<int16_t>(4 + i * 78), 118, 74, 20}, SOTA_MODES[i],
         csvSelected(sotaModesWeb_, SOTA_MODES[i]));
  text("REGION", 4, 148, theme_.fonts.small, theme_.colors.primary, ML_DATUM);
  for (int i = 0; i < 8; ++i) {
    const int row = i / 4, col = i % 4;
    chip(Rect{static_cast<int16_t>(4 + col * 59), static_cast<int16_t>(153 + row * 22), 55, 20},
         SOTA_REGIONS[i], csvSelected(sotaRegionsWeb_, SOTA_REGIONS[i]));
  }
  String refresh = String("REFRESH ") + refreshLabel(sotaRefreshMinutes_);
  button(Rect{4, 205, 232, 29}, refresh.c_str(), false);
  String counts, timing;
  if (!sotaSource_.cacheValid()) {
    counts = "NO SNAPSHOT"; timing = "REFRESH NOW TO LOAD SPOTS";
  } else {
    counts = String(sotaSource_.spots().size()) + " MATCHES OF " + String(sotaSource_.cachedCount()) + " CACHED";
    const uint32_t ageMinutes = sotaLastRefreshAgeSeconds() / 60;
    timing = String("AGE ") + ageMinutes + "m";
    if (sotaRefreshMinutes_ == 0 || sotaNextRefreshAt_ == 0) timing += "  NEXT MANUAL";
    else {
      const int32_t remainingMs = static_cast<int32_t>(sotaNextRefreshAt_ - millis());
      const uint32_t nextMinutes = remainingMs > 0 ? (static_cast<uint32_t>(remainingMs)+59999UL)/60000UL : 0;
      timing += String("  NEXT ") + nextMinutes + "m";
    }
  }
  text(counts, W/2, 245, theme_.fonts.small, theme_.colors.primary, MC_DATUM);
  text(timing, W/2, 260, theme_.fonts.small, theme_.colors.primary, MC_DATUM);
  button(Rect{4,272,112,42}, "REFRESH NOW", false);
  button(Rect{124,272,112,42}, "LOAD MATCHES", false,
         sotaSource_.spots().empty() || sotaSource_.overflow());
}

void NbdUi::drawSotaSpots() {
  clear();
  backButton();
  text("SOTA", 48, 16, theme_.fonts.title, theme_.colors.primary, ML_DATUM);
  button(Rect{162, 3, 74, 26}, "SOURCE", false);
  separator(32);

  const auto& spots = sotaSource_.spots();
  if (spots.empty()) {
    text("NO SOTA SPOTS", W / 2, 150, theme_.fonts.body, theme_.colors.textDim, MC_DATUM);
    return;
  }

  const int start = sotaPage_ * 4;
  const int visible = min(4, static_cast<int>(spots.size()) - start);
  for (int r = 0; r < visible; ++r) {
    const SotaSpot& p = spots[start + r];
    const int y = 50 + r * 58;
    tft_.setTextColor(theme_.colors.primary, theme_.colors.background);
    tft_.setTextFont(theme_.fonts.body);
    tft_.setTextDatum(TL_DATUM);
    tft_.drawString(formatHz(p.frequencyHz), 7, y + 4);
    tft_.setTextDatum(TR_DATUM);
    tft_.drawString(modeLabel(p.mode), W - 7, y + 4);
    tft_.setTextDatum(TL_DATUM);
    tft_.drawString(String(p.activator) + " @ " + p.reference, 7, y + 25);
    tft_.setTextFont(theme_.fonts.small);
    tft_.setTextColor(theme_.colors.textDim, theme_.colors.background);
    tft_.drawString(p.tags, 7, y + 43);
    tft_.drawFastHLine(0, y + 57, W, theme_.colors.primaryDim);
  }

  const int pages = max(1, (static_cast<int>(spots.size()) + 3) / 4);
  if (pages > 1) {
    button(Rect{6, 286, 72, 30}, "< PREV", false);
    text(String(sotaPage_ + 1) + "/" + pages, W / 2, 301,
         theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
    button(Rect{162, 286, 72, 30}, "NEXT >", false);
  }
}

void NbdUi::drawBrightness() {
  clear();
  header("BRIGHTNESS");

  text("DISPLAY BACKLIGHT", W / 2, 72, theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
  button(Rect{12, 102, 70, 54}, "-10", false);
  text(String(brightnessPercent_) + "%", W / 2, 129, theme_.fonts.heading, theme_.colors.primary, MC_DATUM);
  button(Rect{158, 102, 70, 54}, "+10", false);

  text("10% increments", W / 2, 190, theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
  text("Saved automatically", W / 2, 224, theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
}

void NbdUi::drawScanDwell() {
  clear();
  header("SCAN DWELL TIME");

  text("SECONDS PER LIST ITEM", W / 2, 72,
       theme_.fonts.small, theme_.colors.textDim, MC_DATUM);

  button(Rect{8, 102, 52, 48}, "1", scanDwellMs_ == 1000);
  button(Rect{66, 102, 52, 48}, "2", scanDwellMs_ == 2000);
  button(Rect{124, 102, 52, 48}, "5", scanDwellMs_ == 5000);
  button(Rect{182, 102, 52, 48}, "10", scanDwellMs_ == 10000);

  String currentDwell = scanDwellMs_ < 1000
      ? String(static_cast<float>(scanDwellMs_) / 1000.0f, 2) + " seconds"
      : String(scanDwellMs_ / 1000) + " seconds";
  text(String("Current: ") + currentDwell,
       W / 2, 188, theme_.fonts.body, theme_.colors.primary, MC_DATUM);
  text("Saved automatically", W / 2, 224,
       theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
}


void NbdUi::drawSettings() {
  clear();
  header("CONFIGURATION");

  constexpr int ROW_H = 30;
  row(Rect{0, 42 + ROW_H * 0, W, ROW_H}, "Theme", theme_.name);
  String bright = String(brightnessPercent_) + "%";
  row(Rect{0, 42 + ROW_H * 1, W, ROW_H}, "Brightness", bright.c_str());
  String wifiValue;
  if (WiFi.status() == WL_CONNECTED) {
    wifiValue = WiFi.SSID() + " / " + WiFi.localIP().toString();
  } else if (wifiApRunning_) {
    wifiValue = String("AP / ") + WiFi.softAPIP().toString();
  } else {
    wifiValue = wifiStatusText();
  }
  row(Rect{0, 42 + ROW_H * 2, W, ROW_H}, "Wi-Fi", wifiValue.c_str());
  String dwellValue = scanDwellMs_ < 1000
      ? String(static_cast<float>(scanDwellMs_) / 1000.0f, 2) + " sec >"
      : String(scanDwellMs_ / 1000) + " sec >";
  row(Rect{0, 42 + ROW_H * 3, W, ROW_H}, "Scan Dwell Time", dwellValue.c_str());
  row(Rect{0, 42 + ROW_H * 4, W, ROW_H}, "Audio", ">");
  row(Rect{0, 42 + ROW_H * 5, W, ROW_H}, "Radio Connection", "P3 / 19200");
  row(Rect{0, 42 + ROW_H * 6, W, ROW_H}, "Touch Calibration", ">");
  row(Rect{0, 42 + ROW_H * 7, W, ROW_H}, "About", ">");
}



void NbdUi::drawWebInterface() {
  clear();
  header("WEB INTERFACE");

  text("HTTP SERVER", 12, 54, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);
  button(Rect{12, 66, 216, 38}, "RUNNING - PORT 80", true);

  int y = 126;
  if (WiFi.status() == WL_CONNECTED) {
    text("STATION ADDRESS", 12, y, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);
    text(String("http://") + WiFi.localIP().toString() + "/", 12, y + 22,
         theme_.fonts.body, theme_.colors.primary, ML_DATUM);
    y += 58;
  }
  if (wifiApRunning_) {
    text("ACCESS POINT ADDRESS", 12, y, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);
    text(String("http://") + WiFi.softAPIP().toString() + "/", 12, y + 22,
         theme_.fonts.body, theme_.colors.primary, ML_DATUM);
    y += 58;
  }
  if (WiFi.status() != WL_CONNECTED && !wifiApRunning_) {
    text("Connect Wi-Fi or start the AP", W / 2, 150,
         theme_.fonts.body, theme_.colors.primary, MC_DATUM);
    text("then browse to this device.", W / 2, 176,
         theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
  }

  text(String("v") + NBD106_VERSION + ": " + NBD106_VERSION_NOTE, W / 2, 278,
       theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
  text("Same SD memory database as the CYD", W / 2, 298,
       theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
}

void NbdUi::webMemoryStoreChanged() {
  // A browser edit can change vector indexes. Re-resolve any recalled memory by
  // its displayed frequency, then rebuild all touchscreen-derived views.
  if (state_.activeMemory >= 0) {
    state_.activeMemory = memoryStore_.findByFrequency(state_.frequencyHz);
  }
  if (state_.memoryCursor >= static_cast<int>(memoryStore_.count())) {
    state_.memoryCursor = memoryStore_.count() ? static_cast<int>(memoryStore_.count() - 1) : 0;
  }
  rebuildKnownTags();
  rebuildWorkingMemories();

  if (screen_ == Screen::Memories || screen_ == Screen::MemoryDetail ||
      screen_ == Screen::MemoryEdit || screen_ == Screen::TagFilter ||
      screen_ == Screen::Operate) {
    draw();
  }
}

String NbdUi::operateIdentityLine1() const {
  if (activePotaIndex_ >= 0 &&
      activePotaIndex_ < static_cast<int>(potaSource_.spots().size())) {
    const PotaSpot& p = potaSource_.spots()[activePotaIndex_];
    return String(p.activator) + " @ " + p.reference;
  }
  if (activeSotaIndex_ >= 0 &&
      activeSotaIndex_ < static_cast<int>(sotaSource_.spots().size())) {
    const SotaSpot& p = sotaSource_.spots()[activeSotaIndex_];
    return String(p.activator) + " @ " + p.reference;
  }

  if (state_.activeMemory >= 0 && state_.activeMemory < memoryStore_.count()) {
    const Memory* memory = memoryStore_.get(static_cast<size_t>(state_.activeMemory));
    if (memory) return String(memory->name);
  }

  return String("VFO ") + (state_.activeVfo == 0 ? "A" : "B");
}

String NbdUi::operateIdentityLine2() const {
  if (activePotaIndex_ >= 0 &&
      activePotaIndex_ < static_cast<int>(potaSource_.spots().size())) {
    return String(potaSource_.spots()[activePotaIndex_].tags);
  }
  if (activeSotaIndex_ >= 0 &&
      activeSotaIndex_ < static_cast<int>(sotaSource_.spots().size())) {
    return String(sotaSource_.spots()[activeSotaIndex_].tags);
  }

  if (state_.activeMemory >= 0 && state_.activeMemory < memoryStore_.count()) {
    const Memory* memory = memoryStore_.get(static_cast<size_t>(state_.activeMemory));
    if (memory) return String(memory->tags);
  }

  return "Working frequency";
}

size_t NbdUi::workingListCount() const {
  if (workingSource_ == WorkingSource::Pota) {
    return potaSource_.overflow() ? 0U : potaSource_.spots().size();
  }
  if (workingSource_ == WorkingSource::Sota) {
    return sotaSource_.overflow() ? 0U : sotaSource_.spots().size();
  }
  return workingOverflow_ ? 0U : workingMemories_.size();
}

bool NbdUi::workingSourceIsPota() const {
  return workingSource_ == WorkingSource::Pota;
}

bool NbdUi::workingSourceIsSota() const {
  return workingSource_ == WorkingSource::Sota;
}

String NbdUi::workingSourceName() const {
  if (workingSource_ == WorkingSource::Pota) return "POTA";
  if (workingSource_ == WorkingSource::Sota) return "SOTA";
  return "SD MEMORIES";
}

int NbdUi::workingPosition() const {
  if (workingSource_ == WorkingSource::Pota) {
    return activePotaIndex_ >= 0 ? activePotaIndex_ : potaCursor_;
  }
  if (workingSource_ == WorkingSource::Sota) {
    return activeSotaIndex_ >= 0 ? activeSotaIndex_ : sotaCursor_;
  }
  return workingPositionForDbIndex(state_.activeMemory >= 0 ? state_.activeMemory : state_.memoryCursor);
}

void NbdUi::webSetMemoryFilter(const std::vector<String>& tags, bool useOr, bool favoriteOnly) {
  stopScan();
  activeTags_.clear();

  // Normalize exactly as the CYD tag picker does: no '#', uppercase, unique.
  for (String tag : tags) {
    tag.trim();
    if (tag.startsWith("#")) tag.remove(0, 1);
    tag.toUpperCase();
    if (!tag.length()) continue;

    bool exists = false;
    for (const String& active : activeTags_) {
      if (active == tag) {
        exists = true;
        break;
      }
    }
    if (!exists) activeTags_.push_back(tag);
  }

  tagFilterOr_ = useOr;
  favoriteOnly_ = favoriteOnly;
  workingSource_ = WorkingSource::Memories;
  memoryPage_ = 0;
  tagPage_ = 0;
  rebuildWorkingMemories();

  Serial.printf("[web-working] source=memories filter=%s tags=%u favorite=%s matches=%u\n",
                tagFilterOr_ ? "OR" : "AND",
                static_cast<unsigned>(activeTags_.size()),
                favoriteOnly_ ? "yes" : "no",
                static_cast<unsigned>(workingMemories_.size()));

  if (screen_ == Screen::Memories || screen_ == Screen::TagFilter ||
      screen_ == Screen::Operate || screen_ == Screen::Sources) {
    draw();
  }
}

void NbdUi::webTuneMemory(int dbIndex) {
  stopScan();
  // Deliberately reuse the CYD recall path so frequency, mode, active-memory
  // context, CAT writes, and the return to OPERATE all behave identically.
  loadMemory(dbIndex);
}

void NbdUi::webStartScan(int direction) {
  const int requested = direction >= 0 ? 1 : -1;

  // Web scan buttons are stateful toggles. Pressing the active direction
  // stops scanning; pressing the other direction changes scan direction.
  if (scanActive_ && scanDirection_ == requested) {
    stopScan();
    return;
  }

  stopScan();
  startScan(requested);
}

void NbdUi::webStopScan() {
  stopScan();
}

void NbdUi::webSelectSdSource() {
  stopScan();
  workingSource_ = WorkingSource::Memories;
  activePotaIndex_ = -1;
  activeSotaIndex_ = -1;
  rebuildKnownTags();
  rebuildWorkingMemories();

  const int active = state_.activeMemory >= 0 ? state_.activeMemory : state_.memoryCursor;
  const int pos = workingPositionForDbIndex(active);
  memoryPage_ = pos >= 0 ? pos / 4 : 0;

  Serial.printf("[web-source] SD MEMORIES active working-set=%u filters=%u\n",
                static_cast<unsigned>(workingMemories_.size()),
                static_cast<unsigned>(activeTags_.size()));

  if (screen_ == Screen::Operate || screen_ == Screen::Memories ||
      screen_ == Screen::Sources || screen_ == Screen::PotaSpots) {
    draw();
  }
}

void NbdUi::webSetPotaFilters(const String& bands, const String& modes, const String& regions) {
  potaBandsWeb_ = bands.length() ? bands : "ALL";
  potaModesWeb_ = modes.length() ? modes : "ALL";
  potaRegionsWeb_ = regions.length() ? regions : "ALL";
  if (potaSource_.cacheValid()) {
    potaSource_.applyFilters(potaBandsWeb_, potaModesWeb_, potaRegionsWeb_);
    if (potaCursor_ >= static_cast<int>(potaSource_.spots().size())) potaCursor_ = 0;
  }
  if (screen_ == Screen::PotaSource) drawPotaSource();
}

bool NbdUi::webRefreshPota() {
  const bool refreshed = potaSource_.refresh();
  if (potaSource_.cacheValid()) {
    potaSource_.applyFilters(potaBandsWeb_, potaModesWeb_, potaRegionsWeb_);
    if (potaRefreshMinutes_ > 0)
      potaNextRefreshAt_ = millis() + static_cast<uint32_t>(potaRefreshMinutes_) * 60000UL;
  }
  if (screen_ == Screen::Sources || screen_ == Screen::PotaSource || screen_ == Screen::PotaSpots) draw();
  return refreshed || potaSource_.cacheValid();
}

bool NbdUi::webFetchPota() {
  stopScan();
  const bool ok = potaSource_.fetch(potaBandsWeb_, potaModesWeb_, potaRegionsWeb_);
  if (potaSource_.cacheValid() && potaRefreshMinutes_ > 0)
    potaNextRefreshAt_ = millis() + static_cast<uint32_t>(potaRefreshMinutes_) * 60000UL;
  potaPage_ = 0;

  if (ok) {
    workingSource_ = WorkingSource::Pota;
    activePotaIndex_ = -1;
    potaCursor_ = 0;
    Serial.printf("[web-source] POTA active spots=%u bands=%s modes=%s regions=%s\n",
                  static_cast<unsigned>(potaSource_.spots().size()),
                  potaBandsWeb_.c_str(), potaModesWeb_.c_str(), potaRegionsWeb_.c_str());
  }

  if (screen_ == Screen::Operate || screen_ == Screen::Sources ||
      screen_ == Screen::PotaSource || screen_ == Screen::PotaSpots) {
    draw();
  }
  return ok;
}

bool NbdUi::webUseCachedPota() {
  if (potaSource_.spots().empty() || potaSource_.overflow()) return false;
  stopScan();
  workingSource_ = WorkingSource::Pota;
  activePotaIndex_ = -1;
  activeSotaIndex_ = -1;
  if (potaCursor_ < 0 || potaCursor_ >= static_cast<int>(potaSource_.spots().size())) potaCursor_ = 0;
  potaPage_ = potaCursor_ / 4;
  if (screen_ == Screen::Operate || screen_ == Screen::Sources ||
      screen_ == Screen::PotaSource || screen_ == Screen::PotaSpots) {
    draw();
  }
  return true;
}

void NbdUi::webSetPotaRefreshMinutes(uint16_t minutes) {
  if (minutes != 0 && minutes != 5 && minutes != 10 && minutes != 15 &&
      minutes != 30 && minutes != 60) minutes = 5;
  potaRefreshMinutes_ = minutes;
  Preferences prefs;
  if (prefs.begin("nbd-ui", false)) {
    prefs.putUShort("pota_refresh", potaRefreshMinutes_);
    prefs.end();
  }
  potaNextRefreshAt_ = (minutes > 0 && potaSource_.cacheValid())
      ? millis() + static_cast<uint32_t>(minutes) * 60000UL : 0;
}

uint32_t NbdUi::potaLastRefreshAgeSeconds() const {
  if (!potaSource_.cacheValid()) return 0;
  return (millis() - potaSource_.lastRefreshMillis()) / 1000UL;
}

uint32_t NbdUi::potaNextRefreshSeconds() const {
  if (potaRefreshMinutes_ == 0 || potaNextRefreshAt_ == 0) return 0;
  const int32_t remaining = static_cast<int32_t>(potaNextRefreshAt_ - millis());
  return remaining > 0 ? static_cast<uint32_t>(remaining) / 1000UL : 0;
}

void NbdUi::webSetSotaFilters(const String& bands, const String& modes, const String& regions) {
  sotaBandsWeb_ = bands.length() ? bands : "ALL";
  sotaModesWeb_ = modes.length() ? modes : "ALL";
  sotaRegionsWeb_ = regions.length() ? regions : "ALL";
  if (sotaSource_.cacheValid()) {
    sotaSource_.applyFilters(sotaBandsWeb_, sotaModesWeb_, sotaRegionsWeb_);
    if (sotaCursor_ >= static_cast<int>(sotaSource_.spots().size())) sotaCursor_ = 0;
  }
  if (screen_ == Screen::SotaSource) drawSotaSource();
}

bool NbdUi::webRefreshSota() {
  const bool refreshed = sotaSource_.refresh();
  if (sotaSource_.cacheValid()) {
    sotaSource_.applyFilters(sotaBandsWeb_, sotaModesWeb_, sotaRegionsWeb_);
    if (sotaRefreshMinutes_ > 0)
      sotaNextRefreshAt_ = millis() + static_cast<uint32_t>(sotaRefreshMinutes_) * 60000UL;
  }
  if (screen_ == Screen::Sources || screen_ == Screen::SotaSource || screen_ == Screen::SotaSpots) draw();
  return refreshed || sotaSource_.cacheValid();
}

bool NbdUi::webFetchSota() {
  stopScan();
  const bool ok = sotaSource_.fetch(sotaBandsWeb_, sotaModesWeb_, sotaRegionsWeb_);
  if (sotaSource_.cacheValid() && sotaRefreshMinutes_ > 0)
    sotaNextRefreshAt_ = millis() + static_cast<uint32_t>(sotaRefreshMinutes_) * 60000UL;
  sotaPage_ = 0;
  if (ok) {
    workingSource_ = WorkingSource::Sota;
    activeSotaIndex_ = -1; activePotaIndex_ = -1; sotaCursor_ = 0;
  }
  if (screen_ == Screen::Operate || screen_ == Screen::Sources ||
      screen_ == Screen::SotaSource || screen_ == Screen::SotaSpots) draw();
  return ok;
}

bool NbdUi::webUseCachedSota() {
  if (sotaSource_.spots().empty() || sotaSource_.overflow()) return false;
  stopScan(); workingSource_ = WorkingSource::Sota;
  activePotaIndex_ = -1; activeSotaIndex_ = -1;
  if (sotaCursor_ < 0 || sotaCursor_ >= static_cast<int>(sotaSource_.spots().size())) sotaCursor_ = 0;
  sotaPage_ = sotaCursor_ / 4;
  return true;
}

void NbdUi::webSetSotaRefreshMinutes(uint16_t minutes) {
  if (minutes != 0 && minutes != 5 && minutes != 10 && minutes != 15 && minutes != 30 && minutes != 60) minutes = 5;
  sotaRefreshMinutes_ = minutes;
  Preferences prefs;
  if (prefs.begin("nbd-ui", false)) { prefs.putUShort("sota_refresh", minutes); prefs.end(); }
  sotaNextRefreshAt_ = (minutes > 0 && sotaSource_.cacheValid())
      ? millis() + static_cast<uint32_t>(minutes) * 60000UL : 0;
}

uint32_t NbdUi::sotaLastRefreshAgeSeconds() const {
  if (!sotaSource_.cacheValid()) return 0;
  return (millis() - sotaSource_.lastRefreshMillis()) / 1000UL;
}

uint32_t NbdUi::sotaNextRefreshSeconds() const {
  if (sotaRefreshMinutes_ == 0 || sotaNextRefreshAt_ == 0) return 0;
  const int32_t remaining = static_cast<int32_t>(sotaNextRefreshAt_ - millis());
  return remaining > 0 ? static_cast<uint32_t>(remaining) / 1000UL : 0;
}

void NbdUi::webTuneWorkingPosition(int position) {
  stopScan();
  if (position < 0) return;

  if (workingSource_ == WorkingSource::Pota) {
    if (position >= static_cast<int>(potaSource_.spots().size())) return;
    loadPotaSpot(position);
    go(Screen::Operate);
    return;
  }
  if (workingSource_ == WorkingSource::Sota) {
    if (position >= static_cast<int>(sotaSource_.spots().size())) return;
    loadSotaSpot(position);
    go(Screen::Operate);
    return;
  }

  if (workingOverflow_ || position >= static_cast<int>(workingMemories_.size())) return;
  loadMemory(workingMemories_[position]);
}

void NbdUi::webStepWorkingMemory(int direction) {
  stopScan();
  stepWorkingMemory(direction >= 0 ? 1 : -1);
}

bool NbdUi::webSetFrequency(uint32_t hz) {
  if (!G106Controller::frequencySupported(hz)) {
    Serial.printf("[web-radio] rejected frequency=%lu outside G106 HF range\n",
                  static_cast<unsigned long>(hz));
    return false;
  }
  stopScan();
  const bool hadListContext =
    state_.activeMemory >= 0 || activePotaIndex_ >= 0 || activeSotaIndex_ >= 0;
  setDisplayedFrequency(hz, true);
  rigFrequencyTargetHz_ = hz;
  rigFrequencyGuardUntil_ = millis() + RIG_FREQUENCY_GUARD_MS;
  rigFrequencyGuardActive_ = true;
  g106_.setFrequency(hz);
  if (screen_ == Screen::Operate) refreshOperateDynamic(true, false, hadListContext);
  Serial.printf("[web-radio] frequency=%lu\n", static_cast<unsigned long>(hz));
  return true;
}

void NbdUi::webSetMode(G106Mode mode) {
  stopScan();
  const bool hadListContext =
    state_.activeMemory >= 0 || activePotaIndex_ >= 0 || activeSotaIndex_ >= 0;
  setDisplayedMode(mode, true);
  rigModeTarget_ = mode;
  rigModeGuardUntil_ = millis() + RIG_MODE_GUARD_MS;
  rigModeGuardActive_ = true;
  g106_.setMode(mode);
  if (screen_ == Screen::Operate) refreshOperateDynamic(false, true, hadListContext);
  Serial.printf("[web-radio] mode=%s\n", modeLabel(mode));
}

void NbdUi::webVfoButtonPressed() {
  stopScan();

  const bool inWorkingContext =
      state_.activeMemory >= 0 || activePotaIndex_ >= 0 || activeSotaIndex_ >= 0;

  // Browser RIG context selector: VFO A -> VFO B -> current working list -> VFO A.
  // The proven TFT VFO button behavior is intentionally left unchanged.
  if (inWorkingContext) {
    state_.activeVfo = 0;
    g106_.selectVfo(0);
    restoreActiveVfo();
    Serial.printf("[web-vfo] context=VFO A %lu Hz %s\n",
                  static_cast<unsigned long>(state_.frequencyHz), modeLabel(state_.mode));
    if (screen_ == Screen::Operate) refreshOperateDynamic(true, true, true);
    return;
  }

  if (state_.activeVfo == 0) {
    toggleVfo();
    return;
  }

  // VFO B -> MEM/current source. Re-enter the cursor position when it is still
  // in the filtered working set, otherwise start at the first visible item.
  const size_t count = workingListCount();
  if (count == 0) {
    Serial.println("[web-vfo] working list empty; staying on VFO B");
    return;
  }

  int position = workingPosition();
  if (position < 0 || position >= static_cast<int>(count)) position = 0;
  webTuneWorkingPosition(position);
  Serial.printf("[web-vfo] context=%s position=%d/%u\n",
                workingSourceName().c_str(), position + 1, static_cast<unsigned>(count));
}

void NbdUi::webSetG106Link(bool enabled) {
  g106_.setLinkEnabled(enabled);
  if (screen_ == Screen::G106Connection) drawG106Connection();
  Serial.printf("[web-radio] link=%s\n", enabled ? "on" : "off");
}

void NbdUi::webSyncG106() {
  g106_.syncNow();
  Serial.println("[web-radio] sync");
}

void NbdUi::setRadioProfile(RadioModel model) {
  g106_.setRadioProfile(model);
  Preferences prefs;
  if (prefs.begin("nbd-ui", false)) {
    prefs.putUChar("radio_prof", model == RadioModel::G106 ? 1 : (model == RadioModel::G90 ? 2 : 0));
    prefs.end();
  }
  if (g106_.linkEnabled()) g106_.syncNow();
  Serial.printf("[radio-profile] %s\n", model == RadioModel::UNKNOWN ? "AUTO" : radioModelLabel(model));
}

void NbdUi::drawG106Connection() {
  clear();
  header("RADIO CONNECTION");

  const bool link = g106_.linkEnabled();
  const bool connected = g106_.connected();
  const RadioModel profile = g106_.radioProfile();

  text("RADIO PROFILE", 12, 48, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);
  button(Rect{6, 58, 72, 38}, "AUTO", profile == RadioModel::UNKNOWN);
  button(Rect{84, 58, 72, 38}, "G106", profile == RadioModel::G106);
  button(Rect{162, 58, 72, 38}, "G90", profile == RadioModel::G90);

  text("CAT LINK", 12, 104, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);
  button(Rect{12, 112, 216, 36}, link ? "LINK ON" : "LINK OFF", link);

  text("RADIO STATE", 12, 156, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);
  String stateLabel = connected ? String(profile == RadioModel::UNKNOWN ? "XIEGU" : radioModelLabel(profile)) + " OK - SYNC NOW" : "SYNC NOW";
  button(Rect{12, 164, 216, 36}, stateLabel.c_str(), connected);

  text("CAT FRAME LOG", 12, 208, theme_.fonts.small, theme_.colors.textDim, ML_DATUM);
  button(Rect{12, 216, 216, 36}, g106_.catLog() ? "LOG ON" : "LOG OFF", g106_.catLog());

  const uint16_t statusColor = connected ? theme_.colors.primary : theme_.colors.textDim;
  String status = !link ? "Hardware writes are disabled" : (connected ? String("Connected at CI-V 0x") + String(g106_.radioAddress(), HEX) : "Waiting for compatible Xiegu reply");
  text(status, W / 2, 270, theme_.fonts.small, statusColor, MC_DATUM);
  text(profile == RadioModel::UNKNOWN ? "AUTO uses common modes" : "Profile controls available modes", W / 2, 292, theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
  text("P3 / 19200 8N1", W / 2, 308, theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
}

void NbdUi::drawAboutContent() {
  text("MemPuck", W / 2, 60, theme_.fonts.heading, theme_.colors.primary, MC_DATUM);
  text("G-Series Radio Controller", W / 2, 86, theme_.fonts.small, theme_.colors.textDim, MC_DATUM);

  text(String("Firmware  ") + NBD106_VERSION + "  " + NBD106_VERSION_NOTE, 12, 120, theme_.fonts.small, theme_.colors.primary, ML_DATUM);
  text("Hardware  CYD", 12, 142, theme_.fonts.small, theme_.colors.primary, ML_DATUM);

  text("Designed by", W / 2, 184, theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
  text("Mark Zimmerman, N5NBD", W / 2, 207, theme_.fonts.body, theme_.colors.primary, MC_DATUM);

  text("Software developed with", W / 2, 245, theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
  text("OpenAI / ChatGPT", W / 2, 267, theme_.fonts.body, theme_.colors.primary, MC_DATUM);
}

void NbdUi::drawBootSplash() {
  clear();
  drawAboutContent();
}

void NbdUi::drawAbout() {
  clear();
  header("ABOUT");
  drawAboutContent();
}

void NbdUi::drawPlaceholder() {
  clear();
  header(placeholderTitle_.c_str());
  text("This setting is intentionally", W / 2, 115, theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
  text("a stub in the UI bootstrap.", W / 2, 140, theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
  text("No radio command sent.", W / 2, 185, theme_.fonts.small, theme_.colors.primary, MC_DATUM);
}

void NbdUi::beginTouchCalibration() {
  calibrating_ = true;
  calStep_ = 0;
  calArmed_ = false;
  calArmAt_ = millis() + 500;
  touchCal_.valid = false;
  screen_ = Screen::TouchCalibration;
  drawTouchCalibration();
}

void NbdUi::recordCalibrationPoint(int16_t rawX, int16_t rawY) {
  if (!calibrating_ || calStep_ < 0 || calStep_ >= 4) return;

  calRawX_[calStep_] = rawX;
  calRawY_[calStep_] = rawY;

  Serial.printf("[touch-cal] point %d raw=(%d,%d)\\n",
                calStep_, rawX, rawY);

  ++calStep_;
  if (calStep_ >= 4) {
    finishTouchCalibration();
  } else {
    armNextCalibrationPoint();
    drawTouchCalibration();
  }
}

void NbdUi::armNextCalibrationPoint() {
  // Require the panel to be released and remain released briefly before
  // accepting another point. Prevents one physical touch/release from being
  // sampled again as the next corner.
  calArmed_ = false;
  calArmAt_ = millis() + 450;
}

void NbdUi::finishTouchCalibration() {
  // Targets are TL, TR, BR, BL. Determine which raw axis corresponds most
  // strongly to logical X, then solve the raw coordinates of the *actual*
  // screen edges from the inset target coordinates.
  int dxRawX = abs(calRawX_[1] - calRawX_[0]) + abs(calRawX_[2] - calRawX_[3]);
  int dxRawY = abs(calRawY_[1] - calRawY_[0]) + abs(calRawY_[2] - calRawY_[3]);
  touchCal_.swapAxes = dxRawY > dxRawX;

  long hx0, hx1, vy0, vy1;

  if (!touchCal_.swapAxes) {
    hx0 = (calRawX_[0] + calRawX_[3]) / 2;
    hx1 = (calRawX_[1] + calRawX_[2]) / 2;
    vy0 = (calRawY_[0] + calRawY_[1]) / 2;
    vy1 = (calRawY_[3] + calRawY_[2]) / 2;
  } else {
    hx0 = (calRawY_[0] + calRawY_[3]) / 2;
    hx1 = (calRawY_[1] + calRawY_[2]) / 2;
    vy0 = (calRawX_[0] + calRawX_[1]) / 2;
    vy1 = (calRawX_[3] + calRawX_[2]) / 2;
  }

  // Extrapolate from the inset target rectangle to logical screen corners.
  // This is the piece the previous wizard was missing.
  const long leftX   = CAL_TARGET_X[0];
  const long rightX  = CAL_TARGET_X[1];
  const long topY    = CAL_TARGET_Y[0];
  const long bottomY = CAL_TARGET_Y[3];

  long rawAtLeftEdge  = hx0 + (hx1 - hx0) * (0 - leftX) / (rightX - leftX);
  long rawAtRightEdge = hx0 + (hx1 - hx0) * ((W - 1) - leftX) / (rightX - leftX);
  long rawAtTopEdge   = vy0 + (vy1 - vy0) * (0 - topY) / (bottomY - topY);
  long rawAtBottomEdge= vy0 + (vy1 - vy0) * ((H - 1) - topY) / (bottomY - topY);

  // XPT2046 is a 12-bit converter. Keep extrapolated endpoints sane while
  // still allowing the inset-target math to reach the physical panel edges.
  rawAtLeftEdge   = constrain(rawAtLeftEdge,   0L, 4095L);
  rawAtRightEdge  = constrain(rawAtRightEdge,  0L, 4095L);
  rawAtTopEdge    = constrain(rawAtTopEdge,    0L, 4095L);
  rawAtBottomEdge = constrain(rawAtBottomEdge, 0L, 4095L);

  touchCal_.rawXMin = min(rawAtLeftEdge, rawAtRightEdge);
  touchCal_.rawXMax = max(rawAtLeftEdge, rawAtRightEdge);
  touchCal_.rawYMin = min(rawAtTopEdge, rawAtBottomEdge);
  touchCal_.rawYMax = max(rawAtTopEdge, rawAtBottomEdge);
  touchCal_.invertX = rawAtRightEdge < rawAtLeftEdge;
  touchCal_.invertY = rawAtBottomEdge < rawAtTopEdge;

  touchCal_.valid = true;
  touchCalStore_.save(touchCal_);

  Serial.printf("[touch-cal] SAVED swap=%d invX=%d invY=%d x=%d..%d y=%d..%d\n",
                touchCal_.swapAxes, touchCal_.invertX, touchCal_.invertY,
                touchCal_.rawXMin, touchCal_.rawXMax,
                touchCal_.rawYMin, touchCal_.rawYMax);

  calibrating_ = false;
  screen_ = Screen::Operate;
  draw();
}

void NbdUi::mapTouch(int16_t rawX, int16_t rawY, int16_t& x, int16_t& y) const {
  long srcX = touchCal_.swapAxes ? rawY : rawX;
  long srcY = touchCal_.swapAxes ? rawX : rawY;

  long mappedX = map(srcX,
                     touchCal_.rawXMin, touchCal_.rawXMax,
                     0, W - 1);
  long mappedY = map(srcY,
                     touchCal_.rawYMin, touchCal_.rawYMax,
                     0, H - 1);

  if (touchCal_.invertX) mappedX = (W - 1) - mappedX;
  if (touchCal_.invertY) mappedY = (H - 1) - mappedY;

  x = constrain(static_cast<int>(mappedX), 0, W - 1);
  y = constrain(static_cast<int>(mappedY), 0, H - 1);
}

void NbdUi::drawTouchCalibration() {
  clear();

  text("TOUCH CALIBRATION", W / 2, 28,
       theme_.fonts.title, theme_.colors.primary, MC_DATUM);
  text("Tap the amber target", W / 2, 52,
       theme_.fonts.small, theme_.colors.textDim, MC_DATUM);

  int step = constrain(calStep_, 0, 3);
  int16_t x = CAL_TARGET_X[step];
  int16_t y = CAL_TARGET_Y[step];

  tft_.drawCircle(x, y, 12, theme_.colors.primary);
  tft_.drawCircle(x, y, 13, theme_.colors.primary);
  tft_.drawFastHLine(x - 18, y, 37, theme_.colors.primary);
  tft_.drawFastVLine(x, y - 18, 37, theme_.colors.primary);

  text(String(step + 1) + " / 4", W / 2, 178,
       theme_.fonts.heading, theme_.colors.primary, MC_DATUM);

  if (calArmed_) {
    text("Touch and release", W / 2, 210,
         theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
  } else {
    text("Release... next point", W / 2, 210,
         theme_.fonts.small, theme_.colors.textDim, MC_DATUM);
  }
}


} // namespace nbd
