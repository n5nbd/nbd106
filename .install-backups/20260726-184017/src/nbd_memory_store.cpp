#include "nbd_memory_store.h"
#include <cstring>

namespace nbd {

namespace {

Memory makeMemory(uint32_t id,
                  uint32_t frequencyHz,
                  G106Mode mode,
                  const char* name,
                  const char* tags,
                  const char* notes,
                  bool favorite) {
  Memory m{};
  m.id = id;
  m.frequencyHz = frequencyHz;
  m.mode = mode;
  strlcpy(m.name, name ? name : "", sizeof(m.name));
  strlcpy(m.tags, tags ? tags : "", sizeof(m.tags));
  strlcpy(m.notes, notes ? notes : "", sizeof(m.notes));
  m.favorite = favorite;
  return m;
}

} // namespace

bool MemoryStore::begin() {
  if (loadFromNvs()) {
    Serial.printf("[memory-db] loaded %u memories schema=%u\n",
                  static_cast<unsigned>(count_),
                  static_cast<unsigned>(SCHEMA_VERSION));
    return true;
  }

  loadDefaults();
  const bool ok = save();
  Serial.printf("[memory-db] initialized defaults count=%u saved=%d\n",
                static_cast<unsigned>(count_), ok ? 1 : 0);
  return ok;
}

const Memory* MemoryStore::get(uint8_t index) const {
  if (index >= count_) return nullptr;
  return &memories_[index];
}

Memory* MemoryStore::getMutable(uint8_t index) {
  if (index >= count_) return nullptr;
  return &memories_[index];
}

bool MemoryStore::append(const Memory& memory) {
  if (count_ >= MAX_MEMORIES) return false;
  Memory stored = memory;
  if (stored.id == 0) stored.id = nextId_++;
  if (stored.id >= nextId_) nextId_ = stored.id + 1;
  memories_[count_++] = stored;
  return save();
}

bool MemoryStore::update(uint8_t index, const Memory& memory) {
  if (index >= count_) return false;
  memories_[index] = memory;
  return save();
}

bool MemoryStore::erase(uint8_t index) {
  if (index >= count_) return false;
  for (uint8_t i = index; i + 1 < count_; ++i) {
    memories_[i] = memories_[i + 1];
  }
  if (count_ > 0) {
    --count_;
    memories_[count_] = Memory{};
  }
  return save();
}

bool MemoryStore::move(uint8_t from, uint8_t to) {
  if (from >= count_ || to >= count_) return false;
  if (from == to) return true;

  const Memory temp = memories_[from];
  if (from < to) {
    for (uint8_t i = from; i < to; ++i) memories_[i] = memories_[i + 1];
  } else {
    for (uint8_t i = from; i > to; --i) memories_[i] = memories_[i - 1];
  }
  memories_[to] = temp;
  return save();
}

bool MemoryStore::save() {
  Preferences prefs;
  if (!prefs.begin("nbd-mem", false)) return false;

  Header header{MAGIC, SCHEMA_VERSION, count_, 0, nextId_};
  const size_t headerWritten = prefs.putBytes("header", &header, sizeof(header));
  const size_t dataBytes = static_cast<size_t>(count_) * sizeof(Memory);
  const size_t dataWritten = dataBytes ? prefs.putBytes("records", memories_, dataBytes) : 0;
  prefs.end();

  if (headerWritten != sizeof(header)) return false;
  if (dataBytes && dataWritten != dataBytes) return false;
  return true;
}

bool MemoryStore::restoreDefaults() {
  loadDefaults();
  return save();
}

void MemoryStore::loadDefaults() {
  for (uint8_t i = 0; i < MAX_MEMORIES; ++i) memories_[i] = Memory{};

  memories_[0] = makeMemory(1, 14074000, G106Mode::USB_D,
                            "FT8 CALLING", "#FT8  #20M",
                            "Standard 20 meter FT8 calling frequency.", true);
  memories_[1] = makeMemory(2, 7074000, G106Mode::USB_D,
                            "FT8 CALLING", "#FT8  #40M",
                            "Standard 40 meter FT8 calling frequency.", true);
  memories_[2] = makeMemory(3, 14230000, G106Mode::USB,
                            "SSTV", "#SSTV  #20M",
                            "Common 20 meter SSTV activity frequency.", false);
  memories_[3] = makeMemory(4, 10000000, G106Mode::AM,
                            "WWV", "#TIME  #SWL",
                            "WWV time and frequency standard.", true);
  count_ = 4;
  nextId_ = 5;
}

bool MemoryStore::loadFromNvs() {
  Preferences prefs;
  if (!prefs.begin("nbd-mem", true)) return false;

  Header header{};
  const size_t headerRead = prefs.getBytes("header", &header, sizeof(header));
  if (headerRead != sizeof(header) ||
      header.magic != MAGIC ||
      header.version != SCHEMA_VERSION ||
      header.count > MAX_MEMORIES) {
    prefs.end();
    return false;
  }

  const size_t expected = static_cast<size_t>(header.count) * sizeof(Memory);
  if (expected > 0) {
    const size_t actual = prefs.getBytes("records", memories_, expected);
    if (actual != expected) {
      prefs.end();
      return false;
    }
  }
  prefs.end();

  count_ = header.count;
  nextId_ = header.nextId > 0 ? header.nextId : 1;
  for (uint8_t i = 0; i < count_; ++i) {
    if (memories_[i].id >= nextId_) nextId_ = memories_[i].id + 1;
  }
  return true;
}

} // namespace nbd
