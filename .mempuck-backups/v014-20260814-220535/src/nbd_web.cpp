#include "nbd_web.h"
#include "nbd_version.h"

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
<title>MemPuck G-Series</title>
<style>
:root{--bg:#000;--primary:#fff}
*{box-sizing:border-box} body{margin:0;background:var(--bg);color:var(--primary);font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;transition:background .12s,color .12s}
.wrap{max-width:1080px;margin:auto;padding:8px}.box{background:var(--bg);border:2px solid var(--primary);border-radius:5px;padding:10px;margin-bottom:8px}
.head{display:flex;align-items:center;gap:8px}.brand{font-weight:850;letter-spacing:.06em;font-size:1.15rem}.header-source{font-weight:850;letter-spacing:.06em;font-size:1.15rem;text-align:right;white-space:nowrap}.sub{color:var(--primary);font-size:.78rem}.spacer{flex:1}
.nav{display:flex;gap:6px;flex-wrap:wrap;margin-top:8px}.nav button{flex:1;min-width:72px}
button,input,select,textarea{font:inherit;border:2px solid var(--primary);background:var(--bg);color:var(--primary);border-radius:4px;padding:9px}
button{font-weight:760;min-height:42px;cursor:pointer}button:disabled{opacity:.45;cursor:default}button.active,button.primary,.tagcloud button.selected{background:var(--primary);color:var(--bg);border-color:var(--primary)}.danger{border-color:var(--primary)!important;color:var(--primary)!important}
.screen{display:none}.screen.active{display:block}.big{font-size:1.18rem;font-weight:850;margin-top:3px;white-space:nowrap}
.section-title{font-weight:850;letter-spacing:.05em;margin-bottom:7px}.toolbar{display:flex;gap:6px;flex-wrap:wrap;align-items:center}.msg{font-size:.78rem;color:var(--primary);margin-left:auto}
.list{margin-top:8px;max-height:68vh;overflow:auto}.memrow{border:2px solid var(--primary);background:var(--bg);border-radius:5px;padding:10px;margin-bottom:7px;cursor:pointer}
.memsummary{display:flex;align-items:center;gap:10px;min-width:0}.memname{font-weight:800;min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.memfreq{font-family:ui-monospace,SFMono-Regular,Consolas,monospace;font-weight:900;font-size:1.08rem;white-space:nowrap}.memfav{margin-left:auto;font-size:.72rem;font-weight:900}.memdetail{display:none;border-top:1px solid var(--primary);margin-top:9px;padding-top:8px}.memrow.expanded .memdetail{display:block}.memdetail-row{display:grid;grid-template-columns:64px 1fr;gap:8px;margin:5px 0;font-size:.82rem}.memdetail-row b{font-size:.72rem;letter-spacing:.04em}.memactions{display:flex;gap:7px;margin-top:9px;flex-wrap:wrap}.memactions button{min-width:78px}.memhint{font-size:.68rem;margin-top:7px;opacity:.8;font-weight:800}.memtags{color:var(--primary)}
.tags-head{display:flex;align-items:center;gap:6px;margin-bottom:7px}.tags-head .section-title{margin:0}.tagcloud{display:flex;flex-wrap:wrap;gap:6px}.tagcloud button{min-height:36px;padding:6px 9px}
.editor{display:none}.editor.active{display:block}.editor-grid{display:grid;grid-template-columns:1fr 1fr .65fr;gap:7px}.field{margin-bottom:7px}.field label{display:block;font-size:.7rem;color:var(--primary);font-weight:800;margin:0 0 2px 2px}.field input,.field select,.field textarea{width:100%}.field textarea{min-height:82px;resize:vertical}.actions{display:flex;gap:7px;justify-content:flex-end;flex-wrap:wrap}.actions button{min-width:92px}
.settings-row,.source-row{display:flex;align-items:center;gap:8px;border-top:1px solid var(--primary);padding:11px 2px}.settings-row:first-of-type,.source-row:first-of-type{border-top:0}.settings-row b,.source-row b{flex:1}.value{color:var(--primary);text-align:right}
.note{color:var(--primary);font-size:.82rem;line-height:1.35}.empty{text-align:center;color:var(--primary);padding:26px}
.freq-control{display:grid;grid-template-columns:1fr auto;gap:7px;align-items:end}.freq-control input{width:100%;font-family:ui-monospace,SFMono-Regular,Consolas,monospace;font-size:1.35rem;font-weight:850}.freq-control input,.freq-control>button{height:50px;min-height:50px}.freq-control>button{align-self:end}
.freq-wheels{display:flex;align-items:center;justify-content:center;gap:4px;margin-top:8px;overflow-x:auto;padding:3px 0 5px}.freq-wheel{display:grid;grid-template-rows:30px 44px 30px;min-width:48px;border:2px solid var(--primary);border-radius:5px;background:var(--bg);user-select:none}.freq-wheel button{border:0;border-radius:0;min-height:30px;height:30px;padding:0;font-size:1rem;touch-action:manipulation;-webkit-touch-callout:none}.freq-wheel .wheel-digit{display:flex;align-items:center;justify-content:center;font-family:ui-monospace,SFMono-Regular,Consolas,monospace;font-size:1.65rem;font-weight:900;border-top:1px solid var(--primary);border-bottom:1px solid var(--primary)}.wheel-sep{font-family:ui-monospace,SFMono-Regular,Consolas,monospace;font-size:1.7rem;font-weight:900;align-self:center}.freq-wheel.pending{box-shadow:0 0 0 2px var(--primary) inset}
.modebar{display:grid;grid-template-columns:repeat(6,1fr);gap:5px}.modebar button{padding:7px 3px;min-width:0}.operate-buttons{display:grid;grid-template-columns:1fr 1fr;gap:7px;margin-top:8px}
.rig-panel{max-width:590px;margin:0 auto}.rig-direct{width:100%;min-height:40px;margin-top:8px}.rig-audio{display:grid;grid-template-columns:auto 1fr 42px;gap:9px;align-items:center;margin-top:10px}.rig-audio b{font-size:.85rem}.rig-audio input{width:100%;padding:0;border:0}.rig-front{display:grid;grid-template-columns:repeat(3,1fr);gap:6px;margin-top:8px}.rig-hint{font-size:.72rem;margin-top:5px;opacity:.85}
.direct-overlay{display:none;position:fixed;inset:0;background:rgba(0,0,0,.76);z-index:10000;align-items:center;justify-content:center;padding:16px}.direct-overlay.active{display:flex}.direct-box{width:min(470px,100%);background:var(--bg);border:3px solid var(--primary);border-radius:6px;padding:14px;box-shadow:6px 6px 0 var(--primary)}.direct-box input{width:100%;font-family:ui-monospace,SFMono-Regular,Consolas,monospace;font-size:1.6rem;font-weight:850;margin-top:10px}.direct-actions{display:grid;grid-template-columns:1fr 1fr;gap:7px;margin-top:10px}
.g106-panel{display:none}.g106-panel.active{display:block}
.wait-overlay{display:none;position:fixed;inset:0;background:var(--bg);z-index:9999;align-items:center;justify-content:center;padding:18px}
.wait-overlay.active{display:flex}.wait-box{min-width:230px;max-width:90vw;background:var(--bg);border:3px solid var(--primary);border-radius:6px;padding:18px;text-align:center;box-shadow:6px 6px 0 var(--primary)}
.wait-title{font-weight:900;letter-spacing:.07em;font-size:1.05rem}.wait-detail{margin-top:8px;color:var(--primary);font-size:.86rem}
@media(max-width:700px){.wrap{padding:6px}.memsummary{gap:8px}.memfreq{font-size:1rem}.memdetail-row{grid-template-columns:54px 1fr}.editor-grid{grid-template-columns:1fr}.list{max-height:none}.actions button{flex:1}.nav button{min-width:0}.big{font-size:1.05rem}.modebar{grid-template-columns:repeat(3,1fr)}.freq-wheel{min-width:42px}}
</style>
</head>
<body><div class="wrap">
<div class="box">
  <div class="head"><div><div class="brand">MemPuck</div><div class="sub">G-Series Radio Controller</div></div><div class="spacer"></div><div><div class="header-source" id="headerSource">SD CARD</div><div class="sub" id="net" style="text-align:right"></div></div></div>
  <div class="nav">
    <button id="nav-operate" onclick="showScreen('operate')">RIG</button>
    <button id="nav-mem" onclick="showScreen('mem')">LIST</button>
    <button id="nav-sources" onclick="showScreen('sources')">SOURCE</button>
    <button id="nav-settings" onclick="showScreen('settings')">CONFIG</button>
  </div>
</div>

<div id="operate" class="screen">
  <div class="box rig-panel">
    <div class="head"><div class="section-title" style="margin:0">RIG</div><div class="spacer"></div><div class="big" id="workingPos">0/0</div></div>
    <div class="freq-wheels" id="freqWheels" aria-label="Frequency tuning controls"></div>
    <button id="directEntryBtn" class="rig-direct" onclick="showDirectEntry()">DIRECT ENTRY</button>
    <div class="modebar" id="modebar" style="margin-top:8px"></div>
    <div class="box" id="operateMemoryInfo" ondblclick="openRigInfoEditor(event)" style="margin:8px 0 0 0;padding:9px">
      <div class="memname" id="operateLine1">VFO A</div>
      <div class="sub" id="operateLine2" style="margin-top:3px">Working frequency</div>
    </div>
    <div class="operate-buttons" style="grid-template-columns:1fr 1fr 1.35fr 1fr 1fr"><button id="scanPrevBtn" onclick="rigLargeStep(-1)">&lt;&lt;</button><button id="stepPrevBtn" onclick="rigSmallStep(-1)">&lt;</button><button id="vfoBtn" onclick="vfoButton()">VFO A</button><button id="stepNextBtn" onclick="rigSmallStep(1)">&gt;</button><button id="scanNextBtn" onclick="rigLargeStep(1)">&gt;&gt;</button></div>
    <div class="rig-audio"><b>VOL</b><input id="rigVolume" type="range" min="0" max="100" step="1" oninput="previewRigVolume()" onchange="saveRigVolume()"><span class="value" id="rigVolumeValue">50</span></div>
    <div class="rig-front" id="rigFrontEndBar"></div>
    <div class="rig-hint" id="rigStepHint">VFO steps: &lt; &gt; 1 kHz &middot; &lt;&lt; &gt;&gt; 10 kHz</div>
    <div class="note" id="radioMsg" style="margin-top:8px"></div>
  </div>
</div>

<div id="mem" class="screen">
  <div id="memBrowser">
    <div class="box">
      <div class="tags-head"><div class="section-title">MEMORY FILTER</div><div class="spacer"></div><span class="msg" id="memmsg"></span></div>
      <div class="tagcloud" id="tagcloud"></div>
    </div>
    <div class="list" id="memories"></div>
  </div>

  <div id="memEditor" class="editor">
    <div class="box">
      <div class="head"><button type="button" aria-label="Close memory editor" title="Close" onclick="cancelEditor()">X</button><div class="section-title" style="margin:0">MEMORY EDITOR</div><div class="spacer"></div></div>
      <div class="editor-grid" style="margin-top:8px">
        <div class="field"><label>NAME</label><input id="e-name" maxlength="23"></div>
        <div class="field"><label>FREQUENCY Hz</label><input id="e-freq" inputmode="numeric"></div>
        <div class="field"><label>MODE</label><select id="e-mode"></select></div>
      </div>
      <div class="field"><label>TAGS</label><input id="e-tags" maxlength="39"></div>
      <div class="field"><label>NOTES</label><textarea id="e-notes" maxlength="111"></textarea></div>
      <div class="actions"><button onclick="cancelEditor()">CANCEL</button><button id="tuneBtn" onclick="tuneEditing()">TUNE</button><button id="deleteBtn" class="danger" onclick="deleteEditing()">DELETE</button><button class="primary" onclick="saveEditing()">SAVE</button></div>
    </div>
  </div>
</div>

<div id="sources" class="screen">
  <div class="box"><div class="section-title">SOURCES</div>
    <div class="source-row" onclick="selectSdSource()" style="cursor:pointer"><b>SD MEMORIES</b><span class="value" id="sourceSdState">LOAD &gt;</span></div>
    <div class="source-row" onclick="togglePotaPanel()" style="cursor:pointer"><b>POTA</b><span class="value" id="sourcePotaState">LIVE SPOTS &gt;</span></div>
    <div class="source-row"><b>DX CLUSTER</b><span class="value">PLANNED</span></div>
    <div class="source-row" onclick="toggleSotaPanel()" style="cursor:pointer"><b>SOTA</b><span class="value" id="sourceSotaState">LIVE SPOTS &gt;</span></div>
    <div class="note" style="margin-top:8px">Choose what fills the LIST.</div>
  </div>
  <div id="potaPanel" class="g106-panel box">
    <div class="head"><div class="section-title" style="margin:0">POTA</div><div class="spacer"></div></div>
    <div class="field" style="margin-top:8px"><label>BANDS — SELECT ONE OR MORE</label><div class="tagcloud" id="potaBands"></div></div>
    <div class="field"><label>MODES — SELECT ONE OR MORE</label><div class="tagcloud" id="potaModes"></div></div>
    <div class="field"><label>REGIONS — SELECT ONE OR MORE</label><div class="tagcloud" id="potaRegions"></div></div>
    <div class="field"><label>REFRESH</label><select id="potaRefresh" onchange="setPotaRefresh()"><option value="0">MANUAL</option><option value="5">5 MIN</option><option value="10">10 MIN</option><option value="15">15 MIN</option><option value="30">30 MIN</option><option value="60">60 MIN</option></select></div>
    <div class="toolbar"><button onclick="refreshPota()">REFRESH NOW</button><button class="primary" id="usePotaBtn" onclick="useCachedPota()">LOAD MATCHES</button></div>
    <div class="note" id="potaStatus" style="margin-top:8px">No POTA snapshot loaded</div>
  </div>
  <div id="sotaPanel" class="g106-panel box">
    <div class="head"><div class="section-title" style="margin:0">SOTA</div><div class="spacer"></div></div>
    <div class="field" style="margin-top:8px"><label>BANDS — SELECT ONE OR MORE</label><div class="tagcloud" id="sotaBands"></div></div>
    <div class="field"><label>MODES — SELECT ONE OR MORE</label><div class="tagcloud" id="sotaModes"></div></div>
    <div class="field"><label>REGIONS — SELECT ONE OR MORE</label><div class="tagcloud" id="sotaRegions"></div></div>
    <div class="field"><label>REFRESH</label><select id="sotaRefresh" onchange="setSotaRefresh()"><option value="0">MANUAL</option><option value="5">5 MIN</option><option value="10">10 MIN</option><option value="15">15 MIN</option><option value="30">30 MIN</option><option value="60">60 MIN</option></select></div>
    <div class="toolbar"><button onclick="refreshSota()">REFRESH NOW</button><button class="primary" id="useSotaBtn" onclick="useCachedSota()">LOAD MATCHES</button></div>
    <div class="note" id="sotaStatus" style="margin-top:8px">No SOTA snapshot loaded</div>
  </div>
</div>

<div id="settings" class="screen">
  <div class="box"><div class="section-title">CONFIGURATION</div>
    <div class="settings-row"><b>Theme</b><select id="themeSelect" onchange="setTheme(Number(this.value))"><option value="0">MemPuck Amber</option><option value="1">Dark</option><option value="2">Light</option><option value="3">Red</option><option value="4">Blue</option><option value="5">Green</option></select></div>
    <div class="settings-row"><b>Brightness</b><select id="brightnessSelect" onchange="setBrightnessWeb(Number(this.value))"><option>10</option><option>20</option><option>30</option><option>40</option><option>50</option><option>60</option><option>70</option><option>80</option><option>90</option><option>100</option></select></div>
    <div class="settings-row" style="align-items:flex-start"><b>Wi-Fi</b><div style="flex:2;min-width:260px">
      <div class="value" id="wifiSetting" style="text-align:left;margin-bottom:7px">...</div>
      <div class="field"><label>HOSTNAME / AP SSID</label><div class="toolbar"><input id="wifiHost" maxlength="31" autocomplete="off" style="flex:1"><button onclick="saveWifiHost()">SAVE</button></div><div class="note" id="wifiMdns"></div></div>
      <div class="field"><label>NETWORK</label><div class="toolbar"><input id="wifiSsid" maxlength="32" autocomplete="off" placeholder="SSID" style="flex:1"><button onclick="scanWifi()">SCAN</button></div></div>
      <div class="field"><label>PASSWORD</label><input id="wifiPassword" type="password" maxlength="64" autocomplete="new-password" placeholder="Leave blank for open network"></div>
      <div class="toolbar"><button class="primary" onclick="connectWifi()">SAVE & CONNECT</button><button onclick="forgetWifi()">FORGET</button><button id="wifiApBtn" onclick="toggleWifiAp()">START AP</button></div>
      <div class="tagcloud" id="wifiNetworks" style="margin-top:7px"></div>
    </div></div>
    <div class="settings-row" style="align-items:flex-start"><b>Memory Database</b><div style="flex:2;min-width:260px">
      <div class="toolbar"><button onclick="exportMemories()">EXPORT JSON</button><input id="memoryImportFile" type="file" accept=".json,application/json" style="max-width:260px"></div>
      <div class="toolbar" style="margin-top:7px"><button class="primary" onclick="importMemories('append')">IMPORT & APPEND</button><button onclick="importMemories('replace')">IMPORT & REPLACE</button></div>
      <div class="note">Replace validates the complete file before overwriting. Append skips frequencies already present.</div>
    </div></div>
    <div class="settings-row"><b>Scan Dwell Time</b><select id="scanDwellSelect" onchange="setScanDwellWeb(Number(this.value))"><option value="0.25">0.25 sec</option><option value="0.5">0.5 sec</option><option value="1">1 sec</option><option value="2">2 sec</option><option value="5">5 sec</option><option value="10">10 sec</option></select></div>
    <div class="settings-row"><b>AF / RX Front End</b><button type="button" id="audioOpenBtn" onclick="showAudioSettings()">AF 50 / NONE</button></div>
    <div class="settings-row" onclick="showG106Settings()" style="cursor:pointer"><b>Radio Connection</b><span class="value" id="g106Setting">P3 / 19200 &gt;</span></div>
    <div class="settings-row"><b>Touch Calibration</b><span class="value">CYD ONLY</span></div>
    <div class="settings-row" onclick="showScreen('about')" style="cursor:pointer"><b>About</b><span class="value">&gt;</span></div>
  </div>

  <div id="audioPanel" class="g106-panel box">
    <div class="head"><button type="button" aria-label="Close audio settings" title="Close" onclick="hideAudioSettings()">X</button><div class="section-title" style="margin:0">AUDIO / RX FRONT END</div><div class="spacer"></div></div>
    <div class="settings-row"><b>AF Gain</b><input id="audioVolume" type="range" min="0" max="100" step="1" oninput="previewAudioWeb()" onchange="saveAudioWeb()"><span class="value" id="audioVolumeValue"></span></div>
    <div class="settings-row"><b>Mute</b><button id="audioMuteBtn" onclick="toggleMuteWeb()">MUTE</button></div>
    <div class="settings-row"><b>RX Front End</b><div class="modebar" id="frontEndBar" style="width:min(430px,100%);grid-template-columns:repeat(3,1fr)"></div></div>
  </div>

  <div id="g106Panel" class="g106-panel box">
    <div class="head"><button type="button" aria-label="Close radio settings" title="Close" onclick="hideG106Settings()">X</button><div class="section-title" style="margin:0">RADIO CONNECTION</div><div class="spacer"></div></div>
    <div class="settings-row"><b>Radio profile</b><select id="radioProfileSelect" onchange="setRadioProfileWeb(this.value)"><option value="AUTO">Auto</option><option value="G106">G106</option><option value="G90">G90</option></select></div>
    <div class="settings-row"><b>CAT link</b><button id="linkBtn" onclick="toggleLink()">LINK OFF</button></div>
    <div class="settings-row"><b>Radio status</b><span class="value" id="g106Status">OFFLINE</span></div>
    <div class="toolbar" style="margin-top:8px"><button onclick="syncRadio()">SYNC NOW</button></div>
    <div class="note">The browser and CYD share the same CAT link state.</div>
  </div>
</div>

<div id="about" class="screen">
  <div class="box"><div class="head"><button type="button" aria-label="Close About" title="Close" onclick="showScreen('settings')">X</button><div class="section-title" style="margin:0">ABOUT</div></div>
    <div style="margin-top:14px;font-weight:850;font-size:1.25rem">MemPuck</div>
    <div class="note" style="margin-top:6px">G-Series Radio Controller</div>
    <div class="note" style="margin-top:18px">Mark Zimmerman, N5NBD</div>
    <div class="note">Firmware )HTML" NBD106_VERSION R"HTML( &middot; )HTML" NBD106_VERSION_NOTE R"HTML(</div>
  </div>
</div>
</div>
<div id="directOverlay" class="direct-overlay" role="dialog" aria-modal="true" aria-labelledby="directTitle">
  <div class="direct-box">
    <div class="head"><div class="section-title" id="directTitle" style="margin:0">DIRECT ENTRY</div><div class="spacer"></div><button type="button" aria-label="Close direct entry" onclick="hideDirectEntry()">X</button></div>
    <input id="radioFreq" inputmode="decimal" autocomplete="off" placeholder="7.074 or 07.074.000 or 07074">
    <div class="direct-actions"><button onclick="hideDirectEntry()">CANCEL</button><button class="primary" id="directTuneBtn" onclick="setFrequency()">TUNE</button></div>
    <div class="note" id="directMsg" style="margin-top:8px">Enter MHz with a decimal, or type display digits from the left (07074 = 7.074 MHz).</div>
  </div>
</div>
<div id="waitOverlay" class="wait-overlay" aria-live="polite" aria-busy="true">
  <div class="wait-box"><div class="wait-title">PLEASE WAIT</div><div class="wait-detail" id="waitDetail">Loading...</div></div>
</div>
<script>
let memories=[], workingItems=[], sourceState={}, status={}, selectedTags=[], filterLogic='AND', favoriteOnly=false, expandedMemoryId=null, editing=null, editorReturnScreen='mem', workingSignature='',sourceScreenSignature='',currentScreen='operate',sourcePanelIntent='',wheelPendingHz=null,wheelSendTimer=null,memoryClickTimer=null;
let vfoScanStepHz=0,vfoScanTimer=null,vfoScanBusy=false,vfoScanGeneration=0,digitHoldTimer=null,digitHoldLong=false,digitHoldPointer=null,consumeNextControlClickUntil=0;
let stateSocket=null,stateSocketRetry=null,stateFallbackTimer=null,statusTransport='REST';
let wsCommandNextId=1,wsPendingCommands=new Map(),lastWsStateSeq=0;
let modes=['LSB','LSB-D','USB','USB-D','CW','AM'];
const modeButtonLabel=m=>m==='LSB-D'?'L-D':(m==='USB-D'?'U-D':m);
function availableModes(){return status.radioProfile==='G90'?['LSB','LSB-D','USB','USB-D','CW','CWR','AM','NFM']:['LSB','LSB-D','USB','USB-D','CW','AM']}
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const fmtHz=h=>{h=Number(h)||0;let s=String(h).padStart(8,'0');return s.slice(0,-6)+'.'+s.slice(-6,-3)+'.'+s.slice(-3)};
const sourceLabel=s=>s==='SD MEMORIES'?'SD CARD':(s||'SD CARD');
const wheelSteps=[10000000,1000000,100000,10000,1000,100,10,1];
function frequencyDigits(hz){return String(Math.max(0,Math.min(99999999,Number(hz)||0))).padStart(8,'0')}
function renderFrequencyWheels(){
  const host=document.getElementById('freqWheels');if(!host)return;
  const digits=frequencyDigits(wheelPendingHz??status.frequencyHz??0);
  const enabled=!!status.vfoContextActive;
  let html='';
  wheelSteps.forEach((step,i)=>{
    const upScan=vfoScanStepHz===step,downScan=vfoScanStepHz===-step;
    html+=`<div class="freq-wheel ${wheelPendingHz!==null?'pending':''}" ${enabled?`onwheel="frequencyWheelScroll(event,${step})"`:''}><button ${enabled?'':'disabled'} class="${upScan?'active':''}" aria-label="Increase ${step} Hz" oncontextmenu="return false" onpointerdown="digitPressStart(event,${step},1)" onpointerup="digitPressEnd(event)" onpointercancel="digitPressEnd(event)" onclick="digitPressClick(event,${step},1)">&#9650;</button><div class="wheel-digit">${digits[i]}</div><button ${enabled?'':'disabled'} class="${downScan?'active':''}" aria-label="Decrease ${step} Hz" oncontextmenu="return false" onpointerdown="digitPressStart(event,${step},-1)" onpointerup="digitPressEnd(event)" onpointercancel="digitPressEnd(event)" onclick="digitPressClick(event,${step},-1)">&#9660;</button></div>`;
    if(i===1||i===4)html+='<div class="wheel-sep">.</div>';
  });
  host.innerHTML=html;
}
function frequencyWheelScroll(e,step){if(!status.vfoContextActive)return;e.preventDefault();tuneFrequencyWheel(step,e.deltaY<0?1:-1)}
function digitPressStart(e,step,direction){
  if(!status.vfoContextActive)return;
  clearTimeout(digitHoldTimer);digitHoldLong=false;digitHoldPointer=e.pointerId;
  digitHoldTimer=setTimeout(()=>{digitHoldTimer=null;digitHoldLong=true;startVfoScan(Number(step)*Number(direction))},500);
}
function digitPressEnd(e){
  if(digitHoldPointer!==null&&e.pointerId!==digitHoldPointer)return;
  clearTimeout(digitHoldTimer);digitHoldTimer=null;digitHoldPointer=null;
}
function digitPressClick(e,step,direction){
  if(digitHoldLong){digitHoldLong=false;e.preventDefault();e.stopPropagation();return}
  tuneFrequencyWheel(step,direction);
}
function formatVfoScanStep(step){
  const n=Math.abs(Number(step)||0);let label=n>=1000000?(n/1000000)+' MHz':(n>=1000?(n/1000)+' kHz':n+' Hz');
  return (Number(step)<0?'-':'+')+label;
}
function stopVfoScan(message='VFO scan stopped'){
  const wasActive=!!vfoScanStepHz;
  vfoScanGeneration++;vfoScanStepHz=0;clearTimeout(vfoScanTimer);vfoScanTimer=null;vfoScanBusy=false;digitHoldLong=false;
  if(wasActive){const m=document.getElementById('radioMsg');if(m)m.textContent=message;renderFrequencyWheels();updateRigScanHint()}
}
function updateRigScanHint(){
  const h=document.getElementById('rigStepHint');if(!h)return;
  if(vfoScanStepHz)h.textContent='VFO SCAN '+formatVfoScanStep(vfoScanStepHz)+' · touch any control to stop';
  else h.textContent=status.vfoContextActive?'VFO steps: < > 1 kHz · << >> 10 kHz · center cycles A/B/MEM':'LIST: < > step · << >> scan · center returns to VFO A';
}
function startVfoScan(stepHz){
  if(!status.vfoContextActive||!Number(stepHz))return;
  clearTimeout(vfoScanTimer);vfoScanTimer=null;vfoScanGeneration++;vfoScanStepHz=Number(stepHz);vfoScanBusy=false;
  const m=document.getElementById('radioMsg');if(m)m.textContent='VFO scan '+formatVfoScanStep(vfoScanStepHz);
  renderFrequencyWheels();updateRigScanHint();vfoScanTick();
}
async function vfoScanTick(){
  if(!vfoScanStepHz||vfoScanBusy)return;
  if(!status.vfoContextActive){stopVfoScan('VFO scan stopped');return}
  const generation=vfoScanGeneration,step=vfoScanStepHz,base=Number(status.frequencyHz||0),hz=Math.max(1,Math.min(99999999,base+step));
  if(hz===base){stopVfoScan('VFO scan reached the frequency limit');return}
  vfoScanBusy=true;
  try{
    wheelPendingHz=null;status.frequencyHz=hz;renderFrequencyWheels();
    await sendRigCommand('radio.frequency',{frequencyHz:hz},'/api/radio/frequency');
    if(vfoScanGeneration!==generation||vfoScanStepHz!==step)return;
    const m=document.getElementById('radioMsg');if(m)m.textContent='VFO scan '+formatVfoScanStep(step)+' · '+fmtHz(hz);
  }catch(e){stopVfoScan('VFO scan stopped');const m=document.getElementById('radioMsg');if(m)m.textContent=e.message}
  finally{
    vfoScanBusy=false;
    if(vfoScanGeneration===generation&&vfoScanStepHz===step){const dwell=Math.max(0.25,Number(status.scanDwellSeconds)||2)*1000;vfoScanTimer=setTimeout(vfoScanTick,dwell)}
  }
}
function sendScanStopPreempt(){
  if(!status.scanActive)return false;
  status.scanActive=false;status.scanDirection=0;applyStatus(status);
  if(stateSocket&&stateSocket.readyState===WebSocket.OPEN){
    wsCommand('scan.stop').catch(e=>{const m=document.getElementById('radioMsg');if(m)m.textContent=e.message});
  }else{
    fetch('/api/radio/scan/stop',{method:'POST',headers:{'Content-Type':'application/json'},body:'{}'}).then(()=>loadStatus()).catch(()=>{});
  }
  return true;
}
document.addEventListener('pointerdown',e=>{
  const control=e.target&&e.target.closest?e.target.closest('button,input,select,textarea,a,[onclick]'):null;if(!control)return;
  if(vfoScanStepHz){
    stopVfoScan('VFO scan stopped');consumeNextControlClickUntil=Date.now()+750;
    e.preventDefault();e.stopPropagation();if(e.stopImmediatePropagation)e.stopImmediatePropagation();return;
  }
  if(sendScanStopPreempt()){
    consumeNextControlClickUntil=Date.now()+750;
    e.preventDefault();e.stopPropagation();if(e.stopImmediatePropagation)e.stopImmediatePropagation();
  }
},true);
document.addEventListener('click',e=>{
  if(Date.now()>consumeNextControlClickUntil)return;consumeNextControlClickUntil=0;
  e.preventDefault();e.stopPropagation();if(e.stopImmediatePropagation)e.stopImmediatePropagation();
},true);
function tuneFrequencyWheel(step,direction){
  if(!status.vfoContextActive)return;
  const base=Number(wheelPendingHz??status.frequencyHz??0);
  const hz=Math.max(1,Math.min(99999999,base+Number(step)*Number(direction)));
  wheelPendingHz=hz;status.frequencyHz=hz;
  renderFrequencyWheels();
  clearTimeout(wheelSendTimer);
  wheelSendTimer=setTimeout(()=>sendWheelFrequency(hz),70);
}
async function sendWheelFrequency(hz){
  try{
    await sendRigCommand('radio.frequency',{frequencyHz:hz},'/api/radio/frequency');
    document.getElementById('radioMsg').textContent='Frequency '+fmtHz(hz);
  }catch(e){document.getElementById('radioMsg').textContent=e.message}
  finally{if(wheelPendingHz===hz)wheelPendingHz=null;renderFrequencyWheels()}
}
const webThemes=[
  {name:'MemPuck Amber',bg:'#000000',primary:'#ffb000'},
  {name:'Dark',bg:'#000000',primary:'#ffffff'},
  {name:'Light',bg:'#ffffff',primary:'#000000'},
  {name:'Red',bg:'#000000',primary:'#ff3030'},
  {name:'Blue',bg:'#000000',primary:'#4090ff'},
  {name:'Green',bg:'#000000',primary:'#30ff60'}
];
function applyWebTheme(index){
  index=Number(index);if(!Number.isInteger(index)||index<0||index>=webThemes.length)index=1;
  const t=webThemes[index],r=document.documentElement.style;
  r.setProperty('--bg',t.bg);r.setProperty('--primary',t.primary);
  const sel=document.getElementById('themeSelect');if(sel)sel.value=String(index);
}
async function setTheme(index){
  try{
    await postJson('/api/config/theme',{index});
    await loadStatus();
  }catch(e){alert(e.message)}
}
function showWaiting(msg='Loading...'){document.getElementById('waitDetail').textContent=msg;document.getElementById('waitOverlay').classList.add('active')}
function hideWaiting(){document.getElementById('waitOverlay').classList.remove('active')}
function showScreen(name){currentScreen=name;document.querySelectorAll('.screen').forEach(x=>x.classList.remove('active'));document.getElementById(name).classList.add('active');['operate','mem','sources','settings'].forEach(n=>document.getElementById('nav-'+n)?.classList.toggle('active',n===name));if(name==='mem'){cancelEditor(false);loadWorkingList(true)}if(name==='sources'){sourcePanelIntent='';loadSources(true)}if(name!=='settings'){hideG106Settings();hideAudioSettings()}}
function renderModes(){modes=availableModes();const bar=document.getElementById('modebar');bar.style.gridTemplateColumns=`repeat(${modes.length},1fr)`;const enabled=!!status.vfoContextActive;bar.innerHTML=modes.map(m=>`<button ${enabled?'':'disabled'} class="${status.mode===m?'active':''}" onclick='setMode(${JSON.stringify(m)})'>${modeButtonLabel(m)}</button>`).join('')}
function updateRadioControls(){
  renderFrequencyWheels();
  const inVfo=!!status.vfoContextActive;
  const centerLabel=inVfo?(status.vfo||'VFO ?'):(status.workingSource==='SD MEMORIES'?'MEM':String(status.workingSource||'MEM'));
  const center=document.getElementById('vfoBtn');
  center.textContent=centerLabel;
  center.classList.toggle('active',true);
  center.title=inVfo?((status.vfo==='VFO A')?'Switch to VFO B':'Enter the current LIST context'):'Return to VFO A';
  const direct=document.getElementById('directEntryBtn');if(direct)direct.disabled=!inVfo;
  renderModes();
  document.getElementById('linkBtn').textContent=status.g106Link?'LINK ON':'LINK OFF';
  document.getElementById('linkBtn').classList.toggle('active',!!status.g106Link);
  document.getElementById('g106Status').textContent=status.g106Connected?((status.radioProfile==='AUTO'?'XIEGU':status.radioProfile)+' OK'):'OFFLINE';
  const rp=document.getElementById('radioProfileSelect');if(rp)rp.value=status.radioProfile||'AUTO';
  document.getElementById('g106Setting').textContent=(status.g106Link?'LINK ON':'LINK OFF')+' / P3 / 19200 >';
  const count=Number(status.workingCount)||0;
  const pos=Number(status.workingPosition);
  let label=inVfo?(status.vfo||'VFO'):(count>0?((pos>=0?pos+1:0)+'/'+count):'0/0');
  if(status.scanActive)label=(Number(status.scanDirection)<0?'<< ':'>> ')+label;
  document.getElementById('workingPos').textContent=label;
  document.getElementById('scanPrevBtn').classList.toggle('active',!inVfo&&!!status.scanActive&&Number(status.scanDirection)<0);
  document.getElementById('scanNextBtn').classList.toggle('active',!inVfo&&!!status.scanActive&&Number(status.scanDirection)>0);
  document.getElementById('operateLine1').textContent=status.operateLine1||'';
  document.getElementById('operateLine2').textContent=status.operateLine2||'';
  const memoryInfo=document.getElementById('operateMemoryInfo');
  if(memoryInfo){memoryInfo.style.cursor='default';memoryInfo.title=inVfo?'Double-tap to create or edit a memory at this frequency':(status.workingSource==='SD MEMORIES'?'Double-tap to edit this memory':'')}
  updateRigScanHint();
  document.getElementById('headerSource').textContent=sourceLabel(status.workingSource);
  applyWebTheme(Number(status.themeIndex));
  const bs=document.getElementById('brightnessSelect');if(bs)bs.value=String(status.brightnessPercent||100);
  const ds=document.getElementById('scanDwellSelect');if(ds)ds.value=String(status.scanDwellSeconds||2);
  const ab=document.getElementById('audioOpenBtn');if(ab)ab.textContent=(status.muted?'MUTED':('AF '+String(status.volume??50)))+' / '+String(status.rxFrontEnd||'NONE');
  updateRigAudio();
  updateAudioPanel();
}
function applyStatus(next){
  status=next||{};
  const addr=status.ip||status.apIp||'NO NETWORK';
  document.getElementById('net').textContent=addr+' · '+statusTransport;
  document.getElementById('wifiSetting').textContent=status.wifiDetail||status.wifiStatus||'DISCONNECTED';
  const host=document.getElementById('wifiHost');if(host&&!host.matches(':focus'))host.value=status.hostname||'';
  const ssid=document.getElementById('wifiSsid');if(ssid&&!ssid.matches(':focus')&&!ssid.value)ssid.value=status.savedSsid||'';
  const mdns=document.getElementById('wifiMdns');if(mdns)mdns.textContent=status.mdnsAddress?'Address: http://'+status.mdnsAddress+'/':'';
  const ap=document.getElementById('wifiApBtn');if(ap){ap.textContent=status.wifiApRunning?'STOP AP':'START AP';ap.classList.toggle('active',!!status.wifiApRunning)}
  updateRadioControls();applySharedWorkingState();
  const msg=document.getElementById('radioMsg');if(msg&&msg.textContent==='STATUS UNAVAILABLE')msg.textContent='';
}
async function loadStatus(){try{let r=await fetch('/api/status',{cache:'no-store'});if(!r.ok)throw Error(await r.text());applyStatus(await r.json())}catch(e){const msg=document.getElementById('radioMsg');if(msg)msg.textContent='STATUS UNAVAILABLE'}}
function startStatusFallback(){if(stateFallbackTimer)return;stateFallbackTimer=setInterval(()=>{if(!stateSocket||stateSocket.readyState!==WebSocket.OPEN)loadStatus()},1500)}
function stopStatusFallback(){if(stateFallbackTimer){clearInterval(stateFallbackTimer);stateFallbackTimer=null}}
function scheduleStateSocketReconnect(){clearTimeout(stateSocketRetry);stateSocketRetry=setTimeout(connectStateSocket,1000)}
function rejectPendingWsCommands(message){
  for(const [id,p] of wsPendingCommands){clearTimeout(p.timer);p.reject(new Error(message||'WebSocket disconnected'))}
  wsPendingCommands.clear();
}
function wsCommand(cmd,args={}){
  if(!stateSocket||stateSocket.readyState!==WebSocket.OPEN)return Promise.reject(new Error('WebSocket unavailable'));
  const id=wsCommandNextId++;
  if(wsCommandNextId>2147483647)wsCommandNextId=1;
  return new Promise((resolve,reject)=>{
    const timer=setTimeout(()=>{wsPendingCommands.delete(id);reject(new Error('Command acknowledgement timeout: '+cmd))},2500);
    wsPendingCommands.set(id,{cmd,resolve,reject,timer});
    try{stateSocket.send(JSON.stringify({type:'cmd',id,cmd,args}))}
    catch(e){clearTimeout(timer);wsPendingCommands.delete(id);reject(e)}
  });
}
async function sendRigCommand(cmd,args,fallbackUrl,fallbackBody=args){
  if(stateSocket&&stateSocket.readyState===WebSocket.OPEN)return wsCommand(cmd,args);
  await postJson(fallbackUrl,fallbackBody);
  await loadStatus();
  return {transport:'REST'};
}
function connectStateSocket(){
  clearTimeout(stateSocketRetry);stateSocketRetry=null;
  if(stateSocket&&(stateSocket.readyState===WebSocket.OPEN||stateSocket.readyState===WebSocket.CONNECTING))return;
  try{
    stateSocket=new WebSocket('ws://'+location.hostname+':81/');
    stateSocket.onopen=()=>{statusTransport='LIVE';stopStatusFallback();if(Object.keys(status).length)applyStatus(status)};
    stateSocket.onmessage=e=>{
      try{
        const msg=JSON.parse(e.data);
        if(msg.type==='hello'){statusTransport='LIVE';return}
        if(msg.type==='state'&&msg.state){
          const seq=Number(msg.seq)||0;
          if(msg.snapshot||seq>lastWsStateSeq){lastWsStateSeq=seq;statusTransport='LIVE';applyStatus(msg.state)}
          return;
        }
        if(msg.type==='ack'){
          const p=wsPendingCommands.get(Number(msg.id));if(!p)return;
          clearTimeout(p.timer);wsPendingCommands.delete(Number(msg.id));
          if(msg.ok===false)p.reject(new Error(msg.message||('Command failed: '+p.cmd)));else p.resolve(msg);
        }
      }catch(_){}
    };
    stateSocket.onerror=()=>{try{stateSocket.close()}catch(_){}};
    stateSocket.onclose=()=>{rejectPendingWsCommands('WebSocket disconnected');statusTransport='REST';stateSocket=null;if(Object.keys(status).length)applyStatus(status);startStatusFallback();scheduleStateSocketReconnect()};
  }catch(_){statusTransport='REST';startStatusFallback();scheduleStateSocketReconnect()}
}
function parseFrequency(s){
  let n=String(s||'').trim().replace(/\s+/g,'').replace(/,/g,'.');if(!n)return 0;
  const dots=(n.match(/\./g)||[]).length;let hz=0;
  if(dots>=2){const raw=n.replace(/\./g,'');if(!/^\d+$/.test(raw)||raw.length>8)return 0;hz=Number(raw.padEnd(8,'0'))}
  else if(dots===1){if(!/^\d+(?:\.\d+)?$/.test(n))return 0;hz=Math.trunc(Number(n)*1000000)}
  else{if(!/^\d+$/.test(n)||n.length>8)return 0;hz=Number(n.padEnd(8,'0'))}
  return Number.isFinite(hz)&&hz>0&&hz<=99999999?hz:0;
}
async function postJson(url,body={}){let r=await fetch(url,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});let t=await r.text();if(!r.ok)throw Error(t||('HTTP '+r.status));return t}
async function stepMemory(direction){try{await sendRigCommand('radio.step',{direction},'/api/radio/step')}catch(e){document.getElementById('radioMsg').textContent=e.message}}
async function scanMemory(direction){try{await sendRigCommand('radio.scan',{direction},'/api/radio/scan')}catch(e){document.getElementById('radioMsg').textContent=e.message}}
async function tuneRigOffset(deltaHz){if(!status.vfoContextActive)return;const hz=Math.max(1,Math.min(99999999,Number(status.frequencyHz||0)+Number(deltaHz)));try{wheelPendingHz=null;await sendRigCommand('radio.frequency',{frequencyHz:hz},'/api/radio/frequency');document.getElementById('radioMsg').textContent='Frequency '+fmtHz(hz)}catch(e){document.getElementById('radioMsg').textContent=e.message}}
function rigSmallStep(direction){if(status.vfoContextActive)tuneRigOffset(Number(direction)*1000);else stepMemory(direction)}
function rigLargeStep(direction){if(status.vfoContextActive)tuneRigOffset(Number(direction)*10000);else scanMemory(direction)}
function showDirectEntry(){if(!status.vfoContextActive)return;const o=document.getElementById('directOverlay'),i=document.getElementById('radioFreq');i.value='';document.getElementById('directMsg').textContent='Enter MHz with a decimal, or type display digits from the left (07074 = 7.074 MHz).';o.classList.add('active');setTimeout(()=>i.focus(),0)}
function hideDirectEntry(){document.getElementById('directOverlay').classList.remove('active');document.getElementById('radioFreq').value=''}
async function setFrequency(){try{let hz=parseFrequency(document.getElementById('radioFreq').value);if(!hz)throw Error('Invalid frequency');wheelPendingHz=null;await sendRigCommand('radio.frequency',{frequencyHz:hz},'/api/radio/frequency');hideDirectEntry();document.getElementById('radioMsg').textContent='Frequency '+fmtHz(hz)}catch(e){document.getElementById('directMsg').textContent=e.message}}
async function setMode(mode){if(!status.vfoContextActive)return;try{await sendRigCommand('radio.mode',{mode},'/api/radio/mode');document.getElementById('radioMsg').textContent='Mode '+mode}catch(e){document.getElementById('radioMsg').textContent=e.message}}
async function vfoButton(){try{await sendRigCommand('radio.vfo',{},'/api/radio/vfo')}catch(e){document.getElementById('radioMsg').textContent=e.message}}
async function toggleLink(){try{await postJson('/api/radio/link',{enabled:!status.g106Link});await loadStatus()}catch(e){alert(e.message)}}
async function syncRadio(){try{await postJson('/api/radio/sync');await loadStatus()}catch(e){alert(e.message)}}
async function setRadioProfileWeb(profile){try{await postJson('/api/radio/profile',{profile});await loadStatus()}catch(e){alert(e.message)}}
async function setBrightnessWeb(percent){try{await postJson('/api/config/brightness',{percent});await loadStatus()}catch(e){alert(e.message)}}
async function scanWifi(){const box=document.getElementById('wifiNetworks');box.innerHTML='SCANNING...';try{let r=await fetch('/api/wifi/scan',{cache:'no-store'});if(!r.ok)throw Error(await r.text());let nets=await r.json();box.innerHTML=nets.length?nets.map(n=>`<button type="button" onclick="chooseWifi(decodeURIComponent('${encodeURIComponent(n.ssid)}'))">${esc(n.ssid)} ${n.rssi} dBm${n.open?' OPEN':''}</button>`).join(''):'NO NETWORKS FOUND'}catch(e){box.textContent=e.message}}
function chooseWifi(ssid){document.getElementById('wifiSsid').value=ssid;document.getElementById('wifiPassword').focus()}
async function connectWifi(){let ssid=document.getElementById('wifiSsid').value.trim();let password=document.getElementById('wifiPassword').value;if(!ssid){alert('Enter or select an SSID');return}try{await postJson('/api/wifi/connect',{ssid,password});document.getElementById('wifiPassword').value='';await loadStatus()}catch(e){alert(e.message)}}
async function forgetWifi(){if(!confirm('Forget the saved Wi-Fi network?'))return;try{await postJson('/api/wifi/forget',{});document.getElementById('wifiSsid').value='';document.getElementById('wifiPassword').value='';await loadStatus()}catch(e){alert(e.message)}}
async function toggleWifiAp(){try{await postJson('/api/wifi/ap',{enabled:!status.wifiApRunning});await loadStatus()}catch(e){alert(e.message)}}
async function saveWifiHost(){let hostname=document.getElementById('wifiHost').value.trim();try{await postJson('/api/wifi/hostname',{hostname});await loadStatus()}catch(e){alert(e.message)}}
async function setScanDwellWeb(seconds){try{await postJson('/api/config/scan-dwell',{seconds});await loadStatus()}catch(e){alert(e.message)}}
function exportMemories(){window.location.href='/api/memories/export'}
async function importMemories(mode){
  const input=document.getElementById('memoryImportFile');
  const file=input.files&&input.files[0];
  if(!file){alert('Choose a memories.json file first');return}
  if(mode==='replace'&&!confirm('Replace the entire current memory database? A validated backup will be retained on the SD card.'))return;
  const form=new FormData();form.append('file',file,file.name);
  showWaiting(mode==='append'?'Appending memories...':'Replacing memory database...');
  try{
    const endpoint=mode==='append'?'/api/memories/import/append':'/api/memories/import/replace';
    const response=await fetch(endpoint,{method:'POST',body:form});
    const message=await response.text();
    if(!response.ok)throw Error(message||('HTTP '+response.status));
    input.value='';workingSignature='';
    await Promise.all([loadMemories(),loadStatus()]);
    alert(message);
  }catch(e){alert(e.message)}finally{hideWaiting()}
}
function updateRigAudio(){
  const v=document.getElementById('rigVolume');if(v&&!v.matches(':active'))v.value=String(status.volume??50);
  const vv=document.getElementById('rigVolumeValue');if(vv)vv.textContent=status.muted?'M':String(status.volume??50);
  const bar=document.getElementById('rigFrontEndBar');if(bar){const fe=String(status.rxFrontEnd||'NONE');bar.innerHTML=['ATT','NONE','PRE'].map(x=>`<button class="${fe===x?'active':''}" onclick='setRigFrontEnd(${JSON.stringify(x)})'>${x}</button>`).join('')}
}
function previewRigVolume(){const v=document.getElementById('rigVolume');document.getElementById('rigVolumeValue').textContent=v.value}
async function saveRigVolume(){try{const volume=Number(document.getElementById('rigVolume').value);await sendRigCommand('audio.set',{volume,muted:false,frontEnd:String(status.rxFrontEnd||'NONE')},'/api/config/audio')}catch(e){document.getElementById('radioMsg').textContent=e.message}}
async function setRigFrontEnd(frontEnd){try{await sendRigCommand('audio.set',{volume:Number(status.volume??50),muted:!!status.muted,frontEnd},'/api/config/audio')}catch(e){document.getElementById('radioMsg').textContent=e.message}}
function showAudioSettings(){hideG106Settings();const p=document.getElementById('audioPanel');if(!p)return;p.classList.add('active');updateAudioPanel()}
function hideAudioSettings(){document.getElementById('audioPanel').classList.remove('active')}
function updateAudioPanel(){
  const v=document.getElementById('audioVolume');if(!v)return;
  v.value=String(status.volume??50);document.getElementById('audioVolumeValue').textContent=String(status.volume??50);
  const m=document.getElementById('audioMuteBtn');m.textContent=status.muted?'MUTED':'MUTE';m.classList.toggle('active',!!status.muted);
  const fe=String(status.rxFrontEnd||'NONE');
  document.getElementById('frontEndBar').innerHTML=['ATT','NONE','PRE'].map(x=>`<button class="${fe===x?'active':''}" onclick='setFrontEndWeb(${JSON.stringify(x)})'>${x}</button>`).join('');
}
function previewAudioWeb(){document.getElementById('audioVolumeValue').textContent=document.getElementById('audioVolume').value}
async function saveAudioWeb(){try{await sendRigCommand('audio.set',{volume:Number(document.getElementById('audioVolume').value),muted:!!status.muted,frontEnd:String(status.rxFrontEnd||'NONE')},'/api/config/audio')}catch(e){alert(e.message)}}
async function toggleMuteWeb(){status.muted=!status.muted;await saveAudioWeb()}
async function setFrontEndWeb(frontEnd){status.rxFrontEnd=frontEnd;updateAudioPanel();await saveAudioWeb()}
function showG106Settings(){hideAudioSettings();document.getElementById('g106Panel').classList.add('active')}
function hideG106Settings(){document.getElementById('g106Panel').classList.remove('active')}
function applySharedWorkingState(){
  const serverTags=Array.isArray(status.activeTags)?status.activeTags:[];
  const serverLogic=status.filterLogic==='OR'?'OR':'AND';
  const serverFavorite=!!status.favoriteFilter;
  const sig=(status.workingSource||'')+'|'+serverLogic+'|'+serverTags.join(',')+'|'+String(serverFavorite)+'|'+String(status.workingCount??0)+'|'+String(!!status.workingOverflow);
  if(sig!==workingSignature){
    workingSignature=sig;
    selectedTags=[...serverTags];
    filterLogic=serverLogic;
    favoriteOnly=serverFavorite;
    if(expandedMemoryId!==null&&!workingItems.some(x=>String(x.kind||'memory')+':'+String(x.id??x.position)===expandedMemoryId))expandedMemoryId=null;
    renderTagCloud();
    loadWorkingList();
  }

  // SOURCE is also a live view of the same shared model. If the CYD changes
  // source while this page is open, refresh the source cards/statuses.
  const sourceSig=(status.workingSource||'')+'|'+String(status.workingCount??0);
  if(currentScreen==='sources' && sourceSig!==sourceScreenSignature){
    sourceScreenSignature=sourceSig;
    loadSources(false);
  }
}
async function setSharedFilter(tags,logic,favorite=favoriteOnly){
  try{
    await postJson('/api/memory/filter',{tags,logic,favorite});
    workingSignature='';
    await loadStatus();
  }catch(e){
    alert(e.message);
    workingSignature='';
    await loadStatus();
  }
}
const potaBands=['160M','80M','60M','40M','30M','20M','17M','15M','12M','10M'];
const potaModes=['SSB','CW','AM'];
const potaRegions=['US','CANADA','EUROPE','ASIA','OCEANIA','LATAM','AFRICA','OTHER'];
const sotaBands=potaBands;
const sotaModes=potaModes;
const sotaRegions=potaRegions;
let selectedPotaBands=[];
let selectedPotaModes=[];
let selectedPotaRegions=[];
let selectedSotaBands=[];
let selectedSotaModes=[];
let selectedSotaRegions=[];
async function loadSources(showWait=false){
  if(showWait)showWaiting('Loading source status...');
  try{
    let r=await fetch('/api/sources',{cache:'no-store'});
    if(!r.ok)throw Error(await r.text());
    sourceState=await r.json();
    sourceScreenSignature=(sourceState.activeSource||'')+'|'+String(
      sourceState.activeSource==='POTA'?sourceState.potaCount:
      sourceState.activeSource==='SOTA'?sourceState.sotaCount:(status.workingCount??0)
    );
    document.getElementById('sourceSdState').textContent=sourceState.activeSource==='SD MEMORIES'?'ACTIVE >':'LOAD >';
    let p=sourceState.activeSource==='POTA'?'ACTIVE >':(sourceState.potaCount>0&&!sourceState.potaOverflow?'CACHED >':'LIVE SPOTS >');
    document.getElementById('sourcePotaState').textContent=p;
    selectedPotaBands=csvSelections(sourceState.potaBands);
    selectedPotaModes=csvSelections(sourceState.potaModes);
    selectedPotaRegions=csvSelections(sourceState.potaRegions);
    renderPotaFilters();
    document.getElementById('potaRefresh').value=String(sourceState.potaRefreshMinutes??5);
    let age=sourceState.potaCacheValid?formatAge(sourceState.potaLastRefreshAgeSeconds):'';
    let next=(sourceState.potaRefreshMinutes>0&&sourceState.potaNextRefreshSeconds>0)?(' · next '+formatAge(sourceState.potaNextRefreshSeconds)):'';
    document.getElementById('potaStatus').textContent=(sourceState.potaStatus||'No POTA snapshot loaded')+(age?' · refreshed '+age+' ago':'')+next;
    document.getElementById('usePotaBtn').style.display=(sourceState.potaCount>0&&!sourceState.potaOverflow)?'inline-block':'none';
    document.getElementById('sourceSotaState').textContent=sourceState.activeSource==='SOTA'?'ACTIVE >':(sourceState.sotaCacheValid?'CACHED >':'LIVE SPOTS >');
    selectedSotaBands=csvSelections(sourceState.sotaBands);selectedSotaModes=csvSelections(sourceState.sotaModes);selectedSotaRegions=csvSelections(sourceState.sotaRegions);
    renderSotaFilters();document.getElementById('sotaRefresh').value=String(sourceState.sotaRefreshMinutes??5);
    let sage=sourceState.sotaCacheValid?formatAge(sourceState.sotaLastRefreshAgeSeconds):'';
    let snext=(sourceState.sotaRefreshMinutes>0&&sourceState.sotaNextRefreshSeconds>0)?(' · next '+formatAge(sourceState.sotaNextRefreshSeconds)):'';
    document.getElementById('sotaStatus').textContent=(sourceState.sotaStatus||'No SOTA snapshot loaded')+(sage?' · refreshed '+sage+' ago':'')+snext;
    document.getElementById('useSotaBtn').style.display=(sourceState.sotaCount>0&&!sourceState.sotaOverflow)?'inline-block':'none';
    const panel=sourcePanelIntent||(sourceState.activeSource==='POTA'?'pota':(sourceState.activeSource==='SOTA'?'sota':''));
    showSourcePanel(panel);
  }catch(e){document.getElementById('potaStatus').textContent=e.message}finally{if(showWait)hideWaiting()}
}
function showSourcePanel(kind){
  document.getElementById('potaPanel').classList.toggle('active',kind==='pota');
  document.getElementById('sotaPanel').classList.toggle('active',kind==='sota');
}
async function togglePotaPanel(){sourcePanelIntent='pota';showSourcePanel('pota');await loadSources(true);if(!sourceState.potaCacheValid)await refreshPota(false)}
async function selectSdSource(){showWaiting('Loading SD memories...');try{sourcePanelIntent='';await postJson('/api/source/sd');workingSignature='';await Promise.all([loadStatus(),loadSources(),loadWorkingList()]);showSourcePanel('');hideWaiting();showScreen('mem')}catch(e){hideWaiting();alert(e.message)}}
function csvSelections(value){let s=String(value||'ALL').toUpperCase();return s==='ALL'||!s?[]:s.split(',').map(x=>x.trim()).filter(Boolean)}
function filterButton(label,selected,kind){return `<button class="${selected.includes(label)?'selected':''}" onclick="togglePotaFilter('${kind}','${label}')">${label}</button>`}
function renderPotaFilters(){
  document.getElementById('potaBands').innerHTML=potaBands.map(x=>filterButton(x,selectedPotaBands,'band')).join('');
  document.getElementById('potaModes').innerHTML=potaModes.map(x=>filterButton(x,selectedPotaModes,'mode')).join('');
  document.getElementById('potaRegions').innerHTML=potaRegions.map(x=>filterButton(x,selectedPotaRegions,'region')).join('');
}
let potaFilterTimer=0;
function togglePotaFilter(kind,value){
  let target=kind==='band'?selectedPotaBands:(kind==='mode'?selectedPotaModes:selectedPotaRegions);
  let i=target.indexOf(value);if(i>=0)target.splice(i,1);else target.push(value);renderPotaFilters();
  clearTimeout(potaFilterTimer);potaFilterTimer=setTimeout(async()=>{await setPotaFilters();await loadSources();},120);
}

async function setPotaFilters(){await postJson('/api/source/pota/filters',{bands:selectedPotaBands,modes:selectedPotaModes,regions:selectedPotaRegions})}
function formatAge(sec){sec=Number(sec||0);if(sec<60)return sec+'s';let m=Math.floor(sec/60);return m<60?m+'m':Math.floor(m/60)+'h'}
async function setPotaRefresh(){let minutes=Number(document.getElementById('potaRefresh').value);await postJson('/api/source/pota/refresh',{minutes,refresh:false});await loadSources()}
async function refreshPota(showWait=true){if(showWait)showWaiting('Refreshing POTA snapshot...');try{document.getElementById('potaStatus').textContent='Fetching complete pota.app snapshot...';await setPotaFilters();let minutes=Number(document.getElementById('potaRefresh').value);let r=await fetch('/api/source/pota/refresh',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({minutes,refresh:true})});let t=await r.text();if(!r.ok)throw Error(t||('HTTP '+r.status));workingSignature='';await Promise.all([loadStatus(),loadSources(),loadWorkingList()])}catch(e){document.getElementById('potaStatus').textContent=e.message;await loadSources()}finally{if(showWait)hideWaiting()}}
async function useCachedPota(){if(Number(sourceState.potaCount||0)<=0){document.getElementById('potaStatus').textContent='0 spots match these filters — adjust the selections';return}showWaiting('Loading matching POTA spots...');try{await postJson('/api/source/pota/use');workingSignature='';await Promise.all([loadStatus(),loadSources(),loadWorkingList()]);showSourcePanel('pota');hideWaiting();showScreen('mem')}catch(e){hideWaiting();alert(e.message)}}
async function toggleSotaPanel(){sourcePanelIntent='sota';showSourcePanel('sota');await loadSources(true);if(!sourceState.sotaCacheValid)await refreshSota(false)}
function renderSotaFilters(){
  document.getElementById('sotaBands').innerHTML=sotaBands.map(x=>`<button class="${selectedSotaBands.includes(x)?'selected':''}" onclick="toggleSotaFilter('band','${x}')">${x}</button>`).join('');
  document.getElementById('sotaModes').innerHTML=sotaModes.map(x=>`<button class="${selectedSotaModes.includes(x)?'selected':''}" onclick="toggleSotaFilter('mode','${x}')">${x}</button>`).join('');
  document.getElementById('sotaRegions').innerHTML=sotaRegions.map(x=>`<button class="${selectedSotaRegions.includes(x)?'selected':''}" onclick="toggleSotaFilter('region','${x}')">${x}</button>`).join('');
}
let sotaFilterTimer=0;
function toggleSotaFilter(kind,value){let target=kind==='band'?selectedSotaBands:(kind==='mode'?selectedSotaModes:selectedSotaRegions);let i=target.indexOf(value);if(i>=0)target.splice(i,1);else target.push(value);renderSotaFilters();clearTimeout(sotaFilterTimer);sotaFilterTimer=setTimeout(async()=>{await setSotaFilters();await loadSources()},120)}
async function setSotaFilters(){await postJson('/api/source/sota/filters',{bands:selectedSotaBands,modes:selectedSotaModes,regions:selectedSotaRegions})}
async function setSotaRefresh(){let minutes=Number(document.getElementById('sotaRefresh').value);await postJson('/api/source/sota/refresh',{minutes,refresh:false});await loadSources()}
async function refreshSota(showWait=true){if(showWait)showWaiting('Refreshing SOTA snapshot...');try{await setSotaFilters();let minutes=Number(document.getElementById('sotaRefresh').value);let r=await fetch('/api/source/sota/refresh',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({minutes,refresh:true})});let t=await r.text();if(!r.ok)throw Error(t||('HTTP '+r.status));await loadSources()}catch(e){document.getElementById('sotaStatus').textContent=e.message;await loadSources()}finally{if(showWait)hideWaiting()}}
async function fetchSota(){await refreshSota(true)}
async function useCachedSota(){if(Number(sourceState.sotaCount||0)<=0){document.getElementById('sotaStatus').textContent='0 spots match these filters — adjust the selections';return}showWaiting('Loading matching SOTA spots...');try{await postJson('/api/source/sota/use');workingSignature='';await Promise.all([loadStatus(),loadSources(),loadWorkingList()]);hideWaiting();showScreen('mem')}catch(e){hideWaiting();alert(e.message)}}
function normalizeTags(s){return String(s||'').replace(/[,;]/g,' ').split(/\s+/).map(x=>x.trim()).filter(Boolean).map(x=>x.startsWith('#')?x.toUpperCase():('#'+x.toUpperCase()))}
function naturalTagSort(a,b){let A=a.replace(/^#/,'').toUpperCase(),B=b.replace(/^#/,'').toUpperCase();let ma=A.match(/^(\d+)/),mb=B.match(/^(\d+)/);if(ma&&mb){let d=Number(ma[1])-Number(mb[1]);if(d)return d}if(ma&&!mb)return -1;if(!ma&&mb)return 1;return A.localeCompare(B,undefined,{numeric:true,sensitivity:'base'})}
function allTags(){let s=new Set();memories.forEach(m=>normalizeTags(m.tags).forEach(t=>s.add(t)));return [...s].sort(naturalTagSort)}
function renderTagCloud(){
  const external=(status.workingSource||'SD MEMORIES')!=='SD MEMORIES';
  let tags=allTags(),chips=[];
  if(!external){
    chips.push(`<button class="${selectedTags.length?'':'selected'}" onclick="clearTags()">ALL TAGS</button>`);
    chips.push(`<button class="${favoriteOnly?'selected':''}" onclick="toggleFavoriteFilter()">FAV</button>`);
    chips.push(`<button class="selected" onclick="toggleLogic()">${filterLogic}</button>`);
    tags.forEach(t=>chips.push(`<button class="${selectedTags.includes(t)?'selected':''}" onclick='toggleTag(${JSON.stringify(t)})'>${esc(t)}</button>`));
  }
  document.getElementById('tagcloud').innerHTML=chips.length?chips.join(''):'<span class="note">This source has no memory filters.</span>';
}
function toggleTag(t){let next=selectedTags.includes(t)?selectedTags.filter(x=>x!==t):[...selectedTags,t];expandedMemoryId=null;setSharedFilter(next,filterLogic)}
function clearTags(){expandedMemoryId=null;setSharedFilter([],filterLogic)}
function toggleFavoriteFilter(){expandedMemoryId=null;setSharedFilter(selectedTags,filterLogic,!favoriteOnly)}
function toggleLogic(){expandedMemoryId=null;setSharedFilter(selectedTags,filterLogic==='AND'?'OR':'AND')}
function passes(m){if(favoriteOnly&&!m.favorite)return false;if(!selectedTags.length)return true;let own=normalizeTags(m.tags);return filterLogic==='AND'?selectedTags.every(t=>own.includes(t)):selectedTags.some(t=>own.includes(t))}
async function loadMemories(showWait=false){if(showWait)showWaiting('Refreshing memories...');try{let r=await fetch('/api/memories',{cache:'no-store'});if(!r.ok)throw Error(await r.text());memories=await r.json();renderTagCloud();await loadWorkingList()}finally{if(showWait)hideWaiting()}}
async function loadWorkingList(showWait=false){if(showWait)showWaiting('Loading list...');try{let r=await fetch('/api/working',{cache:'no-store'});if(!r.ok)throw Error(await r.text());workingItems=await r.json();if(expandedMemoryId!==null&&!workingItems.some(x=>memoryRowKey(x)===expandedMemoryId))expandedMemoryId=null;renderMemories()}catch(e){document.getElementById('memories').innerHTML='<div class="empty">Working list unavailable</div>'}finally{if(showWait)hideWaiting()}}
function memoryRowKey(m){return String(m.kind||'memory')+':'+String(m.id??m.position)}
function memoryDetailRow(label,value){return `<div class="memdetail-row"><b>${esc(label)}</b><div>${esc(value||'—')}</div></div>`}
function workingRow(m){
  const external=m.kind==='pota'||m.kind==='sota';
  const key=memoryRowKey(m),expanded=expandedMemoryId===key;
  const dbl=external?`workingRowDouble(event,${m.position})`:`memoryRowDouble(event,${m.id})`;
  const fav=(!external&&m.favorite)?'<span class="memfav">FAV</span>':'';
  let actions='';
  if(!external){actions=`<div class="memactions"><button class="${m.favorite?'active':''}" onclick="toggleMemoryFavorite(event,${m.id})">FAV</button><button onclick="editMemoryFromRow(event,${m.id})">EDIT</button></div>`}
  return `<div class="memrow ${expanded?'expanded':''}" onclick='memoryRowClick(event,${JSON.stringify(key)})' ondblclick="${dbl}"><div class="memsummary"><div class="memfreq">${fmtHz(m.frequencyHz)}</div><div class="memname">${esc(m.name||'(unnamed)')}</div>${fav}</div><div class="memdetail">${memoryDetailRow('MODE',m.mode)}${memoryDetailRow('TAGS',m.tags)}${memoryDetailRow('NOTES',m.notes)}${actions}<div class="memhint">DOUBLE-TAP TO LOAD IN MEM MODE</div></div></div>`
}
function memoryRowClick(event,key){if(event&&event.target&&event.target.closest('button'))return;clearTimeout(memoryClickTimer);memoryClickTimer=setTimeout(()=>{expandedMemoryId=expandedMemoryId===key?null:key;renderMemories()},260)}
function memoryRowDouble(event,id){event.preventDefault();clearTimeout(memoryClickTimer);tuneMemoryToRadio(id)}
function workingRowDouble(event,position){event.preventDefault();clearTimeout(memoryClickTimer);tuneWorking(position)}
function editMemoryFromRow(event,id){event.preventDefault();event.stopPropagation();openEditor(id)}
async function toggleMemoryFavorite(event,id){
  event.preventDefault();event.stopPropagation();
  const m=memories.find(x=>Number(x.id)===Number(id));if(!m)return;
  try{
    const body={id:m.id,frequencyHz:Number(m.frequencyHz),mode:m.mode,name:m.name||'',tags:m.tags||'',notes:m.notes||'',favorite:!m.favorite};
    const r=await fetch('/api/memory/save',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});const t=await r.text();if(!r.ok)throw Error(t);
    workingSignature='';await loadStatus();await loadMemories();
  }catch(e){alert(e.message)}
}
async function tuneMemoryToRadio(id){try{await postJson('/api/memory/tune',{id});showScreen('operate');workingSignature='';await loadStatus()}catch(e){alert(e.message)}}
function renderMemories(){
  const view=workingItems,source=status.workingSource||'SD MEMORIES',external=source!=='SD MEMORIES';
  document.getElementById('memories').innerHTML=view.length?view.map(workingRow).join(''):'<div class="empty">'+(external?'No entries in working list':'No matching memories')+'</div>';
  document.getElementById('memmsg').textContent=external?`${source}: ${view.length}`:`${view.length} / ${memories.length}`;
  renderTagCloud();
}
async function tuneWorking(position){try{await postJson('/api/working/tune',{position});showScreen('operate');workingSignature='';await loadStatus()}catch(e){alert(e.message)}}
function editorModeOptions(mode){return modes.map(x=>`<option ${x===mode?'selected':''}>${x}</option>`).join('')}
function openEditor(id){let m=memories.find(x=>x.id===id);if(!m)return;editorReturnScreen='mem';editing={...m};showEditor()}
function openRigInfoEditor(event){
  if(event)event.preventDefault();
  if(status.vfoContextActive){
    const hz=Number(status.frequencyHz||0);
    const existing=memories.find(x=>Number(x.frequencyHz)===hz);
    if(existing){showScreen('mem');editorReturnScreen='operate';editing={...existing};showEditor();return}
    newMemoryFromRadio();return;
  }
  if(status.workingSource==='SD MEMORIES'&&status.memoryActive)openActiveSdMemory();
}
async function openActiveSdMemory(){
  if(status.workingSource!=='SD MEMORIES'||status.vfoContextActive||!status.memoryActive)return;
  const pos=Number(status.workingPosition);
  if(!Number.isInteger(pos)||pos<0)return;
  let item=workingItems.find(x=>Number(x.position)===pos)||workingItems[pos];
  if(!item||!item.id)return;
  let m=memories.find(x=>Number(x.id)===Number(item.id));
  if(!m){await loadMemories();m=memories.find(x=>Number(x.id)===Number(item.id))}
  if(!m)return;
  showScreen('mem');editorReturnScreen='operate';editing={...m};showEditor();
}
function newMemory(){editorReturnScreen='mem';editing={id:0,frequencyHz:status.frequencyHz||0,mode:status.mode||'USB',name:'',tags:selectedTags.join(' '),notes:''};showEditor()}
function newMemoryFromRadio(){const hz=Number(status.frequencyHz||0);if(!hz){document.getElementById('radioMsg').textContent='No active radio frequency available';return}const mode=status.mode||'USB';showScreen('mem');editorReturnScreen='operate';editing={id:0,frequencyHz:hz,mode,name:'',tags:'',notes:''};showEditor()}
function showEditor(){document.getElementById('memBrowser').style.display='none';document.getElementById('memEditor').classList.add('active');document.getElementById('e-name').value=editing.name||'';document.getElementById('e-freq').value=editing.frequencyHz||0;document.getElementById('e-mode').innerHTML=editorModeOptions(editing.mode||'USB');document.getElementById('e-tags').value=editing.tags||'';document.getElementById('e-notes').value=editing.notes||'';document.getElementById('deleteBtn').style.display=editing.id?'inline-block':'none';document.getElementById('tuneBtn').style.display=editing.id?'inline-block':'none';setTimeout(()=>document.getElementById('e-name').focus(),0)}
function cancelEditor(showBrowser=true){const destination=editorReturnScreen;editing=null;document.getElementById('memEditor').classList.remove('active');document.getElementById('memBrowser').style.display='block';editorReturnScreen='mem';if(destination==='operate'&&showBrowser){showScreen('operate');return}if(showBrowser)renderMemories()}
async function saveEditing(){if(!editing)return;let body={id:editing.id,frequencyHz:Number(document.getElementById('e-freq').value),mode:document.getElementById('e-mode').value,name:document.getElementById('e-name').value,tags:document.getElementById('e-tags').value,notes:document.getElementById('e-notes').value,favorite:!!editing.favorite};let r=await fetch('/api/memory/save',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});let t=await r.text();if(!r.ok){alert(t);return}cancelEditor(false);await loadMemories()}
async function tuneEditing(){if(!editing||!editing.id)return;try{await postJson('/api/memory/tune',{id:editing.id});cancelEditor(false);showScreen('operate');workingSignature='';await loadStatus()}catch(e){alert(e.message)}}
async function deleteEditing(){if(!editing||!editing.id)return;if(!confirm('Delete this memory?'))return;let r=await fetch('/api/memory/delete',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({id:editing.id})});let t=await r.text();if(!r.ok){alert(t);return}cancelEditor(false);await loadMemories()}
async function reloadAll(){await Promise.all([loadStatus(),loadMemories()])}
document.getElementById('radioFreq').addEventListener('keydown',e=>{if(e.key==='Enter'){e.preventDefault();setFrequency()}else if(e.key==='Escape'){e.preventDefault();hideDirectEntry()}});
document.addEventListener('keydown',e=>{if(e.key==='Escape'&&document.getElementById('directOverlay').classList.contains('active'))hideDirectEntry()});
showScreen('operate');reloadAll();connectStateSocket();startStatusFallback();
</script></body></html>)HTML";

} // namespace

