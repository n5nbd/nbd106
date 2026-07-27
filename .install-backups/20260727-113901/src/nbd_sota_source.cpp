#include "nbd_sota_source.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <algorithm>
#include <esp_heap_caps.h>

namespace nbd {

String SotaSource::bandForFrequency(uint32_t hz) {
  if (hz >= 1800000UL && hz < 2000000UL) return "160M";
  if (hz >= 3500000UL && hz < 4000000UL) return "80M";
  if (hz >= 5300000UL && hz < 5500000UL) return "60M";
  if (hz >= 7000000UL && hz < 7300000UL) return "40M";
  if (hz >= 10100000UL && hz < 10150000UL) return "30M";
  if (hz >= 14000000UL && hz < 14350000UL) return "20M";
  if (hz >= 18068000UL && hz < 18168000UL) return "17M";
  if (hz >= 21000000UL && hz < 21450000UL) return "15M";
  if (hz >= 24890000UL && hz < 24990000UL) return "12M";
  if (hz >= 28000000UL && hz <= 30000000UL) return "10M";
  return "";
}

bool SotaSource::normalizeMode(const String& apiModeIn, uint32_t hz, G106Mode& mode, String& modeTag) {
  String m = apiModeIn;
  m.toUpperCase();
  m.trim();

  if (m == "CW") {
    mode = G106Mode::CW;
    modeTag = "CW";
    return true;
  }
  if (m == "AM") {
    mode = G106Mode::AM;
    modeTag = "AM";
    return true;
  }
  if (m == "SSB" || m == "USB" || m == "LSB") {
    if (m == "USB") mode = G106Mode::USB;
    else if (m == "LSB") mode = G106Mode::LSB;
    else mode = hz < 10000000UL ? G106Mode::LSB : G106Mode::USB;
    modeTag = (mode == G106Mode::LSB) ? "LSB" : "USB";
    return true;
  }

  // NBD106 intentionally leaves DATA/DV/FM ownership to other software/radios.
  return false;
}

bool SotaSource::fetch(const String& bandFilterIn, const String& modeFilterIn) {
  // A fresh fetch needs a large contiguous block for the HTTPS body and the
  // filtered ArduinoJson document. clear() alone retains vector capacity and
  // can leave ~20 KB pinned after a previous list, which fragments ESP32 heap
  // enough for HTTPClient::getString() to return a truncated body. Swapping
  // with an empty vector actually releases that old list allocation.
  std::vector<SotaSpot>().swap(spots_);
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
  Serial.printf("[sota] heap before fetch free=%u largest=%u\n",
                static_cast<unsigned>(ESP.getFreeHeap()),
                static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));

