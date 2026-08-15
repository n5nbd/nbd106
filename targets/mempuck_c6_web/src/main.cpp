#include <Arduino.h>
#include <ArduinoJson.h>
#include <WebServer.h>
#include <WiFi.h>
#include <algorithm>
#include <vector>

#include "g106_controller.h"
#include "nbd_memory_store.h"
#include "nbd_model.h"
#include "nbd_version.h"

// This target deliberately compiles the exact production CAT implementation
// from the repository. The web transport is target-local until its C6 behavior
// is proven on hardware.
#include "../../../src/g106_civ.cpp"
#include "../../../src/g106_controller.cpp"

namespace {

constexpr uint32_t USB_BAUD = 115200;
constexpr uint32_t RADIO_BAUD = 19200;
constexpr int RADIO_RX_PIN = D7;
constexpr int RADIO_TX_PIN = D6;
constexpr uint32_t BOOT_CAT_TRACE_MS = 5000;
constexpr uint32_t QUIET_STATUS_INTERVAL_MS = 5000;
constexpr char AP_SSID[] = "MemPuck-G106";
const IPAddress AP_IP(10, 10, 10, 10);
const IPAddress AP_GATEWAY(10, 10, 10, 10);
const IPAddress AP_SUBNET(255, 255, 255, 0);

nbd::G106Controller radio(Serial1);
nbd::MemoryStore memoryStore;
WebServer server(80);

uint32_t bootAt = 0;
uint32_t lastStatusAt = 0;
uint32_t lastRevision = 0;
bool traceDisabled = false;

const char WEB_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<title>MemPuck G106</title>
<style>
:root{--bg:#000;--fg:#ffb000}*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--fg);font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
.wrap{max-width:720px;margin:auto;padding:8px}.box{border:2px solid var(--fg);border-radius:5px;padding:10px;margin-bottom:8px}
.head{display:flex;align-items:center;gap:8px}.brand{font-size:1.2rem;font-weight:900;letter-spacing:.06em}.sub{font-size:.78rem}.spacer{flex:1}
.state{font-family:ui-monospace,SFMono-Regular,Consolas,monospace;font-weight:800}.freq{font-family:ui-monospace,SFMono-Regular,Consolas,monospace;font-size:2rem;font-weight:900;text-align:center;margin:8px 0 12px}
label{display:block;font-size:.72rem;font-weight:850;margin-bottom:3px}input,button{font:inherit;border:2px solid var(--fg);background:var(--bg);color:var(--fg);border-radius:4px;padding:9px}
button{font-weight:850;min-height:42px;cursor:pointer}.active{background:var(--fg);color:var(--bg)}
.row{display:grid;grid-template-columns:1fr auto;gap:7px;align-items:end}.row input{width:100%;height:48px;font-family:ui-monospace,SFMono-Regular,Consolas,monospace;font-size:1.2rem;font-weight:850}
.modes,.front{display:grid;grid-template-columns:repeat(3,1fr);gap:6px;margin-top:7px}.audio{display:grid;grid-template-columns:1fr auto;gap:10px;align-items:center}.audio input{width:100%;padding:0;border:0}
.note{font-size:.8rem;line-height:1.35}.ok{font-weight:900}.toolbar{display:flex;gap:7px;flex-wrap:wrap}.toolbar button{flex:1}.err{min-height:1.2em;margin-top:7px;font-size:.8rem}
.memhead{display:flex;align-items:center;gap:8px}.memlist{margin-top:8px;max-height:42vh;overflow:auto}
.memrow{display:grid;grid-template-columns:1fr auto auto;gap:7px;align-items:center;border-top:1px solid var(--fg);padding:8px 0}.memrow:first-child{border-top:0}
.memname{font-weight:900}.memmeta{font-family:ui-monospace,SFMono-Regular,Consolas,monospace;font-size:.82rem}.memtags{font-size:.74rem;opacity:.9;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.memactions{display:flex;gap:5px}.memactions button{min-height:34px;padding:5px 7px}.filepick{max-width:100%;min-width:0}
@media(max-width:520px){.wrap{padding:6px}.freq{font-size:1.65rem}.modes{grid-template-columns:repeat(2,1fr)}}
</style>
</head>
<body><div class="wrap">
<div class="box">
  <div class="head"><div><div class="brand">MemPuck</div><div class="sub">G106 headless web transport</div></div><div class="spacer"></div><div class="state" id="link">...</div></div>
  <div class="sub" id="net">AP: MemPuck-G106</div>
</div>
<div class="box">
  <div class="freq" id="freqDisplay">--.---.---</div>
  <div class="row"><div><label>DIRECT FREQUENCY (Hz)</label><input id="freqInput" inputmode="numeric" autocomplete="off" placeholder="7100000"></div><button onclick="setFrequency()">TUNE</button></div>
  <div style="margin-top:10px"><label>MODE</label><div class="modes" id="modes"></div></div>
</div>
<div class="box">
  <label>AF GAIN</label>
  <div class="audio"><input id="af" type="range" min="0" max="100" step="1" oninput="afValue.textContent=this.value+'%'" onchange="setAudio()"><div class="state" id="afValue">--%</div></div>
  <div style="margin-top:10px"><label>RX FRONT END</label><div class="front" id="front"></div></div>
</div>
<div class="box">
  <div class="memhead"><div class="brand">MEMORIES</div><div class="spacer"></div><div class="state" id="memCount">--</div></div>
  <div class="toolbar" style="margin-top:8px"><button onclick="storeCurrent()">STORE CURRENT</button><button onclick="loadMemories()">REFRESH</button><button onclick="exportMemories()">EXPORT JSON</button></div>
  <div class="toolbar" style="margin-top:8px"><input class="filepick" id="memFile" type="file" accept=".json,application/json"><button onclick="importMemories('append')">APPEND</button><button onclick="importMemories('replace')">REPLACE</button></div>
  <div class="memlist" id="memories"><div class="note">Loading...</div></div>
  <div class="err" id="memmsg"></div>
</div>
<div class="box">
  <div class="toolbar"><button onclick="syncRadio()">SYNC NOW</button><button onclick="refreshStatus()">REFRESH</button></div>
  <div class="note" style="margin-top:9px">Fixed radio profile: G106 &middot; CI-V address 0x70 &middot; UART 19200 8N1</div>
  <div class="err" id="msg"></div>
</div>
</div>
<script>
let status={};
let memoryRows=[];
const modes=['LSB','LSB-D','USB','USB-D','CW','CWR','AM','NFM'];
const fronts=['ATT','NONE','PRE'];
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const fmtHz=h=>{h=Number(h)||0;let s=String(h).padStart(8,'0');return s.slice(0,-6)+'.'+s.slice(-6,-3)+'.'+s.slice(-3)};
async function post(path,body){const r=await fetch(path,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body??{})});const t=await r.text();if(!r.ok)throw new Error(t||('HTTP '+r.status));return t}
function render(){
 document.getElementById('link').textContent=status.connected?'G106 ONLINE':'G106 OFFLINE';
 document.getElementById('net').textContent='AP: '+(status.apSsid||'MemPuck-G106')+'  '+(status.apIp||'');
 document.getElementById('freqDisplay').textContent=status.frequencyHz?fmtHz(status.frequencyHz):'--.---.---';
 if(document.activeElement!==document.getElementById('freqInput')&&status.frequencyHz)document.getElementById('freqInput').value=status.frequencyHz;
 document.getElementById('modes').innerHTML=modes.map(m=>`<button class="${status.mode===m?'active':''}" onclick="setMode('${m}')">${m}</button>`).join('');
 if(Number.isFinite(Number(status.afGain))){document.getElementById('af').value=status.afGain;document.getElementById('afValue').textContent=status.afGain+'%'}
 document.getElementById('front').innerHTML=fronts.map(f=>`<button class="${status.frontEnd===f?'active':''}" onclick="setFront('${f}')">${f}</button>`).join('');
}
async function refreshStatus(){try{const r=await fetch('/api/status',{cache:'no-store'});status=await r.json();render();document.getElementById('msg').textContent=''}catch(e){document.getElementById('msg').textContent=e.message}}
async function setFrequency(){try{let raw=document.getElementById('freqInput').value.replace(/\D/g,'');let hz=Number(raw);if(!hz)throw new Error('Enter a frequency in Hz');await post('/api/radio/frequency',{frequencyHz:hz});document.getElementById('msg').textContent='Frequency command sent';setTimeout(refreshStatus,180)}catch(e){document.getElementById('msg').textContent=e.message}}
async function setMode(mode){try{await post('/api/radio/mode',{mode});document.getElementById('msg').textContent='Mode command sent';setTimeout(refreshStatus,180)}catch(e){document.getElementById('msg').textContent=e.message}}
async function setAudio(){try{await post('/api/radio/audio',{volume:Number(document.getElementById('af').value),frontEnd:status.frontEnd||'NONE'});document.getElementById('msg').textContent='AF command sent';setTimeout(refreshStatus,220)}catch(e){document.getElementById('msg').textContent=e.message}}
async function setFront(frontEnd){try{await post('/api/radio/audio',{volume:Number(document.getElementById('af').value),frontEnd});document.getElementById('msg').textContent='Front-end command sent';setTimeout(refreshStatus,220)}catch(e){document.getElementById('msg').textContent=e.message}}
async function syncRadio(){try{await post('/api/radio/sync',{});document.getElementById('msg').textContent='Sync requested';setTimeout(refreshStatus,250)}catch(e){document.getElementById('msg').textContent=e.message}}
function fmtMemHz(h){return (Number(h)/1000000).toFixed(6)+' MHz'}
function renderMemories(){
 document.getElementById('memCount').textContent=memoryRows.length+' MEM';
 document.getElementById('memories').innerHTML=memoryRows.length?memoryRows.map(m=>`<div class="memrow"><div><div class="memname">${esc(m.name||'(unnamed)')}</div><div class="memmeta">${fmtMemHz(m.frequencyHz)} · ${esc(m.mode||'')}</div><div class="memtags">${esc(m.tags||'')}</div></div><div></div><div class="memactions"><button onclick="tuneMemory(${m.id})">TUNE</button><button onclick="editMemory(${m.id})">EDIT</button><button onclick="deleteMemory(${m.id})">X</button></div></div>`).join(''):'<div class="note">No memories</div>';
}
async function loadMemories(){try{const r=await fetch('/api/memories',{cache:'no-store'});if(!r.ok)throw new Error(await r.text());memoryRows=await r.json();renderMemories();document.getElementById('memmsg').textContent=''}catch(e){document.getElementById('memmsg').textContent=e.message}}
async function saveMemory(m){const r=await fetch('/api/memory/save',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(m)});const t=await r.text();if(!r.ok)throw new Error(t||('HTTP '+r.status));await loadMemories()}
async function storeCurrent(){try{if(!status.frequencyHz||!status.mode)throw new Error('Radio state is not ready');let name=prompt('Memory name','');if(name===null)return;let tags=prompt('Tags','');if(tags===null)return;let notes=prompt('Notes','');if(notes===null)return;await saveMemory({id:0,frequencyHz:Number(status.frequencyHz),mode:status.mode,name,tags,notes,favorite:false});document.getElementById('memmsg').textContent='Stored current radio state'}catch(e){document.getElementById('memmsg').textContent=e.message}}
async function editMemory(id){try{let m=memoryRows.find(x=>Number(x.id)===Number(id));if(!m)throw new Error('Memory not found');let name=prompt('Memory name',m.name||'');if(name===null)return;let f=prompt('Frequency Hz',String(m.frequencyHz));if(f===null)return;let frequencyHz=Number(String(f).replace(/\D/g,''));if(!frequencyHz)throw new Error('Invalid frequency');let mode=(prompt('Mode',m.mode||'USB')||'').trim().toUpperCase();if(!modes.includes(mode))throw new Error('Unsupported mode');let tags=prompt('Tags',m.tags||'');if(tags===null)return;let notes=prompt('Notes',m.notes||'');if(notes===null)return;await saveMemory({id:m.id,frequencyHz,mode,name,tags,notes,favorite:!!m.favorite});document.getElementById('memmsg').textContent='Memory saved'}catch(e){document.getElementById('memmsg').textContent=e.message}}
async function deleteMemory(id){if(!confirm('Delete this memory?'))return;try{await post('/api/memory/delete',{id});await loadMemories();document.getElementById('memmsg').textContent='Memory deleted'}catch(e){document.getElementById('memmsg').textContent=e.message}}
async function tuneMemory(id){try{await post('/api/memory/tune',{id});document.getElementById('memmsg').textContent='Memory tuned';setTimeout(refreshStatus,250)}catch(e){document.getElementById('memmsg').textContent=e.message}}
function exportMemories(){window.location.href='/api/memories/export'}
async function importMemories(mode){try{const input=document.getElementById('memFile');if(!input.files||!input.files.length)throw new Error('Choose a JSON file first');if(mode==='replace'&&!confirm('Replace the complete memory database?'))return;const text=await input.files[0].text();if(text.length>262144)throw new Error('File exceeds 256 KiB');const r=await fetch('/api/memories/import/'+mode,{method:'POST',headers:{'Content-Type':'application/json'},body:text});const t=await r.text();if(!r.ok)throw new Error(t||('HTTP '+r.status));document.getElementById('memmsg').textContent=t;await loadMemories()}catch(e){document.getElementById('memmsg').textContent=e.message}}
document.getElementById('freqInput').addEventListener('keydown',e=>{if(e.key==='Enter'){e.preventDefault();setFrequency()}});
refreshStatus();loadMemories();setInterval(refreshStatus,1000);
</script>
</body></html>)HTML";

