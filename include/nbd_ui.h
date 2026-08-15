#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "nbd_touch.h"
#include "nbd_touch_cal.h"
#include "nbd_frequency_font.h"
#include "nbd_frequency_wheel.h"
#include "nbd_board.h"
#include "nbd_model.h"
#include "nbd_theme.h"
#include "g106_controller.h"
#include "nbd_osk.h"
#include "nbd_memory_store.h"
#include "nbd_pota_source.h"
#include "nbd_sota_source.h"
#include <WiFi.h>
#include <vector>

namespace nbd {

class NbdUi {
public:
  struct Rect {
    int16_t x, y, w, h;
    bool contains(int16_t px, int16_t py) const {
      return px >= x && py >= y && px < (x + w) && py < (y + h);
    }
  };

  NbdUi(TFT_eSPI& display, NbdTouch& touch, G106Controller& g106);
  void begin();
  void tick();

  // Shared model access for the embedded web UI. The web layer operates on
  // the same persistent store/state as the touchscreen; it does not keep a
  // second copy of radio memories.
  MemoryStore& memoryStore() { return memoryStore_; }
  const MemoryStore& memoryStore() const { return memoryStore_; }
  const AppState& appState() const { return state_; }
  void webMemoryStoreChanged();
  bool webSetFrequency(uint32_t hz);
  void webSetMode(G106Mode mode);
  void webVfoButtonPressed();
  void webSetG106Link(bool enabled);
  void webSyncG106();
  void setRadioProfile(RadioModel model);

  // Shared working-list state. Both the CYD and browser operate on these
  // exact filters; the browser does not maintain an independent tag session.
  const std::vector<String>& activeTags() const { return activeTags_; }
  bool tagFilterOr() const { return tagFilterOr_; }
  bool favoriteFilter() const { return favoriteOnly_; }
  const std::vector<String>& knownTags() const { return knownTags_; }
  size_t workingListCount() const;
  bool workingSourceIsPota() const;
  const std::vector<int>& workingMemoryIndexes() const { return workingMemories_; }
  const std::vector<PotaSpot>& workingPotaSpots() const { return potaSource_.spots(); }
  bool workingMemoryOverflow() const { return workingOverflow_; }
  String workingSourceName() const;
  int workingPosition() const;
  void webSetMemoryFilter(const std::vector<String>& tags, bool useOr, bool favoriteOnly);
  void webTuneMemory(int dbIndex);
  void webStepWorkingMemory(int direction);
  void webStartScan(int direction);
  void webStopScan();
  void webTuneWorkingPosition(int position);

  // Shared source controls for browser/CYD.
  void webSelectSdSource();
  void webSetPotaFilters(const String& bands, const String& modes, const String& regions);
  bool webFetchPota();
  bool webRefreshPota();
  bool webUseCachedPota();
  void webSetPotaRefreshMinutes(uint16_t minutes);

  void webSetSotaFilters(const String& bands, const String& modes, const String& regions);
  bool webFetchSota();
  bool webRefreshSota();
  bool webUseCachedSota();
  void webSetSotaRefreshMinutes(uint16_t minutes);

