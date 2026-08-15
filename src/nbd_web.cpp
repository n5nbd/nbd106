#include "nbd_web.h"
#include "nbd_version.h"
#include "nbd_web_assets.h"

#include <ArduinoJson.h>
#include <WiFi.h>
#include <algorithm>
#include <vector>
#include <cstring>

namespace nbd {

NbdWeb::NbdWeb(NbdUi& ui, G106Controller& g106) : ui_(ui), g106_(g106) {}

void NbdWeb::begin() {
  server_.on("/", HTTP_GET, [this]() { handleRoot(); });
  server_.on("/app.css", HTTP_GET, [this]() { handleAppCss(); });
  server_.on("/app.js", HTTP_GET, [this]() { handleAppJs(); });
  server_.on("/brand_about.png", HTTP_GET, [this]() { handleBrandAbout(); });
  server_.on("/api/status", HTTP_GET, [this]() { handleStatus(); });
  server_.on("/api/memories", HTTP_GET, [this]() { handleMemories(); });
  server_.on("/api/working", HTTP_GET, [this]() { handleWorkingList(); });
  server_.on("/api/memory/save", HTTP_POST, [this]() { handleSaveMemory(); });
  server_.on("/api/memory/delete", HTTP_POST, [this]() { handleDeleteMemory(); });
  server_.on("/api/memories/export", HTTP_GET, [this]() { handleMemoryExport(); });
  server_.on("/api/memories/template", HTTP_GET, [this]() { handleMemoryTemplate(); });
  server_.on("/api/memories/import/replace", HTTP_POST,
             [this]() { handleMemoryImport(false); },
             [this]() { handleMemoryUpload(); });
  server_.on("/api/memories/import/append", HTTP_POST,
             [this]() { handleMemoryImport(true); },
             [this]() { handleMemoryUpload(); });
  server_.on("/api/radio/frequency", HTTP_POST, [this]() { handleRadioFrequency(); });
  server_.on("/api/radio/mode", HTTP_POST, [this]() { handleRadioMode(); });
  server_.on("/api/radio/vfo", HTTP_POST, [this]() { handleRadioVfo(); });
  server_.on("/api/radio/link", HTTP_POST, [this]() { handleRadioLink(); });
  server_.on("/api/radio/sync", HTTP_POST, [this]() { handleRadioSync(); });
  server_.on("/api/radio/profile", HTTP_POST, [this]() { handleRadioProfile(); });
  server_.on("/api/memory/filter", HTTP_POST, [this]() { handleMemoryFilter(); });
  server_.on("/api/memory/tune", HTTP_POST, [this]() { handleTuneMemory(); });
  server_.on("/api/working/tune", HTTP_POST, [this]() { handleTuneWorking(); });
  server_.on("/api/radio/step", HTTP_POST, [this]() { handleRadioStep(); });
  server_.on("/api/radio/scan", HTTP_POST, [this]() { handleRadioScan(); });
  server_.on("/api/radio/scan/stop", HTTP_POST, [this]() { handleRadioScanStop(); });
  server_.on("/api/sources", HTTP_GET, [this]() { handleSources(); });
  server_.on("/api/source/sd", HTTP_POST, [this]() { handleSourceSd(); });
  server_.on("/api/source/pota/filters", HTTP_POST, [this]() { handleSourcePotaFilters(); });
  server_.on("/api/source/pota/fetch", HTTP_POST, [this]() { handleSourcePotaFetch(); });
  server_.on("/api/source/pota/use", HTTP_POST, [this]() { handleSourcePotaUse(); });
  server_.on("/api/source/pota/refresh", HTTP_POST, [this]() { handleSourcePotaRefresh(); });
  server_.on("/api/source/sota/filters", HTTP_POST, [this]() { handleSourceSotaFilters(); });
  server_.on("/api/source/sota/fetch", HTTP_POST, [this]() { handleSourceSotaFetch(); });
  server_.on("/api/source/sota/use", HTTP_POST, [this]() { handleSourceSotaUse(); });
  server_.on("/api/source/sota/refresh", HTTP_POST, [this]() { handleSourceSotaRefresh(); });
  server_.on("/api/config/theme", HTTP_POST, [this]() { handleConfigTheme(); });
  server_.on("/api/config/brightness", HTTP_POST, [this]() { handleConfigBrightness(); });
  server_.on("/api/config/audio", HTTP_POST, [this]() { handleConfigAudio(); });
  server_.on("/api/config/scan-dwell", HTTP_POST, [this]() { handleConfigScanDwell(); });
  server_.on("/api/wifi/scan", HTTP_GET, [this]() { handleWifiScan(); });
  server_.on("/api/wifi/connect", HTTP_POST, [this]() { handleWifiConnect(); });
  server_.on("/api/wifi/forget", HTTP_POST, [this]() { handleWifiForget(); });
  server_.on("/api/wifi/ap", HTTP_POST, [this]() { handleWifiAccessPoint(); });
  server_.on("/api/wifi/hostname", HTTP_POST, [this]() { handleWifiHostName(); });
  server_.onNotFound([this]() { handleNotFound(); });
  server_.begin();
  started_ = true;
#ifdef NBD_HEADLESS_S3
  startWebSocket();
#endif
  Serial.println("[web] HTTP server listening on port 80");
}

void NbdWeb::tick() {
  if (ui_.webServerEnabled() && !started_) {
    server_.begin();
    started_ = true;
#ifdef NBD_HEADLESS_S3
    startWebSocket();
#endif
    Serial.println("[web] HTTP server started on port 80");
  } else if (!ui_.webServerEnabled() && started_) {
#ifdef NBD_HEADLESS_S3
    stopWebSocket();
#endif
    server_.stop();
    started_ = false;
    Serial.println("[web] HTTP server stopped");
    return;
  }

  if (started_) {
    server_.handleClient();
#ifdef NBD_HEADLESS_S3
    if (wsStarted_) {
      ws_.loop();
      pushWebSocketStateIfChanged();
    }
#endif
  }
}

void NbdWeb::sendWebAsset(const char* contentType, const uint8_t* data, size_t length) {
  // App source lives in webapp/. The build-generated payload is gzip-compressed
  // binary data in flash; backend C++ contains no HTML/CSS/JavaScript source.
  server_.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
  server_.sendHeader("Pragma", "no-cache");
  server_.sendHeader("Expires", "0");
  server_.sendHeader("Content-Encoding", "gzip");
  server_.send_P(200, contentType, reinterpret_cast<PGM_P>(data), length);
}

void NbdWeb::handleRoot() {
  sendWebAsset("text/html; charset=utf-8", web_assets::INDEX_HTML_GZ, web_assets::INDEX_HTML_GZ_LEN);
}

void NbdWeb::handleAppCss() {
  sendWebAsset("text/css; charset=utf-8", web_assets::APP_CSS_GZ, web_assets::APP_CSS_GZ_LEN);
}

void NbdWeb::handleAppJs() {
  sendWebAsset("application/javascript; charset=utf-8", web_assets::APP_JS_GZ, web_assets::APP_JS_GZ_LEN);
}

void NbdWeb::handleBrandAbout() {
  sendWebAsset("image/png", web_assets::BRAND_ABOUT_GZ, web_assets::BRAND_ABOUT_GZ_LEN);
}

String NbdWeb::buildStatusJson() {
  const AppState& s = ui_.appState();
  JsonDocument doc;
  doc["firmware"] = NBD106_VERSION;
  doc["firmwareNote"] = NBD106_VERSION_NOTE;
  doc["frequencyHz"] = s.frequencyHz;
  doc["mode"] = modeLabel(s.mode);
  doc["vfo"] = s.activeVfo == 0 ? "VFO A" : "VFO B";
  doc["memoryActive"] = s.activeMemory >= 0;
  doc["g106Connected"] = g106_.connected();
  doc["radioModel"] = radioModelLabel(g106_.radioModel());
  doc["radioProfile"] = g106_.radioProfile() == RadioModel::UNKNOWN ? "AUTO" : radioModelLabel(g106_.radioProfile());
  doc["radioAddress"] = g106_.radioAddress();
  doc["g106Link"] = g106_.linkEnabled();
  doc["wifiConnected"] = WiFi.status() == WL_CONNECTED;
  doc["wifiStatus"] = ui_.wifiStatusText();
  doc["wifiDetail"] = ui_.wifiDetailText();
  doc["wifiFallbackReason"] = ui_.wifiFallbackReason();
  doc["ssid"] = WiFi.status() == WL_CONNECTED ? WiFi.SSID() : String();
  doc["ip"] = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String();

  doc["workingSource"] = ui_.workingSourceName();
  doc["filterLogic"] = ui_.tagFilterOr() ? "OR" : "AND";
  doc["favoriteFilter"] = ui_.favoriteFilter();
  JsonArray activeTags = doc["activeTags"].to<JsonArray>();
  for (const String& tag : ui_.activeTags()) {
    activeTags.add(String("#") + tag);
  }
  doc["workingCount"] = ui_.workingListCount();
  doc["workingOverflow"] = ui_.workingMemoryOverflow();
  doc["workingPosition"] = ui_.workingPosition();
  doc["scanActive"] = ui_.scanActive();
  doc["scanDirection"] = ui_.scanDirection();
  doc["vfoContextActive"] = ui_.vfoContextActive();
  doc["operateLine1"] = ui_.operateIdentityLine1();
  doc["operateLine2"] = ui_.operateIdentityLine2();
  doc["themeIndex"] = ui_.themeIndex();
  doc["themeName"] = ui_.themeName();
  doc["brightnessPercent"] = ui_.brightnessPercent();
  doc["volume"] = s.volume;
  doc["rxFrontEnd"] = rxFrontEndLabel(s.rxFrontEnd);
  doc["muted"] = s.muted;
  doc["wifiApRunning"] = ui_.accessPointRunning();
  doc["apSsid"] = ui_.accessPointSsid();
  doc["apIp"] = ui_.accessPointIp();
  doc["webServerEnabled"] = ui_.webServerEnabled();
  doc["scanDwellSeconds"] = ui_.scanDwellSeconds();
  doc["savedSsid"] = ui_.savedWifiSsid();
  doc["hostname"] = ui_.hostName();
  doc["mdnsAddress"] = ui_.mdnsAddress();

  String out;
  serializeJson(doc, out);
  return out;
}

void NbdWeb::handleStatus() {
  server_.send(200, "application/json", buildStatusJson());
}

#ifdef NBD_HEADLESS_S3
String NbdWeb::wrapWebSocketState(const String& stateJson, bool snapshot) {
  const uint32_t seq = ++wsStateSeq_;
  String out;
  out.reserve(stateJson.length() + 96);
  out = "{\"type\":\"state\",\"seq\":";
  out += String(seq);
  out += ",\"snapshot\":";
  out += snapshot ? "true" : "false";
  out += ",\"state\":";
  out += stateJson;
  out += '}';
  return out;
}

void NbdWeb::sendWebSocketHello(uint8_t client) {
  String hello = String("{\"type\":\"hello\",\"protocol\":\"mempuck-ws\",\"version\":2,\"firmware\":\"") +
                 NBD106_VERSION + "\",\"radio\":\"G106\"}";
  ws_.sendTXT(client, hello);
}

void NbdWeb::sendWebSocketState(uint8_t client) {
  String state = buildStatusJson();
  lastWsStateJson_ = state;
  String message = wrapWebSocketState(state, true);
  ws_.sendTXT(client, message);
}

void NbdWeb::sendWebSocketAck(uint8_t client, uint32_t id, const String& command) {
  JsonDocument response;
  response["type"] = "ack";
  response["id"] = id;
  response["cmd"] = command;
  response["ok"] = true;
  String out;
  serializeJson(response, out);
  ws_.sendTXT(client, out);
}

void NbdWeb::sendWebSocketError(uint8_t client, uint32_t id, const String& command, const String& message) {
  JsonDocument response;
  response["type"] = "ack";
  response["id"] = id;
  response["cmd"] = command;
  response["ok"] = false;
  response["message"] = message;
  String out;
  serializeJson(response, out);
  ws_.sendTXT(client, out);
}

void NbdWeb::handleWebSocketEvent(uint8_t client, WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      Serial.printf("[web] WS client %u connected\n", static_cast<unsigned>(client));
      sendWebSocketHello(client);
      sendWebSocketState(client);
      break;
    case WStype_TEXT: {
      String message;
      message.reserve(length);
      for (size_t i = 0; i < length; ++i) message += static_cast<char>(payload[i]);
      JsonDocument doc;
      if (deserializeJson(doc, message)) {
        sendWebSocketError(client, 0, "", "invalid json");
        break;
      }

      const uint32_t id = doc["id"] | 0U;
      const String command = String(doc["cmd"] | "");
      JsonObjectConst args = doc["args"].as<JsonObjectConst>();
      if (String(doc["type"] | "") != "cmd" || id == 0 || command.length() == 0) {
        sendWebSocketError(client, id, command, "type=cmd, id, and cmd are required");
        break;
      }

      if (command == "system.ping") {
        // Application-level heartbeat. This is intentionally lightweight and
        // has no side effects; the ACK proves the browser->S3->browser path.
      } else if (command == "radio.frequency") {
        const uint32_t hz = args["frequencyHz"] | 0U;
        if (!ui_.webSetFrequency(hz)) {
          sendWebSocketError(client, id, command, "G106 HF frequency must be 550000-30000000 Hz");
          sendWebSocketState(client);
          break;
        }
      } else if (command == "radio.mode") {
        G106Mode mode;
        if (!parseMode(args["mode"] | "", mode)) {
          sendWebSocketError(client, id, command, "unsupported mode");
          break;
        }
        ui_.webSetMode(mode);
      } else if (command == "radio.vfo") {
        ui_.webVfoButtonPressed();
      } else if (command == "radio.step") {
        const int direction = args["direction"] | 0;
        if (direction != -1 && direction != 1) {
          sendWebSocketError(client, id, command, "direction must be -1 or 1");
          break;
        }
        ui_.webStepWorkingMemory(direction);
      } else if (command == "radio.scan") {
        const int direction = args["direction"] | 0;
        if (direction != -1 && direction != 1) {
          sendWebSocketError(client, id, command, "direction must be -1 or 1");
          break;
        }
        ui_.webStartScan(direction);
      } else if (command == "scan.stop") {
        ui_.webStopScan();
      } else if (command == "audio.set") {
        const int volume = args["volume"] | 50;
        if (volume < 0 || volume > 100) {
          sendWebSocketError(client, id, command, "volume must be 0-100");
          break;
        }
        String frontEndText = String(args["frontEnd"] | "NONE");
        frontEndText.toUpperCase();
        RxFrontEnd frontEnd = RxFrontEnd::NONE;
        if (frontEndText == "ATT") frontEnd = RxFrontEnd::ATT;
        else if (frontEndText == "PRE") frontEnd = RxFrontEnd::PRE;
        else if (frontEndText != "NONE") {
          sendWebSocketError(client, id, command, "frontEnd must be ATT, NONE, or PRE");
          break;
        }
        ui_.webSetAudio(volume, args["muted"] | false, frontEnd);
      } else {
        sendWebSocketError(client, id, command, "unsupported command");
        break;
      }

      sendWebSocketAck(client, id, command);
      if (command != "system.ping") {
        Serial.printf("[web] WS client %u cmd=%s id=%lu ack\n",
                      static_cast<unsigned>(client), command.c_str(), static_cast<unsigned long>(id));
      }
      break;
    }
    case WStype_DISCONNECTED:
      Serial.printf("[web] WS client %u disconnected\n", static_cast<unsigned>(client));
      break;
    default:
      break;
  }
}