bool parseMode(String text, nbd::G106Mode& mode) {
  text.trim();
  text.toUpperCase();
  if (text == "LSB") mode = nbd::G106Mode::LSB;
  else if (text == "USB") mode = nbd::G106Mode::USB;
  else if (text == "LSB-D" || text == "LSBD") mode = nbd::G106Mode::LSB_D;
  else if (text == "USB-D" || text == "USBD") mode = nbd::G106Mode::USB_D;
  else if (text == "CWR") mode = nbd::G106Mode::CWR;
  else if (text == "NFM") mode = nbd::G106Mode::NFM;
  else if (text == "AM") mode = nbd::G106Mode::AM;
  else if (text == "CW") mode = nbd::G106Mode::CW;
  else return false;
  return true;
}

bool parseFrontEnd(String text, nbd::RxFrontEnd& frontEnd) {
  text.trim();
  text.toUpperCase();
  if (text == "ATT") frontEnd = nbd::RxFrontEnd::ATT;
  else if (text == "PRE") frontEnd = nbd::RxFrontEnd::PRE;
  else if (text == "NONE") frontEnd = nbd::RxFrontEnd::NONE;
  else return false;
  return true;
}

void sendJsonError(int code, const String& message) {
  JsonDocument doc;
  doc["ok"] = false;
  doc["error"] = message;
  String out;
  serializeJson(doc, out);
  server.send(code, "application/json", out);
}

