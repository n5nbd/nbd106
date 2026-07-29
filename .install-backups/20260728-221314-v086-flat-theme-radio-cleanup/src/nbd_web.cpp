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
<title>NBD106</title>
<style>
:root{--bg:#000;--panel:#111;--ink:#fff;--dim:#bbb;--line:#fff;--soft:#444;--danger:#e53935;--accent:#fff;--accent-dim:#bbb;--selection:#777;--inverse:#000}
*{box-sizing:border-box} body{margin:0;background:var(--bg);color:var(--ink);font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;transition:background .12s,color .12s}
.wrap{max-width:1080px;margin:auto;padding:8px}.box{background:var(--panel);border:2px solid var(--line);border-radius:5px;padding:10px;margin-bottom:8px}
.head{display:flex;align-items:center;gap:8px}.brand{font-weight:850;letter-spacing:.06em;font-size:1.15rem}.header-source{font-weight:850;letter-spacing:.06em;font-size:1.15rem;text-align:right;white-space:nowrap}.sub{color:var(--dim);font-size:.78rem}.spacer{flex:1}
.nav{display:flex;gap:6px;flex-wrap:wrap;margin-top:8px}.nav button{flex:1;min-width:72px}
button,input,select,textarea{font:inherit;border:2px solid var(--line);background:var(--panel);color:var(--ink);border-radius:4px;padding:9px}
button{font-weight:760;min-height:42px;cursor:pointer}button.active,button.primary{background:var(--selection);color:var(--inverse);border-color:var(--accent)}.danger{border-color:var(--danger)!important;color:var(--danger)!important}
.screen{display:none}.screen.active{display:block}.status-shell{padding:7px}.status{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:7px}.status .box{margin:0;border-width:1px;padding:7px}.big{font-size:1.18rem;font-weight:850;margin-top:3px;white-space:nowrap}
.section-title{font-weight:850;letter-spacing:.05em;margin-bottom:7px}.toolbar{display:flex;gap:6px;flex-wrap:wrap;align-items:center}.msg{font-size:.78rem;color:var(--dim);margin-left:auto}
.list{margin-top:8px;max-height:68vh;overflow:auto}.memrow{display:grid;grid-template-columns:1.05fr .8fr .55fr;gap:8px;align-items:center;border:2px solid var(--line);background:var(--panel);border-radius:5px;padding:9px;margin-bottom:7px;cursor:pointer}
.memname{font-weight:800}.memfreq{font-family:ui-monospace,SFMono-Regular,Consolas,monospace;font-weight:800}.memmode{text-align:right;font-weight:750}.memtags{grid-column:1/-1;color:var(--dim);font-size:.76rem;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.tags-head{display:flex;align-items:center;gap:6px;margin-bottom:7px}.tags-head .section-title{margin:0}.tagcloud{display:flex;flex-wrap:wrap;gap:6px}.tagcloud button{min-height:36px;padding:6px 9px}.tagcloud button.selected{background:var(--selection);color:var(--inverse);border-color:var(--accent)}
.editor{display:none}.editor.active{display:block}.editor-grid{display:grid;grid-template-columns:1fr 1fr .65fr;gap:7px}.field{margin-bottom:7px}.field label{display:block;font-size:.7rem;color:var(--dim);font-weight:800;margin:0 0 2px 2px}.field input,.field select,.field textarea{width:100%}.field textarea{min-height:82px;resize:vertical}.actions{display:flex;gap:7px;justify-content:flex-end;flex-wrap:wrap}.actions button{min-width:92px}
.settings-row,.source-row{display:flex;align-items:center;gap:8px;border-top:1px solid var(--soft);padding:11px 2px}.settings-row:first-of-type,.source-row:first-of-type{border-top:0}.settings-row b,.source-row b{flex:1}.value{color:var(--dim);text-align:right}
.note{color:var(--dim);font-size:.82rem;line-height:1.35}.empty{text-align:center;color:var(--dim);padding:26px}
.freq-control{display:grid;grid-template-columns:1fr auto;gap:7px;align-items:end}.freq-control input{width:100%;font-family:ui-monospace,SFMono-Regular,Consolas,monospace;font-size:1.35rem;font-weight:850}.freq-control input,.freq-control>button{height:50px;min-height:50px}.freq-control>button{align-self:end}
.freq-wheels{display:flex;align-items:center;justify-content:center;gap:4px;margin-top:8px;overflow-x:auto;padding:3px 0 5px}.freq-wheel{display:grid;grid-template-rows:30px 44px 30px;min-width:48px;border:2px solid var(--line);border-radius:5px;background:var(--panel);user-select:none}.freq-wheel button{border:0;border-radius:0;min-height:30px;height:30px;padding:0;font-size:1rem}.freq-wheel .wheel-digit{display:flex;align-items:center;justify-content:center;font-family:ui-monospace,SFMono-Regular,Consolas,monospace;font-size:1.65rem;font-weight:900;border-top:1px solid var(--soft);border-bottom:1px solid var(--soft)}.wheel-sep{font-family:ui-monospace,SFMono-Regular,Consolas,monospace;font-size:1.7rem;font-weight:900;align-self:center}.freq-wheel.pending{box-shadow:0 0 0 2px var(--accent) inset}
.modebar{display:grid;grid-template-columns:repeat(6,1fr);gap:5px}.modebar button{padding:7px 3px;min-width:0}.operate-buttons{display:grid;grid-template-columns:1fr 1fr;gap:7px;margin-top:8px}
.g106-panel{display:none}.g106-panel.active{display:block}
.wait-overlay{display:none;position:fixed;inset:0;background:rgba(255,255,255,.72);z-index:9999;align-items:center;justify-content:center;padding:18px}
.wait-overlay.active{display:flex}.wait-box{min-width:230px;max-width:90vw;background:var(--panel);border:3px solid var(--line);border-radius:6px;padding:18px;text-align:center;box-shadow:6px 6px 0 var(--line)}
.wait-title{font-weight:900;letter-spacing:.07em;font-size:1.05rem}.wait-detail{margin-top:8px;color:var(--dim);font-size:.86rem}
@media(max-width:700px){.wrap{padding:6px}.status{grid-template-columns:1fr 1fr}.memrow{grid-template-columns:1fr .65fr}.memmode{grid-column:2}.memtags{grid-column:1/-1}.editor-grid{grid-template-columns:1fr}.list{max-height:none}.actions button{flex:1}.nav button{min-width:0}.big{font-size:1.05rem}.modebar{grid-template-columns:repeat(3,1fr)}.freq-wheel{min-width:42px}}
</style>
</head>
<body><div class="wrap">
<div class="box">
  <div class="head"><div><div class="brand">NBD106</div><div class="sub">G106 Radio Controller</div></div><div class="spacer"></div><div><div class="header-source" id="headerSource">SD CARD</div><div class="sub" id="net" style="text-align:right"></div></div></div>
  <div class="nav">
    <button id="nav-operate" onclick="showScreen('operate')">RADIO</button>
    <button id="nav-mem" onclick="showScreen('mem')">LIST</button>
    <button id="nav-sources" onclick="showScreen('sources')">SOURCE</button>
    <button id="nav-settings" onclick="showScreen('settings')">CONFIG</button>
  </div>
</div>

<div id="operate" class="screen">
  <div class="box status-shell"><div class="status" id="status"></div></div>
  <div class="box">
    <div class="head"><div class="section-title" style="margin:0">OPERATE</div><div class="spacer"></div><div class="big" id="workingPos">0/0</div></div>
    <div class="freq-wheels" id="freqWheels" aria-label="Frequency tuning wheels"></div>
    <div class="freq-control" style="margin-top:8px"><div class="field" style="margin:0"><label>DIRECT FREQUENCY</label><input id="radioFreq" inputmode="decimal" autocomplete="off"></div><button class="primary" onclick="setFrequency()">SET</button></div>
    <div class="modebar" id="modebar" style="margin-top:8px"></div>
    <div class="box" style="margin:8px 0 0 0;padding:9px">
      <div class="memname" id="operateLine1">VFO A</div>
      <div class="sub" id="operateLine2" style="margin-top:3px">Working frequency</div>
    </div>
    <div class="operate-buttons" style="grid-template-columns:1fr 1fr 1.35fr 1fr 1fr"><button id="scanPrevBtn" onclick="scanMemory(-1)">&lt;&lt;</button><button onclick="stepMemory(-1)">&lt;</button><button id="vfoBtn" onclick="vfoButton()">VFO A</button><button onclick="stepMemory(1)">&gt;</button><button id="scanNextBtn" onclick="scanMemory(1)">&gt;&gt;</button></div>
    <div class="note" id="radioMsg" style="margin-top:8px"></div>
  </div>
</div>

<div id="mem" class="screen">
  <div id="memBrowser">
    <div class="box">
      <div class="tags-head"><div class="section-title">LIST</div><div class="spacer"></div><button id="logicBtn" onclick="toggleLogic()">AND</button></div>
      <div class="tagcloud" id="tagcloud"></div>
      <div class="toolbar" style="margin-top:8px"><button onclick="clearTags()">CLEAR</button><button class="primary" onclick="newMemory()">NEW</button><button onclick="loadMemories(true)">REFRESH</button><span class="msg" id="memmsg"></span></div>
    </div>
    <div class="list" id="memories"></div>
  </div>

  <div id="memEditor" class="editor">
    <div class="box">
      <div class="head"><button onclick="cancelEditor()">BACK</button><div class="section-title" style="margin:0">MEMORY EDITOR</div><div class="spacer"></div></div>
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
    <div class="head"><button onclick="togglePotaPanel(false)">BACK</button><div class="section-title" style="margin:0">POTA</div><div class="spacer"></div></div>
    <div class="editor-grid" style="margin-top:8px">
      <div class="field"><label>BAND</label><select id="potaBand"></select></div>
      <div class="field"><label>MODE</label><select id="potaMode"></select></div>
    </div>
    <div class="toolbar"><button class="primary" onclick="fetchPota()">FETCH ACTIVE SPOTS</button><button id="usePotaBtn" onclick="useCachedPota()">USE CACHED LIST</button></div>
    <div class="note" id="potaStatus" style="margin-top:8px">No POTA list loaded</div>
  </div>
  <div id="sotaPanel" class="g106-panel box">
    <div class="head"><button onclick="toggleSotaPanel(false)">BACK</button><div class="section-title" style="margin:0">SOTA</div><div class="spacer"></div></div>
    <div class="editor-grid" style="margin-top:8px">
      <div class="field"><label>BAND</label><select id="sotaBand"></select></div>
      <div class="field"><label>MODE</label><select id="sotaMode"></select></div>
    </div>
    <div class="toolbar"><button class="primary" onclick="fetchSota()">FETCH ACTIVE SPOTS</button><button id="useSotaBtn" onclick="useCachedSota()">USE CACHED LIST</button></div>
    <div class="note" id="sotaStatus" style="margin-top:8px">No SOTA list loaded</div>
  </div>
</div>

<div id="settings" class="screen">
  <div class="box"><div class="section-title">CONFIGURATION</div>
    <div class="settings-row"><b>Theme</b><select id="themeSelect" onchange="setTheme(Number(this.value))"><option value="0">NBD Amber</option><option value="1">Dark</option><option value="2">Light</option><option value="3">Red</option><option value="4">Blue</option><option value="5">Green</option></select></div>
    <div class="settings-row"><b>Brightness</b><select id="brightnessSelect" onchange="setBrightnessWeb(Number(this.value))"><option>10</option><option>20</option><option>30</option><option>40</option><option>50</option><option>60</option><option>70</option><option>80</option><option>90</option><option>100</option></select></div>
    <div class="settings-row"><b>Wi-Fi</b><span class="value" id="wifiSetting">...</span></div>
    <div class="settings-row"><b>Scan Dwell Time</b><select id="scanDwellSelect" onchange="setScanDwellWeb(Number(this.value))"><option value="1">1 sec</option><option value="2">2 sec</option><option value="5">5 sec</option><option value="10">10 sec</option></select></div>
    <div class="settings-row"><b>AF / RX Front End</b><button type="button" id="audioOpenBtn" onclick="showAudioSettings()">AF 50 / NONE</button></div>
    <div class="settings-row" onclick="showG106Settings()" style="cursor:pointer"><b>G106 Connection</b><span class="value" id="g106Setting">P3 / 19200 &gt;</span></div>
    <div class="settings-row"><b>Touch Calibration</b><span class="value">CYD ONLY</span></div>
    <div class="settings-row" onclick="showScreen('about')" style="cursor:pointer"><b>About</b><span class="value">&gt;</span></div>
  </div>

  <div id="audioPanel" class="g106-panel box">
    <div class="head"><button onclick="hideAudioSettings()">BACK</button><div class="section-title" style="margin:0">AUDIO / RX FRONT END</div><div class="spacer"></div></div>
    <div class="settings-row"><b>AF Gain</b><input id="audioVolume" type="range" min="0" max="100" step="1" oninput="previewAudioWeb()" onchange="saveAudioWeb()"><span class="value" id="audioVolumeValue"></span></div>
    <div class="settings-row"><b>Mute</b><button id="audioMuteBtn" onclick="toggleMuteWeb()">MUTE</button></div>
    <div class="settings-row"><b>RX Front End</b><div class="modebar" id="frontEndBar" style="width:min(430px,100%);grid-template-columns:repeat(3,1fr)"></div></div>
  </div>

  <div id="g106Panel" class="g106-panel box">
    <div class="head"><button onclick="hideG106Settings()">BACK</button><div class="section-title" style="margin:0">G106 CONNECTION</div><div class="spacer"></div></div>
    <div class="settings-row"><b>CAT link</b><button id="linkBtn" onclick="toggleLink()">LINK OFF</button></div>
    <div class="settings-row"><b>Radio status</b><span class="value" id="g106Status">OFFLINE</span></div>
    <div class="toolbar" style="margin-top:8px"><button onclick="syncRadio()">SYNC NOW</button></div>
    <div class="note">The browser and CYD share the same CAT link state.</div>
  </div>
</div>

<div id="about" class="screen">
  <div class="box"><div class="head"><button onclick="showScreen('settings')">BACK</button><div class="section-title" style="margin:0">ABOUT</div></div>
    <div style="margin-top:14px;font-weight:850;font-size:1.25rem">NBD106</div>
    <div class="note" style="margin-top:6px">G106 Radio Controller</div>
    <div class="note" style="margin-top:18px">Mark Zimmerman, N5NBD</div>
    <div class="note">Firmware )HTML" NBD106_VERSION R"HTML(</div>
  </div>
</div>
</div>
<div id="waitOverlay" class="wait-overlay" aria-live="polite" aria-busy="true">
  <div class="wait-box"><div class="wait-title">PLEASE WAIT</div><div class="wait-detail" id="waitDetail">Loading...</div></div>
</div>
<script>
let memories=[], workingItems=[], sourceState={}, status={}, selectedTags=[], filterLogic='AND', editing=null, freqEditing=false, workingSignature='',sourceScreenSignature='',currentScreen='operate',wheelPendingHz=null,wheelSendTimer=null,memoryClickTimer=null;
const modes=['LSB','USB','LSB-D','USB-D','AM','CW'];
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const fmtHz=h=>{h=Number(h)||0;let s=String(h).padStart(8,'0');return s.slice(0,-6)+'.'+s.slice(-6,-3)+'.'+s.slice(-3)};
const sourceLabel=s=>s==='SD MEMORIES'?'SD CARD':(s||'SD CARD');
const wheelSteps=[10000000,1000000,100000,10000,1000,100,10,1];
function frequencyDigits(hz){return String(Math.max(0,Math.min(99999999,Number(hz)||0))).padStart(8,'0')}
function renderFrequencyWheels(){
  const host=document.getElementById('freqWheels');if(!host)return;
  const digits=frequencyDigits(wheelPendingHz??status.frequencyHz??0);
  let html='';
  wheelSteps.forEach((step,i)=>{
    html+=`<div class="freq-wheel ${wheelPendingHz!==null?'pending':''}" onwheel="frequencyWheelScroll(event,${step})"><button aria-label="Increase ${step} Hz" onclick="tuneFrequencyWheel(${step},1)">&#9650;</button><div class="wheel-digit">${digits[i]}</div><button aria-label="Decrease ${step} Hz" onclick="tuneFrequencyWheel(${step},-1)">&#9660;</button></div>`;
    if(i===1||i===4)html+='<div class="wheel-sep">.</div>';
  });
  host.innerHTML=html;
}
function frequencyWheelScroll(e,step){e.preventDefault();tuneFrequencyWheel(step,e.deltaY<0?1:-1)}
function tuneFrequencyWheel(step,direction){
  const base=Number(wheelPendingHz??status.frequencyHz??0);
  const hz=Math.max(0,Math.min(99999999,base+Number(step)*Number(direction)));
  wheelPendingHz=hz;status.frequencyHz=hz;
  if(!freqEditing)document.getElementById('radioFreq').value=fmtHz(hz);
  renderFrequencyWheels();
  clearTimeout(wheelSendTimer);
  wheelSendTimer=setTimeout(()=>sendWheelFrequency(hz),70);
}
async function sendWheelFrequency(hz){
  try{
    await postJson('/api/radio/frequency',{frequencyHz:hz});
    document.getElementById('radioMsg').textContent='Frequency '+fmtHz(hz);
  }catch(e){document.getElementById('radioMsg').textContent=e.message}
  finally{if(wheelPendingHz===hz)wheelPendingHz=null;renderFrequencyWheels()}
}
const webThemes=[
  {name:'NBD Amber',bg:'#000000',panel:'#1a1200',ink:'#ffb000',dim:'#c77f00',line:'#ffb000',soft:'#604000',danger:'#e53935',accent:'#ffb000',selection:'#8a5f00',inverse:'#000000'},
  {name:'Dark',bg:'#000000',panel:'#202020',ink:'#ffffff',dim:'#bdbdbd',line:'#ffffff',soft:'#555555',danger:'#ffffff',accent:'#ffffff',selection:'#777777',inverse:'#000000'},
  {name:'Light',bg:'#ffffff',panel:'#dedede',ink:'#000000',dim:'#444444',line:'#000000',soft:'#aaaaaa',danger:'#000000',accent:'#000000',selection:'#777777',inverse:'#ffffff'},
  {name:'Red',bg:'#000000',panel:'#180000',ink:'#ff3030',dim:'#aa2020',line:'#ff3030',soft:'#601010',danger:'#ffffff',accent:'#ff3030',selection:'#a82828',inverse:'#000000'},
  {name:'Blue',bg:'#000000',panel:'#000018',ink:'#4090ff',dim:'#2860aa',line:'#4090ff',soft:'#102850',danger:'#ff3030',accent:'#4090ff',selection:'#245fb3',inverse:'#ffffff'},
  {name:'Green',bg:'#000000',panel:'#001800',ink:'#30ff60',dim:'#20aa40',line:'#30ff60',soft:'#105020',danger:'#ff3030',accent:'#30ff60',selection:'#178c38',inverse:'#000000'}
];
function applyWebTheme(index){
  index=Number(index);if(!Number.isInteger(index)||index<0||index>=webThemes.length)index=1;
  const t=webThemes[index],r=document.documentElement.style;
  r.setProperty('--bg',t.bg);r.setProperty('--panel',t.panel);r.setProperty('--ink',t.ink);r.setProperty('--dim',t.dim);
  r.setProperty('--line',t.line);r.setProperty('--soft',t.soft);r.setProperty('--danger',t.danger);
  r.setProperty('--accent',t.accent);r.setProperty('--selection',t.selection);r.setProperty('--inverse',t.inverse);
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
function showScreen(name){currentScreen=name;document.querySelectorAll('.screen').forEach(x=>x.classList.remove('active'));document.getElementById(name).classList.add('active');['operate','mem','sources','settings'].forEach(n=>document.getElementById('nav-'+n)?.classList.toggle('active',n===name));if(name==='mem'){cancelEditor(false);loadWorkingList(true)}if(name==='sources')loadSources(true);if(name!=='settings'){hideG106Settings();hideAudioSettings()}}
function statusBox(k,v){return `<div class="box"><div class="sub">${esc(k)}</div><div class="big">${esc(v)}</div></div>`}
function renderModes(){document.getElementById('modebar').innerHTML=modes.map(m=>`<button class="${status.mode===m?'active':''}" onclick='setMode(${JSON.stringify(m)})'>${m}</button>`).join('')}
function updateRadioControls(){
  if(wheelPendingHz===null&&!freqEditing)document.getElementById('radioFreq').value=fmtHz(status.frequencyHz||0);
  renderFrequencyWheels();
  document.getElementById('vfoBtn').textContent=status.vfo||'VFO ?';
  document.getElementById('vfoBtn').classList.toggle('active',!!status.vfoContextActive);
  renderModes();
  document.getElementById('linkBtn').textContent=status.g106Link?'LINK ON':'LINK OFF';
  document.getElementById('linkBtn').classList.toggle('active',!!status.g106Link);
  document.getElementById('g106Status').textContent=status.g106Connected?'G106 OK':'OFFLINE';
  document.getElementById('g106Setting').textContent=(status.g106Link?'LINK ON':'LINK OFF')+' / P3 / 19200 >';
  const count=Number(status.workingCount)||0;
  const pos=Number(status.workingPosition);
  let label=(count>0?((pos>=0?pos+1:0)+'/'+count):'0/0');
  if(status.scanActive)label=(Number(status.scanDirection)<0?'<< ':'>> ')+label;
  document.getElementById('workingPos').textContent=label;
  document.getElementById('scanPrevBtn').classList.toggle('active',!!status.scanActive&&Number(status.scanDirection)<0);
  document.getElementById('scanNextBtn').classList.toggle('active',!!status.scanActive&&Number(status.scanDirection)>0);
  document.getElementById('operateLine1').textContent=status.operateLine1||'';
  document.getElementById('operateLine2').textContent=status.operateLine2||'';
  document.getElementById('headerSource').textContent=sourceLabel(status.workingSource);
  applyWebTheme(Number(status.themeIndex));
  const bs=document.getElementById('brightnessSelect');if(bs)bs.value=String(status.brightnessPercent||100);
  const ds=document.getElementById('scanDwellSelect');if(ds)ds.value=String(status.scanDwellSeconds||2);
  const ab=document.getElementById('audioOpenBtn');if(ab)ab.textContent=(status.muted?'MUTED':('AF '+String(status.volume??50)))+' / '+String(status.rxFrontEnd||'NONE');
  updateAudioPanel();
}
async function loadStatus(){try{let r=await fetch('/api/status',{cache:'no-store'});status=await r.json();document.getElementById('status').innerHTML=statusBox('FREQUENCY',fmtHz(status.frequencyHz||0))+statusBox('MODE',status.mode||'?')+statusBox('VFO',status.memoryActive?'LIST':(status.vfo||'?'))+statusBox('RADIO',status.g106Connected?'G106 OK':'OFFLINE');document.getElementById('net').textContent=status.ip||'NO NETWORK';document.getElementById('wifiSetting').textContent=status.wifiConnected?(status.ssid+' / '+status.ip):(status.wifiApRunning?('AP '+status.apIp):'DISCONNECTED');updateRadioControls();applySharedWorkingState()}catch(e){document.getElementById('status').innerHTML=statusBox('STATUS','UNAVAILABLE')}}
function parseFrequency(s){s=String(s||'').trim();if(!s)return 0;if(s.includes('.')){let p=s.split('.').filter(x=>x.length);if(p.length===2&&p[0].length<=2)return Number(p[0])*1000000+Number((p[1]+'000000').slice(0,6));let n=Number(p.join(''));return Number.isFinite(n)?n:0}if(!/^\d+$/.test(s))return 0;if(s.length<=8)return Number(s)*Math.pow(10,8-s.length);return Number(s)}
async function postJson(url,body={}){let r=await fetch(url,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});let t=await r.text();if(!r.ok)throw Error(t||('HTTP '+r.status));return t}
async function stepMemory(direction){try{await postJson('/api/radio/step',{direction});await loadStatus()}catch(e){document.getElementById('radioMsg').textContent=e.message}}
async function scanMemory(direction){try{await postJson('/api/radio/scan',{direction});await loadStatus()}catch(e){document.getElementById('radioMsg').textContent=e.message}}
async function setFrequency(){try{let hz=parseFrequency(document.getElementById('radioFreq').value);if(!hz)throw Error('Invalid frequency');wheelPendingHz=null;await postJson('/api/radio/frequency',{frequencyHz:hz});freqEditing=false;document.getElementById('radioMsg').textContent='Frequency set';await loadStatus()}catch(e){document.getElementById('radioMsg').textContent=e.message}}
async function setMode(mode){try{await postJson('/api/radio/mode',{mode});document.getElementById('radioMsg').textContent='Mode '+mode;await loadStatus()}catch(e){document.getElementById('radioMsg').textContent=e.message}}
async function vfoButton(){try{await postJson('/api/radio/vfo');await loadStatus()}catch(e){document.getElementById('radioMsg').textContent=e.message}}
async function toggleLink(){try{await postJson('/api/radio/link',{enabled:!status.g106Link});await loadStatus()}catch(e){alert(e.message)}}
async function syncRadio(){try{await postJson('/api/radio/sync');await loadStatus()}catch(e){alert(e.message)}}
async function setBrightnessWeb(percent){try{await postJson('/api/config/brightness',{percent});await loadStatus()}catch(e){alert(e.message)}}
async function setScanDwellWeb(seconds){try{await postJson('/api/config/scan-dwell',{seconds});await loadStatus()}catch(e){alert(e.message)}}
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
async function saveAudioWeb(){try{await postJson('/api/config/audio',{volume:Number(document.getElementById('audioVolume').value),muted:!!status.muted,frontEnd:String(status.rxFrontEnd||'NONE')});await loadStatus()}catch(e){alert(e.message)}}
async function toggleMuteWeb(){status.muted=!status.muted;await saveAudioWeb()}
async function setFrontEndWeb(frontEnd){status.rxFrontEnd=frontEnd;updateAudioPanel();await saveAudioWeb()}
function showG106Settings(){hideAudioSettings();document.getElementById('g106Panel').classList.add('active')}
function hideG106Settings(){document.getElementById('g106Panel').classList.remove('active')}
function applySharedWorkingState(){
  const serverTags=Array.isArray(status.activeTags)?status.activeTags:[];
  const serverLogic=status.filterLogic==='OR'?'OR':'AND';
  const sig=(status.workingSource||'')+'|'+serverLogic+'|'+serverTags.join(',')+'|'+String(status.workingCount??0)+'|'+String(!!status.workingOverflow);
  if(sig!==workingSignature){
    workingSignature=sig;
    selectedTags=[...serverTags];
    filterLogic=serverLogic;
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
async function setSharedFilter(tags,logic){
  try{
    await postJson('/api/memory/filter',{tags,logic});
    workingSignature='';
    await loadStatus();
  }catch(e){
    alert(e.message);
    workingSignature='';
    await loadStatus();
  }
}
const potaBands=['ALL','160M','80M','60M','40M','30M','20M','17M','15M','12M','10M'];
const potaModes=['ALL','SSB','CW','AM'];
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
    document.getElementById('potaBand').innerHTML=potaBands.map((x,i)=>`<option value="${i}" ${i===sourceState.potaBandIndex?'selected':''}>${x}</option>`).join('');
    document.getElementById('potaMode').innerHTML=potaModes.map((x,i)=>`<option value="${i}" ${i===sourceState.potaModeIndex?'selected':''}>${x}</option>`).join('');
    document.getElementById('potaStatus').textContent=sourceState.potaStatus||'No POTA list loaded';
    document.getElementById('usePotaBtn').style.display=(sourceState.potaCount>0&&!sourceState.potaOverflow)?'inline-block':'none';
    document.getElementById('sourceSotaState').textContent=sourceState.activeSource==='SOTA'?'ACTIVE >':(sourceState.sotaCount>0&&!sourceState.sotaOverflow?'CACHED >':'LIVE SPOTS >');
    document.getElementById('sotaBand').innerHTML=potaBands.map((x,i)=>`<option value="${i}" ${i===sourceState.sotaBandIndex?'selected':''}>${x}</option>`).join('');
    document.getElementById('sotaMode').innerHTML=potaModes.map((x,i)=>`<option value="${i}" ${i===sourceState.sotaModeIndex?'selected':''}>${x}</option>`).join('');
    document.getElementById('sotaStatus').textContent=sourceState.sotaStatus||'No SOTA list loaded';
    document.getElementById('useSotaBtn').style.display=(sourceState.sotaCount>0&&!sourceState.sotaOverflow)?'inline-block':'none';
  }catch(e){document.getElementById('potaStatus').textContent=e.message}finally{if(showWait)hideWaiting()}
}
function togglePotaPanel(force){let p=document.getElementById('potaPanel');let on=typeof force==='boolean'?force:!p.classList.contains('active');if(on)document.getElementById('sotaPanel').classList.remove('active');p.classList.toggle('active',on);if(on)loadSources(true)}
async function selectSdSource(){showWaiting('Loading SD memories...');try{await postJson('/api/source/sd');workingSignature='';await Promise.all([loadStatus(),loadSources(),loadWorkingList()]);togglePotaPanel(false);toggleSotaPanel(false);hideWaiting();showScreen('mem')}catch(e){hideWaiting();alert(e.message)}}
async function setPotaFilters(){await postJson('/api/source/pota/filters',{bandIndex:Number(document.getElementById('potaBand').value),modeIndex:Number(document.getElementById('potaMode').value)})}
async function fetchPota(){showWaiting('Fetching POTA spots...');try{document.getElementById('potaStatus').textContent='Fetching pota.app...';await setPotaFilters();let r=await fetch('/api/source/pota/fetch',{method:'POST'});let t=await r.text();if(!r.ok)throw Error(t||('HTTP '+r.status));workingSignature='';await Promise.all([loadStatus(),loadSources(),loadWorkingList()]);togglePotaPanel(false);hideWaiting();showScreen('mem')}catch(e){document.getElementById('potaStatus').textContent=e.message;await loadSources();hideWaiting()}}
async function useCachedPota(){showWaiting('Loading cached POTA list...');try{await postJson('/api/source/pota/use');workingSignature='';await Promise.all([loadStatus(),loadSources(),loadWorkingList()]);togglePotaPanel(false);hideWaiting();showScreen('mem')}catch(e){hideWaiting();alert(e.message)}}
function toggleSotaPanel(force){let p=document.getElementById('sotaPanel');let on=typeof force==='boolean'?force:!p.classList.contains('active');if(on)document.getElementById('potaPanel').classList.remove('active');p.classList.toggle('active',on);if(on)loadSources(true)}
async function setSotaFilters(){await postJson('/api/source/sota/filters',{bandIndex:Number(document.getElementById('sotaBand').value),modeIndex:Number(document.getElementById('sotaMode').value)})}
async function fetchSota(){showWaiting('Fetching SOTA spots...');try{document.getElementById('sotaStatus').textContent='Fetching SOTAwatch...';await setSotaFilters();let r=await fetch('/api/source/sota/fetch',{method:'POST'});let t=await r.text();if(!r.ok)throw Error(t||('HTTP '+r.status));workingSignature='';await Promise.all([loadStatus(),loadSources(),loadWorkingList()]);toggleSotaPanel(false);hideWaiting();showScreen('mem')}catch(e){document.getElementById('sotaStatus').textContent=e.message;await loadSources();hideWaiting()}}
async function useCachedSota(){showWaiting('Loading cached SOTA list...');try{await postJson('/api/source/sota/use');workingSignature='';await Promise.all([loadStatus(),loadSources(),loadWorkingList()]);toggleSotaPanel(false);hideWaiting();showScreen('mem')}catch(e){hideWaiting();alert(e.message)}}
function normalizeTags(s){return String(s||'').replace(/[,;]/g,' ').split(/\s+/).map(x=>x.trim()).filter(Boolean).map(x=>x.startsWith('#')?x.toUpperCase():('#'+x.toUpperCase()))}
function naturalTagSort(a,b){let A=a.replace(/^#/,'').toUpperCase(),B=b.replace(/^#/,'').toUpperCase();let ma=A.match(/^(\d+)/),mb=B.match(/^(\d+)/);if(ma&&mb){let d=Number(ma[1])-Number(mb[1]);if(d)return d}if(ma&&!mb)return -1;if(!ma&&mb)return 1;return A.localeCompare(B,undefined,{numeric:true,sensitivity:'base'})}
function allTags(){let s=new Set();memories.forEach(m=>normalizeTags(m.tags).forEach(t=>s.add(t)));return [...s].sort(naturalTagSort)}
function renderTagCloud(){let tags=allTags();document.getElementById('tagcloud').innerHTML=tags.length?tags.map(t=>`<button class="${selectedTags.includes(t)?'selected':''}" onclick='toggleTag(${JSON.stringify(t)})'>${esc(t)}</button>`).join(''):'<span class="note">No tags yet</span>';document.getElementById('logicBtn').textContent=filterLogic}
function toggleTag(t){let next=selectedTags.includes(t)?selectedTags.filter(x=>x!==t):[...selectedTags,t];setSharedFilter(next,filterLogic)}
function clearTags(){setSharedFilter([],filterLogic)}
function toggleLogic(){setSharedFilter(selectedTags,filterLogic==='AND'?'OR':'AND')}
function passes(m){if(!selectedTags.length)return true;let own=normalizeTags(m.tags);return filterLogic==='AND'?selectedTags.every(t=>own.includes(t)):selectedTags.some(t=>own.includes(t))}
async function loadMemories(showWait=false){if(showWait)showWaiting('Refreshing memories...');try{let r=await fetch('/api/memories',{cache:'no-store'});if(!r.ok)throw Error(await r.text());memories=await r.json();renderTagCloud();await loadWorkingList()}finally{if(showWait)hideWaiting()}}
async function loadWorkingList(showWait=false){if(showWait)showWaiting('Loading list...');try{let r=await fetch('/api/working',{cache:'no-store'});if(!r.ok)throw Error(await r.text());workingItems=await r.json();renderMemories()}catch(e){document.getElementById('memories').innerHTML='<div class="empty">Working list unavailable</div>'}finally{if(showWait)hideWaiting()}}
function workingRow(m){
  const external=m.kind==='pota'||m.kind==='sota';
  const click=external?`workingRowClick(${m.position})`:`memoryRowClick(${m.id})`;
  const dbl=external?`workingRowDouble(event,${m.position})`:`memoryRowDouble(event,${m.id})`;
  return `<div class="memrow" onclick="${click}" ondblclick="${dbl}"><div class="memname">${esc(m.name||'(unnamed)')}</div><div class="memfreq">${fmtHz(m.frequencyHz)}</div><div class="memmode">${esc(m.mode)}</div><div class="memtags">${esc(m.tags||'')}</div></div>`
}
function memoryRowClick(id){clearTimeout(memoryClickTimer);memoryClickTimer=setTimeout(()=>openEditor(id),260)}
function memoryRowDouble(event,id){event.preventDefault();clearTimeout(memoryClickTimer);tuneMemoryToRadio(id)}
function workingRowClick(position){clearTimeout(memoryClickTimer);memoryClickTimer=setTimeout(()=>tuneWorking(position),260)}
function workingRowDouble(event,position){event.preventDefault();clearTimeout(memoryClickTimer);tuneWorking(position)}
async function tuneMemoryToRadio(id){try{await postJson('/api/memory/tune',{id});showScreen('operate');workingSignature='';await loadStatus()}catch(e){alert(e.message)}}
function renderMemories(){let view=workingItems;document.getElementById('memories').innerHTML=view.length?view.map(workingRow).join(''):'<div class="empty">No entries in working list</div>';let source=status.workingSource||'SD MEMORIES';document.getElementById('memmsg').textContent=`${source}: ${view.length}`;let external=source==='POTA'||source==='SOTA';document.getElementById('tagcloud').style.display=external?'none':'flex';document.getElementById('logicBtn').style.display=external?'none':'inline-block';document.querySelectorAll('#memBrowser .toolbar button').forEach((b,i)=>{if(i<2)b.style.display=external?'none':'inline-block'})}
async function tuneWorking(position){try{await postJson('/api/working/tune',{position});showScreen('operate');workingSignature='';await loadStatus()}catch(e){alert(e.message)}}
function editorModeOptions(mode){return modes.map(x=>`<option ${x===mode?'selected':''}>${x}</option>`).join('')}
function openEditor(id){let m=memories.find(x=>x.id===id);if(!m)return;editing={...m};showEditor()}
function newMemory(){editing={id:0,frequencyHz:status.frequencyHz||0,mode:status.mode||'USB',name:'',tags:selectedTags.join(' '),notes:''};showEditor()}
function showEditor(){document.getElementById('memBrowser').style.display='none';document.getElementById('memEditor').classList.add('active');document.getElementById('e-name').value=editing.name||'';document.getElementById('e-freq').value=editing.frequencyHz||0;document.getElementById('e-mode').innerHTML=editorModeOptions(editing.mode||'USB');document.getElementById('e-tags').value=editing.tags||'';document.getElementById('e-notes').value=editing.notes||'';document.getElementById('deleteBtn').style.display=editing.id?'inline-block':'none';document.getElementById('tuneBtn').style.display=editing.id?'inline-block':'none';setTimeout(()=>document.getElementById('e-name').focus(),0)}
function cancelEditor(showBrowser=true){editing=null;document.getElementById('memEditor').classList.remove('active');document.getElementById('memBrowser').style.display='block';if(showBrowser)renderMemories()}
async function saveEditing(){if(!editing)return;let body={id:editing.id,frequencyHz:Number(document.getElementById('e-freq').value),mode:document.getElementById('e-mode').value,name:document.getElementById('e-name').value,tags:document.getElementById('e-tags').value,notes:document.getElementById('e-notes').value};let r=await fetch('/api/memory/save',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});let t=await r.text();if(!r.ok){alert(t);return}cancelEditor(false);await loadMemories()}
async function tuneEditing(){if(!editing||!editing.id)return;try{await postJson('/api/memory/tune',{id:editing.id});cancelEditor(false);showScreen('operate');workingSignature='';await loadStatus()}catch(e){alert(e.message)}}
async function deleteEditing(){if(!editing||!editing.id)return;if(!confirm('Delete this memory?'))return;let r=await fetch('/api/memory/delete',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({id:editing.id})});let t=await r.text();if(!r.ok){alert(t);return}cancelEditor(false);await loadMemories()}
async function reloadAll(){await Promise.all([loadStatus(),loadMemories()])}
document.getElementById('radioFreq').addEventListener('focus',()=>freqEditing=true);document.getElementById('radioFreq').addEventListener('blur',()=>freqEditing=false);document.getElementById('radioFreq').addEventListener('keydown',e=>{if(e.key==='Enter'){e.preventDefault();setFrequency()}});
showScreen('operate');reloadAll();setInterval(loadStatus,1200);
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
  server_.on("/api/radio/frequency", HTTP_POST, [this]() { handleRadioFrequency(); });
  server_.on("/api/radio/mode", HTTP_POST, [this]() { handleRadioMode(); });
  server_.on("/api/radio/vfo", HTTP_POST, [this]() { handleRadioVfo(); });
  server_.on("/api/radio/link", HTTP_POST, [this]() { handleRadioLink(); });
  server_.on("/api/radio/sync", HTTP_POST, [this]() { handleRadioSync(); });
  server_.on("/api/memory/filter", HTTP_POST, [this]() { handleMemoryFilter(); });
  server_.on("/api/memory/tune", HTTP_POST, [this]() { handleTuneMemory(); });
  server_.on("/api/working/tune", HTTP_POST, [this]() { handleTuneWorking(); });
  server_.on("/api/radio/step", HTTP_POST, [this]() { handleRadioStep(); });
  server_.on("/api/radio/scan", HTTP_POST, [this]() { handleRadioScan(); });
  server_.on("/api/sources", HTTP_GET, [this]() { handleSources(); });
  server_.on("/api/source/sd", HTTP_POST, [this]() { handleSourceSd(); });
  server_.on("/api/source/pota/filters", HTTP_POST, [this]() { handleSourcePotaFilters(); });
  server_.on("/api/source/pota/fetch", HTTP_POST, [this]() { handleSourcePotaFetch(); });
  server_.on("/api/source/pota/use", HTTP_POST, [this]() { handleSourcePotaUse(); });
  server_.on("/api/source/sota/filters", HTTP_POST, [this]() { handleSourceSotaFilters(); });
  server_.on("/api/source/sota/fetch", HTTP_POST, [this]() { handleSourceSotaFetch(); });
  server_.on("/api/source/sota/use", HTTP_POST, [this]() { handleSourceSotaUse(); });
  server_.on("/api/config/theme", HTTP_POST, [this]() { handleConfigTheme(); });
  server_.on("/api/config/brightness", HTTP_POST, [this]() { handleConfigBrightness(); });
  server_.on("/api/config/audio", HTTP_POST, [this]() { handleConfigAudio(); });
  server_.on("/api/config/scan-dwell", HTTP_POST, [this]() { handleConfigScanDwell(); });
  server_.onNotFound([this]() { handleNotFound(); });
  server_.begin();
  started_ = true;
  Serial.println("[web] HTTP server listening on port 80");
}

void NbdWeb::tick() {
  if (ui_.webServerEnabled() && !started_) {
    server_.begin();
    started_ = true;
    Serial.println("[web] HTTP server started on port 80");
  } else if (!ui_.webServerEnabled() && started_) {
    server_.stop();
    started_ = false;
    Serial.println("[web] HTTP server stopped");
    return;
  }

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

  doc["workingSource"] = ui_.workingSourceName();
  doc["filterLogic"] = ui_.tagFilterOr() ? "OR" : "AND";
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

  ui_.webSetMemoryFilter(tags, logic == "OR");

  JsonDocument response;
  response["ok"] = true;
  response["logic"] = ui_.tagFilterOr() ? "OR" : "AND";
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

void NbdWeb::handleSources() {
  JsonDocument doc;
  doc["activeSource"] = ui_.workingSourceName();
  doc["potaBandIndex"] = ui_.potaBandIndex();
  doc["potaModeIndex"] = ui_.potaModeIndex();
  doc["potaCount"] = ui_.potaSpotCount();
  doc["potaOverflow"] = ui_.potaOverflow();
  doc["potaStatus"] = ui_.potaStatus();
  doc["sotaBandIndex"] = ui_.sotaBandIndex();
  doc["sotaModeIndex"] = ui_.sotaModeIndex();
  doc["sotaCount"] = ui_.sotaSpotCount();
  doc["sotaOverflow"] = ui_.sotaOverflow();
  doc["sotaStatus"] = ui_.sotaStatus();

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

  const int bandIndex = doc["bandIndex"] | 0;
  const int modeIndex = doc["modeIndex"] | 0;
  if (bandIndex < 0 || bandIndex > 10 || modeIndex < 0 || modeIndex > 3) {
    server_.send(400, "text/plain", "Invalid POTA band/mode selection");
    return;
  }

  ui_.webSetPotaFilters(bandIndex, modeIndex);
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

void NbdWeb::handleSourceSotaFilters() {
  if (!server_.hasArg("plain")) {
    server_.send(400, "text/plain", "Missing JSON body");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "text/plain", "Invalid JSON");
    return;
  }
  const int bandIndex = doc["bandIndex"] | 0;
  const int modeIndex = doc["modeIndex"] | 0;
  if (bandIndex < 0 || bandIndex > 10 || modeIndex < 0 || modeIndex > 3) {
    server_.send(400, "text/plain", "Invalid SOTA band/mode selection");
    return;
  }
  ui_.webSetSotaFilters(bandIndex, modeIndex);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleSourceSotaFetch() {
  if (!ui_.webFetchSota()) {
    server_.send(502, "text/plain", ui_.sotaStatus());
    return;
  }
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleSourceSotaUse() {
  if (!ui_.webUseCachedSota()) {
    server_.send(409, "text/plain", "No usable cached SOTA list");
    return;
  }
  server_.send(200, "application/json", "{\"ok\":true}");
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
  const int seconds = doc["seconds"] | 0;
  if (seconds != 1 && seconds != 2 && seconds != 5 && seconds != 10) {
    server_.send(400, "text/plain", "Scan dwell must be 1, 2, 5, or 10 seconds");
    return;
  }
  ui_.webSetScanDwellSeconds(static_cast<uint8_t>(seconds));
  server_.send(200, "application/json", "{\"ok\":true}");
}

void NbdWeb::handleNotFound() {
  server_.send(404, "text/plain", "NBD106: not found");
}

} // namespace nbd
