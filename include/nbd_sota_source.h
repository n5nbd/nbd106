#pragma once

#include <Arduino.h>
#include <vector>
#include "nbd_model.h"

namespace nbd {

struct SotaSpot {
  uint32_t frequencyHz = 0;
  G106Mode mode = G106Mode::USB;
  char activator[20] = {0};
  char reference[20] = {0};
  char tags[48] = {0};
  char notes[128] = {0};
  char band[8] = {0};
  char modeGroup[8] = {0};
  char region[12] = {0};
};

class SotaSource {
public:
  static constexpr size_t MAX_SPOTS = 96;
  static constexpr size_t MAX_CACHED_SPOTS = 192;

  bool fetch(const String& bandFilters, const String& modeFilters,
             const String& regionFilters = "ALL");
  bool refresh();
  bool applyFilters(const String& bandFilters, const String& modeFilters,
                    const String& regionFilters = "ALL");

  const std::vector<SotaSpot>& spots() const { return spots_; }
  bool overflow() const { return overflow_; }
  const String& status() const { return status_; }
  bool cacheValid() const { return cacheValid_; }
  bool cacheOverflow() const { return cacheOverflow_; }
  size_t cachedCount() const { return cache_.size(); }
  uint32_t lastRefreshMillis() const { return lastRefreshMillis_; }

private:
  std::vector<SotaSpot> cache_;
  std::vector<SotaSpot> spots_;
  bool overflow_ = false;
  bool cacheOverflow_ = false;
  bool cacheValid_ = false;
  uint32_t lastRefreshMillis_ = 0;
  String status_;

  static String bandForFrequency(uint32_t hz);
  static bool normalizeMode(const String& apiMode, uint32_t hz, G106Mode& mode, String& modeTag);
  static bool tokenSelected(const String& csv, const String& token);
  static String regionForAssociation(const String& associationCode);
};

} // namespace nbd
