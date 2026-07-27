#include "nbd_memory_store.h"
#include "nbd_board.h"

#include <ArduinoJson.h>
#include <SD.h>
#include <SPI.h>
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

bool modeFromLabel(const char* text, G106Mode& mode) {
  if (!text) return false;
  if (!strcmp(text, "LSB"))   mode = G106Mode::LSB;
  else if (!strcmp(text, "USB"))   mode = G106Mode::USB;
  else if (!strcmp(text, "LSB-D")) mode = G106Mode::LSB_D;
  else if (!strcmp(text, "USB-D")) mode = G106Mode::USB_D;
  else if (!strcmp(text, "AM"))    mode = G106Mode::AM;
  else if (!strcmp(text, "CW"))    mode = G106Mode::CW;
  else return false;
  return true;
}

} // namespace

bool MemoryStore::begin() {
  storageReady_ = mountSd();

  if (storageReady_ && loadFromSd()) {
    Serial.printf("[memory-db] loaded %u memories from %s schema=%u\n",
                  static_cast<unsigned>(memories_.size()), DATABASE_PATH,
                  static_cast<unsigned>(SCHEMA_VERSION));
    return true;
  }

  loadDefaults();

  if (!storageReady_) {
    Serial.printf("[memory-db] SD unavailable; using %u in-RAM defaults (not persistent)\n",
                  static_cast<unsigned>(memories_.size()));
    return false;
  }

  const bool ok = save();
  Serial.printf("[memory-db] initialized %u defaults at %s saved=%d\n",
                static_cast<unsigned>(memories_.size()), DATABASE_PATH, ok ? 1 : 0);
  return ok;
}

const Memory* MemoryStore::get(size_t index) const {
  if (index >= memories_.size()) return nullptr;
  return &memories_[index];
}

Memory* MemoryStore::getMutable(size_t index) {
  if (index >= memories_.size()) return nullptr;
  return &memories_[index];
}

bool MemoryStore::append(const Memory& memory) {
  if (memory.frequencyHz == 0 || findByFrequency(memory.frequencyHz) >= 0) return false;
  Memory stored = memory;
  if (stored.id == 0) stored.id = nextId_++;
  if (stored.id >= nextId_) nextId_ = stored.id + 1;
  memories_.push_back(stored);
  if (save()) return true;
  memories_.pop_back();
  return false;
}

bool MemoryStore::update(size_t index, const Memory& memory) {
  if (index >= memories_.size() || memory.frequencyHz == 0) return false;
  const int duplicate = findByFrequency(memory.frequencyHz);
  if (duplicate >= 0 && static_cast<size_t>(duplicate) != index) return false;
  const Memory old = memories_[index];
  memories_[index] = memory;
  if (memories_[index].id == 0) memories_[index].id = old.id ? old.id : nextId_++;
  if (memories_[index].id >= nextId_) nextId_ = memories_[index].id + 1;
  if (save()) return true;
  memories_[index] = old;
  return false;
}

bool MemoryStore::erase(size_t index) {
  if (index >= memories_.size()) return false;
  const Memory old = memories_[index];
  memories_.erase(memories_.begin() + index);
  if (save()) return true;
  memories_.insert(memories_.begin() + index, old);
  return false;
}

bool MemoryStore::move(size_t from, size_t to) {
  if (from >= memories_.size() || to >= memories_.size()) return false;
  if (from == to) return true;

  const auto backup = memories_;
  const Memory temp = memories_[from];
  memories_.erase(memories_.begin() + from);
  memories_.insert(memories_.begin() + to, temp);
  if (save()) return true;
  memories_ = backup;
  return false;
}

int MemoryStore::findByFrequency(uint32_t frequencyHz) const {
  for (size_t i = 0; i < memories_.size(); ++i) {
    if (memories_[i].frequencyHz == frequencyHz) return static_cast<int>(i);
  }
  return -1;
}

bool MemoryStore::save() {
  if (!storageReady_) return false;
  if (!SD.exists(DIRECTORY) && !SD.mkdir(DIRECTORY)) {
    Serial.printf("[memory-db] mkdir failed: %s\n", DIRECTORY);
    return false;
  }

  static constexpr const char* TMP_PATH = "/nbd106/memories.tmp";
  if (!writeJson(TMP_PATH)) return false;

  // Replace through a backup so a failed rename does not destroy the last
  // known-good database.
  static constexpr const char* BAK_PATH = "/nbd106/memories.bak";
  if (SD.exists(BAK_PATH)) SD.remove(BAK_PATH);
  const bool hadDatabase = SD.exists(DATABASE_PATH);
  if (hadDatabase && !SD.rename(DATABASE_PATH, BAK_PATH)) {
    Serial.println("[memory-db] unable to stage old database backup");
    if (SD.exists(TMP_PATH)) SD.remove(TMP_PATH);
    return false;
  }
  if (!SD.rename(TMP_PATH, DATABASE_PATH)) {
    Serial.println("[memory-db] rename temp database failed; restoring backup");
    if (hadDatabase) SD.rename(BAK_PATH, DATABASE_PATH);
    if (SD.exists(TMP_PATH)) SD.remove(TMP_PATH);
    return false;
  }
  if (SD.exists(BAK_PATH)) SD.remove(BAK_PATH);
  return true;
}

