#include "nbd_pota_source.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <SD.h>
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

bool PotaSource::tokenSelected(const String& csvIn, const String& tokenIn) {
  String csv = csvIn; csv.toUpperCase(); csv.replace(" ", "");
  String token = tokenIn; token.toUpperCase();
  if (!csv.length() || csv == "ALL") return true;
  return (String(",") + csv + ",").indexOf(String(",") + token + ",") >= 0;
}

String PotaSource::regionForSpot(const String& locationDescIn, double latitude, double longitude) {
  String location = locationDescIn; location.toUpperCase();
  if (location.startsWith("US-")) return "US";
  if (location.startsWith("CA-")) return "CANADA";
  if (latitude >= 34.0 && latitude <= 72.0 && longitude >= -25.0 && longitude <= 45.0) return "EUROPE";
  if (latitude >= 5.0 && longitude > 45.0) return "ASIA";
  if (latitude < 5.0 && longitude >= 105.0) return "OCEANIA";
  if (latitude < 34.0 && longitude >= -120.0 && longitude <= -30.0) return "LATAM";
  if (latitude >= -36.0 && latitude <= 37.0 && longitude >= -20.0 && longitude <= 55.0) return "AFRICA";
  return "OTHER";
}

bool PotaSource::refresh() {
  if (WiFi.status() != WL_CONNECTED) {
    status_ = cacheValid_ ? "POTA REFRESH FAILED - USING LAST GOOD SNAPSHOT" : "WI-FI NOT CONNECTED";
    return false;
  }

  static constexpr const char* TEMP_PATH = "/nbd106/pota-refresh.tmp";
  int httpCode = 0;
  int received = 0;
  Serial.printf("[pota] heap before refresh free=%u largest=%u cached=%u\n",
                static_cast<unsigned>(ESP.getFreeHeap()),
                static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)),
                static_cast<unsigned>(cache_.size()));

  static constexpr uint32_t REFRESH_DEADLINE_MS = 10000;
  static constexpr uint32_t STREAM_IDLE_TIMEOUT_MS = 1800;
  static constexpr size_t STREAM_BUFFER_BYTES = 512;

  const uint32_t refreshStartedAt = millis();
  bool downloadComplete = false;
  bool storageFailure = false;
  int announced = -1;
  String failureStage = "POTA CONNECTION FAILED";

  auto refreshExpired = [&]() -> bool {
    return static_cast<uint32_t>(millis() - refreshStartedAt) >= REFRESH_DEADLINE_MS;
  };

  SD.remove(TEMP_PATH);
  for (int attempt = 0; attempt < 2 && !refreshExpired(); ++attempt) {
    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(1000);

    HTTPClient http;
    http.setConnectTimeout(3500);
    http.setTimeout(2000);
    http.setReuse(false);
    Serial.printf("[pota] HTTP attempt=%d requesting full activator snapshot\n", attempt + 1);
    if (!http.begin(client, "https://api.pota.app/spot/activator")) {
      Serial.printf("[pota] HTTP attempt=%d begin failed\n", attempt + 1);
      failureStage = "POTA CONNECTION FAILED";
      client.stop();
      continue;
    }

    http.addHeader("User-Agent", "MemPuck/1.0.0");
    http.addHeader("Accept-Encoding", "identity");
    http.addHeader("Connection", "close");
    httpCode = http.GET();
    announced = http.getSize();
    Serial.printf("[pota] HTTP attempt=%d code=%d announced=%d\n", attempt + 1, httpCode, announced);

    received = 0;
    bool attemptComplete = false;
    if (httpCode == HTTP_CODE_OK) {
      File temp = SD.open(TEMP_PATH, FILE_WRITE);
      if (!temp) {
        Serial.println("[pota] SD temp open failed");
        failureStage = "POTA SD TEMP FAILED";
        storageFailure = true;
      } else {
        WiFiClient* stream = http.getStreamPtr();
        uint8_t buffer[STREAM_BUFFER_BYTES];
        uint32_t lastProgressAt = millis();

        while (!refreshExpired()) {
          const int available = stream ? stream->available() : 0;
          if (available > 0) {
            size_t wanted = std::min(static_cast<size_t>(available), sizeof(buffer));
            if (announced >= 0) {
              const int remaining = announced - received;
              if (remaining <= 0) {
                attemptComplete = received == announced;
                break;
              }
              wanted = std::min(wanted, static_cast<size_t>(remaining));
            }

            const int count = stream->read(buffer, wanted);
            if (count > 0) {
              const size_t written = temp.write(buffer, static_cast<size_t>(count));
              if (written != static_cast<size_t>(count)) {
                Serial.printf("[pota] SD write failed wanted=%d written=%u\n",
                              count, static_cast<unsigned>(written));
                failureStage = "POTA SD WRITE FAILED";
                storageFailure = true;
                break;
              }
              received += count;
              lastProgressAt = millis();
              if (announced >= 0 && received == announced) {
                attemptComplete = true;
                break;
              }
              delay(1);
              continue;
            }
          }

          if (announced < 0 && stream && !stream->connected() && stream->available() == 0) {
            attemptComplete = received > 0;
            break;
          }
          if (announced >= 0 && stream && !stream->connected() && stream->available() == 0) {
            failureStage = "POTA DOWNLOAD INCOMPLETE";
            break;
          }
          if (static_cast<uint32_t>(millis() - lastProgressAt) >= STREAM_IDLE_TIMEOUT_MS) {
            failureStage = "POTA DOWNLOAD TIMED OUT";
            break;
          }

          // Keep the ESP32 watchdog and network tasks serviced while waiting,
          // but never surrender control to an unbounded stream helper.
          delay(2);
        }

        if (refreshExpired() && !attemptComplete && !storageFailure)
          failureStage = "POTA REFRESH TIMED OUT";

        temp.flush();
        temp.close();
      }
    } else {
      failureStage = httpCode > 0 ? String("POTA HTTP ") + httpCode : "POTA CONNECTION FAILED";
    }

    http.end();
    client.stop();
    downloadComplete = httpCode == HTTP_CODE_OK && attemptComplete && received > 0 &&
                       (announced < 0 || received == announced);
    Serial.printf("[pota] HTTP attempt=%d announced=%d received=%d complete=%u stage='%s' free=%u largest=%u\n",
                  attempt + 1, announced, received, downloadComplete ? 1U : 0U,
                  failureStage.c_str(), static_cast<unsigned>(ESP.getFreeHeap()),
                  static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));

    if (downloadComplete) break;
    SD.remove(TEMP_PATH);
    if (storageFailure || refreshExpired()) break;
    if (attempt == 0) {
      const uint32_t elapsed = static_cast<uint32_t>(millis() - refreshStartedAt);
      if (elapsed + 5000UL >= REFRESH_DEADLINE_MS) break;
      delay(150);
    }
  }

  if (!downloadComplete) {
    SD.remove(TEMP_PATH);
    status_ = cacheValid_ ? failureStage + " - USING LAST GOOD SNAPSHOT" : failureStage;
    Serial.printf("[pota] refresh abandoned safely: %s\n", status_.c_str());
    return false;
  }

  Serial.printf("[pota] payload spooled to SD bytes=%d; building JSON filter\n", received);

  JsonDocument filter;
  filter[0]["activator"] = true;
  filter[0]["frequency"] = true;
  filter[0]["mode"] = true;
  filter[0]["reference"] = true;
  filter[0]["comments"] = true;
  filter[0]["expire"] = true;
  filter[0]["locationDesc"] = true;
  filter[0]["latitude"] = true;
  filter[0]["longitude"] = true;

  File input = SD.open(TEMP_PATH, FILE_READ);
  if (!input) {
    SD.remove(TEMP_PATH);
    status_ = cacheValid_ ? "POTA SD READ FAILED - USING LAST GOOD SNAPSHOT" : "POTA SD READ FAILED";
    return false;
  }

  JsonDocument doc;
  Serial.printf("[pota] JSON parse begin free=%u largest=%u\n",
                static_cast<unsigned>(ESP.getFreeHeap()),
                static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));
  DeserializationError err = deserializeJson(doc, input, DeserializationOption::Filter(filter));
  input.close();
  SD.remove(TEMP_PATH);
  Serial.printf("[pota] JSON parse end error=%s records=%u free=%u largest=%u\n",
                err ? err.c_str() : "none",
                err ? 0U : static_cast<unsigned>(doc.as<JsonArray>().size()),
                static_cast<unsigned>(ESP.getFreeHeap()),
                static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));
  if (err) {
    status_ = cacheValid_ ? "POTA JSON FAILED - USING LAST GOOD SNAPSHOT" : String("POTA JSON: ") + err.c_str();
    return false;
  }

  std::vector<PotaSpot> candidate;
  candidate.reserve(std::min(static_cast<size_t>(doc.as<JsonArray>().size()), MAX_CACHED_SPOTS));
  bool candidateOverflow = false;
  size_t rejectedFrequency = 0, rejectedRange = 0, rejectedBand = 0, rejectedMode = 0;

  for (JsonObject item : doc.as<JsonArray>()) {
    const char* freqText = item["frequency"] | "";
    if (!freqText[0]) { ++rejectedFrequency; continue; }
    const double khz = atof(freqText);
    if (khz <= 0.0) { ++rejectedFrequency; continue; }
    const uint32_t hz = static_cast<uint32_t>(khz * 1000.0 + 0.5);
    if (hz < 500000UL || hz > 30000000UL) { ++rejectedRange; continue; }

    const String band = bandForFrequency(hz);
    if (!band.length()) { ++rejectedBand; continue; }

    String apiMode = item["mode"] | "";
    String apiModeUpper = apiMode; apiModeUpper.toUpperCase();
    String modeGroup;
    if (apiModeUpper == "SSB" || apiModeUpper == "USB" || apiModeUpper == "LSB") modeGroup = "SSB";
    else if (apiModeUpper == "CW") modeGroup = "CW";
    else if (apiModeUpper == "AM") modeGroup = "AM";
    else { ++rejectedMode; continue; }

    G106Mode normalized;
    String modeTag;
    if (!normalizeMode(apiMode, hz, normalized, modeTag)) { ++rejectedMode; continue; }

    if (candidate.size() >= MAX_CACHED_SPOTS) {
      candidateOverflow = true;
      continue;
    }

    const String locationDesc = item["locationDesc"] | "";
    const double latitude = item["latitude"] | 999.0;
    const double longitude = item["longitude"] | 999.0;
    const String region = regionForSpot(locationDesc, latitude, longitude);

    PotaSpot spot;
    spot.frequencyHz = hz;
    spot.mode = normalized;
    strlcpy(spot.activator, item["activator"] | "?", sizeof(spot.activator));
    strlcpy(spot.reference, item["reference"] | "?", sizeof(spot.reference));
    strlcpy(spot.band, band.c_str(), sizeof(spot.band));
    strlcpy(spot.modeGroup, modeGroup.c_str(), sizeof(spot.modeGroup));
    strlcpy(spot.region, region.c_str(), sizeof(spot.region));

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
    candidate.push_back(spot);
  }

  std::sort(candidate.begin(), candidate.end(), [](const PotaSpot& a, const PotaSpot& b) {
    if (a.frequencyHz != b.frequencyHz) return a.frequencyHz < b.frequencyHz;
    return strcmp(a.activator, b.activator) < 0;
  });

  Serial.printf("[pota] accepted=%u rejected missing-frequency=%u range=%u band=%u mode=%u overflow=%u; committing cache\n",
                static_cast<unsigned>(candidate.size()), static_cast<unsigned>(rejectedFrequency),
                static_cast<unsigned>(rejectedRange), static_cast<unsigned>(rejectedBand),
                static_cast<unsigned>(rejectedMode), candidateOverflow ? 1U : 0U);
  cache_.swap(candidate);
  cacheOverflow_ = candidateOverflow;
  cacheValid_ = true;
  lastRefreshMillis_ = millis();
  Serial.printf("[pota] cached=%u overflow=%d free=%u largest=%u\n",
                static_cast<unsigned>(cache_.size()), cacheOverflow_ ? 1 : 0,
                static_cast<unsigned>(ESP.getFreeHeap()),
                static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));
  return true;
}