  int potaBandIndex() const { return potaBandIndex_; }
  int potaModeIndex() const { return potaModeIndex_; }
  String potaBandsWeb() const { return potaBandsWeb_; }
  String potaModesWeb() const { return potaModesWeb_; }
  String potaRegionsWeb() const { return potaRegionsWeb_; }
  size_t potaSpotCount() const { return potaSource_.spots().size(); }
  bool potaOverflow() const { return potaSource_.overflow(); }
  String potaStatus() const { return potaSource_.status(); }
  bool potaCacheValid() const { return potaSource_.cacheValid(); }
  size_t potaCachedCount() const { return potaSource_.cachedCount(); }
  bool potaCacheOverflow() const { return potaSource_.cacheOverflow(); }
  uint16_t potaRefreshMinutes() const { return potaRefreshMinutes_; }
  uint32_t potaLastRefreshAgeSeconds() const;
  uint32_t potaNextRefreshSeconds() const;
  String sotaBandsWeb() const { return sotaBandsWeb_; }
  String sotaModesWeb() const { return sotaModesWeb_; }
  String sotaRegionsWeb() const { return sotaRegionsWeb_; }
  size_t sotaSpotCount() const { return sotaSource_.spots().size(); }
  bool sotaOverflow() const { return sotaSource_.overflow(); }
  String sotaStatus() const { return sotaSource_.status(); }
  bool sotaCacheValid() const { return sotaSource_.cacheValid(); }
  size_t sotaCachedCount() const { return sotaSource_.cachedCount(); }
  bool sotaCacheOverflow() const { return sotaSource_.cacheOverflow(); }
  uint16_t sotaRefreshMinutes() const { return sotaRefreshMinutes_; }
  uint32_t sotaLastRefreshAgeSeconds() const;
  uint32_t sotaNextRefreshSeconds() const;
  const std::vector<SotaSpot>& workingSotaSpots() const { return sotaSource_.spots(); }
  bool workingSourceIsSota() const;
  bool scanActive() const { return scanActive_; }
  int scanDirection() const { return scanDirection_; }
  bool vfoContextActive() const { return state_.activeMemory < 0 && activePotaIndex_ < 0 && activeSotaIndex_ < 0; }
  String operateIdentityLine1() const;
  String operateIdentityLine2() const;

  uint8_t themeIndex() const { return themeIndex_; }
  const char* themeName() const { return theme_.name; }
  void webSetThemeIndex(uint8_t index);

  uint8_t brightnessPercent() const { return brightnessPercent_; }
  void webSetBrightness(uint8_t percent);

  bool webServerEnabled() const { return webServerEnabled_; }
  void setWebServerEnabled(bool enabled) { webServerEnabled_ = enabled; }

  bool accessPointRunning() const { return wifiApRunning_; }
  String accessPointSsid() const { return wifiApSsid_; }
  String accessPointIp() const { return wifiApRunning_ ? WiFi.softAPIP().toString() : String(); }
  String wifiStatusText() const;
  String wifiDetailText() const;
  String wifiFallbackReason() const { return wifiFallbackReason_; }
  String savedWifiSsid() const { return wifiSavedSsid_; }
  String hostName() const { return wifiHostName_; }
  String mdnsAddress() const { return wifiHostName_ + ".local"; }
  void webSetAccessPoint(bool enabled);
  void webForgetWiFi();
  bool webSetWiFiCredentials(const String& ssid, const String& password);
  bool webSetHostName(const String& hostName, String& error);
  void webSetAudio(int volume, bool muted, RxFrontEnd frontEnd);

  float scanDwellSeconds() const { return static_cast<float>(scanDwellMs_) / 1000.0f; }
  void webSetScanDwellSeconds(float seconds);

private:
  enum class Screen : uint8_t {
    Operate,
    Frequency,
    Memories,
    MemoryDetail,
    MemoryEdit,
    MemoryTextEdit,
    TagFilter,
    Mode,
    Audio,
    Brightness,
    ScanDwell,
    Settings,
    G106Connection,
    WiFiSettings,
    WiFiScan,
    WiFiPassword,
    WebInterface,
    Sources,
    PotaSource,
    PotaSpots,
    SotaSource,
    SotaSpots,
    About,
    Placeholder,
    TouchCalibration
  };

  TFT_eSPI& tft_;
  NbdTouch& touch_;
  G106Controller& g106_;
  Theme theme_ = NBD_AMBER;
  uint8_t themeIndex_ = 0;
  AppState state_;
  uint32_t g106RevisionSeen_ = 0;
  uint32_t g106FrequencyRevisionSeen_ = 0;
  uint32_t g106ModeRevisionSeen_ = 0;
  uint32_t g106AfGainRevisionSeen_ = 0;
  uint32_t g106FrontEndRevisionSeen_ = 0;
  Screen screen_ = Screen::Operate;
  Screen detailReturn_ = Screen::Operate;

