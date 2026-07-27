#include "nbd_web.h"

#include <ArduinoJson.h>
#include <WiFi.h>
#include <algorithm>
#include <vector>
#include <cstring>

namespace nbd {

namespace {

const char WEB_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<title>NBD106</title>
<style>
:root{--bg:#f2f2f2;--panel:#fff;--ink:#111;--dim:#666;--line:#111;--soft:#ddd;--danger:#9b0000}
*{box-sizing:border-box} body{margin:0;background:var(--bg);color:var(--ink);font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
.wrap{max-width:1100px;margin:auto;padding:10px}.box{background:var(--panel);border:2px solid var(--line);border-radius:5px;padding:10px;margin-bottom:10px}
h1,h2{margin:0;font-size:1rem;letter-spacing:.06em}.title{font-weight:800;font-size:1.25rem}.sub{color:var(--dim);font-size:.82rem;margin-top:2px}
.status{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:8px}.status .box{margin:0}.big{font-size:1.25rem;font-weight:800;margin-top:4px;white-space:nowrap}
.toolbar{display:flex;gap:7px;flex-wrap:wrap;align-items:center;margin-top:8px}button,input,select,textarea{font:inherit;border:2px solid var(--line);background:#fff;color:#111;border-radius:4px;padding:9px}
button{font-weight:750;min-height:42px;cursor:pointer}button.primary{background:#111;color:#fff}button.danger{border-color:var(--danger);color:var(--danger)}
input[type=search]{flex:1;min-width:150px}.list{max-height:62vh;overflow-y:auto;padding-right:2px;margin-top:10px}.memory{border:2px solid var(--line);border-radius:5px;padding:9px;margin-bottom:8px;background:#fff}
.row{display:grid;grid-template-columns:1.1fr 1fr .65fr;gap:7px;margin-bottom:7px}.row2{display:grid;grid-template-columns:1fr 1fr;gap:7px;margin-bottom:7px}.field label{display:block;font-size:.7rem;color:var(--dim);font-weight:750;margin:0 0 2px 2px}.field input,.field select,.field textarea{width:100%}.field textarea{min-height:62px;resize:vertical}
.actions{display:flex;gap:7px;justify-content:flex-end}.freqhint{font-size:.72rem;color:var(--dim);margin-top:2px}.empty{text-align:center;color:var(--dim);padding:30px}.msg{font-size:.8rem;margin-left:auto;color:var(--dim)}
@media(max-width:720px){.status{grid-template-columns:1fr 1fr}.row{grid-template-columns:1fr}.row2{grid-template-columns:1fr}.list{max-height:none}.wrap{padding:7px}.actions button{flex:1}.big{font-size:1.1rem}}
</style>
</head><body><div class="wrap">
<div class="box"><div class="title">NBD106 WEB</div><div class="sub">G106 Radio Controller</div></div>
<div class="status" id="status"></div>
<div class="box">
<h2>MEMORIES</h2>
<div class="toolbar"><button class="primary" onclick="newMemory()">NEW</button><button onclick="reloadAll()">REFRESH</button><input id="search" type="search" placeholder="Filter name, tags, notes, frequency" oninput="renderMemories()"><span class="msg" id="msg"></span></div>
<div class="list" id="memories"></div>
</div>
</div>
<script>
let memories=[]; let status={};
const modes=['LSB','USB','LSB-D','USB-D','AM','CW'];
const esc=s=>String(s??'').replace(/[&<>\"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','\"':'&quot;',"'":'&#39;'}[c]));
const fmtHz=h=>{h=Number(h)||0;let s=String(h).padStart(8,'0');return s.slice(0,-6)+'.'+s.slice(-6,-3)+'.'+s.slice(-3)};
function statusBox(k,v){return `<div class="box"><div class="sub">${esc(k)}</div><div class="big">${esc(v)}</div></div>`}
async function loadStatus(){try{let r=await fetch('/api/status',{cache:'no-store'});status=await r.json();document.getElementById('status').innerHTML=statusBox('FREQUENCY',fmtHz(status.frequencyHz||0))+statusBox('MODE',status.mode||'?')+statusBox('VFO',status.vfo||'?')+statusBox('RADIO',status.g106Connected?'G106 OK':'OFFLINE');}catch(e){document.getElementById('status').innerHTML=statusBox('STATUS','UNAVAILABLE')}}
async function loadMemories(){let r=await fetch('/api/memories',{cache:'no-store'});if(!r.ok)throw Error(await r.text());memories=await r.json();renderMemories()}
function memoryCard(m){let opts=modes.map(x=>`<option ${x===m.mode?'selected':''}>${x}</option>`).join('');return `<div class="memory" data-id="${m.id}"><div class="row"><div class="field"><label>NAME</label><input class="name" maxlength="23" value="${esc(m.name)}"></div><div class="field"><label>FREQUENCY Hz</label><input class="freq" inputmode="numeric" value="${m.frequencyHz}"><div class="freqhint">${fmtHz(m.frequencyHz)}</div></div><div class="field"><label>MODE</label><select class="mode">${opts}</select></div></div><div class="row2"><div class="field"><label>TAGS</label><input class="tags" maxlength="39" value="${esc(m.tags)}"></div><div class="field"><label>NOTES</label><textarea class="notes" maxlength="111">${esc(m.notes)}</textarea></div></div><div class="actions"><button onclick="saveMemory(${m.id})">SAVE</button><button class="danger" onclick="deleteMemory(${m.id})">DELETE</button></div></div>`}
function renderMemories(){let q=(document.getElementById('search').value||'').trim().toLowerCase();let view=memories.filter(m=>!q||[m.name,m.tags,m.notes,m.mode,String(m.frequencyHz),fmtHz(m.frequencyHz)].join(' ').toLowerCase().includes(q));document.getElementById('memories').innerHTML=view.length?view.map(memoryCard).join(''):'<div class="empty">No matching memories</div>';document.getElementById('msg').textContent=`${view.length} / ${memories.length}`}
function card(id){return document.querySelector(`.memory[data-id="${id}"]`)}
async function saveMemory(id){let c=card(id);if(!c)return;let body={id,frequencyHz:Number(c.querySelector('.freq').value),mode:c.querySelector('.mode').value,name:c.querySelector('.name').value,tags:c.querySelector('.tags').value,notes:c.querySelector('.notes').value};let r=await fetch('/api/memory/save',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});let t=await r.text();if(!r.ok){alert(t);return}await loadMemories()}
async function deleteMemory(id){if(!confirm('Delete this memory?'))return;let r=await fetch('/api/memory/delete',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({id})});let t=await r.text();if(!r.ok){alert(t);return}await loadMemories()}
function newMemory(){let id=0,m={id,frequencyHz:status.frequencyHz||0,mode:status.mode||'USB',name:'',tags:'',notes:''};memories.unshift(m);renderMemories();setTimeout(()=>document.querySelector('.memory[data-id="0"] .name')?.focus(),0)}
async function reloadAll(){await Promise.all([loadStatus(),loadMemories()])}
reloadAll();setInterval(loadStatus,2500);
</script></body></html>)HTML";

} // namespace

NbdWeb::NbdWeb(NbdUi& ui, G106Controller& g106) : ui_(ui), g106_(g106) {}

void NbdWeb::begin() {
  server_.on("/", HTTP_GET, [this]() { handleRoot(); });
  server_.on("/api/status", HTTP_GET, [this]() { handleStatus(); });
  server_.on("/api/memories", HTTP_GET, [this]() { handleMemories(); });
  server_.on("/api/memory/save", HTTP_POST, [this]() { handleSaveMemory(); });
  server_.on("/api/memory/delete", HTTP_POST, [this]() { handleDeleteMemory(); });
  server_.onNotFound([this]() { handleNotFound(); });
  server_.begin();
  started_ = true;
  Serial.println("[web] HTTP server listening on port 80");
}

void NbdWeb::tick() {
  if (started_) server_.handleClient();
}

void NbdWeb::handleRoot() {
  server_.send_P(200, "text/html; charset=utf-8", WEB_PAGE);
}

void NbdWeb::handleStatus() {
  const AppState& s = ui_.appState();
  JsonDocument doc;
  doc["frequencyHz"] = s.frequencyHz;
  doc["mode"] = modeLabel(s.mode);
  doc["vfo"] = s.activeVfo == 0 ? "VFO A" : "VFO B";
  doc["memoryActive"] = s.activeMemory >= 0;
  doc["g106Connected"] = g106_.connected();
  doc["g106Link"] = g106_.linkEnabled();
  doc["wifiConnected"] = WiFi.status() == WL_CONNECTED;
  doc["ssid"] = WiFi.status() == WL_CONNECTED ? WiFi.SSID() : String();
  doc["ip"] = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String();
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

String NbdWeb::jsonEscape(const char* text) {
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

void NbdWeb::handleMemories() {
  const MemoryStore& store = ui_.memoryStore();
  std::vector<size_t> order;
  order.reserve(store.count());
  for (size_t i = 0; i < store.count(); ++i) order.push_back(i);
  std::sort(order.begin(), order.end(), [&store](size_t a, size_t b) {
    const Memory* ma = store.get(a);
    const Memory* mb = store.get(b);
    if (!ma || !mb) return a < b;
    if (ma->frequencyHz != mb->frequencyHz) return ma->frequencyHz < mb->frequencyHz;
    return ma->id < mb->id;
  });

  server_.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server_.send(200, "application/json", "");
  server_.sendContent("[");
  bool first = true;
  for (size_t idx : order) {
    const Memory* m = store.get(idx);
    if (!m) continue;
    String item;
    item.reserve(300);
    if (!first) item += ',';
    first = false;
    item += "{\"id\":" + String(m->id);
    item += ",\"frequencyHz\":" + String(m->frequencyHz);
    item += ",\"mode\":\"" + String(modeLabel(m->mode)) + "\"";
    item += ",\"name\":\"" + jsonEscape(m->name) + "\"";
    item += ",\"tags\":\"" + jsonEscape(m->tags) + "\"";
    item += ",\"notes\":\"" + jsonEscape(m->notes) + "\"";
    item += ",\"favorite\":" + String(m->favorite ? "true" : "false") + "}";
    server_.sendContent(item);
  }
  server_.sendContent("]");
  server_.sendContent("");
}

bool NbdWeb::parseMode(const char* text, G106Mode& mode) {
  if (!text) return false;
  if (!strcmp(text, "LSB")) mode = G106Mode::LSB;
  else if (!strcmp(text, "USB")) mode = G106Mode::USB;
  else if (!strcmp(text, "LSB-D")) mode = G106Mode::LSB_D;
  else if (!strcmp(text, "USB-D")) mode = G106Mode::USB_D;
  else if (!strcmp(text, "AM")) mode = G106Mode::AM;
  else if (!strcmp(text, "CW")) mode = G106Mode::CW;
  else return false;
  return true;
}

int NbdWeb::findMemoryById(uint32_t id) const {
  const MemoryStore& store = ui_.memoryStore();
  for (size_t i = 0; i < store.count(); ++i) {
    const Memory* m = store.get(i);
    if (m && m->id == id) return static_cast<int>(i);
  }
  return -1;
}

void NbdWeb::handleSaveMemory() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }
  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, server_.arg("plain"));
  if (err) {
    server_.send(400, "text/plain", String("Invalid JSON: ") + err.c_str());
    return;
  }

  Memory m{};
  const uint32_t id = doc["id"] | 0U;
  m.id = id;
  m.frequencyHz = doc["frequencyHz"] | 0U;
  if (m.frequencyHz == 0) {
    server_.send(400, "text/plain", "Frequency must be greater than zero");
    return;
  }
  if (!parseMode(doc["mode"] | "", m.mode)) {
    server_.send(400, "text/plain", "Unsupported mode");
    return;
  }
  strlcpy(m.name, doc["name"] | "", sizeof(m.name));
  strlcpy(m.tags, doc["tags"] | "", sizeof(m.tags));
  strlcpy(m.notes, doc["notes"] | "", sizeof(m.notes));
  m.favorite = doc["favorite"] | false;

  MemoryStore& store = ui_.memoryStore();
  bool ok = false;
  if (id == 0) {
    ok = store.append(m);
  } else {
    const int index = findMemoryById(id);
    if (index < 0) {
      server_.send(404, "text/plain", "Memory ID not found");
      return;
    }
    ok = store.update(static_cast<size_t>(index), m);
  }

  if (!ok) {
    server_.send(409, "text/plain", "Save failed. Frequency may already exist or SD write failed.");
    return;
  }

  ui_.webMemoryStoreChanged();
  Serial.printf("[web] memory saved id=%lu freq=%lu\n",
                static_cast<unsigned long>(id), static_cast<unsigned long>(m.frequencyHz));
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleDeleteMemory() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }
  const uint32_t id = doc["id"] | 0U;
  const int index = findMemoryById(id);
  if (index < 0) {
    server_.send(404, "text/plain", "Memory ID not found");
    return;
  }
  if (!ui_.memoryStore().erase(static_cast<size_t>(index))) {
    server_.send(500, "text/plain", "Delete failed; SD database unchanged");
    return;
  }
  ui_.webMemoryStoreChanged();
  Serial.printf("[web] memory deleted id=%lu\n", static_cast<unsigned long>(id));
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleNotFound() {
  server_.send(404, "text/plain", "NBD106: not found");
}

} // namespace nbd
