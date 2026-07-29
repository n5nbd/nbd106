#include "nbd_sota_source.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <algorithm>
#include <esp_heap_caps.h>
#include "nbd_version.h"

namespace nbd {

String SotaSource::bandForFrequency(uint32_t hz) {
  if (hz >= 1800000UL && hz <= 2000000UL) return "160M";
  if (hz >= 3500000UL && hz <= 4000000UL) return "80M";
  if (hz >= 5300000UL && hz <= 5500000UL) return "60M";
  if (hz >= 7000000UL && hz <= 7300000UL) return "40M";
  if (hz >= 10100000UL && hz <= 10150000UL) return "30M";
  if (hz >= 14000000UL && hz <= 14350000UL) return "20M";
  if (hz >= 18068000UL && hz <= 18168000UL) return "17M";
  if (hz >= 21000000UL && hz <= 21450000UL) return "15M";
  if (hz >= 24890000UL && hz <= 24990000UL) return "12M";
  if (hz >= 28000000UL && hz <= 30000000UL) return "10M";
  return "";
}

bool SotaSource::normalizeMode(const String& apiModeIn, uint32_t hz, G106Mode& mode, String& modeTag) {
  String m = apiModeIn; m.toUpperCase(); m.trim();
  if (m == "CW") { mode = G106Mode::CW; modeTag = "CW"; return true; }
  if (m == "AM") { mode = G106Mode::AM; modeTag = "AM"; return true; }
  if (m == "SSB" || m == "USB" || m == "LSB") {
    if (m == "USB") mode = G106Mode::USB;
    else if (m == "LSB") mode = G106Mode::LSB;
    else mode = hz < 10000000UL ? G106Mode::LSB : G106Mode::USB;
    modeTag = (mode == G106Mode::LSB) ? "LSB" : "USB";
    return true;
  }
  return false;
}

bool SotaSource::tokenSelected(const String& csvIn, const String& tokenIn) {
  String csv = csvIn; csv.toUpperCase(); csv.replace(" ", "");
  String token = tokenIn; token.toUpperCase();
  if (!csv.length() || csv == "ALL") return true;
  return (String(",") + csv + ",").indexOf(String(",") + token + ",") >= 0;
}

String SotaSource::regionForAssociation(const String& associationCodeIn) {
  String a = associationCodeIn; a.toUpperCase(); a.trim();
  if (a.startsWith("W") || a.startsWith("K") || a.startsWith("N") || a == "KH6" || a == "KL7") return "US";
  if (a.startsWith("VE") || a.startsWith("VA") || a.startsWith("VO") || a.startsWith("VY")) return "CANADA";
  if (a.startsWith("VK") || a.startsWith("ZL") || a.startsWith("FK") || a.startsWith("FO")) return "OCEANIA";
  if (a.startsWith("JA") || a.startsWith("HL") || a.startsWith("BY") || a.startsWith("VR") ||
      a.startsWith("VU") || a.startsWith("HS") || a.startsWith("9M") || a.startsWith("4X")) return "ASIA";
  if (a.startsWith("PY") || a.startsWith("LU") || a.startsWith("CE") || a.startsWith("CX") ||
      a.startsWith("YV") || a.startsWith("HK") || a.startsWith("OA")) return "LATAM";
  if (a.startsWith("ZS") || a.startsWith("5R") || a.startsWith("EA8") || a.startsWith("CN") ||
      a.startsWith("7X") || a.startsWith("5H")) return "AFRICA";
  if (a.startsWith("G") || a.startsWith("GM") || a.startsWith("GW") || a.startsWith("GI") ||
      a.startsWith("EI") || a.startsWith("F") || a.startsWith("DL") || a.startsWith("EA") ||
      a.startsWith("I") || a.startsWith("OE") || a.startsWith("HB") || a.startsWith("ON") ||
      a.startsWith("PA") || a.startsWith("OK") || a.startsWith("OM") || a.startsWith("SP") ||
      a.startsWith("SM") || a.startsWith("LA") || a.startsWith("OH") || a.startsWith("CT") ||
      a.startsWith("S5") || a.startsWith("9A") || a.startsWith("YO") || a.startsWith("LZ") ||
      a.startsWith("SV") || a.startsWith("TA")) return "EUROPE";
  return "OTHER";
}

bool SotaSource::refresh() {
  if (WiFi.status() != WL_CONNECTED) {
    status_ = cacheValid_ ? "SOTA REFRESH FAILED - USING LAST GOOD SNAPSHOT" : "WI-FI NOT CONNECTED";
    return false;
  }

  String payload;
  int httpCode = 0;
  Serial.printf("[sota] heap before refresh free=%u largest=%u cached=%u\n",
                static_cast<unsigned>(ESP.getFreeHeap()),
                static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)),
                static_cast<unsigned>(cache_.size()));

  for (int attempt = 0; attempt < 2; ++attempt) {
    WiFiClientSecure client; client.setInsecure(); client.setTimeout(20000);
    HTTPClient http; http.setTimeout(20000); http.setReuse(false); http.useHTTP10(true);
    if (!http.begin(client, "https://api2.sota.org.uk/api/spots/2/all")) continue;
    http.addHeader("User-Agent", String("MemPuck/") + NBD106_VERSION);
    http.addHeader("Accept-Encoding", "identity");
    Serial.printf("[sota] HTTP attempt=%d requesting 2-hour snapshot\n", attempt + 1);
    httpCode = http.GET();
    Serial.printf("[sota] HTTP attempt=%d code=%d announced=%d\n", attempt + 1, httpCode, http.getSize());
    if (httpCode == HTTP_CODE_OK) {
      payload = http.getString();
      Serial.printf("[sota] HTTP attempt=%d received=%u free=%u largest=%u\n",
                    attempt + 1, static_cast<unsigned>(payload.length()),
                    static_cast<unsigned>(ESP.getFreeHeap()),
                    static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));
      String trimmed = payload; trimmed.trim();
      const bool complete = trimmed.length() >= 2 && trimmed[0] == '[' && trimmed[trimmed.length()-1] == ']';
      http.end();
      if (complete) break;
      payload = ""; delay(150);
    } else { http.end(); payload = ""; if (attempt == 0) delay(150); }
  }

  if (httpCode != HTTP_CODE_OK || !payload.length()) {
    status_ = cacheValid_ ? "SOTA REFRESH FAILED - USING LAST GOOD SNAPSHOT" :
              (httpCode ? String("SOTA HTTP ") + httpCode : "SOTA CONNECTION FAILED");
    return false;
  }

  Serial.printf("[sota] payload complete bytes=%u; building JSON filter\n",
                static_cast<unsigned>(payload.length()));

  JsonDocument filter;
  filter[0]["activatorCallsign"] = true;
  filter[0]["associationCode"] = true;
  filter[0]["summitCode"] = true;
  filter[0]["frequency"] = true;
  filter[0]["mode"] = true;
  filter[0]["comments"] = true;
  JsonDocument doc;
  Serial.printf("[sota] JSON parse begin free=%u largest=%u\n",
                static_cast<unsigned>(ESP.getFreeHeap()),
                static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));
  DeserializationError err = deserializeJson(doc, payload, DeserializationOption::Filter(filter));
  Serial.printf("[sota] JSON parse end error=%s records=%u free=%u largest=%u\n",
                err ? err.c_str() : "none",
                err ? 0U : static_cast<unsigned>(doc.as<JsonArray>().size()),
                static_cast<unsigned>(ESP.getFreeHeap()),
                static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));
  if (err) {
    status_ = cacheValid_ ? "SOTA JSON FAILED - USING LAST GOOD SNAPSHOT" : String("SOTA JSON: ") + err.c_str();
    return false;
  }
  payload = "";

  std::vector<SotaSpot> candidate;
  candidate.reserve(std::min(static_cast<size_t>(doc.as<JsonArray>().size()), MAX_CACHED_SPOTS));
  bool candidateOverflow = false;

  unsigned rejectedFrequencyMissing = 0;
  unsigned rejectedFrequencyRange = 0;
  unsigned rejectedBand = 0;
  unsigned rejectedMode = 0;
  unsigned recordIndex = 0;

  for (JsonObject item : doc.as<JsonArray>()) {
    JsonVariant freqValue = item["frequency"];
    double rawFrequency = 0.0;
    String rawFrequencyText;
    if (freqValue.is<const char*>()) {
      rawFrequencyText = freqValue.as<const char*>();
      rawFrequencyText.trim();
      rawFrequency = rawFrequencyText.toDouble();
    } else if (freqValue.is<double>() || freqValue.is<float>() ||
               freqValue.is<long>() || freqValue.is<unsigned long>() ||
               freqValue.is<int>() || freqValue.is<unsigned int>()) {
      rawFrequency = freqValue.as<double>();
      rawFrequencyText = String(rawFrequency, 6);
    }

    String apiMode = item["mode"] | "";
    apiMode.trim();
    if (recordIndex == 0) {
      Serial.printf("[sota] first record frequency='%s' mode='%s' assoc='%s' summit='%s'\n",
                    rawFrequencyText.c_str(), apiMode.c_str(),
                    (item["associationCode"] | ""), (item["summitCode"] | ""));
    }
    ++recordIndex;

    if (rawFrequency <= 0.0) { ++rejectedFrequencyMissing; continue; }

    // SOTA clients have encountered frequency represented as either a JSON
    // number or string. Accept MHz, kHz, or Hz magnitudes defensively.
    double hzDouble = rawFrequency;
    if (rawFrequency < 1000.0) hzDouble = rawFrequency * 1000000.0;
    else if (rawFrequency < 100000.0) hzDouble = rawFrequency * 1000.0;
    if (hzDouble < 500000.0 || hzDouble > 30000000.0) {
      ++rejectedFrequencyRange;
      continue;
    }
    const uint32_t hz = static_cast<uint32_t>(hzDouble + 0.5);
    const String band = bandForFrequency(hz);
    if (!band.length()) { ++rejectedBand; continue; }

    String apiModeUpper = apiMode; apiModeUpper.toUpperCase();
    String modeGroup;
    if (apiModeUpper == "SSB" || apiModeUpper == "USB" || apiModeUpper == "LSB") modeGroup = "SSB";
    else if (apiModeUpper == "CW") modeGroup = "CW";
    else if (apiModeUpper == "AM") modeGroup = "AM";
    else { ++rejectedMode; continue; }

    G106Mode normalized; String modeTag;
    if (!normalizeMode(apiMode, hz, normalized, modeTag)) { ++rejectedMode; continue; }
    if (candidate.size() >= MAX_CACHED_SPOTS) { candidateOverflow = true; continue; }

    String assoc = item["associationCode"] | "";
    String summit = item["summitCode"] | "";
    String reference = assoc.length() && summit.length() ? assoc + "/" + summit : (summit.length() ? summit : "?");
    String region = regionForAssociation(assoc);

    SotaSpot spot;
    spot.frequencyHz = hz;
    spot.mode = normalized;
    strlcpy(spot.activator, item["activatorCallsign"] | "?", sizeof(spot.activator));
    strlcpy(spot.reference, reference.c_str(), sizeof(spot.reference));
    strlcpy(spot.band, band.c_str(), sizeof(spot.band));
    strlcpy(spot.modeGroup, modeGroup.c_str(), sizeof(spot.modeGroup));
    strlcpy(spot.region, region.c_str(), sizeof(spot.region));
    String tags = String("#SOTA #") + band + " #" + modeTag;
    strlcpy(spot.tags, tags.c_str(), sizeof(spot.tags));
    String notes = item["comments"] | ""; notes.trim();
    strlcpy(spot.notes, notes.c_str(), sizeof(spot.notes));
    candidate.push_back(spot);
  }

  std::sort(candidate.begin(), candidate.end(), [](const SotaSpot& a, const SotaSpot& b) {
    if (a.frequencyHz != b.frequencyHz) return a.frequencyHz < b.frequencyHz;
    return strcmp(a.activator, b.activator) < 0;
  });
  Serial.printf("[sota] accepted=%u rejected missing-frequency=%u range=%u band=%u mode=%u overflow=%d; committing cache\n",
                static_cast<unsigned>(candidate.size()), rejectedFrequencyMissing,
                rejectedFrequencyRange, rejectedBand, rejectedMode,
                candidateOverflow ? 1 : 0);
  cache_.swap(candidate);
  cacheOverflow_ = candidateOverflow;
  cacheValid_ = true;
  lastRefreshMillis_ = millis();
  status_ = String(cache_.size()) + " SOTA SPOTS CACHED";
  Serial.printf("[sota] cached=%u overflow=%d free=%u largest=%u\n",
                static_cast<unsigned>(cache_.size()), cacheOverflow_ ? 1 : 0,
                static_cast<unsigned>(ESP.getFreeHeap()),
                static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));
  return true;
}