  TouchCalibration touchCal_;
  TouchCalStore touchCalStore_;
  bool calibrating_ = false;
  bool calArmed_ = false;
  uint32_t calArmAt_ = 0;
  int calStep_ = 0;
  int16_t calRawX_[4] = {0,0,0,0};
  int16_t calRawY_[4] = {0,0,0,0};

  MemoryStore memoryStore_;
  PotaSource potaSource_;
  SotaSource sotaSource_;
  int activePotaIndex_ = -1;
  int potaCursor_ = 0;
  int potaPage_ = 0;
  int potaBandIndex_ = 0;
  int potaModeIndex_ = 0;
  String potaBandsWeb_ = "ALL";
  String potaModesWeb_ = "ALL";
  String potaRegionsWeb_ = "ALL";
  uint16_t potaRefreshMinutes_ = 5;
  uint32_t potaNextRefreshAt_ = 0;
  int activeSotaIndex_ = -1;
  int sotaCursor_ = 0;
  int sotaPage_ = 0;
  String sotaBandsWeb_ = "ALL";
  String sotaModesWeb_ = "ALL";
  String sotaRegionsWeb_ = "ALL";
  uint16_t sotaRefreshMinutes_ = 5;
  uint32_t sotaNextRefreshAt_ = 0;
  enum class WorkingSource : uint8_t { Memories, Pota, Sota };
  WorkingSource workingSource_ = WorkingSource::Memories;

  int detailMemory_ = 0;

  static constexpr size_t MAX_WORKING_MEMORIES = 96;
  std::vector<int> workingMemories_;
  bool workingOverflow_ = false;
  int memoryPage_ = 0;
  std::vector<String> activeTags_;
  std::vector<String> knownTags_;
  int tagPage_ = 0;
  bool tagFilterOr_ = false;  // false=AND, true=OR
  bool favoriteOnly_ = false; // browser LIST FAV filter; shared working set follows it

  struct TagChip {
    int index = -1;
    Rect rect{0,0,0,0};
  };

  Memory editMemory_{};
  int editMemoryIndex_ = -1;
  bool editMemoryIsNew_ = false;
  enum class MemoryTextField : uint8_t { Name, Tags };
  MemoryTextField memoryTextField_ = MemoryTextField::Name;
  String memoryTextEntry_;
  size_t memoryTextCursor_ = 0;
  size_t wifiPasswordCursor_ = 0;
  bool textCursorVisible_ = true;
  uint32_t textCursorToggleAt_ = 0;
  int pendingMemory_ = -1;
  uint32_t pendingMemoryAt_ = 0;
  static constexpr uint32_t DOUBLE_TAP_MS = 280;

  bool scanActive_ = false;
  int scanDirection_ = 0;
  uint32_t scanNextAt_ = 0;
  uint16_t scanDwellMs_ = 2000;
  uint32_t workingRecallGuardUntil_ = 0;
  static constexpr uint32_t WORKING_RECALL_GUARD_MS = 500;

  // Web/RIG commands update the UI optimistically before the G106 has had
  // time to return the new state.  A poll reply for the previous state can
  // therefore arrive after the command and must not be published back to the
  // client as though the radio had reverted.  Keep the commanded target
  // authoritative for a short confirmation window, ending early as soon as
  // matching CAT readback arrives.
  bool rigFrequencyGuardActive_ = false;
  uint32_t rigFrequencyTargetHz_ = 0;
  uint32_t rigFrequencyGuardUntil_ = 0;
  bool rigModeGuardActive_ = false;
  G106Mode rigModeTarget_ = G106Mode::USB;
  uint32_t rigModeGuardUntil_ = 0;
  static constexpr uint32_t RIG_FREQUENCY_GUARD_MS = 750;
  static constexpr uint32_t RIG_MODE_GUARD_MS = 1500;

