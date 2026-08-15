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
                  bool favorite,
                  bool skip = false) {
  Memory m{};
  m.id = id;
  m.frequencyHz = frequencyHz;
  m.mode = mode;
  strlcpy(m.name, name ? name : "", sizeof(m.name));
  strlcpy(m.tags, tags ? tags : "", sizeof(m.tags));
  strlcpy(m.notes, notes ? notes : "", sizeof(m.notes));
  m.favorite = favorite;
  m.skip = skip;
  return m;
}

bool modeFromLabel(const char* text, G106Mode& mode) {
  if (!text) return false;
  if (!strcmp(text, "LSB"))   mode = G106Mode::LSB;
  else if (!strcmp(text, "USB"))   mode = G106Mode::USB;
  else if (!strcmp(text, "LSB-D")) mode = G106Mode::LSB_D;
  else if (!strcmp(text, "USB-D")) mode = G106Mode::USB_D;
  else if (!strcmp(text, "CWR")) mode = G106Mode::CWR;
  else if (!strcmp(text, "NFM")) mode = G106Mode::NFM;
  else if (!strcmp(text, "AM"))    mode = G106Mode::AM;
  else if (!strcmp(text, "CW"))    mode = G106Mode::CW;
  else return false;
  return true;
}

} // namespace

bool MemoryStore::begin() {
  databaseError_ = false;
  storageReady_ = mountSd();

  if (!storageReady_) {
    loadDefaults();
    Serial.printf("[memory-db] SD unavailable; using %u in-RAM defaults (not persistent)\n",
                  static_cast<unsigned>(memories_.size()));
    return false;
  }

  // First boot is the only case where a missing primary database is allowed
  // to create defaults automatically.  An existing-but-invalid database is
  // user data and must never be silently replaced.
  if (!SD.exists(DATABASE_PATH)) {
    static constexpr const char* BAK_PATH = "/nbd106/memories.bak";

    // A missing primary with an existing backup usually means power was lost
    // between the transactional rename steps. Recover that backup before ever
    // considering this a true first boot.
    if (SD.exists(BAK_PATH)) {
      if (loadFromPath(BAK_PATH)) {
        Serial.printf("[memory-db] primary missing; recovered %u memories from %s\n",
                      static_cast<unsigned>(memories_.size()), BAK_PATH);
        if (SD.rename(BAK_PATH, DATABASE_PATH)) {
          Serial.println("[memory-db] backup restored as missing primary database");
          if (!save()) {
            databaseError_ = true;
            Serial.println("[memory-db] recovered database active, but refreshing backup failed");
          }
        } else {
          databaseError_ = true;
          Serial.println("[memory-db] backup loaded, but could not restore primary filename; using recovered RAM image");
        }
        return true;
      }

      databaseError_ = true;
      loadDefaults();
      Serial.println("[memory-db] MEMORY DB ERROR - primary missing and backup invalid; using RAM defaults only");
      Serial.println("[memory-db] backup left untouched for manual recovery");
      return false;
    }

    loadDefaults();
    const bool ok = save();
    Serial.printf("[memory-db] initialized %u defaults at %s saved=%d\n",
                  static_cast<unsigned>(memories_.size()), DATABASE_PATH, ok ? 1 : 0);
    return ok;
  }

  if (loadFromPath(DATABASE_PATH)) {
    Serial.printf("[memory-db] loaded %u memories from %s schema=%u\n",
                  static_cast<unsigned>(memories_.size()), DATABASE_PATH,
                  static_cast<unsigned>(loadedSchema_));
    if (loadedSchema_ < SCHEMA_VERSION) {
      const uint16_t oldSchema = loadedSchema_;
      if (save()) {
        Serial.printf("[memory-db] migrated schema %u -> %u (skip defaults false)\n",
                      static_cast<unsigned>(oldSchema),
                      static_cast<unsigned>(SCHEMA_VERSION));
      } else {
        databaseError_ = true;
        Serial.println("[memory-db] schema migration save failed; loaded memories remain active in RAM");
      }
    }
    return true;
  }

  Serial.println("[memory-db] primary database exists but is invalid; WILL NOT OVERWRITE");
  if (recoverFromBackup()) return true;

  databaseError_ = true;
  loadDefaults();
  Serial.println("[memory-db] MEMORY DB ERROR - primary/backup unusable; using RAM defaults only");
  Serial.println("[memory-db] SD database files left untouched for manual recovery");
  return false;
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
  // Keep the previous known-good database as a persistent recovery copy.
  // It is replaced only on the next successful save.
  loadedSchema_ = SCHEMA_VERSION;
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
#if defined(NBD_HEADLESS_S3)
  // Proven XIAO ESP32-S3 SPI wiring: D8/D9/D10 with D3 chip select.
  SPI.begin(board::SD_SCLK, board::SD_MISO, board::SD_MOSI, board::SD_CS);
  if (!SD.begin(board::SD_CS, SPI, 4000000)) {
    Serial.println("[memory-db] SD mount failed");
    return false;
  }
#else
  static SPIClass sdSpi(VSPI);
  sdSpi.begin(board::SD_SCLK, board::SD_MISO, board::SD_MOSI, board::SD_CS);
  if (!SD.begin(board::SD_CS, sdSpi, 10000000)) {
    Serial.println("[memory-db] SD mount failed");
    return false;
  }
#endif
  if (SD.cardType() == CARD_NONE) {
    Serial.println("[memory-db] no SD card detected");
    SD.end();
    return false;
  }
  Serial.printf("[memory-db] SD mounted size=%llu MB\n",
                static_cast<unsigned long long>(SD.cardSize() / (1024ULL * 1024ULL)));
  return true;
}