void NbdWeb::startWebSocket() {
  if (wsStarted_) return;
  ws_.begin();
  ws_.onEvent([this](uint8_t client, WStype_t type, uint8_t* payload, size_t length) {
    handleWebSocketEvent(client, type, payload, length);
  });
  ws_.enableHeartbeat(15000, 3000, 2);
  wsStarted_ = true;
  lastWsStateJson_ = "";
  lastWsStateCheckMs_ = 0;
  wsStateSeq_ = 0;
  Serial.println("[web] WebSocket state channel listening on port 81");
}

void NbdWeb::stopWebSocket() {
  if (!wsStarted_) return;
  ws_.close();
  wsStarted_ = false;
  lastWsStateJson_ = "";
  Serial.println("[web] WebSocket state channel stopped");
}

void NbdWeb::pushWebSocketStateIfChanged() {
  if (!wsStarted_ || ws_.connectedClients() <= 0) return;
  const uint32_t now = millis();
  if (static_cast<uint32_t>(now - lastWsStateCheckMs_) < 50U) return;
  lastWsStateCheckMs_ = now;

  String state = buildStatusJson();
  if (state == lastWsStateJson_) return;
  lastWsStateJson_ = state;
  String message = wrapWebSocketState(state, false);
  ws_.broadcastTXT(message);
}
#endif