  static constexpr uint32_t LONG_PRESS_MS = 650;

  bool wasTouched_ = false;
  uint32_t touchStartedAt_ = 0;
  int16_t touchX_ = 0;
  int16_t touchY_ = 0;
  int16_t rawX_ = 0;
  int16_t rawY_ = 0;

  String freqEntry_;
  bool freqEntryStarted_ = false;
  bool entryError_ = false;
  String placeholderTitle_;
  bool noticeModalVisible_ = false;
  String noticeModalTitle_;
  String noticeModalLine1_;
  String noticeModalLine2_;
  uint8_t brightnessPercent_ = 100;

  OnScreenKeyboard osk_;
  String wifiSavedSsid_;
  String wifiSavedPassword_;
  String wifiSelectedSsid_;
  String wifiPasswordEntry_;
  bool wifiSelectedOpen_ = false;
  bool wifiApRunning_ = false;
  bool webServerEnabled_ = true;
  String wifiApSsid_;
  String wifiHostName_;
  bool mdnsRunning_ = false;
  wl_status_t wifiStatusSeen_ = WL_IDLE_STATUS;
  uint32_t wifiConnectStartedAt_ = 0;
  uint32_t wifiLastRetryAt_ = 0;
  uint32_t wifiApRestartAt_ = 0;
  String wifiFallbackReason_;
  static constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 15000;
  static constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 60000;
  int wifiScanCount_ = 0;
  int wifiScanPage_ = 0;
  static constexpr int WIFI_SCAN_MAX = 16;
  static constexpr int WIFI_SCAN_PAGE_SIZE = 4;
  String wifiScanSsid_[WIFI_SCAN_MAX];
  int32_t wifiScanRssi_[WIFI_SCAN_MAX] = {0};
  bool wifiScanOpen_[WIFI_SCAN_MAX] = {false};

  FrequencyWheel frequencyWheels_[8] = {
    {2,   0, 10000000UL},
    {28,  1,  1000000UL},
    {68,  2,   100000UL},
    {94,  3,    10000UL},
    {120, 4,     1000UL},
    {160, 5,      100UL},
    {186, 6,       10UL},
    {212, 7,        1UL}
  };

  int spinnerFlashDigit_ = -1;
  int spinnerFlashDirection_ = 0;
  uint32_t spinnerFlashUntil_ = 0;

  // Operate-screen cache. CAT polling must never repaint the whole window.
  bool operateCacheValid_ = false;
  uint32_t operateFrequencyDrawn_ = 0;
  G106Mode operateModeDrawn_ = G106Mode::USB;
  int operateSpinnerFlashDrawn_ = -1;

  void pollTouch();
  void handleTap(int16_t x, int16_t y, uint32_t heldMs);
  void handlePendingSingleTap();
  void goBack();

  void beginTouchCalibration();
  void recordCalibrationPoint(int16_t rawX, int16_t rawY);
  void armNextCalibrationPoint();
  void finishTouchCalibration();
  void mapTouch(int16_t rawX, int16_t rawY, int16_t& x, int16_t& y) const;

  void draw();
  void drawOperate();
  void drawOperateFrequency(bool force = false);
  void drawOperateMode(bool force = false);
  void drawOperateSourceStatus();
  void drawOperateIdentityAndNav();
  void refreshOperateDynamic(bool frequency, bool mode, bool context);
  void invalidateOperateCache();
  void drawFrequency();
  void drawMemories();
  void drawMemoryDetail();
  void drawMemoryEdit();
  void drawMemoryTextEdit();
  void drawMemoryTextInputLine();
  void drawTagFilter();
  void drawMode();
  void drawAudio();
  void drawBrightness();
  void drawScanDwell();
  void drawSettings();
  void drawG106Connection();
  void drawWiFiSettings();
  void drawWiFiScan();
  void drawWiFiPassword();
  void drawWebInterface();
  void drawSources();
  void drawPotaSource();
  void drawPotaSpots();
  void drawSotaSource();
  void drawSotaSpots();
  void drawWiFiPasswordInputLine();
  void drawAbout();
  void drawAboutContent();
  void drawBootSplash();
  void drawPlaceholder();
  void drawTouchCalibration();

