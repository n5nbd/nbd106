#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include "nbd_touch.h"
#include "nbd_board.h"

namespace nbd {

struct TouchCalibration {
  bool valid = false;
  bool swapAxes = false;
  bool invertX = false;
  bool invertY = false;
  int16_t rawXMin = 200;
  int16_t rawXMax = 3700;
  int16_t rawYMin = 240;
  int16_t rawYMax = 3800;
};

class TouchCalStore {
public:
  bool load(TouchCalibration& cal) {
    Preferences prefs;
    if (!prefs.begin("nbd106", true)) return false;
    bool ok = prefs.getBool("tc_valid", false);
    if (ok) {
      cal.valid = true;
      cal.swapAxes = prefs.getBool("tc_swap", false);
      cal.invertX = prefs.getBool("tc_invx", false);
      cal.invertY = prefs.getBool("tc_invy", false);
      cal.rawXMin = prefs.getShort("tc_xmin", 200);
      cal.rawXMax = prefs.getShort("tc_xmax", 3700);
      cal.rawYMin = prefs.getShort("tc_ymin", 240);
      cal.rawYMax = prefs.getShort("tc_ymax", 3800);
    }
    prefs.end();
    return ok;
  }

  bool save(const TouchCalibration& cal) {
    Preferences prefs;
    if (!prefs.begin("nbd106", false)) return false;
    prefs.putBool("tc_valid", cal.valid);
    prefs.putBool("tc_swap", cal.swapAxes);
    prefs.putBool("tc_invx", cal.invertX);
    prefs.putBool("tc_invy", cal.invertY);
    prefs.putShort("tc_xmin", cal.rawXMin);
    prefs.putShort("tc_xmax", cal.rawXMax);
    prefs.putShort("tc_ymin", cal.rawYMin);
    prefs.putShort("tc_ymax", cal.rawYMax);
    prefs.end();
    return true;
  }

  void clear() {
    Preferences prefs;
    if (!prefs.begin("nbd106", false)) return;
    prefs.remove("tc_valid");
    prefs.remove("tc_swap");
    prefs.remove("tc_invx");
    prefs.remove("tc_invy");
    prefs.remove("tc_xmin");
    prefs.remove("tc_xmax");
    prefs.remove("tc_ymin");
    prefs.remove("tc_ymax");
    prefs.end();
  }
};

} // namespace nbd