NbdWeb::NbdWeb(NbdUi& ui, G106Controller& g106) : ui_(ui), g106_(g106) {}

void NbdWeb::begin() {
  server_.on("/", HTTP_GET, [this]() { handleRoot(); });
  server_.on("/api/status", HTTP_GET, [this]() { handleStatus(); });
  server_.on("/api/memories", HTTP_GET, [this]() { handleMemories(); });
  server_.on("/api/working", HTTP_GET, [this]() { handleWorkingList(); });
  server_.on("/api/memory/save", HTTP_POST, [this]() { handleSaveMemory(); });
  server_.on("/api/memory/delete", HTTP_POST, [this]() { handleDeleteMemory(); });
  server_.on("/api/memories/export", HTTP_GET, [this]() { handleMemoryExport(); });
  server_.on("/api/memories/import/replace", HTTP_POST,
             [this]() { handleMemoryImport(false); },
             [this]() { handleMemoryUpload(); });
  server_.on("/api/memories/import/append", HTTP_POST,
             [this]() { handleMemoryImport(true); },
             [this]() { handleMemoryUpload(); });
  server_.on("/api/radio/frequency", HTTP_POST, [this]() { handleRadioFrequency(); });
  server_.on("/api/radio/mode", HTTP_POST, [this]() { handleRadioMode(); });
  server_.on("/api/radio/vfo", HTTP_POST, [this]() { handleRadioVfo(); });
  server_.on("/api/radio/link", HTTP_POST, [this]() { handleRadioLink(); });
  server_.on("/api/radio/sync", HTTP_POST, [this]() { handleRadioSync(); });
  server_.on("/api/radio/profile", HTTP_POST, [this]() { handleRadioProfile(); });
  server_.on("/api/memory/filter", HTTP_POST, [this]() { handleMemoryFilter(); });
  server_.on("/api/memory/tune", HTTP_POST, [this]() { handleTuneMemory(); });
  server_.on("/api/working/tune", HTTP_POST, [this]() { handleTuneWorking(); });
  server_.on("/api/radio/step", HTTP_POST, [this]() { handleRadioStep(); });
  server_.on("/api/radio/scan", HTTP_POST, [this]() { handleRadioScan(); });
  server_.on("/api/radio/scan/stop", HTTP_POST, [this]() { handleRadioScanStop(); });
  server_.on("/api/sources", HTTP_GET, [this]() { handleSources(); });
  server_.on("/api/source/sd", HTTP_POST, [this]() { handleSourceSd(); });
  server_.on("/api/source/pota/filters", HTTP_POST, [this]() { handleSourcePotaFilters(); });
  server_.on("/api/source/pota/fetch", HTTP_POST, [this]() { handleSourcePotaFetch(); });
  server_.on("/api/source/pota/use", HTTP_POST, [this]() { handleSourcePotaUse(); });
  server_.on("/api/source/pota/refresh", HTTP_POST, [this]() { handleSourcePotaRefresh(); });
  server_.on("/api/source/sota/filters", HTTP_POST, [this]() { handleSourceSotaFilters(); });
  server_.on("/api/source/sota/fetch", HTTP_POST, [this]() { handleSourceSotaFetch(); });
  server_.on("/api/source/sota/use", HTTP_POST, [this]() { handleSourceSotaUse(); });
  server_.on("/api/source/sota/refresh", HTTP_POST, [this]() { handleSourceSotaRefresh(); });
  server_.on("/api/config/theme", HTTP_POST, [this]() { handleConfigTheme(); });
  server_.on("/api/config/brightness", HTTP_POST, [this]() { handleConfigBrightness(); });
  server_.on("/api/config/audio", HTTP_POST, [this]() { handleConfigAudio(); });
  server_.on("/api/config/scan-dwell", HTTP_POST, [this]() { handleConfigScanDwell(); });
  server_.on("/api/wifi/scan", HTTP_GET, [this]() { handleWifiScan(); });
  server_.on("/api/wifi/connect", HTTP_POST, [this]() { handleWifiConnect(); });
  server_.on("/api/wifi/forget", HTTP_POST, [this]() { handleWifiForget(); });
  server_.on("/api/wifi/ap", HTTP_POST, [this]() { handleWifiAccessPoint(); });
  server_.on("/api/wifi/hostname", HTTP_POST, [this]() { handleWifiHostName(); });
  server_.onNotFound([this]() { handleNotFound(); });
  server_.begin();
  started_ = true;
#ifdef NBD_HEADLESS_S3
  startWebSocket();
#endif
  Serial.println("[web] HTTP server listening on port 80");
}