String NbdWeb::jsonEscape(const char* text) {
  String out;
  if (!text) return out;
  for (const char* p = text; *p; ++p) {
    switch (*p) {
      case '\\': out += "\\\\"; break;
      case '"': out += "\\\""; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (static_cast<uint8_t>(*p) < 0x20) out += ' ';
        else out += *p;
        break;
    }
  }
  return out;
}

void NbdWeb::handleMemories() {
  const MemoryStore& store = ui_.memoryStore();
  std::vector<size_t> order;
  order.reserve(store.count());
  for (size_t i = 0; i < store.count(); ++i) order.push_back(i);
  std::sort(order.begin(), order.end(), [&store](size_t a, size_t b) {
    const Memory* ma = store.get(a);
    const Memory* mb = store.get(b);
    if (!ma || !mb) return a < b;
    if (ma->frequencyHz != mb->frequencyHz) return ma->frequencyHz < mb->frequencyHz;
    return ma->id < mb->id;
  });

  server_.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server_.send(200, "application/json", "");
  server_.sendContent("[");
  bool first = true;
  for (size_t idx : order) {
    const Memory* m = store.get(idx);
    if (!m) continue;
    String item;
    item.reserve(300);
    if (!first) item += ',';
    first = false;
    item += "{\"id\":" + String(m->id);
    item += ",\"frequencyHz\":" + String(m->frequencyHz);
    item += ",\"mode\":\"" + String(modeLabel(m->mode)) + "\"";
    item += ",\"name\":\"" + jsonEscape(m->name) + "\"";
    item += ",\"tags\":\"" + jsonEscape(m->tags) + "\"";
    item += ",\"notes\":\"" + jsonEscape(m->notes) + "\"";
    item += ",\"favorite\":" + String(m->favorite ? "true" : "false");
    item += ",\"skip\":" + String(m->skip ? "true" : "false") + "}";
    server_.sendContent(item);
  }
  server_.sendContent("]");
  server_.sendContent("");
}

