#include "nbd_memory_store.h"
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <Preferences.h>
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
    Serial.printf("[memory-db] LittleFS unavailable; using %u in-RAM defaults (not persistent)\n",
                  static_cast<unsigned>(memories_.size()));
    return false;
  }

  // First boot is the only case where a missing primary database is allowed
  // to create defaults automatically.  An existing-but-invalid database is
  // user data and must never be silently replaced.
  if (!LittleFS.exists(DATABASE_PATH)) {
    static constexpr const char* BAK_PATH = "/nbd106/memories.bak";

    // A missing primary with an existing backup usually means power was lost
    // between the transactional rename steps. Recover that backup before ever
    // considering this a true first boot.
    if (LittleFS.exists(BAK_PATH)) {
      if (loadFromPath(BAK_PATH)) {
        Serial.printf("[memory-db] primary missing; recovered %u memories from %s\n",
                      static_cast<unsigned>(memories_.size()), BAK_PATH);
        if (LittleFS.rename(BAK_PATH, DATABASE_PATH)) {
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
                  static_cast<unsigned>(SCHEMA_VERSION));
    return true;
  }

  Serial.println("[memory-db] primary database exists but is invalid; WILL NOT OVERWRITE");
  if (recoverFromBackup()) return true;

  databaseError_ = true;
  loadDefaults();
  Serial.println("[memory-db] MEMORY DB ERROR - primary/backup unusable; using RAM defaults only");
  Serial.println("[memory-db] LittleFS database files left untouched for manual recovery");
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
  if (!LittleFS.exists(DIRECTORY) && !LittleFS.mkdir(DIRECTORY)) {
    Serial.printf("[memory-db] mkdir failed: %s\n", DIRECTORY);
    return false;
  }

  static constexpr const char* TMP_PATH = "/nbd106/memories.tmp";
  if (!writeJson(TMP_PATH)) return false;

  // Replace through a backup so a failed rename does not destroy the last
  // known-good database.
  static constexpr const char* BAK_PATH = "/nbd106/memories.bak";
  if (LittleFS.exists(BAK_PATH)) LittleFS.remove(BAK_PATH);
  const bool hadDatabase = LittleFS.exists(DATABASE_PATH);
  if (hadDatabase && !LittleFS.rename(DATABASE_PATH, BAK_PATH)) {
    Serial.println("[memory-db] unable to stage old database backup");
    if (LittleFS.exists(TMP_PATH)) LittleFS.remove(TMP_PATH);
    return false;
  }
  if (!LittleFS.rename(TMP_PATH, DATABASE_PATH)) {
    Serial.println("[memory-db] rename temp database failed; restoring backup");
    if (hadDatabase) LittleFS.rename(BAK_PATH, DATABASE_PATH);
    if (LittleFS.exists(TMP_PATH)) LittleFS.remove(TMP_PATH);
    return false;
  }
  // Keep the previous known-good database as a persistent recovery copy.
  // It is replaced only on the next successful save.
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
  // Keep the production MemoryStore API intact while substituting the C6's
  // onboard LittleFS for the CYD SD card. A one-time NVS marker allows first
  // boot formatting, but prevents a later mount failure from silently
  // formatting an established memory database.
  Preferences prefs;
  bool initialized = false;
  if (prefs.begin("mempuckfs", true)) {
    initialized = prefs.getBool("ready", false);
    prefs.end();
  }

  if (!LittleFS.begin(false)) {
    LittleFS.end();
    if (initialized) {
      Serial.println("[memory-db] LittleFS mount failed; existing store marker present - REFUSING AUTO-FORMAT");
      return false;
    }
    Serial.println("[memory-db] first-use LittleFS mount failed; formatting filesystem once");
    if (!LittleFS.begin(true)) {
      Serial.println("[memory-db] LittleFS format/mount failed");
      return false;
    }
  }

  if (!initialized && prefs.begin("mempuckfs", false)) {
    prefs.putBool("ready", true);
    prefs.end();
  }

  Serial.printf("[memory-db] LittleFS mounted total=%u KiB used=%u KiB\n",
                static_cast<unsigned>(LittleFS.totalBytes() / 1024U),
                static_cast<unsigned>(LittleFS.usedBytes() / 1024U));
  return true;
}

bool MemoryStore::loadFromPath(const char* path) {
  if (!path || !LittleFS.exists(path)) return false;

  File file = LittleFS.open(path, FILE_READ);
  if (!file) return false;

  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, file);
  file.close();
  if (err) {
    Serial.printf("[memory-db] JSON parse failed in %s: %s\n", path, err.c_str());
    return false;
  }

  const uint16_t schema = doc["schema"] | 0;
  if (schema != SCHEMA_VERSION) {
    Serial.printf("[memory-db] unsupported schema in %s: %u expected=%u\n",
                  path,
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
      Serial.printf("[memory-db] invalid record in %s\n", path);
      return false;
    }
    m.mode = parsedMode;
    strlcpy(m.name, obj["name"] | "", sizeof(m.name));
    strlcpy(m.tags, obj["tags"] | "", sizeof(m.tags));
    strlcpy(m.notes, obj["notes"] | "", sizeof(m.notes));
    m.favorite = obj["favorite"] | false;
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

  const uint16_t schema = doc["schema"] | 0;
  if (schema != SCHEMA_VERSION) {
    error = String("Unsupported schema ") + schema + "; expected " + SCHEMA_VERSION;
    return false;
  }

  JsonArrayConst records = doc["memories"].as<JsonArrayConst>();
  if (records.isNull()) {
    error = "Missing memories array";
    return false;
  }
  if (records.size() > 512) {
    error = "Import contains more than 512 memories";
    return false;
  }

  std::vector<Memory> uploaded;
  uploaded.reserve(records.size());
  uint32_t highestId = 0;

  for (JsonObjectConst obj : records) {
    Memory m{};
    m.id = obj["id"] | 0U;
    m.frequencyHz = obj["frequencyHz"] | 0U;
    G106Mode parsedMode;
    if (m.frequencyHz == 0 || !modeFromLabel(obj["mode"] | "", parsedMode)) {
      error = "Import contains an invalid frequency or mode";
      return false;
    }
    if (!appendMode && m.id == 0) {
      error = "Replacement import contains a zero memory ID";
      return false;
    }
    m.mode = parsedMode;
    strlcpy(m.name, obj["name"] | "", sizeof(m.name));
    strlcpy(m.tags, obj["tags"] | "", sizeof(m.tags));
    strlcpy(m.notes, obj["notes"] | "", sizeof(m.notes));
    m.favorite = obj["favorite"] | false;

    bool duplicateInUpload = false;
    for (const Memory& existing : uploaded) {
      if (existing.frequencyHz == m.frequencyHz) {
        duplicateInUpload = true;
        break;
      }
    }
    if (duplicateInUpload) {
      if (appendMode) {
        ++skippedCount;
        continue;
      }
      error = String("Replacement import contains duplicate frequency ") + m.frequencyHz;
      return false;
    }

    uploaded.push_back(m);
    if (m.id > highestId) highestId = m.id;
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
    memories_ = std::move(uploaded);
    nextId_ = doc["nextId"] | (highestId + 1);
    if (nextId_ <= highestId) nextId_ = highestId + 1;
    if (nextId_ == 0) nextId_ = 1;
    importedCount = memories_.size();
  }

  if (!storageReady_) {
    error = "LittleFS storage is unavailable; database was not changed";
    memories_ = oldMemories;
    nextId_ = oldNextId;
    importedCount = 0;
    return false;
  }

  if (!save()) {
    memories_ = oldMemories;
    nextId_ = oldNextId;
    importedCount = 0;
    error = "LittleFS write failed; original database restored";
    return false;
  }

  databaseError_ = false;
  return true;
}

bool MemoryStore::recoverFromBackup() {
  static constexpr const char* BAK_PATH = "/nbd106/memories.bak";
  if (!LittleFS.exists(BAK_PATH)) {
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
  if (LittleFS.exists(badPath.c_str())) {
    bool found = false;
    for (int i = 1; i <= 99; ++i) {
      String candidate = String("/nbd106/memories.bad") + i;
      if (!LittleFS.exists(candidate.c_str())) {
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

  if (!LittleFS.rename(DATABASE_PATH, badPath.c_str())) {
    databaseError_ = true;
    Serial.println("[memory-db] backup loaded, but failed to archive invalid primary; files left untouched");
    return true;
  }

  if (!LittleFS.rename(BAK_PATH, DATABASE_PATH)) {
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
  if (LittleFS.exists(path)) LittleFS.remove(path);
  File file = LittleFS.open(path, FILE_WRITE);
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
    if (LittleFS.exists(path)) LittleFS.remove(path);
    return false;
  }
  return true;
}

} // namespace nbd