void NbdWeb::tick() {
  if (ui_.webServerEnabled() && !started_) {
    server_.begin();
    started_ = true;
#ifdef NBD_HEADLESS_S3
    startWebSocket();
#endif
    Serial.println("[web] HTTP server started on port 80");
  } else if (!ui_.webServerEnabled() && started_) {
#ifdef NBD_HEADLESS_S3
    stopWebSocket();
#endif
    server_.stop();
    started_ = false;
    Serial.println("[web] HTTP server stopped");
    return;
  }

  if (started_) {
    server_.handleClient();
#ifdef NBD_HEADLESS_S3
    if (wsStarted_) {
      ws_.loop();
      pushWebSocketStateIfChanged();
    }
#endif
  }
}

void NbdWeb::handleRoot() {
  // The web application is compiled into firmware. Never let a browser keep
  // serving an older UI after a firmware update.
  server_.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
  server_.sendHeader("Pragma", "no-cache");
  server_.sendHeader("Expires", "0");
  server_.send_P(200, "text/html; charset=utf-8", WEB_PAGE);
}

String NbdWeb::buildStatusJson() {
  const AppState& s = ui_.appState();
  JsonDocument doc;
  doc["frequencyHz"] = s.frequencyHz;
  doc["mode"] = modeLabel(s.mode);
  doc["vfo"] = s.activeVfo == 0 ? "VFO A" : "VFO B";
  doc["memoryActive"] = s.activeMemory >= 0;
  doc["g106Connected"] = g106_.connected();
  doc["radioModel"] = radioModelLabel(g106_.radioModel());
  doc["radioProfile"] = g106_.radioProfile() == RadioModel::UNKNOWN ? "AUTO" : radioModelLabel(g106_.radioProfile());
  doc["radioAddress"] = g106_.radioAddress();
  doc["g106Link"] = g106_.linkEnabled();
  doc["wifiConnected"] = WiFi.status() == WL_CONNECTED;
  doc["wifiStatus"] = ui_.wifiStatusText();
  doc["wifiDetail"] = ui_.wifiDetailText();
  doc["wifiFallbackReason"] = ui_.wifiFallbackReason();
  doc["ssid"] = WiFi.status() == WL_CONNECTED ? WiFi.SSID() : String();
  doc["ip"] = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String();

  doc["workingSource"] = ui_.workingSourceName();
  doc["filterLogic"] = ui_.tagFilterOr() ? "OR" : "AND";
  doc["favoriteFilter"] = ui_.favoriteFilter();
  JsonArray activeTags = doc["activeTags"].to<JsonArray>();
  for (const String& tag : ui_.activeTags()) {
    activeTags.add(String("#") + tag);
  }
  doc["workingCount"] = ui_.workingListCount();
  doc["workingOverflow"] = ui_.workingMemoryOverflow();
  doc["workingPosition"] = ui_.workingPosition();
  doc["scanActive"] = ui_.scanActive();
  doc["scanDirection"] = ui_.scanDirection();
  doc["vfoContextActive"] = ui_.vfoContextActive();
  doc["operateLine1"] = ui_.operateIdentityLine1();
  doc["operateLine2"] = ui_.operateIdentityLine2();
  doc["themeIndex"] = ui_.themeIndex();
  doc["themeName"] = ui_.themeName();
  doc["brightnessPercent"] = ui_.brightnessPercent();
  doc["volume"] = s.volume;
  doc["rxFrontEnd"] = rxFrontEndLabel(s.rxFrontEnd);
  doc["muted"] = s.muted;
  doc["wifiApRunning"] = ui_.accessPointRunning();
  doc["apSsid"] = ui_.accessPointSsid();
  doc["apIp"] = ui_.accessPointIp();
  doc["webServerEnabled"] = ui_.webServerEnabled();
  doc["scanDwellSeconds"] = ui_.scanDwellSeconds();
  doc["savedSsid"] = ui_.savedWifiSsid();
  doc["hostname"] = ui_.hostName();
  doc["mdnsAddress"] = ui_.mdnsAddress();

  String out;
  serializeJson(doc, out);
  return out;
}