void NbdWeb::handleWorkingList() {
  server_.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server_.send(200, "application/json", "");
  server_.sendContent("[");

  bool first = true;
  if (ui_.workingSourceIsPota()) {
    const auto& spots = ui_.workingPotaSpots();
    for (size_t i = 0; i < spots.size(); ++i) {
      const PotaSpot& p = spots[i];
      String item;
      item.reserve(320);
      if (!first) item += ',';
      first = false;
      item += "{\"kind\":\"pota\",\"position\":" + String(i);
      item += ",\"frequencyHz\":" + String(p.frequencyHz);
      item += ",\"mode\":\"" + String(modeLabel(p.mode)) + "\"";
      item += ",\"name\":\"" + jsonEscape((String(p.activator) + " @ " + p.reference).c_str()) + "\"";
      item += ",\"tags\":\"" + jsonEscape(p.tags) + "\"";
      item += ",\"notes\":\"" + jsonEscape(p.notes) + "\"}";
      server_.sendContent(item);
    }
  } else if (ui_.workingSourceIsSota()) {
    const auto& spots = ui_.workingSotaSpots();
    for (size_t i = 0; i < spots.size(); ++i) {
      const SotaSpot& p = spots[i];
      String item;
      item.reserve(320);
      if (!first) item += ',';
      first = false;
      item += "{\"kind\":\"sota\",\"position\":" + String(i);
      item += ",\"frequencyHz\":" + String(p.frequencyHz);
      item += ",\"mode\":\"" + String(modeLabel(p.mode)) + "\"";
      item += ",\"name\":\"" + jsonEscape((String(p.activator) + " @ " + p.reference).c_str()) + "\"";
      item += ",\"tags\":\"" + jsonEscape(p.tags) + "\"";
      item += ",\"notes\":\"" + jsonEscape(p.notes) + "\"}";
      server_.sendContent(item);
    }
  } else {
    const MemoryStore& store = ui_.memoryStore();
    const auto& indexes = ui_.workingMemoryIndexes();
    for (size_t pos = 0; pos < indexes.size(); ++pos) {
      const int dbIndex = indexes[pos];
      if (dbIndex < 0) continue;
      const Memory* mem = store.get(static_cast<size_t>(dbIndex));
      if (!mem) continue;

      String item;
      item.reserve(320);
      if (!first) item += ',';
      first = false;
      item += "{\"kind\":\"memory\",\"position\":" + String(pos);
      item += ",\"id\":" + String(mem->id);
      item += ",\"frequencyHz\":" + String(mem->frequencyHz);
      item += ",\"mode\":\"" + String(modeLabel(mem->mode)) + "\"";
      item += ",\"name\":\"" + jsonEscape(mem->name) + "\"";
      item += ",\"tags\":\"" + jsonEscape(mem->tags) + "\"";
      item += ",\"notes\":\"" + jsonEscape(mem->notes) + "\"";
      item += ",\"favorite\":" + String(mem->favorite ? "true" : "false");
      item += ",\"skip\":" + String(mem->skip ? "true" : "false") + "}";
      server_.sendContent(item);
    }
  }

  server_.sendContent("]");
  server_.sendContent("");
}


