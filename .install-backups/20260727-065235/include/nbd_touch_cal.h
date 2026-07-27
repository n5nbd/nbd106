#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include "nbd_touch.h"
#include "nbd_board.h"

namespace nbd {

struct TouchCalibration {
  bool valid = true;
  bool swapAxes = false;
  bool invertX = false;
  bool invertY = true;
  int16_t rawXMin = board::TOUCH_X_MIN;
  int16_t rawXMax = board::TOUCH_X_MAX;
  int16_t rawYMin = board::TOUCH_Y_MIN;
  int16_t rawYMax = board::TOUCH_Y_MAX;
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
      cal.rawXMin = prefs.getShort("tc_xmin", board::TOUCH_X_MIN);
      cal.rawXMax = prefs.getShort("tc_xmax", board::TOUCH_X_MAX);
      cal.rawYMin = prefs.getShort("tc_ymin", board::TOUCH_Y_MIN);
      cal.rawYMax = prefs.getShort("tc_ymax", board::TOUCH_Y_MAX);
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
