#include "nbd_pota_source.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <algorithm>
#include <esp_heap_caps.h>

namespace nbd {

String PotaSource::bandForFrequency(uint32_t hz) {
  struct Band { uint32_t lo, hi; const char* tag; };
  static const Band bands[] = {
    {1800000, 2000000, "160M"}, {3500000, 4000000, "80M"},
    {5300000, 5500000, "60M"},  {7000000, 7300000, "40M"},
    {10100000, 10150000, "30M"},{14000000, 14350000, "20M"},
    {18068000, 18168000, "17M"},{21000000, 21450000, "15M"},
    {24890000, 24990000, "12M"},{28000000, 29700000, "10M"}
  };
  for (const Band& b : bands) if (hz >= b.lo && hz <= b.hi) return b.tag;
  return "";
}

bool PotaSource::normalizeMode(const String& apiModeIn, uint32_t hz,
                               G106Mode& mode, String& modeTag) {
  String apiMode = apiModeIn;
  apiMode.toUpperCase();
  if (apiMode == "CW") {
    mode = G106Mode::CW; modeTag = "CW"; return true;
  }
  if (apiMode == "AM") {
    mode = G106Mode::AM; modeTag = "AM"; return true;
  }
  if (apiMode == "USB") {
    mode = G106Mode::USB; modeTag = "USB"; return true;
  }
  if (apiMode == "LSB") {
    mode = G106Mode::LSB; modeTag = "LSB"; return true;
  }
  if (apiMode == "SSB") {
    // Common HF convention: LSB below 10 MHz except 60 m, USB above.
    const String band = bandForFrequency(hz);
    const bool useLsb = hz < 10000000UL && band != "60M";
    mode = useLsb ? G106Mode::LSB : G106Mode::USB;
    modeTag = useLsb ? "LSB" : "USB";
    return true;
  }
  return false;
}

bool PotaSource::fetch(const String& bandFilterIn, const String& modeFilterIn) {
  // A fresh fetch needs a large contiguous block for the HTTPS body and the
  // filtered ArduinoJson document. clear() alone retains vector capacity and
  // can leave ~20 KB pinned after a previous list, which fragments ESP32 heap
  // enough for HTTPClient::getString() to return a truncated body. Swapping
  // with an empty vector actually releases that old list allocation.
  std::vector<PotaSpot>().swap(spots_);
  overflow_ = false;

  if (WiFi.status() != WL_CONNECTED) {
    status_ = "WI-FI NOT CONNECTED";
    return false;
  }

  String bandFilter = bandFilterIn;
  String modeFilter = modeFilterIn;
  bandFilter.toUpperCase();
  modeFilter.toUpperCase();

  String payload;
  int httpCode = 0;
  Serial.printf("[pota] heap before fetch free=%u largest=%u\n",
                static_cast<unsigned>(ESP.getFreeHeap()),
                static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));

  // Do not feed ArduinoJson directly from the TLS stream here. In field use,
  // a temporarily empty secure-client stream can look like EOF to the parser
  // and produce "IncompleteInput" even though the HTTP transaction is still
  // finishing. Buffering the response also lets us reject a visibly truncated
  // JSON array before parsing it.
  for (int attempt = 0; attempt < 2; ++attempt) {
    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(20000);

    HTTPClient http;
    http.setTimeout(20000);
    http.setReuse(false);

    if (!http.begin(client, "https://api.pota.app/spot/activator")) {
      httpCode = 0;
      continue;
    }

    http.addHeader("User-Agent", "NBD106/0.0.71");
    http.addHeader("Accept-Encoding", "identity");
    httpCode = http.GET();
    if (httpCode == HTTP_CODE_OK) {
      const int announced = http.getSize();
      payload = http.getString();

      Serial.printf("[pota] HTTP attempt=%d announced=%d received=%u\n",
                    attempt + 1, announced,
                    static_cast<unsigned>(payload.length()));

      String trimmed = payload;
      trimmed.trim();
      // Trust the JSON envelope rather than Content-Length. Some HTTPS
      // responses/proxies report a transport length that does not match the
      // String bytes HTTPClient presents. ArduinoJson is the definitive
      // structural validator below.
      const bool looksComplete =
          trimmed.length() >= 2 &&
          trimmed[0] == '[' &&
          trimmed[trimmed.length() - 1] == ']';

      http.end();

      if (looksComplete) break;

      Serial.printf("[pota] truncated/incomplete body; retrying (%u bytes)\n",
                    static_cast<unsigned>(payload.length()));
      payload = "";
      delay(150);
      continue;
    }

    http.end();
    payload = "";
    if (attempt == 0) delay(150);
  }