bool MemoryStore::restoreDefaults() {
  const auto backup = memories_;
  const uint32_t oldNextId = nextId_;
  loadDefaults();
  if (!storageReady_) return true;
  if (save()) return true;
  memories_ = backup;
  nextId_ = oldNextId;
  return false;
}

void MemoryStore::loadDefaults() {
  memories_.clear();
  memories_.reserve(8);
  memories_.push_back(makeMemory(1, 14074000, G106Mode::USB_D,
                                 "FT8 CALLING", "#FT8  #20M",
                                 "Standard 20 meter FT8 calling frequency.", true));
  memories_.push_back(makeMemory(2, 7074000, G106Mode::USB_D,
                                 "FT8 CALLING", "#FT8  #40M",
                                 "Standard 40 meter FT8 calling frequency.", true));
  memories_.push_back(makeMemory(3, 14230000, G106Mode::USB,
                                 "SSTV", "#SSTV  #20M",
                                 "Common 20 meter SSTV activity frequency.", false));
  memories_.push_back(makeMemory(4, 10000000, G106Mode::AM,
                                 "WWV", "#TIME  #SWL",
                                 "WWV time and frequency standard.", true));
  nextId_ = 5;
}

bool MemoryStore::mountSd() {
  static SPIClass sdSpi(VSPI);
  sdSpi.begin(board::SD_SCLK, board::SD_MISO, board::SD_MOSI, board::SD_CS);
  if (!SD.begin(board::SD_CS, sdSpi, 10000000)) {
    Serial.println("[memory-db] SD mount failed");
    return false;
  }
  if (SD.cardType() == CARD_NONE) {
    Serial.println("[memory-db] no SD card detected");
    SD.end();
    return false;
  }
  Serial.printf("[memory-db] SD mounted size=%llu MB\n",
                static_cast<unsigned long long>(SD.cardSize() / (1024ULL * 1024ULL)));
  return true;
}

bool MemoryStore::loadFromSd() {
  if (!SD.exists(DATABASE_PATH)) return false;

  File file = SD.open(DATABASE_PATH, FILE_READ);
  if (!file) return false;

  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, file);
  file.close();
  if (err) {
    Serial.printf("[memory-db] JSON parse failed: %s\n", err.c_str());
    return false;
  }

  const uint16_t schema = doc["schema"] | 0;
  if (schema != SCHEMA_VERSION) {
    Serial.printf("[memory-db] unsupported schema=%u expected=%u\n",
                  static_cast<unsigned>(schema), static_cast<unsigned>(SCHEMA_VERSION));
    return false;
  }

  JsonArray records = doc["memories"].as<JsonArray>();
  if (records.isNull()) return false;

  std::vector<Memory> loaded;
  loaded.reserve(records.size());
  uint32_t highestId = 0;

  for (JsonObject obj : records) {
    Memory m{};
    m.id = obj["id"] | 0U;
    m.frequencyHz = obj["frequencyHz"] | 0U;
    G106Mode parsedMode;
    if (m.id == 0 || m.frequencyHz == 0 || !modeFromLabel(obj["mode"] | "", parsedMode)) {
      Serial.println("[memory-db] invalid record in JSON");
      return false;
    }
    m.mode = parsedMode;
    strlcpy(m.name, obj["name"] | "", sizeof(m.name));
    strlcpy(m.tags, obj["tags"] | "", sizeof(m.tags));
    strlcpy(m.notes, obj["notes"] | "", sizeof(m.notes));
    m.favorite = obj["favorite"] | false;
    for (const Memory& existing : loaded) {
      if (existing.frequencyHz == m.frequencyHz) {
        Serial.printf("[memory-db] duplicate frequency in JSON: %lu Hz\n",
                      static_cast<unsigned long>(m.frequencyHz));
        return false;
      }
    }
    loaded.push_back(m);
    if (m.id > highestId) highestId = m.id;
  }

  memories_ = std::move(loaded);
  nextId_ = doc["nextId"] | (highestId + 1);
  if (nextId_ <= highestId) nextId_ = highestId + 1;
  if (nextId_ == 0) nextId_ = 1;
  return true;
}

bool MemoryStore::writeJson(const char* path) {
  if (SD.exists(path)) SD.remove(path);
  File file = SD.open(path, FILE_WRITE);
  if (!file) {
    Serial.printf("[memory-db] cannot open %s for write\n", path);
    return false;
  }

  JsonDocument doc;
  doc["schema"] = SCHEMA_VERSION;
  doc["nextId"] = nextId_;
  JsonArray records = doc["memories"].to<JsonArray>();
  for (const Memory& m : memories_) {
    JsonObject obj = records.add<JsonObject>();
    obj["id"] = m.id;
    obj["frequencyHz"] = m.frequencyHz;
    obj["mode"] = modeLabel(m.mode);
    obj["name"] = m.name;
    obj["tags"] = m.tags;
    obj["notes"] = m.notes;
    obj["favorite"] = m.favorite;
  }

  const size_t written = serializeJsonPretty(doc, file);
  file.flush();
  file.close();
  if (written == 0) {
    Serial.println("[memory-db] JSON write failed");
    if (SD.exists(path)) SD.remove(path);
    return false;
  }
  return true;
}

} // namespace nbd