  void clear();
  void header(const char* title, bool back = true);
  void text(const String& s, int16_t x, int16_t y, uint8_t font, uint16_t color, uint8_t datum = TL_DATUM);
  void frequencyText(const String& s, int16_t x, int16_t y, uint16_t color, uint8_t datum = MC_DATUM);
  void drawFrequencySpinner(uint32_t hz);
  void drawModeStrip();
  bool handleModeStripTap(int16_t x, int16_t y);
  void drawFrequencyGlyph(char c, int16_t x, int16_t y, uint16_t color, uint16_t bg);
  bool handleFrequencySpinnerTap(int16_t x, int16_t y);
  void nudgeFrequencyDigit(int digitIndex, int direction);
  void button(const Rect& r, const char* label, bool filled = false, bool error = false);
  void row(const Rect& r, const char* label, const char* value = nullptr);
  void backButton();
  void separator(int16_t y);
  void drawWaiting(const String& detail);
  void showPotaFailureModal(bool retainedCache);
  void drawNoticeModal();
  void cycleTheme();
  void applyBrightness();
  void setBrightness(uint8_t percent, bool persist = true);
  void setScanDwellSeconds(uint8_t seconds, bool persist = true);
  void setScanDwellMilliseconds(uint16_t milliseconds, bool persist = true);

  void beginWiFi();
  void wifiTick();
  void startAccessPoint();
  void stopAccessPoint();
  void startMdns();
  void stopMdns();
  static String sanitizeHostName(const String& input);
  void scanWiFiNetworks();
  void selectWiFiNetwork(int index);
  void connectSelectedWiFi();
  void saveWiFiCredentials(const String& ssid, const String& password);
  bool loadWiFiCredentialsFromSd(String& ssid, String& password);
  bool saveWiFiCredentialsToSd(const String& ssid, const String& password);
  void removeWiFiCredentialsFromSd();
  void forgetWiFiCredentials();
  void fetchPotaSpots();
  void loadPotaSpot(int index);
  void stepPotaSpot(int direction);
  void fetchSotaSpots();
  void loadSotaSpot(int index);
  void stepSotaSpot(int direction);
  void applyThemeIndex();

  void go(Screen screen);
  void loadMemory(int index);
  void openMemory(int index);
  void vfoButtonPressed();
  void toggleVfo();
  void restoreActiveVfo();
  void commitDisplayedToActiveVfo();
  void setDisplayedFrequency(uint32_t hz, bool operatorEdit);
  void setDisplayedMode(G106Mode mode, bool operatorEdit);
  void memoryRowTap(int index);
  void rebuildWorkingMemories();
  void rebuildKnownTags();
  bool memoryMatchesFilters(const Memory& memory) const;
  bool memoryHasTag(const Memory& memory, const String& tag) const;
  int workingPositionForDbIndex(int dbIndex) const;
  void stepWorkingMemory(int direction);
  bool stepWorkingMemoryForScan(int direction);
  void startScan(int direction);
  void stopScan();
  void openMemoryEditorForCurrent();
  void openMemoryEditor(int dbIndex);
  void commitMemoryTextEntry();
  void saveMemoryEditor();
  void deleteMemoryEditor();
  void cycleEditMode();
  void toggleFilterTag(const String& tag);
  bool filterTagActive(const String& tag) const;
  int buildTagPageLayout(int page, std::vector<TagChip>& chips);
  int tagAt(int16_t x, int16_t y);

  String formatHz(uint32_t hz) const;
  String formatHzFixed(uint32_t hz) const;
  String formatEntry() const;
  uint32_t parseEntryHz() const;

  int memoryRowAt(int16_t y) const;
  int modeAt(int16_t x, int16_t y) const;
};

} // namespace nbd