bool NbdWeb::parseMode(const char* text, G106Mode& mode) {
  if (!text) return false;
  if (!strcmp(text, "LSB")) mode = G106Mode::LSB;
  else if (!strcmp(text, "USB")) mode = G106Mode::USB;
  else if (!strcmp(text, "LSB-D")) mode = G106Mode::LSB_D;
  else if (!strcmp(text, "USB-D")) mode = G106Mode::USB_D;
  else if (!strcmp(text, "CWR")) mode = G106Mode::CWR;
  else if (!strcmp(text, "NFM")) mode = G106Mode::NFM;
  else if (!strcmp(text, "AM")) mode = G106Mode::AM;
  else if (!strcmp(text, "CW")) mode = G106Mode::CW;
  else return false;
  return true;
}

int NbdWeb::findMemoryById(uint32_t id) const {
  const MemoryStore& store = ui_.memoryStore();
  for (size_t i = 0; i < store.count(); ++i) {
    const Memory* m = store.get(i);
    if (m && m->id == id) return static_cast<int>(i);
  }
  return -1;
}

void NbdWeb::handleSaveMemory() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }
  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, server_.arg("plain"));
  if (err) {
    server_.send(400, "text/plain", String("Invalid JSON: ") + err.c_str());
    return;
  }

  Memory m{};
  const uint32_t id = doc["id"] | 0U;
  m.id = id;
  m.frequencyHz = doc["frequencyHz"] | 0U;
  if (m.frequencyHz == 0) {
    server_.send(400, "text/plain", "Frequency must be greater than zero");
    return;
  }
  if (!parseMode(doc["mode"] | "", m.mode)) {
    server_.send(400, "text/plain", "Unsupported mode");
    return;
  }
  strlcpy(m.name, doc["name"] | "", sizeof(m.name));
  strlcpy(m.tags, doc["tags"] | "", sizeof(m.tags));
  strlcpy(m.notes, doc["notes"] | "", sizeof(m.notes));
  m.favorite = doc["favorite"] | false;
  m.skip = doc["skip"] | false;

  MemoryStore& store = ui_.memoryStore();
  bool ok = false;
  if (id == 0) {
    ok = store.append(m);
  } else {
    const int index = findMemoryById(id);
    if (index < 0) {
      server_.send(404, "text/plain", "Memory ID not found");
      return;
    }
    // Backward-compatible update: an older client that does not know about
    // the schema-v3 skip flag must not silently clear it.
    if (!doc["skip"].is<bool>()) {
      const Memory* existing = store.get(static_cast<size_t>(index));
      if (existing) m.skip = existing->skip;
    }
    ok = store.update(static_cast<size_t>(index), m);
  }

  if (!ok) {
    server_.send(409, "text/plain", "Save failed. Frequency may already exist or SD write failed.");
    return;
  }

  ui_.webMemoryStoreChanged();
  Serial.printf("[web] memory saved id=%lu freq=%lu\n",
                static_cast<unsigned long>(id), static_cast<unsigned long>(m.frequencyHz));
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleDeleteMemory() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }
  const uint32_t id = doc["id"] | 0U;
  const int index = findMemoryById(id);
  if (index < 0) {
    server_.send(404, "text/plain", "Memory ID not found");
    return;
  }
  if (!ui_.memoryStore().erase(static_cast<size_t>(index))) {
    server_.send(500, "text/plain", "Delete failed; SD database unchanged");
    return;
  }
  ui_.webMemoryStoreChanged();
  Serial.printf("[web] memory deleted id=%lu\n", static_cast<unsigned long>(id));
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleMemoryExport() {
  String json;
  if (!ui_.memoryStore().exportJson(json)) {
    server_.send(500, "text/plain", "Unable to serialize memory database");
    return;
  }
  server_.sendHeader("Content-Disposition", "attachment; filename=memories.json");
  server_.sendHeader("Cache-Control", "no-store");
  server_.send(200, "application/json", json);
}

void NbdWeb::handleMemoryTemplate() {
  JsonDocument doc;
  doc["schema"] = MemoryStore::SCHEMA_VERSION;
  doc["packName"] = "MY FREQUENCY PACK";
  doc["nextId"] = 3;
  JsonArray records = doc["memories"].to<JsonArray>();

  JsonObject first = records.add<JsonObject>();
  first["id"] = 1;
  first["frequencyHz"] = 7074000;
  first["mode"] = "USB-D";
  first["name"] = "40M FT8";
  first["tags"] = "#40M #FT8";
  first["notes"] = "Example entry - edit or replace before importing";
  first["favorite"] = false;
  first["skip"] = false;

  JsonObject second = records.add<JsonObject>();
  second["id"] = 2;
  second["frequencyHz"] = 14230000;
  second["mode"] = "USB";
  second["name"] = "20M SSTV";
  second["tags"] = "#20M #SSTV";
  second["notes"] = "Modes: LSB, LSB-D, USB, USB-D, AM, CW, CWR, NFM";
  second["favorite"] = false;
  second["skip"] = false;

  String json;
  serializeJsonPretty(doc, json);
  server_.sendHeader("Content-Disposition",
                     "attachment; filename=mempuck-frequency-pack-template.json");
  server_.sendHeader("Cache-Control", "no-store");
  server_.send(200, "application/json", json);
}