void NbdWeb::handleStatus() {
  server_.send(200, "application/json", buildStatusJson());
}

#ifdef NBD_HEADLESS_S3
String NbdWeb::wrapWebSocketState(const String& stateJson, bool snapshot) {
  const uint32_t seq = ++wsStateSeq_;
  String out;
  out.reserve(stateJson.length() + 96);
  out = "{\"type\":\"state\",\"seq\":";
  out += String(seq);
  out += ",\"snapshot\":";
  out += snapshot ? "true" : "false";
  out += ",\"state\":";
  out += stateJson;
  out += '}';
  return out;
}

void NbdWeb::sendWebSocketHello(uint8_t client) {
  String hello = String("{\"type\":\"hello\",\"protocol\":\"mempuck-ws\",\"version\":2,\"firmware\":\"") +
                 NBD106_VERSION + "\",\"radio\":\"G106\"}";
  ws_.sendTXT(client, hello);
}

void NbdWeb::sendWebSocketState(uint8_t client) {
  String state = buildStatusJson();
  lastWsStateJson_ = state;
  String message = wrapWebSocketState(state, true);
  ws_.sendTXT(client, message);
}

void NbdWeb::sendWebSocketAck(uint8_t client, uint32_t id, const String& command) {
  JsonDocument response;
  response["type"] = "ack";
  response["id"] = id;
  response["cmd"] = command;
  response["ok"] = true;
  String out;
  serializeJson(response, out);
  ws_.sendTXT(client, out);
}

