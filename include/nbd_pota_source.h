#pragma once

#include <Arduino.h>
#include <vector>
#include "nbd_model.h"

namespace nbd {

struct PotaSpot {
  uint32_t frequencyHz = 0;
  G106Mode mode = G106Mode::USB;
  char activator[20] = {0};
  char reference[16] = {0};
  char tags[48] = {0};
  char notes[128] = {0};
  // Cached source metadata used for instant local filtering.
  char band[8] = {0};
  char modeGroup[8] = {0};
  char region[12] = {0};
};

class PotaSource {
public:
  static constexpr size_t MAX_SPOTS = 96;
  static constexpr size_t MAX_CACHED_SPOTS = 192;

  // Compatibility entry point: refresh the complete feed, then filter locally.
  bool fetch(const String& bandFilters, const String& modeFilters, const String& regionFilters = "ALL");
  bool refresh();
  bool applyFilters(const String& bandFilters, const String& modeFilters,
                    const String& regionFilters = "ALL");

  const std::vector<PotaSpot>& spots() const { return spots_; }
  bool overflow() const { return overflow_; }
  const String& status() const { return status_; }
  bool cacheValid() const { return cacheValid_; }
  bool cacheOverflow() const { return cacheOverflow_; }
  size_t cachedCount() const { return cache_.size(); }
  uint32_t lastRefreshMillis() const { return lastRefreshMillis_; }

  static String bandForFrequency(uint32_t hz);

private:
  std::vector<PotaSpot> cache_;
  std::vector<PotaSpot> spots_;
  bool overflow_ = false;
  bool cacheOverflow_ = false;
  bool cacheValid_ = false;
  uint32_t lastRefreshMillis_ = 0;
  String status_;

  static bool normalizeMode(const String& apiMode, uint32_t hz, G106Mode& mode, String& modeTag);
  static bool tokenSelected(const String& csv, const String& token);
  static String regionForSpot(const String& locationDesc, double latitude, double longitude);
};

} // namespace nbd