bool MemoryStore::loadFromPath(const char* path) {
  if (!path || !SD.exists(path)) return false;

  File file = SD.open(path, FILE_READ);
  if (!file) return false;

  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, file);
  file.close();
  if (err) {
    Serial.printf("[memory-db] JSON parse failed in %s: %s\n", path, err.c_str());
    return false;
  }

  const uint16_t schema = doc["schema"] | 0;
  if (schema < MIN_READABLE_SCHEMA_VERSION || schema > SCHEMA_VERSION) {
    Serial.printf("[memory-db] unsupported schema in %s: %u supported=%u..%u\n",
                  path,
                  static_cast<unsigned>(schema),
                  static_cast<unsigned>(MIN_READABLE_SCHEMA_VERSION),
                  static_cast<unsigned>(SCHEMA_VERSION));
    return false;
  }
  loadedSchema_ = schema;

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
      Serial.printf("[memory-db] invalid record in %s\n", path);
      return false;
    }
    m.mode = parsedMode;
    strlcpy(m.name, obj["name"] | "", sizeof(m.name));
    strlcpy(m.tags, obj["tags"] | "", sizeof(m.tags));
    strlcpy(m.notes, obj["notes"] | "", sizeof(m.notes));
    m.favorite = obj["favorite"] | false;
    m.skip = schema >= 3 ? (obj["skip"] | false) : false;
    for (const Memory& existing : loaded) {
      if (existing.frequencyHz == m.frequencyHz) {
        Serial.printf("[memory-db] duplicate frequency in %s: %lu Hz\n",
                      path,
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

bool MemoryStore::exportJson(String& out) const {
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
    obj["skip"] = m.skip;
  }
  out = "";
  return serializeJsonPretty(doc, out) > 0;
}

bool MemoryStore::importJson(const String& json,
                             bool appendMode,
                             size_t& importedCount,
                             size_t& skippedCount,
                             String& error) {
  importedCount = 0;
  skippedCount = 0;
  error = "";

  JsonDocument doc;
  const DeserializationError parseError = deserializeJson(doc, json);
  if (parseError) {
    error = String("Invalid JSON: ") + parseError.c_str();
    return false;
  }

  JsonArrayConst records = doc["memories"].as<JsonArrayConst>();
  if (records.isNull()) {
    error = "Missing memories array";
    return false;
  }

  const bool explicitSchema = !doc["schema"].isNull();
  uint16_t schema = doc["schema"] | 0;
  if (!explicitSchema) {
    // Legacy MemPuck packs predate the top-level schema field. Infer the
    // newest compatible schema only from fields that actually appear.
    schema = 2;
    for (JsonObjectConst obj : records) {
      if (!obj["skip"].isNull()) {
        schema = 3;
        break;
      }
    }
    Serial.printf("[memory-db] import legacy pack inferred schema=%u\n",
                  static_cast<unsigned>(schema));
  }
  if (schema < MIN_READABLE_SCHEMA_VERSION || schema > SCHEMA_VERSION) {
    error = String("Unsupported schema ") + schema + "; supported " +
            MIN_READABLE_SCHEMA_VERSION + ".." + SCHEMA_VERSION;
    return false;
  }

  Serial.printf("[memory-db] import mode=%s schema=%u records=%u\n",
                appendMode ? "append" : "replace",
                static_cast<unsigned>(schema),
                static_cast<unsigned>(records.size()));
  Serial.println("[memory-db] frequency-pack import: FAV/SKIP sanitized to false");
  Serial.println("[memory-db] frequency-pack import: local IDs normalized; duplicate frequencies skipped");
  if (records.size() > 512) {
    error = "Import contains more than 512 memories";
    return false;
  }

  std::vector<Memory> uploaded;
  uploaded.reserve(records.size());
  for (JsonObjectConst obj : records) {
    Memory m{};
    m.id = obj["id"] | 0U;
    m.frequencyHz = obj["frequencyHz"] | 0U;
    if (m.frequencyHz < 550000UL || m.frequencyHz > 30000000UL) {
      error = String("Import contains unsupported frequency ") + m.frequencyHz +
              " Hz; G106 range is 550000..30000000 Hz";
      return false;
    }
    G106Mode parsedMode;
    if (!modeFromLabel(obj["mode"] | "", parsedMode)) {
      error = String("Import contains invalid mode '") +
              String(obj["mode"] | "") + "'";
      return false;
    }
    // Frequency-pack IDs are advisory input only. MemPuck owns local memory
    // IDs and normalizes them during import, so malformed/duplicate AI IDs
    // cannot corrupt edit/delete addressing.
    m.mode = parsedMode;
    strlcpy(m.name, obj["name"] | "", sizeof(m.name));
    strlcpy(m.tags, obj["tags"] | "", sizeof(m.tags));
    strlcpy(m.notes, obj["notes"] | "", sizeof(m.notes));
    // Frequency packs describe stations/frequencies, not local user state.
    // Imported records always begin un-favorited and included in scan.
    // Existing memories retained by append keep their current local flags.
    m.favorite = false;
    m.skip = false;

    bool duplicateInUpload = false;
    for (const Memory& existing : uploaded) {
      if (existing.frequencyHz == m.frequencyHz) {
        duplicateInUpload = true;
        break;
      }
    }
    if (duplicateInUpload) {
      ++skippedCount;
      continue;
    }

    uploaded.push_back(m);
  }

  const auto oldMemories = memories_;
  const uint32_t oldNextId = nextId_;

  if (appendMode) {
    for (Memory m : uploaded) {
      if (findByFrequency(m.frequencyHz) >= 0) {
        ++skippedCount;
        continue;
      }
      m.id = nextId_++;
      memories_.push_back(m);
      ++importedCount;
    }
  } else {
    // REPLACE means exactly the unique records in the uploaded pack. Assign
    // fresh local IDs rather than trusting AI-generated id/nextId fields.
    memories_.clear();
    nextId_ = 1;
    memories_.reserve(uploaded.size());
    for (Memory m : uploaded) {
      m.id = nextId_++;
      memories_.push_back(m);
    }
    importedCount = memories_.size();
  }

  if (!storageReady_) {
    error = "SD storage is unavailable; database was not changed";
    memories_ = oldMemories;
    nextId_ = oldNextId;
    importedCount = 0;
    return false;
  }

  if (!save()) {
    memories_ = oldMemories;
    nextId_ = oldNextId;
    importedCount = 0;
    error = "SD write failed; original database restored";
    return false;
  }

  databaseError_ = false;
  return true;
}

bool MemoryStore::recoverFromBackup() {
  static constexpr const char* BAK_PATH = "/nbd106/memories.bak";
  if (!SD.exists(BAK_PATH)) {
    Serial.println("[memory-db] no backup database available");
    return false;
  }

  if (!loadFromPath(BAK_PATH)) {
    Serial.println("[memory-db] backup database is also invalid");
    return false;
  }

  Serial.printf("[memory-db] recovered %u memories from %s\n",
                static_cast<unsigned>(memories_.size()), BAK_PATH);

  // Preserve the broken primary under an unused .bad name before restoring
  // the known-good backup.  Never delete an existing .bad file just to make
  // recovery convenient.
  String badPath = "/nbd106/memories.bad";
  if (SD.exists(badPath.c_str())) {
    bool found = false;
    for (int i = 1; i <= 99; ++i) {
      String candidate = String("/nbd106/memories.bad") + i;
      if (!SD.exists(candidate.c_str())) {
        badPath = candidate;
        found = true;
        break;
      }
    }
    if (!found) {
      databaseError_ = true;
      Serial.println("[memory-db] backup loaded, but no free .bad archive name; primary left untouched");
      return true;
    }
  }

  if (!SD.rename(DATABASE_PATH, badPath.c_str())) {
    databaseError_ = true;
    Serial.println("[memory-db] backup loaded, but failed to archive invalid primary; files left untouched");
    return true;
  }

  if (!SD.rename(BAK_PATH, DATABASE_PATH)) {
    databaseError_ = true;
    Serial.println("[memory-db] backup loaded, but failed to restore it as primary");
    Serial.printf("[memory-db] invalid primary archived as %s\n", badPath.c_str());
    return true;
  }

  Serial.printf("[memory-db] invalid primary archived as %s\n", badPath.c_str());
  Serial.println("[memory-db] backup restored as primary database");

  // Re-save the recovered RAM image once so the restored primary also gains
  // a fresh persistent .bak recovery copy.  A failure here does not discard
  // the successfully recovered in-RAM database.
  if (!save()) {
    databaseError_ = true;
    Serial.println("[memory-db] recovered database is active, but refreshing backup failed");
  }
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
    obj["skip"] = m.skip;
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