void NbdWeb::sendWebSocketError(uint8_t client, uint32_t id, const String& command, const String& message) {
  JsonDocument response;
  response["type"] = "ack";
  response["id"] = id;
  response["cmd"] = command;
  response["ok"] = false;
  response["message"] = message;
  String out;
  serializeJson(response, out);
  ws_.sendTXT(client, out);
}

void NbdWeb::handleWebSocketEvent(uint8_t client, WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      Serial.printf("[web] WS client %u connected\n", static_cast<unsigned>(client));
      sendWebSocketHello(client);
      sendWebSocketState(client);
      break;
    case WStype_TEXT: {
      String message;
      message.reserve(length);
      for (size_t i = 0; i < length; ++i) message += static_cast<char>(payload[i]);
      JsonDocument doc;
      if (deserializeJson(doc, message)) {
        sendWebSocketError(client, 0, "", "invalid json");
        break;
      }

      const uint32_t id = doc["id"] | 0U;
      const String command = String(doc["cmd"] | "");
      JsonObjectConst args = doc["args"].as<JsonObjectConst>();
      if (String(doc["type"] | "") != "cmd" || id == 0 || command.length() == 0) {
        sendWebSocketError(client, id, command, "type=cmd, id, and cmd are required");
        break;
      }

      if (command == "radio.frequency") {
        const uint32_t hz = args["frequencyHz"] | 0U;
        if (hz == 0 || hz > 99999999UL) {
          sendWebSocketError(client, id, command, "frequencyHz must be 1-99999999");
          break;
        }
        ui_.webSetFrequency(hz);
      } else if (command == "radio.mode") {
        G106Mode mode;
        if (!parseMode(args["mode"] | "", mode)) {
          sendWebSocketError(client, id, command, "unsupported mode");
          break;
        }
        ui_.webSetMode(mode);
      } else if (command == "radio.vfo") {
        ui_.webVfoButtonPressed();
      } else if (command == "radio.step") {
        const int direction = args["direction"] | 0;
        if (direction != -1 && direction != 1) {
          sendWebSocketError(client, id, command, "direction must be -1 or 1");
          break;
        }
        ui_.webStepWorkingMemory(direction);
      } else if (command == "radio.scan") {
        const int direction = args["direction"] | 0;
        if (direction != -1 && direction != 1) {
          sendWebSocketError(client, id, command, "direction must be -1 or 1");
          break;
        }
        ui_.webStartScan(direction);
      } else if (command == "scan.stop") {
        ui_.webStopScan();
      } else if (command == "audio.set") {
        const int volume = args["volume"] | 50;
        if (volume < 0 || volume > 100) {
          sendWebSocketError(client, id, command, "volume must be 0-100");
          break;
        }
        String frontEndText = String(args["frontEnd"] | "NONE");
        frontEndText.toUpperCase();
        RxFrontEnd frontEnd = RxFrontEnd::NONE;
        if (frontEndText == "ATT") frontEnd = RxFrontEnd::ATT;
        else if (frontEndText == "PRE") frontEnd = RxFrontEnd::PRE;
        else if (frontEndText != "NONE") {
          sendWebSocketError(client, id, command, "frontEnd must be ATT, NONE, or PRE");
          break;
        }
        ui_.webSetAudio(volume, args["muted"] | false, frontEnd);
      } else {
        sendWebSocketError(client, id, command, "unsupported command");
        break;
      }

      sendWebSocketAck(client, id, command);
      Serial.printf("[web] WS client %u cmd=%s id=%lu ack\n",
                    static_cast<unsigned>(client), command.c_str(), static_cast<unsigned long>(id));
      break;
    }
    case WStype_DISCONNECTED:
      Serial.printf("[web] WS client %u disconnected\n", static_cast<unsigned>(client));
      break;
    default:
      break;
  }
}