void NbdWeb::handleMemoryUpload() {
  HTTPUpload& upload = server_.upload();
  if (upload.status == UPLOAD_FILE_START) {
    memoryUploadBuffer_ = "";
    memoryUploadTooLarge_ = false;
    Serial.printf("[web] memory upload start file=%s declared=%u\n",
                  upload.filename.c_str(),
                  static_cast<unsigned>(upload.totalSize));
    if (upload.totalSize > 0 && upload.totalSize <= MAX_MEMORY_UPLOAD_BYTES) {
      memoryUploadBuffer_.reserve(upload.totalSize + 1);
    }
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (memoryUploadTooLarge_) return;
    if (memoryUploadBuffer_.length() + upload.currentSize > MAX_MEMORY_UPLOAD_BYTES) {
      memoryUploadTooLarge_ = true;
      memoryUploadBuffer_ = "";
      return;
    }
    memoryUploadBuffer_.concat(reinterpret_cast<const char*>(upload.buf), upload.currentSize);
  } else if (upload.status == UPLOAD_FILE_END) {
    Serial.printf("[web] memory upload complete file=%s bytes=%u\n",
                  upload.filename.c_str(),
                  static_cast<unsigned>(memoryUploadBuffer_.length()));
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    memoryUploadTooLarge_ = true;
    memoryUploadBuffer_ = "";
  }
}

void NbdWeb::handleMemoryImport(bool appendMode) {
  if (memoryUploadTooLarge_) {
    memoryUploadTooLarge_ = false;
    memoryUploadBuffer_ = "";
    server_.send(413, "text/plain", "Upload failed or exceeds 256 KiB");
    return;
  }
  if (memoryUploadBuffer_.length() == 0) {
    server_.send(400, "text/plain", "No JSON file was uploaded");
    return;
  }

  size_t imported = 0;
  size_t skipped = 0;
  String error;
  const bool ok = ui_.memoryStore().importJson(memoryUploadBuffer_, appendMode,
                                                imported, skipped, error);
  memoryUploadBuffer_ = "";
  if (!ok) {
    const String reason = error.length() ? error : "Import failed";
    Serial.printf("[web] memory import mode=%s FAILED: %s\n",
                  appendMode ? "append" : "replace", reason.c_str());
    server_.send(400, "text/plain", reason);
    return;
  }

  ui_.webMemoryStoreChanged();
  String message;
  if (appendMode) {
    message = String("Append complete: ") + imported + " added, " + skipped + " skipped.";
  } else {
    message = String("Replacement complete: ") + imported + " memories loaded, " +
              skipped + " duplicate frequencies skipped.";
  }
  Serial.printf("[web] memory import mode=%s imported=%u skipped=%u\n",
                appendMode ? "append" : "replace",
                static_cast<unsigned>(imported),
                static_cast<unsigned>(skipped));
  server_.send(200, "text/plain", message);
}

