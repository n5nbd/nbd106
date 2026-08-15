#pragma once

#include <Arduino.h>
#include <WebServer.h>
#ifdef NBD_HEADLESS_S3
#include <WebSocketsServer.h>
#endif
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
#ifdef NBD_HEADLESS_S3
  WebSocketsServer ws_{81};
  bool wsStarted_ = false;
  String lastWsStateJson_;
  uint32_t lastWsStateCheckMs_ = 0;
  uint32_t wsStateSeq_ = 0;
#endif
  bool started_ = false;
  String memoryUploadBuffer_;
  bool memoryUploadTooLarge_ = false;
  static constexpr size_t MAX_MEMORY_UPLOAD_BYTES = 262144;

  void handleRoot();
  void handleAppCss();
  void handleAppJs();
  void handleBrandAbout();
  void sendWebAsset(const char* contentType, const uint8_t* data, size_t length);
  void handleStatus();
  String buildStatusJson();
#ifdef NBD_HEADLESS_S3
  void startWebSocket();
  void stopWebSocket();
  void handleWebSocketEvent(uint8_t client, WStype_t type, uint8_t* payload, size_t length);
  void sendWebSocketHello(uint8_t client);
  void sendWebSocketState(uint8_t client);
  void sendWebSocketAck(uint8_t client, uint32_t id, const String& command);
  void sendWebSocketError(uint8_t client, uint32_t id, const String& command, const String& message);
  void pushWebSocketStateIfChanged();
  String wrapWebSocketState(const String& stateJson, bool snapshot);
#endif
  void handleMemories();
  void handleWorkingList();
  void handleSaveMemory();
  void handleDeleteMemory();
  void handleMemoryExport();
  void handleMemoryTemplate();
  void handleMemoryImport(bool appendMode);
  void handleMemoryUpload();
  void handleRadioFrequency();
  void handleRadioMode();
  void handleRadioVfo();
  void handleRadioLink();
  void handleRadioSync();
  void handleRadioProfile();
  void handleMemoryFilter();
  void handleTuneMemory();
  void handleTuneWorking();
  void handleRadioStep();
  void handleRadioScan();
  void handleRadioScanStop();
  void handleSources();
  void handleSourceSd();
  void handleSourcePotaFilters();
  void handleSourcePotaFetch();
  void handleSourcePotaUse();
  void handleSourcePotaRefresh();
  void handleSourceSotaFilters();
  void handleSourceSotaFetch();
  void handleSourceSotaUse();
  void handleSourceSotaRefresh();
  void handleConfigTheme();
  void handleConfigBrightness();
  void handleConfigAudio();
  void handleConfigScanDwell();
  void handleWifiScan();
  void handleWifiConnect();
  void handleWifiForget();
  void handleWifiAccessPoint();
  void handleWifiHostName();
  void handleNotFound();

  static String jsonEscape(const char* text);
  static bool parseMode(const char* text, G106Mode& mode);
  int findMemoryById(uint32_t id) const;
};

} // namespace nbd
