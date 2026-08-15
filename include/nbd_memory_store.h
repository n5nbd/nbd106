#pragma once

#include <Arduino.h>
#include <vector>
#include "nbd_model.h"

namespace nbd {

// Persistent, UI-independent memory database.
//
// Memory records live on the CYD SD card in /nbd106/memories.json.  NVS is
// intentionally reserved for small device settings (theme, Wi-Fi, touch, ...).
// The touchscreen and future web interface both operate on this same store.
class MemoryStore {
public:
  static constexpr uint16_t SCHEMA_VERSION = 3;
  static constexpr uint16_t MIN_READABLE_SCHEMA_VERSION = 2;
  static constexpr const char* DIRECTORY = "/nbd106";
  static constexpr const char* DATABASE_PATH = "/nbd106/memories.json";

  bool begin();

  size_t count() const { return memories_.size(); }
  const Memory* get(size_t index) const;
  Memory* getMutable(size_t index);

  bool append(const Memory& memory);
  bool update(size_t index, const Memory& memory);
  bool erase(size_t index);
  bool move(size_t from, size_t to);
  bool save();
  bool restoreDefaults();
  int findByFrequency(uint32_t frequencyHz) const;

  // Portable JSON backup/restore used by the web interface. Replace swaps the
  // complete database only after the uploaded document validates. Append adds
  // only previously unseen frequencies and assigns fresh local IDs.
  bool exportJson(String& out) const;
  bool importJson(const String& json,
                  bool appendMode,
                  size_t& importedCount,
                  size_t& skippedCount,
                  String& error);

  bool storageReady() const { return storageReady_; }
  bool databaseError() const { return databaseError_; }
  const char* databasePath() const { return DATABASE_PATH; }

private:
  std::vector<Memory> memories_;
  uint32_t nextId_ = 1;
  bool storageReady_ = false;
  bool databaseError_ = false;
  uint16_t loadedSchema_ = SCHEMA_VERSION;

  void loadDefaults();
  bool mountSd();
  bool loadFromPath(const char* path);
  bool recoverFromBackup();
  bool writeJson(const char* path);
};

} // namespace nbd
