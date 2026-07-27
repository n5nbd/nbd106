#include "nbd_pota_source.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <algorithm>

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
  spots_.clear();
  overflow_ = false;

  if (WiFi.status() != WL_CONNECTED) {
    status_ = "WI-FI NOT CONNECTED";
    return false;
  }

  String bandFilter = bandFilterIn;
  String modeFilter = modeFilterIn;
  bandFilter.toUpperCase();
  modeFilter.toUpperCase();

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(12000);
  if (!http.begin(client, "https://api.pota.app/spot/activator")) {
    status_ = "POTA CONNECTION FAILED";
    return false;
  }
  http.addHeader("User-Agent", "NBD106/0.0.46");
  const int code = http.GET();
  if (code != HTTP_CODE_OK) {
    status_ = String("POTA HTTP ") + code;
    http.end();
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
  DeserializationError err = deserializeJson(doc, http.getStream(),
                                               DeserializationOption::Filter(filter));
  http.end();
  if (err) {
    status_ = String("POTA JSON: ") + err.c_str();
    return false;
  }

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
