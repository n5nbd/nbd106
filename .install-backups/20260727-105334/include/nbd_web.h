#pragma once

#include <Arduino.h>
#include <WebServer.h>
#include "nbd_ui.h"
#include "g106_controller.h"

namespace nbd {

// Small HTTP/JSON facade over the same model used by the CYD UI.
// Browser facade over the same model/controller used by the CYD UI.
// v050 adds live G106 controls while keeping the touchscreen state authoritative.
class NbdWeb {
public:
  NbdWeb(NbdUi& ui, G106Controller& g106);
  void begin();
  void tick();

private:
  NbdUi& ui_;
  G106Controller& g106_;
  WebServer server_{80};
  bool started_ = false;

  void handleRoot();
  void handleStatus();
  void handleMemories();
  void handleWorkingList();
  void handleSaveMemory();
  void handleDeleteMemory();
  void handleRadioFrequency();
  void handleRadioMode();
  void handleRadioVfo();
  void handleRadioLink();
  void handleRadioSync();
  void handleMemoryFilter();
  void handleTuneMemory();
  void handleTuneWorking();
  void handleRadioStep();
  void handleRadioScan();
  void handleSources();
  void handleSourceSd();
  void handleSourcePotaFilters();
  void handleSourcePotaFetch();
  void handleSourcePotaUse();
  void handleSourceSotaFilters();
  void handleSourceSotaFetch();
  void handleSourceSotaUse();
  void handleConfigTheme();
  void handleConfigBrightness();
  void handleConfigAudio();
  void handleConfigAccessPoint();
  void handleConfigForgetWiFi();
  void handleConfigWebServer();
  void handleConfigScanDwell();
  void handleNotFound();

  static String jsonEscape(const char* text);
  static bool parseMode(const char* text, G106Mode& mode);
  int findMemoryById(uint32_t id) const;
};

} // namespace nbd