bool SotaSource::applyFilters(const String& bandFilters, const String& modeFilters,
                              const String& regionFilters) {
  std::vector<SotaSpot>().swap(spots_);
  overflow_ = false;
  if (!cacheValid_) { status_ = "NO SOTA SNAPSHOT - REFRESH FIRST"; return false; }
  for (const SotaSpot& spot : cache_) {
    if (!tokenSelected(bandFilters, spot.band)) continue;
    if (!tokenSelected(modeFilters, spot.modeGroup)) continue;
    if (!tokenSelected(regionFilters, spot.region)) continue;
    if (spots_.size() >= MAX_SPOTS) { overflow_ = true; continue; }
    spots_.push_back(spot);
  }
  if (overflow_) status_ = "MORE THAN 96 MATCH - FILTER MORE";
  else {
    status_ = String(spots_.size()) + " MATCHING OF " + cache_.size() + " CACHED";
    if (cacheOverflow_) status_ += " (CACHE LIMIT REACHED)";
  }
  return !overflow_;
}

bool SotaSource::fetch(const String& bandFilters, const String& modeFilters,
                       const String& regionFilters) {
  const bool refreshed = refresh();
  if (!refreshed && !cacheValid_) return false;
  applyFilters(bandFilters, modeFilters, regionFilters);
  return refreshed && !spots_.empty() && !overflow_;
}

} // namespace nbd