void NbdWeb::startWebSocket() {
  if (wsStarted_) return;
  ws_.begin();
  ws_.onEvent([this](uint8_t client, WStype_t type, uint8_t* payload, size_t length) {
    handleWebSocketEvent(client, type, payload, length);
  });
  ws_.enableHeartbeat(15000, 3000, 2);
  wsStarted_ = true;
  lastWsStateJson_ = "";
  lastWsStateCheckMs_ = 0;
  wsStateSeq_ = 0;
  Serial.println("[web] WebSocket state channel listening on port 81");
}

void NbdWeb::stopWebSocket() {
  if (!wsStarted_) return;
  ws_.close();
  wsStarted_ = false;
  lastWsStateJson_ = "";
  Serial.println("[web] WebSocket state channel stopped");
}

void NbdWeb::pushWebSocketStateIfChanged() {
  if (!wsStarted_ || ws_.connectedClients() <= 0) return;
  const uint32_t now = millis();
  if (static_cast<uint32_t>(now - lastWsStateCheckMs_) < 50U) return;
  lastWsStateCheckMs_ = now;

  String state = buildStatusJson();
  if (state == lastWsStateJson_) return;
  lastWsStateJson_ = state;
  String message = wrapWebSocketState(state, false);
  ws_.broadcastTXT(message);
}
#endif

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