bool readJsonBody(JsonDocument& doc) {
  if (!server.hasArg("plain")) {
    sendJsonError(400, "Missing JSON body");
    return false;
  }
  const DeserializationError err = deserializeJson(doc, server.arg("plain"));
  if (err) {
    sendJsonError(400, String("Invalid JSON: ") + err.c_str());
    return false;
  }
  return true;
}

void handleStatus() {
  JsonDocument doc;
  doc["connected"] = radio.connected();
  doc["radioModel"] = "G106";
  doc["radioProfile"] = "G106";
  doc["radioAddress"] = radio.radioAddress();
  doc["linkEnabled"] = radio.linkEnabled();
  if (radio.hasFrequency()) doc["frequencyHz"] = radio.frequencyHz();
  else doc["frequencyHz"] = nullptr;
  if (radio.hasMode()) doc["mode"] = nbd::modeLabel(radio.mode());
  else doc["mode"] = nullptr;
  if (radio.hasAfGain()) doc["afGain"] = radio.afGain();
  else doc["afGain"] = nullptr;
  if (radio.hasFrontEnd()) doc["frontEnd"] = nbd::rxFrontEndLabel(radio.frontEnd());
  else doc["frontEnd"] = nullptr;
  doc["apSsid"] = AP_SSID;
  doc["apIp"] = WiFi.softAPIP().toString();
  doc["stationCount"] = WiFi.softAPgetStationNum();
  doc["memoryCount"] = memoryStore.count();
  doc["memoryStorageReady"] = memoryStore.storageReady();
  doc["memoryDatabaseError"] = memoryStore.databaseError();
  doc["uptimeMs"] = millis();
  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

String jsonEscape(const char* text) {
  String out;
  if (!text) return out;
  for (const char* p = text; *p; ++p) {
    switch (*p) {
      case '\\': out += "\\\\"; break;
      case '"': out += "\\\""; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (static_cast<uint8_t>(*p) < 0x20) out += ' ';
        else out += *p;
        break;
    }
  }
  return out;
}

int findMemoryById(uint32_t id) {
  for (size_t i = 0; i < memoryStore.count(); ++i) {
    const nbd::Memory* m = memoryStore.get(i);
    if (m && m->id == id) return static_cast<int>(i);
  }
  return -1;
}

void handleMemories() {
  std::vector<size_t> order;
  order.reserve(memoryStore.count());
  for (size_t i = 0; i < memoryStore.count(); ++i) order.push_back(i);
  std::sort(order.begin(), order.end(), [](size_t a, size_t b) {
    const nbd::Memory* ma = memoryStore.get(a);
    const nbd::Memory* mb = memoryStore.get(b);
    if (!ma || !mb) return a < b;
    if (ma->frequencyHz != mb->frequencyHz) return ma->frequencyHz < mb->frequencyHz;
    return ma->id < mb->id;
  });

  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", "");
  server.sendContent("[");
  bool first = true;
  for (size_t idx : order) {
    const nbd::Memory* m = memoryStore.get(idx);
    if (!m) continue;
    String item;
    item.reserve(300);
    if (!first) item += ',';
    first = false;
    item += "{\"id\":" + String(m->id);
    item += ",\"frequencyHz\":" + String(m->frequencyHz);
    item += ",\"mode\":\"" + String(nbd::modeLabel(m->mode)) + "\"";
    item += ",\"name\":\"" + jsonEscape(m->name) + "\"";
    item += ",\"tags\":\"" + jsonEscape(m->tags) + "\"";
    item += ",\"notes\":\"" + jsonEscape(m->notes) + "\"";
    item += ",\"favorite\":" + String(m->favorite ? "true" : "false") + "}";
    server.sendContent(item);
  }
  server.sendContent("]");
  server.sendContent("");
}

void handleMemorySave() {
  JsonDocument doc;
  if (!readJsonBody(doc)) return;
  nbd::Memory m{};
  const uint32_t id = doc["id"] | 0U;
  m.id = id;
  m.frequencyHz = doc["frequencyHz"] | 0U;
  if (m.frequencyHz == 0) { sendJsonError(400, "Frequency must be greater than zero"); return; }
  if (!parseMode(String(doc["mode"] | ""), m.mode)) { sendJsonError(400, "Unsupported G106 mode"); return; }
  strlcpy(m.name, doc["name"] | "", sizeof(m.name));
  strlcpy(m.tags, doc["tags"] | "", sizeof(m.tags));
  strlcpy(m.notes, doc["notes"] | "", sizeof(m.notes));
  m.favorite = doc["favorite"] | false;

  bool ok = false;
  if (id == 0) {
    ok = memoryStore.append(m);
  } else {
    const int index = findMemoryById(id);
    if (index < 0) { sendJsonError(404, "Memory ID not found"); return; }
    ok = memoryStore.update(static_cast<size_t>(index), m);
  }
  if (!ok) { sendJsonError(409, "Save failed: duplicate frequency or LittleFS write failure"); return; }
  Serial.printf("[web-memory] saved id=%lu freq=%lu count=%u\n",
                static_cast<unsigned long>(id), static_cast<unsigned long>(m.frequencyHz),
                static_cast<unsigned>(memoryStore.count()));
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleMemoryDelete() {
  JsonDocument doc;
  if (!readJsonBody(doc)) return;
  const uint32_t id = doc["id"] | 0U;
  const int index = findMemoryById(id);
  if (index < 0) { sendJsonError(404, "Memory ID not found"); return; }
  if (!memoryStore.erase(static_cast<size_t>(index))) { sendJsonError(500, "Delete failed; database unchanged"); return; }
  Serial.printf("[web-memory] deleted id=%lu count=%u\n",
                static_cast<unsigned long>(id), static_cast<unsigned>(memoryStore.count()));
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleMemoryTune() {
  JsonDocument doc;
  if (!readJsonBody(doc)) return;
  const uint32_t id = doc["id"] | 0U;
  const int index = findMemoryById(id);
  if (index < 0) { sendJsonError(404, "Memory ID not found"); return; }
  const nbd::Memory* m = memoryStore.get(static_cast<size_t>(index));
  if (!m) { sendJsonError(404, "Memory not found"); return; }
  radio.setFrequency(m->frequencyHz);
  radio.setMode(m->mode);
  Serial.printf("[web-memory] tune id=%lu freq=%lu mode=%s\n",
                static_cast<unsigned long>(id), static_cast<unsigned long>(m->frequencyHz),
                nbd::modeLabel(m->mode));
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleMemoryExport() {
  String json;
  if (!memoryStore.exportJson(json)) { sendJsonError(500, "Unable to serialize memory database"); return; }
  server.sendHeader("Content-Disposition", "attachment; filename=MemPuck-G106-memories.json");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void handleMemoryImport(bool appendMode) {
  if (!server.hasArg("plain")) { sendJsonError(400, "No JSON body received"); return; }
  const String body = server.arg("plain");
  if (body.length() == 0) { sendJsonError(400, "Empty JSON document"); return; }
  if (body.length() > 262144U) { sendJsonError(413, "Import exceeds 256 KiB"); return; }
  size_t imported = 0, skipped = 0;
  String error;
  if (!memoryStore.importJson(body, appendMode, imported, skipped, error)) {
    sendJsonError(400, error.length() ? error : "Import failed");
    return;
  }
  String message = appendMode
      ? String("Append complete: ") + imported + " added, " + skipped + " skipped."
      : String("Replacement complete: ") + imported + " memories loaded.";
  Serial.printf("[web-memory] import mode=%s imported=%u skipped=%u count=%u\n",
                appendMode ? "append" : "replace",
                static_cast<unsigned>(imported), static_cast<unsigned>(skipped),
                static_cast<unsigned>(memoryStore.count()));
  server.send(200, "text/plain", message);
}

void handleFrequency() {
  JsonDocument doc;
  if (!readJsonBody(doc)) return;
  const uint32_t hz = doc["frequencyHz"] | 0U;
  if (hz == 0) {
    sendJsonError(400, "Frequency must be greater than zero");
    return;
  }
  radio.setFrequency(hz);
  Serial.printf("[web-radio] frequency=%lu\n", static_cast<unsigned long>(hz));
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleMode() {
  JsonDocument doc;
  if (!readJsonBody(doc)) return;
  nbd::G106Mode mode;
  if (!parseMode(String(doc["mode"] | ""), mode)) {
    sendJsonError(400, "Unsupported G106 mode");
    return;
  }
  radio.setMode(mode);
  Serial.printf("[web-radio] mode=%s\n", nbd::modeLabel(mode));
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleAudio() {
  JsonDocument doc;
  if (!readJsonBody(doc)) return;
  const int volume = doc["volume"] | -1;
  if (volume < 0 || volume > 100) {
    sendJsonError(400, "AF gain must be 0-100");
    return;
  }
  nbd::RxFrontEnd frontEnd;
  if (!parseFrontEnd(String(doc["frontEnd"] | "NONE"), frontEnd)) {
    sendJsonError(400, "Front end must be ATT, NONE, or PRE");
    return;
  }
  radio.setAfGain(static_cast<uint8_t>(volume));
  radio.setFrontEnd(frontEnd);
  Serial.printf("[web-radio] af=%d front=%s\n", volume, nbd::rxFrontEndLabel(frontEnd));
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleSync() {
  radio.syncNow();
  Serial.println("[web-radio] sync");
  server.send(200, "application/json", "{\"ok\":true}");
}

void startWeb() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  delay(100);

  if (!WiFi.softAPConfig(AP_IP, AP_GATEWAY, AP_SUBNET)) {
    Serial.println("[web] ERROR: softAPConfig 10.10.10.10 failed");
  }
  if (!WiFi.softAP(AP_SSID)) {
    Serial.println("[web] ERROR: softAP start failed");
  } else {
    Serial.printf("[web] AP ready ssid=%s ip=%s\n", AP_SSID, WiFi.softAPIP().toString().c_str());
  }

  server.on("/", HTTP_GET, []() {
    // ESP32-C6 large-page workaround: keep WebServer in control of the
    // complete HTTP response, but feed the PROGMEM page in bounded pieces.
    // A single large send_P() has proven unreliable on this target.
    constexpr size_t kPageLength = sizeof(WEB_PAGE) - 1;
    constexpr size_t kChunkSize = 1024;

    server.sendHeader("Cache-Control", "no-store");
    server.setContentLength(kPageLength);
    server.send(200, "text/html; charset=utf-8", "");

    size_t offset = 0;
    while (offset < kPageLength) {
      const size_t remaining = kPageLength - offset;
      const size_t count = remaining < kChunkSize ? remaining : kChunkSize;
      server.sendContent_P(WEB_PAGE + offset, count);
      offset += count;
      delay(0);
    }

    Serial.printf("[web] root page streamed bytes=%u/%u\\n",
                  static_cast<unsigned>(offset),
                  static_cast<unsigned>(kPageLength));
  });
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/memories", HTTP_GET, handleMemories);
  server.on("/api/memory/save", HTTP_POST, handleMemorySave);
  server.on("/api/memory/delete", HTTP_POST, handleMemoryDelete);
  server.on("/api/memory/tune", HTTP_POST, handleMemoryTune);
  server.on("/api/memories/export", HTTP_GET, handleMemoryExport);
  server.on("/api/memories/import/append", HTTP_POST, []() { handleMemoryImport(true); });
  server.on("/api/memories/import/replace", HTTP_POST, []() { handleMemoryImport(false); });
  server.on("/api/radio/frequency", HTTP_POST, handleFrequency);
  server.on("/api/radio/mode", HTTP_POST, handleMode);
  server.on("/api/radio/audio", HTTP_POST, handleAudio);
  server.on("/api/radio/sync", HTTP_POST, handleSync);
  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });
  server.begin();
  Serial.println("[web] HTTP server ready on port 80");
}

void printState(const char* reason) {
  Serial.printf("[state] %s connected=%s radio=G106 addr=0x%02X",
                reason,
                radio.connected() ? "YES" : "NO",
                radio.radioAddress());
  if (radio.hasFrequency()) Serial.printf(" freq=%luHz", static_cast<unsigned long>(radio.frequencyHz()));
  else Serial.print(" freq=?");
  if (radio.hasMode()) Serial.printf(" mode=%s", nbd::modeLabel(radio.mode()));
  else Serial.print(" mode=?");
  if (radio.hasAfGain()) Serial.printf(" af=%u%%", static_cast<unsigned>(radio.afGain()));
  else Serial.print(" af=?");
  if (radio.hasFrontEnd()) Serial.printf(" front=%s", nbd::rxFrontEndLabel(radio.frontEnd()));
  else Serial.print(" front=?");
  Serial.printf(" webClients=%u\n", static_cast<unsigned>(WiFi.softAPgetStationNum()));
}

void printBanner() {
  Serial.println();
  Serial.println("============================================================");
  Serial.println("MemPuck G106 C6 web + persistent memory v002");
  Serial.printf("Production CAT core: v%s (%s)\n", NBD106_VERSION, NBD106_VERSION_NOTE);
  Serial.println("Target: Seeed Studio XIAO ESP32-C6");
  Serial.println("Radio profile: XIEGU G106 (FIXED)");
  Serial.println("Wi-Fi mode: OPEN AP ONLY (memory checkpoint)");
  Serial.printf("AP SSID: %s\n", AP_SSID);
  Serial.println("Browser: http://10.10.10.10/");
  Serial.printf("G106 UART: RX=D7 GPIO%d, TX=D6 GPIO%d, %lu 8N1\n",
                RADIO_RX_PIN, RADIO_TX_PIN, static_cast<unsigned long>(RADIO_BAUD));
  Serial.println("Production CAT files are compiled directly and are not modified.");
  Serial.println("============================================================");
}

} // namespace

void setup() {
  Serial.begin(USB_BAUD);
  delay(350);
  printBanner();

  Serial1.begin(RADIO_BAUD, SERIAL_8N1, RADIO_RX_PIN, RADIO_TX_PIN);
  radio.begin();
  radio.setRadioProfile(nbd::RadioModel::G106);
  radio.setCatLog(true);
  radio.setLinkEnabled(true);

  const bool memoryOk = memoryStore.begin();
  Serial.printf("[memory-db] startup ready=%s count=%u error=%s\n",
                memoryStore.storageReady() ? "YES" : "NO",
                static_cast<unsigned>(memoryStore.count()),
                memoryStore.databaseError() ? "YES" : "NO");
  (void)memoryOk;

  startWeb();

  bootAt = millis();
  lastStatusAt = bootAt;
  lastRevision = radio.stateRevision();
}

void loop() {
  radio.tick();
  radio.consoleTick(Serial);
  server.handleClient();

  const uint32_t now = millis();
  const uint32_t revision = radio.stateRevision();
  if (revision != lastRevision) {
    lastRevision = revision;
    lastStatusAt = now;
    printState("changed");
  }

  if (!traceDisabled && static_cast<uint32_t>(now - bootAt) >= BOOT_CAT_TRACE_MS) {
    traceDisabled = true;
    radio.setCatLog(false);
    Serial.println("[test] automatic raw CAT trace OFF; use 'g106 catlog on' to re-enable it");
    printState("5-second checkpoint");
  }

  if (traceDisabled && static_cast<uint32_t>(now - lastStatusAt) >= QUIET_STATUS_INTERVAL_MS) {
    lastStatusAt = now;
    printState("heartbeat");
  }

  delay(2);
}
