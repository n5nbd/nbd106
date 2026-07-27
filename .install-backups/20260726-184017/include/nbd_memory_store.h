#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include "nbd_model.h"

namespace nbd {

// Persistent, UI-independent memory database.  The touchscreen and future web
// interface both operate on this same model rather than maintaining separate
// channel lists.
class MemoryStore {
public:
  static constexpr uint8_t MAX_MEMORIES = 32;
  static constexpr uint16_t SCHEMA_VERSION = 1;

  bool begin();

  uint8_t count() const { return count_; }
  const Memory* get(uint8_t index) const;
  Memory* getMutable(uint8_t index);

  bool append(const Memory& memory);
  bool update(uint8_t index, const Memory& memory);
  bool erase(uint8_t index);
  bool move(uint8_t from, uint8_t to);
  bool save();
  bool restoreDefaults();

private:
  static constexpr uint32_t MAGIC = 0x4E42444DUL; // "NBDM"

  struct Header {
    uint32_t magic;
    uint16_t version;
    uint8_t count;
    uint8_t reserved;
    uint32_t nextId;
  };

  Memory memories_[MAX_MEMORIES]{};
  uint8_t count_ = 0;
  uint32_t nextId_ = 1;

  void loadDefaults();
  bool loadFromNvs();
};

} // namespace nbd
