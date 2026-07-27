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
};

class PotaSource {
public:
  static constexpr size_t MAX_SPOTS = 96;

  bool fetch(const String& bandFilter, const String& modeFilter);
  const std::vector<PotaSpot>& spots() const { return spots_; }
  bool overflow() const { return overflow_; }
  const String& status() const { return status_; }

  static String bandForFrequency(uint32_t hz);

private:
  std::vector<PotaSpot> spots_;
  bool overflow_ = false;
  String status_;

  static bool normalizeMode(const String& apiMode, uint32_t hz, G106Mode& mode, String& modeTag);
};

} // namespace nbd
