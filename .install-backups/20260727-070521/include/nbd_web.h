#pragma once

#include <Arduino.h>
#include <WebServer.h>
#include "nbd_ui.h"
#include "g106_controller.h"

namespace nbd {

// Small HTTP/JSON facade over the same model used by the CYD UI.
// v048 intentionally starts with status + memory CRUD; live radio control can
// be layered onto the same API after the browser plumbing is field-tested.
class NbdWeb {
public:
  NbdWeb(NbdUi& ui, G106Controller& g106);
  void begin();
  void tick();

private:
  NbdUi& ui_;
  G106Controller& g106_;
  WebServer server_{80};
  bool started_ = false;

  void handleRoot();
  void handleStatus();
  void handleMemories();
  void handleSaveMemory();
  void handleDeleteMemory();
  void handleNotFound();

  static String jsonEscape(const char* text);
  static bool parseMode(const char* text, G106Mode& mode);
  int findMemoryById(uint32_t id) const;
};

} // namespace nbd