bool PotaSource::applyFilters(const String& bandFilterIn, const String& modeFilterIn,
                              const String& regionFilterIn) {
  std::vector<PotaSpot>().swap(spots_);
  overflow_ = false;
  if (!cacheValid_) {
    status_ = "NO POTA SNAPSHOT - REFRESH FIRST";
    return false;
  }

  String bands = bandFilterIn; bands.toUpperCase();
  String modes = modeFilterIn; modes.toUpperCase();
  String regions = regionFilterIn; regions.toUpperCase();

  for (const PotaSpot& spot : cache_) {
    if (!tokenSelected(bands, spot.band)) continue;
    if (!tokenSelected(modes, spot.modeGroup)) continue;
    if (!tokenSelected(regions, spot.region)) continue;
    if (spots_.size() >= MAX_SPOTS) {
      overflow_ = true;
      continue;
    }
    spots_.push_back(spot);
  }

  if (overflow_) status_ = "MORE THAN 96 MATCH - FILTER MORE";
  else {
    status_ = String(spots_.size()) + " MATCHING OF " + cache_.size() + " CACHED";
    if (cacheOverflow_) status_ += " (CACHE LIMIT REACHED)";
  }
  return !overflow_;
}

bool PotaSource::fetch(const String& bandFilters, const String& modeFilters,
                       const String& regionFilters) {
  const bool refreshed = refresh();
  if (!refreshed && !cacheValid_) return false;
  applyFilters(bandFilters, modeFilters, regionFilters);
  return refreshed && !spots_.empty() && !overflow_;
}

} // namespace nbd