  for (int attempt = 0; attempt < 2; ++attempt) {
    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(20000);

    HTTPClient http;
    http.setTimeout(20000);
    http.setReuse(false);

    // SOTAwatch API: recent live spots. 50 gives us enough headroom to filter
    // down to the G106-supported HF working list without polling aggressively.
    if (!http.begin(client, "https://api2.sota.org.uk/api/spots/50/all")) {
      httpCode = 0;
      continue;
    }

    http.addHeader("User-Agent", "NBD106/0.0.68");
    http.addHeader("Accept-Encoding", "identity");
    httpCode = http.GET();

    if (httpCode == HTTP_CODE_OK) {
      const int announced = http.getSize();
      payload = http.getString();

      Serial.printf("[sota] HTTP attempt=%d announced=%d received=%u\n",
                    attempt + 1, announced,
                    static_cast<unsigned>(payload.length()));

      String trimmed = payload;
      trimmed.trim();
      // Trust the JSON envelope rather than Content-Length. Some HTTPS
      // responses/proxies can report a transport length that does not match
      // the String bytes presented by HTTPClient. ArduinoJson performs the
      // definitive structural validation below.
      const bool looksComplete =
          trimmed.length() >= 2 &&
          trimmed[0] == '[' &&
          trimmed[trimmed.length() - 1] == ']';

      http.end();
      if (looksComplete) break;

      Serial.printf("[sota] truncated/incomplete body; retrying (%u bytes)\n",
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
    status_ = httpCode ? String("SOTA HTTP ") + httpCode : "SOTA CONNECTION FAILED";
    return false;
  }

  if (!payload.length()) {
    status_ = "SOTA RESPONSE INCOMPLETE";
    return false;
  }

  JsonDocument filter;
  filter[0]["activatorCallsign"] = true;
  filter[0]["associationCode"] = true;
  filter[0]["summitCode"] = true;
  filter[0]["frequency"] = true;
  filter[0]["mode"] = true;
  filter[0]["comments"] = true;

  JsonDocument doc;
  DeserializationError err =
      deserializeJson(doc, payload, DeserializationOption::Filter(filter));

  if (err) {
    Serial.printf("[sota] JSON error=%s bytes=%u\n",
                  err.c_str(), static_cast<unsigned>(payload.length()));
    status_ = String("SOTA JSON: ") + err.c_str();
    return false;
  }
  payload = "";

  JsonArray array = doc.as<JsonArray>();
  unsigned rejectedNoFreq = 0;
  unsigned rejectedRange = 0;
  unsigned rejectedBand = 0;
  unsigned rejectedModeFilter = 0;
  unsigned rejectedUnsupportedMode = 0;

  Serial.printf("[sota] JSON records=%u\n", static_cast<unsigned>(array.size()));

  for (JsonObject item : array) {
    const char* freqText = item["frequency"] | "";
    if (!freqText[0]) {
      ++rejectedNoFreq;
      continue;
    }

    // SOTAwatch returns MHz as text, e.g. "7.1355" or "14.058".
    const double mhz = atof(freqText);
    if (mhz <= 0.0) {
      ++rejectedNoFreq;
      continue;
    }

    const uint32_t hz = static_cast<uint32_t>(mhz * 1000000.0 + 0.5);
    if (hz < 500000UL || hz > 30000000UL) {
      ++rejectedRange;
      continue;
    }

    const String band = bandForFrequency(hz);
    if (!band.length()) {
      ++rejectedBand;
      continue;
    }
    if (bandFilter != "ALL" && bandFilter != band) {
      ++rejectedBand;
      continue;
    }

    String apiMode = item["mode"] | "";
    String apiModeUpper = apiMode;
    apiModeUpper.toUpperCase();

    if (modeFilter != "ALL") {
      if (modeFilter == "SSB") {
        if (apiModeUpper != "SSB" && apiModeUpper != "USB" && apiModeUpper != "LSB") {
          ++rejectedModeFilter;
          continue;
        }
      } else if (apiModeUpper != modeFilter) {
        ++rejectedModeFilter;
        continue;
      }
    }

    G106Mode normalized;
    String modeTag;
    if (!normalizeMode(apiMode, hz, normalized, modeTag)) {
      ++rejectedUnsupportedMode;
      continue;
    }

    if (spots_.size() >= MAX_SPOTS) {
      overflow_ = true;
      continue;
    }

    SotaSpot spot;
    spot.frequencyHz = hz;
    spot.mode = normalized;

    strlcpy(spot.activator, item["activatorCallsign"] | "?", sizeof(spot.activator));

    String assoc = item["associationCode"] | "";
    String summit = item["summitCode"] | "";
    String reference;
    if (assoc.length() && summit.length()) reference = assoc + "/" + summit;
    else if (summit.length()) reference = summit;
    else reference = "?";
    strlcpy(spot.reference, reference.c_str(), sizeof(spot.reference));

    String tags = String("#SOTA #") + band + " #" + modeTag;
    strlcpy(spot.tags, tags.c_str(), sizeof(spot.tags));

    String notes = item["comments"] | "";
    notes.trim();
    strlcpy(spot.notes, notes.c_str(), sizeof(spot.notes));

    spots_.push_back(spot);
  }

  std::sort(spots_.begin(), spots_.end(), [](const SotaSpot& a, const SotaSpot& b) {
    if (a.frequencyHz != b.frequencyHz) return a.frequencyHz < b.frequencyHz;
    return strcmp(a.activator, b.activator) < 0;
  });

  if (overflow_) status_ = "SOTA LIMIT REACHED - FILTER MORE";
  else status_ = String(spots_.size()) + " SOTA SPOTS LOADED";

  Serial.printf("[sota] loaded=%u band=%s mode=%s overflow=%d "
                "reject nofreq=%u range=%u band=%u modefilter=%u unsupported=%u\n",
                static_cast<unsigned>(spots_.size()), bandFilter.c_str(),
                modeFilter.c_str(), overflow_ ? 1 : 0,
                rejectedNoFreq, rejectedRange, rejectedBand,
                rejectedModeFilter, rejectedUnsupportedMode);

  return !spots_.empty() && !overflow_;
}

} // namespace nbd