  if (httpCode != HTTP_CODE_OK) {
    status_ = httpCode ? String("POTA HTTP ") + httpCode : "POTA CONNECTION FAILED";
    return false;
  }

  if (!payload.length()) {
    status_ = "POTA RESPONSE INCOMPLETE";
    return false;
  }

  JsonDocument filter;
  filter[0]["activator"] = true;
  filter[0]["frequency"] = true;
  filter[0]["mode"] = true;
  filter[0]["reference"] = true;
  filter[0]["comments"] = true;
  filter[0]["expire"] = true;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, payload,
                                               DeserializationOption::Filter(filter));
  if (err) {
    Serial.printf("[pota] JSON error=%s bytes=%u\n",
                  err.c_str(), static_cast<unsigned>(payload.length()));
    status_ = String("POTA JSON: ") + err.c_str();
    return false;
  }

  // Release the full HTTP body before we build the filtered spot vector.
  payload = "";

  JsonArray array = doc.as<JsonArray>();
  for (JsonObject item : array) {
    const char* freqText = item["frequency"] | "";
    if (!freqText[0]) continue;
    const double khz = atof(freqText);
    if (khz <= 0.0) continue;
    const uint32_t hz = static_cast<uint32_t>(khz * 1000.0 + 0.5);
    if (hz < 500000UL || hz > 30000000UL) continue; // G106 useful coverage

    const String band = bandForFrequency(hz);
    if (!band.length()) continue;
    if (bandFilter != "ALL" && bandFilter != band) continue;

    String apiMode = item["mode"] | "";
    String apiModeUpper = apiMode;
    apiModeUpper.toUpperCase();
    if (modeFilter != "ALL") {
      if (modeFilter == "SSB") {
        if (apiModeUpper != "SSB" && apiModeUpper != "USB" && apiModeUpper != "LSB") continue;
      } else if (apiModeUpper != modeFilter) {
        continue;
      }
    }

    G106Mode normalized;
    String modeTag;
    if (!normalizeMode(apiMode, hz, normalized, modeTag)) continue; // intentionally skip digital/FM

    if (spots_.size() >= MAX_SPOTS) {
      overflow_ = true;
      continue;
    }

    PotaSpot spot;
    spot.frequencyHz = hz;
    spot.mode = normalized;
    strlcpy(spot.activator, item["activator"] | "?", sizeof(spot.activator));
    strlcpy(spot.reference, item["reference"] | "?", sizeof(spot.reference));

    String tags = String("#POTA #") + band + " #" + modeTag;
    strlcpy(spot.tags, tags.c_str(), sizeof(spot.tags));

    String notes = item["comments"] | "";
    notes.trim();
    int expire = item["expire"] | 1800;
    int ageSec = constrain(1800 - expire, 0, 1800);
    String age = String("Last heard ") + (ageSec / 60) + "m ago";
    if (notes.length()) notes += " | ";
    notes += age;
    strlcpy(spot.notes, notes.c_str(), sizeof(spot.notes));

    spots_.push_back(spot);
  }

  std::sort(spots_.begin(), spots_.end(), [](const PotaSpot& a, const PotaSpot& b) {
    if (a.frequencyHz != b.frequencyHz) return a.frequencyHz < b.frequencyHz;
    return strcmp(a.activator, b.activator) < 0;
  });

  if (overflow_) status_ = "POTA LIMIT REACHED - FILTER MORE";
  else status_ = String(spots_.size()) + " POTA SPOTS LOADED";

  Serial.printf("[pota] loaded=%u band=%s mode=%s overflow=%d\n",
                static_cast<unsigned>(spots_.size()), bandFilter.c_str(),
                modeFilter.c_str(), overflow_ ? 1 : 0);
  return !spots_.empty() && !overflow_;
}

} // namespace nbd