void NbdWeb::handleWorkingList() {
  server_.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server_.send(200, "application/json", "");
  server_.sendContent("[");

  bool first = true;
  if (ui_.workingSourceIsPota()) {
    const auto& spots = ui_.workingPotaSpots();
    for (size_t i = 0; i < spots.size(); ++i) {
      const PotaSpot& p = spots[i];
      String item;
      item.reserve(320);
      if (!first) item += ',';
      first = false;
      item += "{\"kind\":\"pota\",\"position\":" + String(i);
      item += ",\"frequencyHz\":" + String(p.frequencyHz);
      item += ",\"mode\":\"" + String(modeLabel(p.mode)) + "\"";
      item += ",\"name\":\"" + jsonEscape((String(p.activator) + " @ " + p.reference).c_str()) + "\"";
      item += ",\"tags\":\"" + jsonEscape(p.tags) + "\"";
      item += ",\"notes\":\"" + jsonEscape(p.notes) + "\"}";
      server_.sendContent(item);
    }
  } else if (ui_.workingSourceIsSota()) {
    const auto& spots = ui_.workingSotaSpots();
    for (size_t i = 0; i < spots.size(); ++i) {
      const SotaSpot& p = spots[i];
      String item;
      item.reserve(320);
      if (!first) item += ',';
      first = false;
      item += "{\"kind\":\"sota\",\"position\":" + String(i);
      item += ",\"frequencyHz\":" + String(p.frequencyHz);
      item += ",\"mode\":\"" + String(modeLabel(p.mode)) + "\"";
      item += ",\"name\":\"" + jsonEscape((String(p.activator) + " @ " + p.reference).c_str()) + "\"";
      item += ",\"tags\":\"" + jsonEscape(p.tags) + "\"";
      item += ",\"notes\":\"" + jsonEscape(p.notes) + "\"}";
      server_.sendContent(item);
    }
  } else {
    const MemoryStore& store = ui_.memoryStore();
    const auto& indexes = ui_.workingMemoryIndexes();
    for (size_t pos = 0; pos < indexes.size(); ++pos) {
      const int dbIndex = indexes[pos];
      if (dbIndex < 0) continue;
      const Memory* mem = store.get(static_cast<size_t>(dbIndex));
      if (!mem) continue;

      String item;
      item.reserve(320);
      if (!first) item += ',';
      first = false;
      item += "{\"kind\":\"memory\",\"position\":" + String(pos);
      item += ",\"id\":" + String(mem->id);
      item += ",\"frequencyHz\":" + String(mem->frequencyHz);
      item += ",\"mode\":\"" + String(modeLabel(mem->mode)) + "\"";
      item += ",\"name\":\"" + jsonEscape(mem->name) + "\"";
      item += ",\"tags\":\"" + jsonEscape(mem->tags) + "\"";
      item += ",\"notes\":\"" + jsonEscape(mem->notes) + "\"";
      item += ",\"favorite\":" + String(mem->favorite ? "true" : "false") + "}";
      server_.sendContent(item);
    }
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
  else if (!strcmp(text, "CWR")) mode = G106Mode::CWR;
  else if (!strcmp(text, "NFM")) mode = G106Mode::NFM;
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

void NbdWeb::handleMemoryExport() {
  String json;
  if (!ui_.memoryStore().exportJson(json)) {
    server_.send(500, "text/plain", "Unable to serialize memory database");
    return;
  }
  server_.sendHeader("Content-Disposition", "attachment; filename=memories.json");
  server_.sendHeader("Cache-Control", "no-store");
  server_.send(200, "application/json", json);
}

void NbdWeb::handleMemoryUpload() {
  HTTPUpload& upload = server_.upload();
  if (upload.status == UPLOAD_FILE_START) {
    memoryUploadBuffer_ = "";
    memoryUploadTooLarge_ = false;
    if (upload.totalSize > 0 && upload.totalSize <= MAX_MEMORY_UPLOAD_BYTES) {
      memoryUploadBuffer_.reserve(upload.totalSize + 1);
    }
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (memoryUploadTooLarge_) return;
    if (memoryUploadBuffer_.length() + upload.currentSize > MAX_MEMORY_UPLOAD_BYTES) {
      memoryUploadTooLarge_ = true;
      memoryUploadBuffer_ = "";
      return;
    }
    memoryUploadBuffer_.concat(reinterpret_cast<const char*>(upload.buf), upload.currentSize);
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    memoryUploadTooLarge_ = true;
    memoryUploadBuffer_ = "";
  }
}

void NbdWeb::handleMemoryImport(bool appendMode) {
  if (memoryUploadTooLarge_) {
    memoryUploadTooLarge_ = false;
    memoryUploadBuffer_ = "";
    server_.send(413, "text/plain", "Upload failed or exceeds 256 KiB");
    return;
  }
  if (memoryUploadBuffer_.length() == 0) {
    server_.send(400, "text/plain", "No JSON file was uploaded");
    return;
  }

  size_t imported = 0;
  size_t skipped = 0;
  String error;
  const bool ok = ui_.memoryStore().importJson(memoryUploadBuffer_, appendMode,
                                                imported, skipped, error);
  memoryUploadBuffer_ = "";
  if (!ok) {
    server_.send(400, "text/plain", error.length() ? error : "Import failed");
    return;
  }

  ui_.webMemoryStoreChanged();
  String message;
  if (appendMode) {
    message = String("Append complete: ") + imported + " added, " + skipped + " skipped.";
  } else {
    message = String("Replacement complete: ") + imported + " memories loaded.";
  }
  Serial.printf("[web] memory import mode=%s imported=%u skipped=%u\n",
                appendMode ? "append" : "replace",
                static_cast<unsigned>(imported),
                static_cast<unsigned>(skipped));
  server_.send(200, "text/plain", message);
}

void NbdWeb::handleRadioFrequency() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }
  const uint32_t hz = doc["frequencyHz"] | 0U;
  if (hz == 0) {
    server_.send(400, "text/plain", "Frequency must be greater than zero");
    return;
  }
  ui_.webSetFrequency(hz);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleRadioMode() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }
  G106Mode mode;
  if (!parseMode(doc["mode"] | "", mode)) {
    server_.send(400, "text/plain", "Unsupported mode");
    return;
  }
  ui_.webSetMode(mode);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleRadioVfo() {
  ui_.webVfoButtonPressed();
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleRadioLink() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }
  const bool enabled = doc["enabled"] | false;
  ui_.webSetG106Link(enabled);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleRadioSync() {
  ui_.webSyncG106();
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleRadioProfile() {
  if (!server_.hasArg("plain")) { server_.send(400, "text/plain", "Missing JSON body"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) { server_.send(400, "text/plain", "Invalid JSON"); return; }
  String profile = String(doc["profile"] | "AUTO"); profile.toUpperCase();
  RadioModel model = RadioModel::UNKNOWN;
  if (profile == "G106") model = RadioModel::G106;
  else if (profile == "G90") model = RadioModel::G90;
  else if (profile != "AUTO") { server_.send(400, "text/plain", "Unsupported radio profile"); return; }
  ui_.setRadioProfile(model);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleMemoryFilter() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }

  std::vector<String> tags;
  JsonArrayConst array = doc["tags"].as<JsonArrayConst>();
  for (JsonVariantConst value : array) {
    const char* raw = value.as<const char*>();
    if (raw && *raw) tags.push_back(String(raw));
  }

  String logic = doc["logic"] | "AND";
  logic.toUpperCase();
  if (logic != "AND" && logic != "OR") {
    server_.send(400, "text/plain", "logic must be AND or OR");
    return;
  }
  const bool favoriteOnly = doc["favorite"] | false;

  ui_.webSetMemoryFilter(tags, logic == "OR", favoriteOnly);

  JsonDocument response;
  response["ok"] = true;
  response["logic"] = ui_.tagFilterOr() ? "OR" : "AND";
  response["favorite"] = ui_.favoriteFilter();
  JsonArray responseTags = response["tags"].to<JsonArray>();
  for (const String& tag : ui_.activeTags()) {
    responseTags.add(String("#") + tag);
  }
  response["workingCount"] = ui_.workingListCount();

  String out;
  serializeJson(response, out);
  server_.send(200, "application/json", out);
}

void NbdWeb::handleTuneMemory() {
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
  if (id == 0) {
    server_.send(400, "text/plain", "Missing memory id");
    return;
  }

  const int index = findMemoryById(id);
  if (index < 0) {
    server_.send(404, "text/plain", "Memory not found");
    return;
  }

  ui_.webTuneMemory(index);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleTuneWorking() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }

  const int position = doc["position"] | -1;
  if (position < 0 || position >= static_cast<int>(ui_.workingListCount())) {
    server_.send(400, "text/plain", "Working-list position out of range");
    return;
  }

  ui_.webTuneWorkingPosition(position);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleRadioStep() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }

  const int direction = doc["direction"] | 0;
  if (direction == 0) {
    server_.send(400, "text/plain", "direction must be -1 or 1");
    return;
  }

  ui_.webStepWorkingMemory(direction);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleRadioScan() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }

  const int direction = doc["direction"] | 0;
  if (direction == 0) {
    server_.send(400, "text/plain", "direction must be -1 or 1");
    return;
  }

  ui_.webStartScan(direction);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleRadioScanStop() {
  ui_.webStopScan();
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleSources() {
  JsonDocument doc;
  doc["activeSource"] = ui_.workingSourceName();
  doc["potaBandIndex"] = ui_.potaBandIndex();
  doc["potaModeIndex"] = ui_.potaModeIndex();
  doc["potaBands"] = ui_.potaBandsWeb();
  doc["potaModes"] = ui_.potaModesWeb();
  doc["potaRegions"] = ui_.potaRegionsWeb();
  doc["potaCount"] = ui_.potaSpotCount();
  doc["potaOverflow"] = ui_.potaOverflow();
  doc["potaStatus"] = ui_.potaStatus();
  doc["potaCacheValid"] = ui_.potaCacheValid();
  doc["potaCachedCount"] = ui_.potaCachedCount();
  doc["potaCacheOverflow"] = ui_.potaCacheOverflow();
  doc["potaRefreshMinutes"] = ui_.potaRefreshMinutes();
  doc["potaLastRefreshAgeSeconds"] = ui_.potaLastRefreshAgeSeconds();
  doc["potaNextRefreshSeconds"] = ui_.potaNextRefreshSeconds();
  doc["sotaBands"] = ui_.sotaBandsWeb();
  doc["sotaModes"] = ui_.sotaModesWeb();
  doc["sotaRegions"] = ui_.sotaRegionsWeb();
  doc["sotaCount"] = ui_.sotaSpotCount();
  doc["sotaOverflow"] = ui_.sotaOverflow();
  doc["sotaStatus"] = ui_.sotaStatus();
  doc["sotaCacheValid"] = ui_.sotaCacheValid();
  doc["sotaCachedCount"] = ui_.sotaCachedCount();
  doc["sotaCacheOverflow"] = ui_.sotaCacheOverflow();
  doc["sotaRefreshMinutes"] = ui_.sotaRefreshMinutes();
  doc["sotaLastRefreshAgeSeconds"] = ui_.sotaLastRefreshAgeSeconds();
  doc["sotaNextRefreshSeconds"] = ui_.sotaNextRefreshSeconds();

  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void NbdWeb::handleSourceSd() {
  ui_.webSelectSdSource();
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleSourcePotaFilters() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }

  auto joinSelections = [](JsonVariantConst value) {
    String out;
    if (!value.is<JsonArrayConst>()) return String("ALL");
    for (const JsonVariantConst item : value.as<JsonArrayConst>()) {
      String token = item.as<String>(); token.trim(); token.toUpperCase();
      if (!token.length()) continue;
      if (out.length()) out += ',';
      out += token;
    }
    return out.length() ? out : String("ALL");
  };

  const String bands = joinSelections(doc["bands"]);
  const String modes = joinSelections(doc["modes"]);
  const String regions = joinSelections(doc["regions"]);
  ui_.webSetPotaFilters(bands, modes, regions);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleSourcePotaFetch() {
  if (!ui_.webFetchPota()) {
    server_.send(502, "text/plain", ui_.potaStatus());
    return;
  }
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleSourcePotaUse() {
  if (!ui_.webUseCachedPota()) {
    server_.send(409, "text/plain", "No usable cached POTA list");
    return;
  }
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleSourcePotaRefresh() {
  bool doRefresh = true;
  if (server_.hasArg("plain") && server_.arg("plain").length()) {
    JsonDocument doc;
    if (deserializeJson(doc, server_.arg("plain"))) {
      server_.send(400, "text/plain", "Invalid JSON");
      return;
    }
    if (doc["minutes"].is<int>()) ui_.webSetPotaRefreshMinutes(doc["minutes"].as<int>());
    doRefresh = doc["refresh"] | true;
  }
  if (doRefresh && !ui_.webRefreshPota()) {
    server_.send(502, "text/plain", ui_.potaStatus());
    return;
  }
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleSourceSotaFilters() {
  if (!server_.hasArg("plain")) { server_.send(400,"text/plain","Missing JSON body"); return; }
  JsonDocument doc; if (deserializeJson(doc, server_.arg("plain"))) { server_.send(400,"text/plain","Invalid JSON"); return; }
  auto joinSelections=[](JsonVariantConst value){String out;if(!value.is<JsonArrayConst>())return String("ALL");for(const JsonVariantConst item:value.as<JsonArrayConst>()){String token=item.as<String>();token.trim();token.toUpperCase();if(!token.length())continue;if(out.length())out+=',';out+=token;}return out.length()?out:String("ALL");};
  ui_.webSetSotaFilters(joinSelections(doc["bands"]),joinSelections(doc["modes"]),joinSelections(doc["regions"]));
  server_.send(200,"application/json","{\"ok\":true}");
}
void NbdWeb::handleSourceSotaFetch() { if(!ui_.webFetchSota()){server_.send(502,"text/plain",ui_.sotaStatus());return;}server_.send(200,"application/json","{\"ok\":true}"); }
void NbdWeb::handleSourceSotaUse() { if(!ui_.webUseCachedSota()){server_.send(409,"text/plain","No usable cached SOTA list");return;}server_.send(200,"application/json","{\"ok\":true}"); }
void NbdWeb::handleSourceSotaRefresh() {
  bool doRefresh=true;
  if(server_.hasArg("plain")&&server_.arg("plain").length()){JsonDocument doc;if(deserializeJson(doc,server_.arg("plain"))){server_.send(400,"text/plain","Invalid JSON");return;}if(doc["minutes"].is<int>())ui_.webSetSotaRefreshMinutes(doc["minutes"].as<int>());doRefresh=doc["refresh"]|true;}
  if(doRefresh&&!ui_.webRefreshSota()){server_.send(502,"text/plain",ui_.sotaStatus());return;}
  server_.send(200,"application/json","{\"ok\":true}");
}

void NbdWeb::handleConfigTheme() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }

  const int index = doc["index"] | -1;
  if (index < 0 || index > 5) {
    server_.send(400, "text/plain", "Invalid theme");
    return;
  }

  ui_.webSetThemeIndex(static_cast<uint8_t>(index));
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleConfigBrightness() {
  if (!server_.hasArg("plain")) { server_.send(400, "text/plain", "Missing JSON body"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) { server_.send(400, "text/plain", "Invalid JSON"); return; }
  const int percent = doc["percent"] | -1;
  if (percent < 10 || percent > 100) { server_.send(400, "text/plain", "Brightness must be 10-100"); return; }
  ui_.webSetBrightness(static_cast<uint8_t>(percent));
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleConfigAudio() {
  if (!server_.hasArg("plain")) { server_.send(400, "text/plain", "Missing JSON body"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) { server_.send(400, "text/plain", "Invalid JSON"); return; }
  String frontEndText = doc["frontEnd"] | "NONE";
  frontEndText.toUpperCase();
  RxFrontEnd frontEnd = RxFrontEnd::NONE;
  if (frontEndText == "ATT") frontEnd = RxFrontEnd::ATT;
  else if (frontEndText == "PRE") frontEnd = RxFrontEnd::PRE;
  else if (frontEndText != "NONE") { server_.send(400, "text/plain", "Front end must be ATT, NONE, or PRE"); return; }
  ui_.webSetAudio(doc["volume"] | 50, doc["muted"] | false, frontEnd);
  server_.send(200, "application/json", "{\"ok\":true}");
}




void NbdWeb::handleConfigScanDwell() {
  if (!server_.hasArg("plain")) { server_.send(400, "text/plain", "Missing JSON body"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) { server_.send(400, "text/plain", "Invalid JSON"); return; }
  const float seconds = doc["seconds"] | 0.0f;
  const int milliseconds = static_cast<int>(seconds * 1000.0f + 0.5f);
  if (milliseconds != 250 && milliseconds != 500 && milliseconds != 1000 &&
      milliseconds != 2000 && milliseconds != 5000 && milliseconds != 10000) {
    server_.send(400, "text/plain", "Scan dwell must be 0.25, 0.5, 1, 2, 5, or 10 seconds");
    return;
  }
  ui_.webSetScanDwellSeconds(static_cast<float>(milliseconds) / 1000.0f);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleWifiScan() {
  WiFi.mode(ui_.accessPointRunning() ? WIFI_AP_STA : WIFI_STA);
  const int count = WiFi.scanNetworks(false, true);
  JsonDocument doc;
  JsonArray networks = doc.to<JsonArray>();
  for (int i = 0; i < count; ++i) {
    const String ssid = WiFi.SSID(i);
    if (!ssid.length()) continue;
    JsonObject item = networks.add<JsonObject>();
    item["ssid"] = ssid;
    item["rssi"] = WiFi.RSSI(i);
    item["open"] = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
  }
  WiFi.scanDelete();
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void NbdWeb::handleWifiConnect() {
  if (!server_.hasArg("plain")) { server_.send(400, "text/plain", "Missing JSON body"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) { server_.send(400, "text/plain", "Invalid JSON"); return; }
  const String ssid = doc["ssid"] | "";
  const String password = doc["password"] | "";
  if (!ui_.webSetWiFiCredentials(ssid, password)) {
    server_.send(400, "text/plain", "SSID must be 1-32 characters");
    return;
  }
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleWifiForget() {
  ui_.webForgetWiFi();
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleWifiAccessPoint() {
  if (!server_.hasArg("plain")) { server_.send(400, "text/plain", "Missing JSON body"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) { server_.send(400, "text/plain", "Invalid JSON"); return; }
  ui_.webSetAccessPoint(doc["enabled"] | false);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleWifiHostName() {
  if (!server_.hasArg("plain")) { server_.send(400, "text/plain", "Missing JSON body"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) { server_.send(400, "text/plain", "Invalid JSON"); return; }
  String error;
  if (!ui_.webSetHostName(doc["hostname"] | "", error)) {
    server_.send(400, "text/plain", error);
    return;
  }
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleNotFound() {
  server_.send(404, "text/plain", "MemPuck: not found");
}

} // namespace nbd