void NbdWeb::handleRadioFrequency() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }
  const uint32_t hz = doc["frequencyHz"] | 0U;
  if (!ui_.webSetFrequency(hz)) {
    server_.send(400, "text/plain", "G106 HF frequency must be 550000-30000000 Hz");
    return;
  }
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleRadioMode() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }
  G106Mode mode;
  if (!parseMode(doc["mode"] | "", mode)) {
    server_.send(400, "text/plain", "Unsupported mode");
    return;
  }
  ui_.webSetMode(mode);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleRadioVfo() {
  ui_.webVfoButtonPressed();
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleRadioLink() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }
  const bool enabled = doc["enabled"] | false;
  ui_.webSetG106Link(enabled);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleRadioSync() {
  ui_.webSyncG106();
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleRadioProfile() {
  if (!server_.hasArg("plain")) { server_.send(400, "text/plain", "Missing JSON body"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) { server_.send(400, "text/plain", "Invalid JSON"); return; }
  String profile = String(doc["profile"] | "AUTO"); profile.toUpperCase();
  RadioModel model = RadioModel::UNKNOWN;
  if (profile == "G106") model = RadioModel::G106;
  else if (profile == "G90") model = RadioModel::G90;
  else if (profile != "AUTO") { server_.send(400, "text/plain", "Unsupported radio profile"); return; }
  ui_.setRadioProfile(model);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleMemoryFilter() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }

  std::vector<String> tags;
  JsonArrayConst array = doc["tags"].as<JsonArrayConst>();
  for (JsonVariantConst value : array) {
    const char* raw = value.as<const char*>();
    if (raw && *raw) tags.push_back(String(raw));
  }

  String logic = doc["logic"] | "AND";
  logic.toUpperCase();
  if (logic != "AND" && logic != "OR") {
    server_.send(400, "text/plain", "logic must be AND or OR");
    return;
  }
  const bool favoriteOnly = doc["favorite"] | false;

  ui_.webSetMemoryFilter(tags, logic == "OR", favoriteOnly);

  JsonDocument response;
  response["ok"] = true;
  response["logic"] = ui_.tagFilterOr() ? "OR" : "AND";
  response["favorite"] = ui_.favoriteFilter();
  JsonArray responseTags = response["tags"].to<JsonArray>();
  for (const String& tag : ui_.activeTags()) {
    responseTags.add(String("#") + tag);
  }
  response["workingCount"] = ui_.workingListCount();

  String out;
  serializeJson(response, out);
  server_.send(200, "application/json", out);
}

void NbdWeb::handleTuneMemory() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }

  const uint32_t id = doc["id"] | 0U;
  if (id == 0) {
    server_.send(400, "text/plain", "Missing memory id");
    return;
  }

  const int index = findMemoryById(id);
  if (index < 0) {
    server_.send(404, "text/plain", "Memory not found");
    return;
  }

  ui_.webTuneMemory(index);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleTuneWorking() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }

  const int position = doc["position"] | -1;
  if (position < 0 || position >= static_cast<int>(ui_.workingListCount())) {
    server_.send(400, "text/plain", "Working-list position out of range");
    return;
  }

  ui_.webTuneWorkingPosition(position);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleRadioStep() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }

  const int direction = doc["direction"] | 0;
  if (direction == 0) {
    server_.send(400, "text/plain", "direction must be -1 or 1");
    return;
  }

  ui_.webStepWorkingMemory(direction);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleRadioScan() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }

  const int direction = doc["direction"] | 0;
  if (direction == 0) {
    server_.send(400, "text/plain", "direction must be -1 or 1");
    return;
  }

  ui_.webStartScan(direction);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleRadioScanStop() {
  ui_.webStopScan();
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleSources() {
  JsonDocument doc;
  doc["activeSource"] = ui_.workingSourceName();
  doc["potaBandIndex"] = ui_.potaBandIndex();
  doc["potaModeIndex"] = ui_.potaModeIndex();
  doc["potaBands"] = ui_.potaBandsWeb();
  doc["potaModes"] = ui_.potaModesWeb();
  doc["potaRegions"] = ui_.potaRegionsWeb();
  doc["potaCount"] = ui_.potaSpotCount();
  doc["potaOverflow"] = ui_.potaOverflow();
  doc["potaStatus"] = ui_.potaStatus();
  doc["potaCacheValid"] = ui_.potaCacheValid();
  doc["potaCachedCount"] = ui_.potaCachedCount();
  doc["potaCacheOverflow"] = ui_.potaCacheOverflow();
  doc["potaRefreshMinutes"] = ui_.potaRefreshMinutes();
  doc["potaLastRefreshAgeSeconds"] = ui_.potaLastRefreshAgeSeconds();
  doc["potaNextRefreshSeconds"] = ui_.potaNextRefreshSeconds();
  doc["sotaBands"] = ui_.sotaBandsWeb();
  doc["sotaModes"] = ui_.sotaModesWeb();
  doc["sotaRegions"] = ui_.sotaRegionsWeb();
  doc["sotaCount"] = ui_.sotaSpotCount();
  doc["sotaOverflow"] = ui_.sotaOverflow();
  doc["sotaStatus"] = ui_.sotaStatus();
  doc["sotaCacheValid"] = ui_.sotaCacheValid();
  doc["sotaCachedCount"] = ui_.sotaCachedCount();
  doc["sotaCacheOverflow"] = ui_.sotaCacheOverflow();
  doc["sotaRefreshMinutes"] = ui_.sotaRefreshMinutes();
  doc["sotaLastRefreshAgeSeconds"] = ui_.sotaLastRefreshAgeSeconds();
  doc["sotaNextRefreshSeconds"] = ui_.sotaNextRefreshSeconds();

  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void NbdWeb::handleSourceSd() {
  ui_.webSelectSdSource();
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleSourcePotaFilters() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }

  auto joinSelections = [](JsonVariantConst value) {
    String out;
    if (!value.is<JsonArrayConst>()) return String("ALL");
    for (const JsonVariantConst item : value.as<JsonArrayConst>()) {
      String token = item.as<String>(); token.trim(); token.toUpperCase();
      if (!token.length()) continue;
      if (out.length()) out += ',';
      out += token;
    }
    return out.length() ? out : String("ALL");
  };

  const String bands = joinSelections(doc["bands"]);
  const String modes = joinSelections(doc["modes"]);
  const String regions = joinSelections(doc["regions"]);
  ui_.webSetPotaFilters(bands, modes, regions);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleSourcePotaFetch() {
  if (!ui_.webFetchPota()) {
    server_.send(502, "text/plain", ui_.potaStatus());
    return;
  }
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleSourcePotaUse() {
  if (!ui_.webUseCachedPota()) {
    server_.send(409, "text/plain", "No usable cached POTA list");
    return;
  }
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleSourcePotaRefresh() {
  bool doRefresh = true;
  if (server_.hasArg("plain") && server_.arg("plain").length()) {
    JsonDocument doc;
    if (deserializeJson(doc, server_.arg("plain"))) {
      server_.send(400, "text/plain", "Invalid JSON");
      return;
    }
    if (doc["minutes"].is<int>()) ui_.webSetPotaRefreshMinutes(doc["minutes"].as<int>());
    doRefresh = doc["refresh"] | true;
  }
  if (doRefresh && !ui_.webRefreshPota()) {
    server_.send(502, "text/plain", ui_.potaStatus());
    return;
  }
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleSourceSotaFilters() {
  if (!server_.hasArg("plain")) { server_.send(400,"text/plain","Missing JSON body"); return; }
  JsonDocument doc; if (deserializeJson(doc, server_.arg("plain"))) { server_.send(400,"text/plain","Invalid JSON"); return; }
  auto joinSelections=[](JsonVariantConst value){String out;if(!value.is<JsonArrayConst>())return String("ALL");for(const JsonVariantConst item:value.as<JsonArrayConst>()){String token=item.as<String>();token.trim();token.toUpperCase();if(!token.length())continue;if(out.length())out+=',';out+=token;}return out.length()?out:String("ALL");};
  ui_.webSetSotaFilters(joinSelections(doc["bands"]),joinSelections(doc["modes"]),joinSelections(doc["regions"]));
  server_.send(200,"application/json","{\"ok\":true}");
}
void NbdWeb::handleSourceSotaFetch() { if(!ui_.webFetchSota()){server_.send(502,"text/plain",ui_.sotaStatus());return;}server_.send(200,"application/json","{\"ok\":true}"); }
void NbdWeb::handleSourceSotaUse() { if(!ui_.webUseCachedSota()){server_.send(409,"text/plain","No usable cached SOTA list");return;}server_.send(200,"application/json","{\"ok\":true}"); }
void NbdWeb::handleSourceSotaRefresh() {
  bool doRefresh=true;
  if(server_.hasArg("plain")&&server_.arg("plain").length()){JsonDocument doc;if(deserializeJson(doc,server_.arg("plain"))){server_.send(400,"text/plain","Invalid JSON");return;}if(doc["minutes"].is<int>())ui_.webSetSotaRefreshMinutes(doc["minutes"].as<int>());doRefresh=doc["refresh"]|true;}
  if(doRefresh&&!ui_.webRefreshSota()){server_.send(502,"text/plain",ui_.sotaStatus());return;}
  server_.send(200,"application/json","{\"ok\":true}");
}

void NbdWeb::handleConfigTheme() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }

  const int index = doc["index"] | -1;
  if (index < 0 || index > 5) {
    server_.send(400, "text/plain", "Invalid theme");
    return;
  }

  ui_.webSetThemeIndex(static_cast<uint8_t>(index));
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleConfigBrightness() {
  if (!server_.hasArg("plain")) { server_.send(400, "text/plain", "Missing JSON body"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) { server_.send(400, "text/plain", "Invalid JSON"); return; }
  const int percent = doc["percent"] | -1;
  if (percent < 10 || percent > 100) { server_.send(400, "text/plain", "Brightness must be 10-100"); return; }
  ui_.webSetBrightness(static_cast<uint8_t>(percent));
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleConfigAudio() {
  if (!server_.hasArg("plain")) { server_.send(400, "text/plain", "Missing JSON body"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) { server_.send(400, "text/plain", "Invalid JSON"); return; }
  String frontEndText = doc["frontEnd"] | "NONE";
  frontEndText.toUpperCase();
  RxFrontEnd frontEnd = RxFrontEnd::NONE;
  if (frontEndText == "ATT") frontEnd = RxFrontEnd::ATT;
  else if (frontEndText == "PRE") frontEnd = RxFrontEnd::PRE;
  else if (frontEndText != "NONE") { server_.send(400, "text/plain", "Front end must be ATT, NONE, or PRE"); return; }
  ui_.webSetAudio(doc["volume"] | 50, doc["muted"] | false, frontEnd);
  server_.send(200, "application/json", "{\"ok\":true}");
}




void NbdWeb::handleConfigScanDwell() {
  if (!server_.hasArg("plain")) { server_.send(400, "text/plain", "Missing JSON body"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) { server_.send(400, "text/plain", "Invalid JSON"); return; }
  const float seconds = doc["seconds"] | 0.0f;
  const int milliseconds = static_cast<int>(seconds * 1000.0f + 0.5f);
  if (milliseconds != 250 && milliseconds != 500 && milliseconds != 1000 &&
      milliseconds != 2000 && milliseconds != 5000 && milliseconds != 10000) {
    server_.send(400, "text/plain", "Scan dwell must be 0.25, 0.5, 1, 2, 5, or 10 seconds");
    return;
  }
  ui_.webSetScanDwellSeconds(static_cast<float>(milliseconds) / 1000.0f);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleWifiScan() {
  WiFi.mode(ui_.accessPointRunning() ? WIFI_AP_STA : WIFI_STA);
  const int count = WiFi.scanNetworks(false, true);
  JsonDocument doc;
  JsonArray networks = doc.to<JsonArray>();
  for (int i = 0; i < count; ++i) {
    const String ssid = WiFi.SSID(i);
    if (!ssid.length()) continue;
    JsonObject item = networks.add<JsonObject>();
    item["ssid"] = ssid;
    item["rssi"] = WiFi.RSSI(i);
    item["open"] = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
  }
  WiFi.scanDelete();
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void NbdWeb::handleWifiConnect() {
  if (!server_.hasArg("plain")) { server_.send(400, "text/plain", "Missing JSON body"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) { server_.send(400, "text/plain", "Invalid JSON"); return; }
  const String ssid = doc["ssid"] | "";
  const String password = doc["password"] | "";
  if (!ui_.webSetWiFiCredentials(ssid, password)) {
    server_.send(400, "text/plain", "SSID must be 1-32 characters");
    return;
  }
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleWifiForget() {
  ui_.webForgetWiFi();
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleWifiAccessPoint() {
  if (!server_.hasArg("plain")) { server_.send(400, "text/plain", "Missing JSON body"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) { server_.send(400, "text/plain", "Invalid JSON"); return; }
  ui_.webSetAccessPoint(doc["enabled"] | false);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleWifiHostName() {
  if (!server_.hasArg("plain")) { server_.send(400, "text/plain", "Missing JSON body"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) { server_.send(400, "text/plain", "Invalid JSON"); return; }
  String error;
  if (!ui_.webSetHostName(doc["hostname"] | "", error)) {
    server_.send(400, "text/plain", error);
    return;
  }
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleNotFound() {
  server_.send(404, "text/plain", "MemPuck: not found");
}

} // namespace nbd
