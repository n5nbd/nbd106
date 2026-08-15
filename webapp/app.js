let memories=[], workingItems=[], sourceState={}, status={}, selectedTags=[], filterLogic='AND', favoriteOnly=false, expandedMemoryId=null, editing=null, editorReturnScreen='mem', workingSignature='',sourceScreenSignature='',currentScreen='operate',sourcePanelIntent='',wheelPendingHz=null,wheelSendTimer=null,memoryClickTimer=null;
let vfoScanStepHz=0,vfoScanTimer=null,vfoScanBusy=false,vfoScanGeneration=0,digitHoldTimer=null,digitHoldLong=false,digitHoldPointer=null,consumeNextControlClickUntil=0;
let stateSocket=null,stateSocketRetry=null,stateFallbackTimer=null,statusTransport='REST';
let stateSocketConnectTimer=null,stateSocketHealthTimer=null,stateSocketHealthBusy=false;
let wsCommandNextId=1,wsPendingCommands=new Map(),lastWsStateSeq=0;
const WS_CONNECT_TIMEOUT_MS=3500,WS_HEALTH_INTERVAL_MS=4000,WS_HEALTH_ACK_TIMEOUT_MS=1500;
const MEMPUCK_CLIENT_VERSION='v026';
let clientTheme=localStorage.getItem('mempuck.theme')||'dark';
let clientHue=Number(localStorage.getItem('mempuck.hue')||45);
if(!Number.isFinite(clientHue)||clientHue<0||clientHue>359)clientHue=45;
let hfSmallStepHz=Number(localStorage.getItem('mempuck.hfSmallStepHz')||1000);
if(![1000,100,10,1].includes(hfSmallStepHz))hfSmallStepHz=1000;
let hfLargeStepHz=Number(localStorage.getItem('mempuck.hfLargeStepHz')||10000);
if(![1000000,100000,10000].includes(hfLargeStepHz))hfLargeStepHz=10000;
let cfgOpenSection='';
let appNoticeTimer=null;
function showNotice(message,kind='info',timeout=3600){
  const box=document.getElementById('appNotice'),title=document.getElementById('appNoticeTitle'),text=document.getElementById('appNoticeText');
  if(!box||!text)return;
  clearTimeout(appNoticeTimer);box.className='app-notice active '+kind;title.textContent=kind==='error'?'COMMAND FAILED':'NOTICE';text.textContent=String(message||'');
  appNoticeTimer=setTimeout(()=>{box.classList.remove('active')},timeout);
}
function tuneRangeMessage(){return 'Tune rejected — G106 range is 0.550–30.000 MHz'}
function restoreDirectEntryToRadio(message){
  const input=document.getElementById('radioFreq'),detail=document.getElementById('directMsg');
  if(input)input.value=fmtHz(Number(status.frequencyHz)||0);
  if(detail){detail.textContent=message;detail.classList.add('error')}
  const rig=document.getElementById('radioMsg');if(rig)rig.textContent=message;
  showNotice(message,'error',4600);
}
function rigCommandError(error,fallback='Command failed'){
  wheelPendingHz=null;renderFrequencyWheels();
  const message=String(error&&error.message?error.message:fallback)||fallback;
  const rig=document.getElementById('radioMsg');if(rig)rig.textContent=message;
  showNotice(message,'error',4200);
}
let modes=['LSB','LSB-D','USB','USB-D','CW','AM'];
const modeButtonLabel=m=>m==='LSB-D'?'L-D':(m==='USB-D'?'U-D':m);
function availableModes(){return status.radioProfile==='G90'?['LSB','LSB-D','USB','USB-D','CW','CWR','AM','NFM']:['LSB','LSB-D','USB','USB-D','CW','AM']}
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const fmtHz=h=>{h=Number(h)||0;let s=String(h).padStart(8,'0');return s.slice(0,-6)+'.'+s.slice(-6,-3)+'.'+s.slice(-3)};
const sourceLabel=s=>s==='SD MEMORIES'?'SD CARD':(s||'SD CARD');
const G106_MIN_HZ=550000,G106_MAX_HZ=30000000;
const wheelSteps=[10000000,1000000,100000,10000,1000,100,10,1];
function frequencyDigits(hz){return String(Math.max(0,Math.min(G106_MAX_HZ,Number(hz)||0))).padStart(8,'0')}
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
  else h.textContent=status.vfoContextActive?('VFO steps: < > '+stepText(hfSmallStepHz)+' · << >> '+stepText(hfLargeStepHz)+' · center cycles A/B/MEM'):'LIST: < > step · << >> scan · center returns to VFO A';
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
  const generation=vfoScanGeneration,step=vfoScanStepHz,base=Number(status.frequencyHz||0),hz=Math.max(G106_MIN_HZ,Math.min(G106_MAX_HZ,base+step));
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
  const hz=Math.max(G106_MIN_HZ,Math.min(G106_MAX_HZ,base+Number(step)*Number(direction)));
  wheelPendingHz=hz;status.frequencyHz=hz;
  renderFrequencyWheels();
  clearTimeout(wheelSendTimer);
  wheelSendTimer=setTimeout(()=>sendWheelFrequency(hz),70);
}
async function sendWheelFrequency(hz){
  try{
    await sendRigCommand('radio.frequency',{frequencyHz:hz},'/api/radio/frequency');
    document.getElementById('radioMsg').textContent='Frequency '+fmtHz(hz);
  }catch(e){rigCommandError(e,'Tune failed')}
  finally{if(wheelPendingHz===hz)wheelPendingHz=null;renderFrequencyWheels()}
}
function applyClientTheme(){
  const r=document.documentElement.style;
  if(clientTheme==='light'){
    r.setProperty('--bg','#ffffff');r.setProperty('--primary','#000000');
  }else if(clientTheme==='hue'){
    r.setProperty('--bg','#000000');r.setProperty('--primary',`hsl(${Math.round(clientHue)} 100% 50%)`);
  }else{
    clientTheme='dark';r.setProperty('--bg','#000000');r.setProperty('--primary','#ffffff');
  }
  localStorage.setItem('mempuck.theme',clientTheme);
  localStorage.setItem('mempuck.hue',String(Math.round(clientHue)));
  updateCfgControls();
}
function setClientTheme(choice){
  clientTheme=['dark','light','hue'].includes(choice)?choice:'dark';
  applyClientTheme();
}
function setClientHue(value){
  clientHue=Math.max(0,Math.min(359,Number(value)||0));clientTheme='hue';applyClientTheme();
}
function stepText(hz){
  const n=Number(hz)||0;
  if(n>=1000000)return (n/1000000)+' MHz';
  if(n>=1000)return (n/1000)+' kHz';
  return n+' Hz';
}
function setSmallStep(hz){
  hz=Number(hz);if(![1000,100,10,1].includes(hz))return;
  hfSmallStepHz=hz;localStorage.setItem('mempuck.hfSmallStepHz',String(hz));updateCfgControls();updateRigScanHint();
}
function setLargeStep(hz){
  hz=Number(hz);if(![1000000,100000,10000].includes(hz))return;
  hfLargeStepHz=hz;localStorage.setItem('mempuck.hfLargeStepHz',String(hz));updateCfgControls();updateRigScanHint();
}
function toggleCfgSection(name){
  cfgOpenSection=cfgOpenSection===name?'':name;
  ['display','steps','scan','wifi','radio'].forEach(n=>{
    const body=document.getElementById('cfgBody-'+n),mark=document.getElementById('cfgMark-'+n);
    if(body)body.classList.toggle('active',cfgOpenSection===n);
    if(mark)mark.textContent=cfgOpenSection===n?'−':'+';
  });
}
function updateCfgControls(){
  const themeMap={dark:'cfgThemeDark',light:'cfgThemeLight',hue:'cfgThemeHue'};
  Object.values(themeMap).forEach(id=>document.getElementById(id)?.classList.remove('active'));
  document.getElementById(themeMap[clientTheme])?.classList.add('active');
  const hue=document.getElementById('cfgHue');if(hue)hue.value=String(Math.round(clientHue));
  const hv=document.getElementById('cfgHueValue');if(hv)hv.textContent=String(Math.round(clientHue)).padStart(3,'0')+'°';
  const hr=document.getElementById('cfgHueRow');if(hr)hr.style.display=clientTheme==='hue'?'grid':'none';
  [1000000,100000,10000].forEach(v=>document.getElementById('cfgLarge'+v)?.classList.toggle('active',hfLargeStepHz===v));
  [1000,100,10,1].forEach(v=>document.getElementById('cfgSmall'+v)?.classList.toggle('active',hfSmallStepHz===v));
  const dwell=Number(status.scanDwellSeconds)||2;
  const dwellMap=[[.25,'cfgDwell025'],[.5,'cfgDwell05'],[1,'cfgDwell1'],[2,'cfgDwell2'],[5,'cfgDwell5'],[10,'cfgDwell10']];
  dwellMap.forEach(([v,id])=>document.getElementById(id)?.classList.toggle('active',Math.abs(dwell-v)<.001));
  const rs=document.getElementById('cfgRadioState');if(rs)rs.textContent=status.g106Connected?'G106 CONNECTED':'G106 OFFLINE';
  const ts=document.getElementById('cfgTransportState');if(ts)ts.textContent=statusTransport;
  const hvh=document.getElementById('clientVersionHeader');if(hvh)hvh.textContent=MEMPUCK_CLIENT_VERSION;
  const av=document.getElementById('aboutClientVersion');if(av)av.textContent=MEMPUCK_CLIENT_VERSION;
}
function showWaiting(msg='Loading...'){document.getElementById('waitDetail').textContent=msg;document.getElementById('waitOverlay').classList.add('active')}
function hideWaiting(){document.getElementById('waitOverlay').classList.remove('active')}
function showScreen(name){currentScreen=name;document.querySelectorAll('.screen').forEach(x=>x.classList.remove('active'));document.getElementById(name).classList.add('active');['operate','mem','sources','settings'].forEach(n=>document.getElementById('nav-'+n)?.classList.toggle('active',n===name));if(name==='mem'){cancelEditor(false);loadWorkingList(true)}if(name==='sources'){sourcePanelIntent='';loadSources(true)}if(name==='settings')updateCfgControls()}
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
  updateRigAudio();
  updateCfgControls();
}
function applyStatus(next){
  status=next||{};
  const addr=status.ip||status.apIp||'NO NETWORK';
  document.getElementById('net').textContent=addr+' · '+statusTransport;
  const receiver=document.getElementById('receiverState');if(receiver)receiver.textContent=(status.g106Connected?'G106':'G106 OFFLINE')+' · '+statusTransport;
  document.getElementById('wifiSetting').textContent=status.wifiDetail||status.wifiStatus||'DISCONNECTED';
  const host=document.getElementById('wifiHost');if(host&&!host.matches(':focus'))host.value=status.hostname||'';
  const ssid=document.getElementById('wifiSsid');if(ssid&&!ssid.matches(':focus')&&!ssid.value)ssid.value=status.savedSsid||'';
  const mdns=document.getElementById('wifiMdns');if(mdns)mdns.textContent=status.mdnsAddress?'Address: http://'+status.mdnsAddress+'/':'';
  const ap=document.getElementById('wifiApBtn');if(ap){ap.textContent=status.wifiApRunning?'STOP AP':'START AP';ap.classList.toggle('active',!!status.wifiApRunning)}
  const fw=document.getElementById('aboutFirmware');if(fw)fw.textContent=status.firmware||'...';
  const vn=document.getElementById('aboutVersionNote');if(vn)vn.textContent=status.firmwareNote?(' · '+status.firmwareNote):'';
  updateRadioControls();applySharedWorkingState();
  const msg=document.getElementById('radioMsg');if(msg&&msg.textContent==='STATUS UNAVAILABLE')msg.textContent='';
}
async function loadStatus(){try{let r=await fetch('/api/status',{cache:'no-store'});if(!r.ok)throw Error(await r.text());applyStatus(await r.json())}catch(e){const msg=document.getElementById('radioMsg');if(msg)msg.textContent='STATUS UNAVAILABLE'}}
function startStatusFallback(){if(stateFallbackTimer)return;stateFallbackTimer=setInterval(()=>{if(!stateSocket||stateSocket.readyState!==WebSocket.OPEN)loadStatus()},1500)}
function stopStatusFallback(){if(stateFallbackTimer){clearInterval(stateFallbackTimer);stateFallbackTimer=null}}
function scheduleStateSocketReconnect(delay=750){clearTimeout(stateSocketRetry);stateSocketRetry=setTimeout(connectStateSocket,delay)}
function clearStateSocketConnectTimer(){if(stateSocketConnectTimer){clearTimeout(stateSocketConnectTimer);stateSocketConnectTimer=null}}
function stopStateSocketHealth(){if(stateSocketHealthTimer){clearInterval(stateSocketHealthTimer);stateSocketHealthTimer=null}stateSocketHealthBusy=false}
function rejectPendingWsCommands(message){
  for(const [id,p] of wsPendingCommands){clearTimeout(p.timer);p.reject(new Error(message||'WebSocket disconnected'))}
  wsPendingCommands.clear();
}
function resetStateSocket(reason='WebSocket disconnected'){
  const socket=stateSocket;
  clearStateSocketConnectTimer();stopStateSocketHealth();rejectPendingWsCommands(reason);
  statusTransport='REST';stateSocket=null;
  if(Object.keys(status).length)applyStatus(status);
  startStatusFallback();scheduleStateSocketReconnect();
  if(socket){try{socket.close()}catch(_){}}
}
function wsCommand(cmd,args={},timeoutMs=2500){
  if(!stateSocket||stateSocket.readyState!==WebSocket.OPEN)return Promise.reject(new Error('WebSocket unavailable'));
  const id=wsCommandNextId++;
  if(wsCommandNextId>2147483647)wsCommandNextId=1;
  return new Promise((resolve,reject)=>{
    const timer=setTimeout(()=>{wsPendingCommands.delete(id);reject(new Error('Command acknowledgement timeout: '+cmd))},timeoutMs);
    wsPendingCommands.set(id,{cmd,resolve,reject,timer});
    try{stateSocket.send(JSON.stringify({type:'cmd',id,cmd,args}))}
    catch(e){clearTimeout(timer);wsPendingCommands.delete(id);reject(e)}
  });
}
function startStateSocketHealth(){
  stopStateSocketHealth();
  stateSocketHealthTimer=setInterval(async()=>{
    if(stateSocketHealthBusy)return;
    if(!stateSocket||stateSocket.readyState!==WebSocket.OPEN){resetStateSocket('WebSocket unavailable');return}
    stateSocketHealthBusy=true;
    try{await wsCommand('system.ping',{},WS_HEALTH_ACK_TIMEOUT_MS)}
    catch(_){resetStateSocket('WebSocket heartbeat timeout')}
    finally{stateSocketHealthBusy=false}
  },WS_HEALTH_INTERVAL_MS);
}
async function sendRigCommand(cmd,args,fallbackUrl,fallbackBody=args){
  if(stateSocket&&stateSocket.readyState===WebSocket.OPEN)return wsCommand(cmd,args);
  await postJson(fallbackUrl,fallbackBody);
  await loadStatus();
  return {transport:'REST'};
}
function connectStateSocket(){
  clearTimeout(stateSocketRetry);stateSocketRetry=null;
  if(stateSocket&&stateSocket.readyState===WebSocket.OPEN)return;
  if(stateSocket&&stateSocket.readyState===WebSocket.CONNECTING)return;
  let socket;
  try{
    socket=new WebSocket('ws://'+location.hostname+':81/');stateSocket=socket;
    clearStateSocketConnectTimer();
    stateSocketConnectTimer=setTimeout(()=>{
      if(stateSocket===socket&&socket.readyState!==WebSocket.OPEN)resetStateSocket('WebSocket connect timeout');
    },WS_CONNECT_TIMEOUT_MS);
    socket.onopen=()=>{
      if(stateSocket!==socket)return;
      clearStateSocketConnectTimer();statusTransport='LIVE';stopStatusFallback();startStateSocketHealth();if(Object.keys(status).length)applyStatus(status);
    };
    socket.onmessage=e=>{
      if(stateSocket!==socket)return;
      try{
        const msg=JSON.parse(e.data);
        if(msg.type==='hello'){statusTransport='LIVE';if(Object.keys(status).length)applyStatus(status);return}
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
    socket.onerror=()=>{if(stateSocket===socket)resetStateSocket('WebSocket error')};
    socket.onclose=()=>{if(stateSocket!==socket)return;resetStateSocket('WebSocket disconnected')};
  }catch(_){resetStateSocket('WebSocket connection failed')}
}
window.addEventListener('online',()=>{if(!stateSocket||stateSocket.readyState!==WebSocket.OPEN){resetStateSocket('Network restored')}});
document.addEventListener('visibilitychange',()=>{if(!document.hidden&&(!stateSocket||stateSocket.readyState!==WebSocket.OPEN)){resetStateSocket('App resumed')}});
function parseFrequency(s){
  let n=String(s||'').trim().replace(/\s+/g,'').replace(/,/g,'.');if(!n)return 0;
  const dots=(n.match(/\./g)||[]).length;let hz=0;
  if(dots>=2){const raw=n.replace(/\./g,'');if(!/^\d+$/.test(raw)||raw.length>8)return 0;hz=Number(raw.padEnd(8,'0'))}
  else if(dots===1){if(!/^\d+(?:\.\d+)?$/.test(n))return 0;hz=Math.trunc(Number(n)*1000000)}
  else{if(!/^\d+$/.test(n)||n.length>8)return 0;hz=Number(n.padEnd(8,'0'))}
  return Number.isFinite(hz)&&hz>=G106_MIN_HZ&&hz<=G106_MAX_HZ?hz:0;
}
async function postJson(url,body={}){let r=await fetch(url,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});let t=await r.text();if(!r.ok)throw Error(t||('HTTP '+r.status));return t}
async function stepMemory(direction){try{await sendRigCommand('radio.step',{direction},'/api/radio/step')}catch(e){rigCommandError(e,'Memory step failed')}}
async function scanMemory(direction){try{await sendRigCommand('radio.scan',{direction},'/api/radio/scan')}catch(e){rigCommandError(e,'Memory scan failed')}}
async function tuneRigOffset(deltaHz){if(!status.vfoContextActive)return;const hz=Math.max(G106_MIN_HZ,Math.min(G106_MAX_HZ,Number(status.frequencyHz||0)+Number(deltaHz)));try{wheelPendingHz=null;await sendRigCommand('radio.frequency',{frequencyHz:hz},'/api/radio/frequency');document.getElementById('radioMsg').textContent='Frequency '+fmtHz(hz)}catch(e){rigCommandError(e,'Tune failed')}}
function rigSmallStep(direction){if(status.vfoContextActive)tuneRigOffset(Number(direction)*hfSmallStepHz);else stepMemory(direction)}
function rigLargeStep(direction){if(status.vfoContextActive)tuneRigOffset(Number(direction)*hfLargeStepHz);else scanMemory(direction)}
function showDirectEntry(){if(!status.vfoContextActive)return;const o=document.getElementById('directOverlay'),i=document.getElementById('radioFreq'),m=document.getElementById('directMsg');i.value='';m.classList.remove('error');m.textContent='G106 HF: 0.550-30.000 MHz. Enter MHz with a decimal, or type display digits from the left (07074 = 7.074 MHz).';o.classList.add('active');setTimeout(()=>i.focus(),0)}
function hideDirectEntry(){document.getElementById('directOverlay').classList.remove('active');document.getElementById('radioFreq').value=''}
async function setFrequency(){const input=document.getElementById('radioFreq');let hz=parseFrequency(input.value);if(!hz){restoreDirectEntryToRadio(tuneRangeMessage());return}try{wheelPendingHz=null;await sendRigCommand('radio.frequency',{frequencyHz:hz},'/api/radio/frequency');hideDirectEntry();document.getElementById('radioMsg').textContent='Frequency '+fmtHz(hz)}catch(e){restoreDirectEntryToRadio(e&&e.message?e.message:'Tune rejected')}}
async function setMode(mode){if(!status.vfoContextActive)return;try{await sendRigCommand('radio.mode',{mode},'/api/radio/mode');document.getElementById('radioMsg').textContent='Mode '+mode}catch(e){rigCommandError(e,'Mode change failed')}}
async function vfoButton(){try{await sendRigCommand('radio.vfo',{},'/api/radio/vfo')}catch(e){rigCommandError(e,'VFO/MEM change failed')}}
async function syncRadio(){try{await postJson('/api/radio/sync');await loadStatus()}catch(e){alert(e.message)}}
async function scanWifi(){const box=document.getElementById('wifiNetworks');box.innerHTML='SCANNING...';try{let r=await fetch('/api/wifi/scan',{cache:'no-store'});if(!r.ok)throw Error(await r.text());let nets=await r.json();box.innerHTML=nets.length?nets.map(n=>`<button type="button" onclick="chooseWifi(decodeURIComponent('${encodeURIComponent(n.ssid)}'))">${esc(n.ssid)} ${n.rssi} dBm${n.open?' OPEN':''}</button>`).join(''):'NO NETWORKS FOUND'}catch(e){box.textContent=e.message}}
function chooseWifi(ssid){document.getElementById('wifiSsid').value=ssid;document.getElementById('wifiPassword').focus()}
async function connectWifi(){let ssid=document.getElementById('wifiSsid').value.trim();let password=document.getElementById('wifiPassword').value;if(!ssid){alert('Enter or select an SSID');return}try{await postJson('/api/wifi/connect',{ssid,password});document.getElementById('wifiPassword').value='';await loadStatus()}catch(e){alert(e.message)}}
async function forgetWifi(){if(!confirm('Forget the saved Wi-Fi network?'))return;try{await postJson('/api/wifi/forget',{});document.getElementById('wifiSsid').value='';document.getElementById('wifiPassword').value='';await loadStatus()}catch(e){alert(e.message)}}
async function toggleWifiAp(){try{await postJson('/api/wifi/ap',{enabled:!status.wifiApRunning});await loadStatus()}catch(e){alert(e.message)}}
async function saveWifiHost(){let hostname=document.getElementById('wifiHost').value.trim();try{await postJson('/api/wifi/hostname',{hostname});await loadStatus()}catch(e){alert(e.message)}}
async function setScanDwellWeb(seconds){try{await postJson('/api/config/scan-dwell',{seconds});status.scanDwellSeconds=Number(seconds);updateCfgControls();await loadStatus()}catch(e){showNotice(e.message,'error')}}
function exportMemories(){window.location.href='/api/memories/export'}
function downloadMemoryTemplate(){window.location.href='/api/memories/template'}
function memoryPackAiPrompt(){return `Create a MemPuck G106 frequency pack for this request:

[REPLACE THIS LINE WITH THE FREQUENCIES, SERVICE, BAND, REGION, OR PURPOSE I WANT]

Create the result as a downloadable file attachment named mempuck_frequency_pack.json. The file itself must contain JSON only. Do not wrap it in Markdown code fences and do not put explanations inside the file. Do not make me copy a long JSON block from the chat. If your platform genuinely cannot create a downloadable file, return only the JSON as the fallback.

The JSON must use exactly this top-level structure:
{
  "schema": 3,
  "packName": "DESCRIPTIVE PACK NAME",
  "nextId": 2,
  "memories": [
    {
      "id": 1,
      "frequencyHz": 7074000,
      "mode": "USB-D",
      "name": "Example memory",
      "tags": "#EXAMPLE #20M",
      "notes": "",
      "favorite": false,
      "skip": false
    }
  ]
}

MemPuck G106 pack requirements:
- schema must be the integer 3.
- packName must describe the pack.
- memories must be a JSON array with no more than 512 entries.
- Every memory must contain id, frequencyHz, mode, name, tags, notes, favorite, and skip.
- id must be a unique positive integer. Number entries sequentially starting at 1 unless there is a reason not to.
- nextId must be an integer greater than every memory id.
- frequencyHz must be an integer number of Hz from 550000 through 30000000 inclusive. Do not use MHz strings or decimal MHz values.
- mode must be exactly one of: LSB, LSB-D, USB, USB-D, AM, CW, CWR, NFM.
- tags must be one string containing useful #HASHTAGS separated by spaces.
- notes must be a string; use an empty string if no note is needed.
- favorite and skip must be JSON booleans, not strings, and MUST both be false for every entry. MemPuck treats FAV and SKIP as local user state and ignores imported values for those fields.
- Do not add JSON comments or fields outside this format.
- Do not invent uncertain frequencies. Include only entries you can identify confidently from the request or reliable information available to you.
- Preserve distinct frequencies even when several entries have the same station or service name.
- Produce the complete downloadable file mempuck_frequency_pack.json so it can be imported directly into MemPuck.`}
async function copyMemoryPackAiPrompt(){
  const text=memoryPackAiPrompt();
  try{
    if(navigator.clipboard&&window.isSecureContext){
      await navigator.clipboard.writeText(text);
    }else{
      const ta=document.createElement('textarea');ta.value=text;ta.setAttribute('readonly','');ta.style.position='fixed';ta.style.left='-9999px';ta.style.top='0';ta.style.opacity='0';document.body.appendChild(ta);ta.focus();ta.select();ta.setSelectionRange(0,ta.value.length);let copied=false;try{copied=document.execCommand('copy')}finally{ta.remove()}if(!copied)throw Error('Browser clipboard access was denied');
    }
    showNotice('AI prompt copied. Paste it into your AI and replace the request line. Ask it to return the downloadable mempuck_frequency_pack.json file.','info',6200);
  }catch(e){
    showNotice('Could not copy the AI prompt in this browser. Use DOWNLOAD TEMPLATE instead.','error',5200);
  }
}
let memoryPackPreview=null;
const packModes=new Set(['LSB','LSB-D','USB','USB-D','AM','CW','CWR','NFM']);
function resetMemoryPackPreview(message='NO PACK SELECTED',error=false){
  memoryPackPreview=null;
  const statusEl=document.getElementById('memoryPackStatus');if(statusEl){statusEl.textContent=message;statusEl.classList.toggle('error',!!error)}
  const append=document.getElementById('packAppendBtn'),replace=document.getElementById('packReplaceBtn');if(append)append.disabled=true;if(replace)replace.disabled=true;
}
async function inspectMemoryPack(){
  const input=document.getElementById('memoryImportFile'),file=input&&input.files&&input.files[0];
  if(!file){resetMemoryPackPreview();return false}
  if(file.size>262144){resetMemoryPackPreview(`${file.name} · TOO LARGE (MAX 256 KiB)`,true);showNotice('Frequency pack exceeds the 256 KiB upload limit','error',4800);return false}
  try{
    const doc=JSON.parse(await file.text()),items=Array.isArray(doc.memories)?doc.memories:null;
    if(!items)throw Error('Missing memories array');
    const explicitSchema=doc.schema!==undefined&&doc.schema!==null;
    const schema=explicitSchema?Number(doc.schema):(items.some(m=>m&&Object.prototype.hasOwnProperty.call(m,'skip'))?3:2);
    if(schema<2||schema>3)throw Error(`Unsupported schema ${schema}; supported 2..3`);
    if(items.length>512)throw Error('Pack contains more than 512 memories');
    const seenHz=new Set();let duplicateFreqs=0;
    for(let i=0;i<items.length;i++){
      const m=items[i]||{},hz=Number(m.frequencyHz),mode=String(m.mode||'');
      if(!Number.isInteger(hz)||hz<G106_MIN_HZ||hz>G106_MAX_HZ)throw Error(`Entry ${i+1} has unsupported frequency ${m.frequencyHz??''}`);
      if(!packModes.has(mode))throw Error(`Entry ${i+1} has invalid mode ${mode||'(blank)'}`);
      if(seenHz.has(hz))duplicateFreqs++;else seenHz.add(hz);
    }
    const packName=String(doc.packName||file.name).trim()||file.name;
    memoryPackPreview={fileName:file.name,packName,schema,count:items.length,duplicateFreqs};
    const duplicateNote=duplicateFreqs?` · ${duplicateFreqs} DUPLICATE ${duplicateFreqs===1?'FREQUENCY':'FREQUENCIES'} WILL BE SKIPPED`:'';
    const statusEl=document.getElementById('memoryPackStatus');if(statusEl){statusEl.classList.remove('error');statusEl.textContent=`${packName} · ${explicitSchema?'SCHEMA':'LEGACY → SCHEMA'} ${schema} · ${items.length} ${items.length===1?'MEMORY':'MEMORIES'}${duplicateNote}`}
    const append=document.getElementById('packAppendBtn'),replace=document.getElementById('packReplaceBtn');if(append)append.disabled=false;if(replace)replace.disabled=false;
    return true;
  }catch(e){
    const message=String(e&&e.message?e.message:'Invalid frequency pack');resetMemoryPackPreview(`${file.name} · ${message}`,true);showNotice(message,'error',4800);return false;
  }
}
async function importMemories(mode){
  const input=document.getElementById('memoryImportFile'),file=input&&input.files&&input.files[0];
  if(!file){showNotice('Choose a frequency-pack JSON file first','error',4200);return}
  if(!await inspectMemoryPack())return;
  if(mode==='replace'&&!confirm('Replace the entire current SD memory database? The upload is validated before the database is changed.'))return;
  const form=new FormData();form.append('file',file,file.name);
  showWaiting(mode==='append'?'Appending frequency pack...':'Replacing memory database...');
  try{
    const endpoint=mode==='append'?'/api/memories/import/append':'/api/memories/import/replace';
    const response=await fetch(endpoint,{method:'POST',body:form});
    const message=await response.text();
    if(!response.ok)throw Error(message||('HTTP '+response.status));
    input.value='';resetMemoryPackPreview();workingSignature='';
    await Promise.all([loadMemories(),loadStatus(),loadSources()]);
    showNotice(message,'info',5000);
  }catch(e){showNotice(String(e&&e.message?e.message:'Import failed'),'error',5200)}finally{hideWaiting()}
}
function updateRigAudio(){
  const v=document.getElementById('rigVolume');if(v&&!v.matches(':active'))v.value=String(status.volume??50);
  const vv=document.getElementById('rigVolumeValue');if(vv)vv.textContent=status.muted?'M':String(status.volume??50);
  const bar=document.getElementById('rigFrontEndBar');if(bar){const fe=String(status.rxFrontEnd||'NONE');bar.innerHTML=['ATT','NONE','PRE'].map(x=>`<button class="${fe===x?'active':''}" onclick='setRigFrontEnd(${JSON.stringify(x)})'>${x}</button>`).join('')}
}
function previewRigVolume(){const v=document.getElementById('rigVolume');document.getElementById('rigVolumeValue').textContent=v.value}
async function saveRigVolume(){try{const volume=Number(document.getElementById('rigVolume').value);await sendRigCommand('audio.set',{volume,muted:false,frontEnd:String(status.rxFrontEnd||'NONE')},'/api/config/audio')}catch(e){document.getElementById('radioMsg').textContent=e.message}}
async function setRigFrontEnd(frontEnd){try{await sendRigCommand('audio.set',{volume:Number(status.volume??50),muted:!!status.muted,frontEnd},'/api/config/audio')}catch(e){rigCommandError(e,'Front-end change failed')}}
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
    const potaCount=Number(sourceState.potaCount||0),sotaCount=Number(sourceState.sotaCount||0);
    document.getElementById('sourcePotaState').textContent=sourceState.activeSource==='POTA'?`ACTIVE · ${potaCount} >`:(sourceState.potaOverflow?'FILTER MORE >':(sourceState.potaCacheValid?`${potaCount} MATCH${potaCount===1?'':'ES'} >`:'LIVE SPOTS >'));
    selectedPotaBands=csvSelections(sourceState.potaBands);
    selectedPotaModes=csvSelections(sourceState.potaModes);
    selectedPotaRegions=csvSelections(sourceState.potaRegions);
    renderPotaFilters();
    document.getElementById('potaRefresh').value=String(sourceState.potaRefreshMinutes??5);
    let age=sourceState.potaCacheValid?formatAge(sourceState.potaLastRefreshAgeSeconds):'';
    let next=(sourceState.potaRefreshMinutes>0&&sourceState.potaNextRefreshSeconds>0)?(' · next '+formatAge(sourceState.potaNextRefreshSeconds)):'';
    document.getElementById('potaStatus').textContent=(sourceState.potaStatus||'No POTA snapshot loaded')+(age?' · refreshed '+age+' ago':'')+next;
    document.getElementById('usePotaBtn').style.display=(sourceState.potaCount>0&&!sourceState.potaOverflow)?'inline-block':'none';
    const pc=document.getElementById('potaCount');if(pc)pc.textContent=sourceState.potaOverflow?'FILTER MORE':`${potaCount} MATCH${potaCount===1?'':'ES'}`;
    document.getElementById('sourceSotaState').textContent=sourceState.activeSource==='SOTA'?`ACTIVE · ${sotaCount} >`:(sourceState.sotaOverflow?'FILTER MORE >':(sourceState.sotaCacheValid?`${sotaCount} MATCH${sotaCount===1?'':'ES'} >`:'LIVE SPOTS >'));
    selectedSotaBands=csvSelections(sourceState.sotaBands);selectedSotaModes=csvSelections(sourceState.sotaModes);selectedSotaRegions=csvSelections(sourceState.sotaRegions);
    renderSotaFilters();document.getElementById('sotaRefresh').value=String(sourceState.sotaRefreshMinutes??5);
    let sage=sourceState.sotaCacheValid?formatAge(sourceState.sotaLastRefreshAgeSeconds):'';
    let snext=(sourceState.sotaRefreshMinutes>0&&sourceState.sotaNextRefreshSeconds>0)?(' · next '+formatAge(sourceState.sotaNextRefreshSeconds)):'';
    document.getElementById('sotaStatus').textContent=(sourceState.sotaStatus||'No SOTA snapshot loaded')+(sage?' · refreshed '+sage+' ago':'')+snext;
    document.getElementById('useSotaBtn').style.display=(sourceState.sotaCount>0&&!sourceState.sotaOverflow)?'inline-block':'none';
    const sc=document.getElementById('sotaCount');if(sc)sc.textContent=sourceState.sotaOverflow?'FILTER MORE':`${sotaCount} MATCH${sotaCount===1?'':'ES'}`;
    const panel=sourcePanelIntent||(sourceState.activeSource==='POTA'?'pota':(sourceState.activeSource==='SOTA'?'sota':''));
    showSourcePanel(panel);
  }catch(e){document.getElementById('potaStatus').textContent=e.message}finally{if(showWait)hideWaiting()}
}
function showSourcePanel(kind){
  document.getElementById('potaPanel').classList.toggle('active',kind==='pota');
  document.getElementById('sotaPanel').classList.toggle('active',kind==='sota');
  document.getElementById('packPanel').classList.toggle('active',kind==='pack');
}
function closeSourcePanel(){sourcePanelIntent='';showSourcePanel('')}
function togglePackPanel(){sourcePanelIntent='pack';showSourcePanel('pack');if(!document.getElementById('memoryImportFile')?.files?.length)resetMemoryPackPreview()}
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
async function clearPotaFilters(){clearTimeout(potaFilterTimer);selectedPotaBands=[];selectedPotaModes=[];selectedPotaRegions=[];renderPotaFilters();await setPotaFilters();await loadSources()}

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
async function clearSotaFilters(){clearTimeout(sotaFilterTimer);selectedSotaBands=[];selectedSotaModes=[];selectedSotaRegions=[];renderSotaFilters();await setSotaFilters();await loadSources()}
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
    chips.push(`<button class="${(!selectedTags.length&&!favoriteOnly)?'selected':''}" onclick="clearTags()">CLEAR</button>`);
    chips.push(`<button class="${favoriteOnly?'selected':''}" onclick="toggleFavoriteFilter()">FAV</button>`);
    chips.push(`<button class="selected" onclick="toggleLogic()">${filterLogic}</button>`);
    tags.forEach(t=>chips.push(`<button class="${selectedTags.includes(t)?'selected':''}" onclick='toggleTag(${JSON.stringify(t)})'>${esc(t)}</button>`));
  }
  document.getElementById('tagcloud').innerHTML=chips.length?chips.join(''):'<span class="note">This source has no memory filters.</span>';
}
function toggleTag(t){let next=selectedTags.includes(t)?selectedTags.filter(x=>x!==t):[...selectedTags,t];expandedMemoryId=null;setSharedFilter(next,filterLogic)}
function clearTags(){expandedMemoryId=null;setSharedFilter([],filterLogic,false)}
function toggleFavoriteFilter(){expandedMemoryId=null;setSharedFilter(selectedTags,filterLogic,!favoriteOnly)}
function toggleLogic(){expandedMemoryId=null;setSharedFilter(selectedTags,filterLogic==='AND'?'OR':'AND')}
function passes(m){if(favoriteOnly&&!m.favorite)return false;if(!selectedTags.length)return true;let own=normalizeTags(m.tags);return filterLogic==='AND'?selectedTags.every(t=>own.includes(t)):selectedTags.some(t=>own.includes(t))}
async function loadMemories(showWait=false){if(showWait)showWaiting('Refreshing memories...');try{let r=await fetch('/api/memories',{cache:'no-store'});if(!r.ok)throw Error(await r.text());memories=await r.json();const packState=document.getElementById('sourcePackState');if(packState)packState.textContent=`${memories.length} SAVED >`;renderTagCloud();await loadWorkingList()}finally{if(showWait)hideWaiting()}}
async function loadWorkingList(showWait=false){if(showWait)showWaiting('Loading list...');try{let r=await fetch('/api/working',{cache:'no-store'});if(!r.ok)throw Error(await r.text());workingItems=await r.json();if(expandedMemoryId!==null&&!workingItems.some(x=>memoryRowKey(x)===expandedMemoryId))expandedMemoryId=null;renderMemories()}catch(e){document.getElementById('memories').innerHTML='<div class="empty">Working list unavailable</div>'}finally{if(showWait)hideWaiting()}}
function memoryRowKey(m){return String(m.kind||'memory')+':'+String(m.id??m.position)}
function memoryDetailRow(label,value){return `<div class="memdetail-row"><b>${esc(label)}</b><div>${esc(value||'—')}</div></div>`}
function workingRow(m){
  const external=m.kind==='pota'||m.kind==='sota';
  const key=memoryRowKey(m),expanded=expandedMemoryId===key;
  const dbl=external?`workingRowDouble(event,${m.position})`:`memoryRowDouble(event,${m.id})`;
  const flagItems=!external?`${m.favorite?'<span class="memfav">FAV</span>':''}${m.skip?'<span class="memskip">SKIP</span>':''}`:'';
  const flags=flagItems?`<div class="memflags">${flagItems}</div>`:'';
  let actions='';
  if(!external){actions=`<div class="memactions"><button class="${m.favorite?'active':''}" onclick="toggleMemoryFavorite(event,${m.id})">FAV</button><button class="${m.skip?'active':''}" onclick="toggleMemorySkip(event,${m.id})">SKIP</button><button onclick="editMemoryFromRow(event,${m.id})">EDIT</button></div>`}
  return `<div class="memrow ${expanded?'expanded':''}" onclick='memoryRowClick(event,${JSON.stringify(key)})' ondblclick="${dbl}"><div class="memsummary"><div class="memfreq">${fmtHz(m.frequencyHz)}</div><div class="memname">${esc(m.name||'(unnamed)')}</div>${flags}</div><div class="memdetail">${memoryDetailRow('MODE',m.mode)}${memoryDetailRow('TAGS',m.tags)}${memoryDetailRow('NOTES',m.notes)}${memoryDetailRow('SCAN',m.skip?'SKIP':'INCLUDE')}${actions}<div class="memhint">DOUBLE-TAP TO LOAD IN MEM MODE</div></div></div>`
}
function memoryRowClick(event,key){if(event&&event.target&&event.target.closest('button'))return;clearTimeout(memoryClickTimer);memoryClickTimer=setTimeout(()=>{expandedMemoryId=expandedMemoryId===key?null:key;renderMemories()},260)}
function memoryRowDouble(event,id){event.preventDefault();clearTimeout(memoryClickTimer);tuneMemoryToRadio(id)}
function workingRowDouble(event,position){event.preventDefault();clearTimeout(memoryClickTimer);tuneWorking(position)}
function editMemoryFromRow(event,id){event.preventDefault();event.stopPropagation();openEditor(id)}
async function toggleMemoryFavorite(event,id){
  event.preventDefault();event.stopPropagation();
  const m=memories.find(x=>Number(x.id)===Number(id));if(!m)return;
  try{
    const body={id:m.id,frequencyHz:Number(m.frequencyHz),mode:m.mode,name:m.name||'',tags:m.tags||'',notes:m.notes||'',favorite:!m.favorite,skip:!!m.skip};
    const r=await fetch('/api/memory/save',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});const t=await r.text();if(!r.ok)throw Error(t);
    workingSignature='';await loadStatus();await loadMemories();
  }catch(e){alert(e.message)}
}
async function toggleMemorySkip(event,id){
  event.preventDefault();event.stopPropagation();
  const m=memories.find(x=>Number(x.id)===Number(id));if(!m)return;
  try{
    const body={id:m.id,frequencyHz:Number(m.frequencyHz),mode:m.mode,name:m.name||'',tags:m.tags||'',notes:m.notes||'',favorite:!!m.favorite,skip:!m.skip};
    const r=await fetch('/api/memory/save',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});const t=await r.text();if(!r.ok)throw Error(t);
    workingSignature='';await loadStatus();await loadMemories();
  }catch(e){alert(e.message)}
}
async function tuneMemoryToRadio(id){try{await postJson('/api/memory/tune',{id});showScreen('operate');workingSignature='';await loadStatus()}catch(e){alert(e.message)}}
function renderMemories(){
  const view=workingItems,source=status.workingSource||'SD MEMORIES',external=source!=='SD MEMORIES';
  const sourceLabelEl=document.getElementById('listSourceLabel');if(sourceLabelEl)sourceLabelEl.textContent=sourceLabel(source);
  const filterTitle=document.getElementById('listFilterTitle');if(filterTitle)filterTitle.textContent=external?'WORKING LIST':'MEMORY FILTER';
  document.getElementById('memories').innerHTML=view.length?view.map(workingRow).join(''):'<div class="box empty app-list-empty">'+(external?'NO ENTRIES IN WORKING LIST':'NO MATCHING MEMORIES')+'</div>';
  document.getElementById('memmsg').textContent=external?`${view.length}`:`${view.length} / ${memories.length}`;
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
function newMemory(){editorReturnScreen='mem';editing={id:0,frequencyHz:status.frequencyHz||0,mode:status.mode||'USB',name:'',tags:selectedTags.join(' '),notes:'',favorite:false,skip:false};showEditor()}
function newMemoryFromRadio(){const hz=Number(status.frequencyHz||0);if(!hz){document.getElementById('radioMsg').textContent='No active radio frequency available';return}const mode=status.mode||'USB';showScreen('mem');editorReturnScreen='operate';editing={id:0,frequencyHz:hz,mode,name:'',tags:'',notes:'',favorite:false,skip:false};showEditor()}
function showEditor(){document.getElementById('memBrowser').style.display='block';document.getElementById('memEditor').classList.add('active');document.getElementById('e-name').value=editing.name||'';document.getElementById('e-freq').value=editing.frequencyHz||0;document.getElementById('e-mode').innerHTML=editorModeOptions(editing.mode||'USB');document.getElementById('e-tags').value=editing.tags||'';document.getElementById('e-notes').value=editing.notes||'';const fav=document.getElementById('e-fav');if(fav)fav.classList.toggle('active',!!editing.favorite);const skip=document.getElementById('e-skip');if(skip)skip.classList.toggle('active',!!editing.skip);document.getElementById('deleteBtn').style.display=editing.id?'inline-block':'none';document.getElementById('tuneBtn').style.display=editing.id?'inline-block':'none';setTimeout(()=>document.getElementById('e-name').focus(),0)}
function toggleEditingFavorite(){if(!editing)return;editing.favorite=!editing.favorite;const b=document.getElementById('e-fav');if(b)b.classList.toggle('active',!!editing.favorite)}
function toggleEditingSkip(){if(!editing)return;editing.skip=!editing.skip;const b=document.getElementById('e-skip');if(b)b.classList.toggle('active',!!editing.skip)}
function cancelEditor(showBrowser=true){const destination=editorReturnScreen;editing=null;document.getElementById('memEditor').classList.remove('active');document.getElementById('memBrowser').style.display='block';editorReturnScreen='mem';if(destination==='operate'&&showBrowser){showScreen('operate');return}if(showBrowser)renderMemories()}
async function saveEditing(){if(!editing)return;let body={id:editing.id,frequencyHz:Number(document.getElementById('e-freq').value),mode:document.getElementById('e-mode').value,name:document.getElementById('e-name').value,tags:document.getElementById('e-tags').value,notes:document.getElementById('e-notes').value,favorite:!!editing.favorite,skip:!!editing.skip};let r=await fetch('/api/memory/save',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});let t=await r.text();if(!r.ok){alert(t);return}cancelEditor(false);await loadMemories()}
async function tuneEditing(){if(!editing||!editing.id)return;try{await postJson('/api/memory/tune',{id:editing.id});cancelEditor(false);showScreen('operate');workingSignature='';await loadStatus()}catch(e){alert(e.message)}}
async function deleteEditing(){if(!editing||!editing.id)return;if(!confirm('Delete this memory?'))return;let r=await fetch('/api/memory/delete',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({id:editing.id})});let t=await r.text();if(!r.ok){alert(t);return}cancelEditor(false);await loadMemories()}
async function reloadAll(){await Promise.all([loadStatus(),loadMemories()])}
document.getElementById('radioFreq').addEventListener('keydown',e=>{if(e.key==='Enter'){e.preventDefault();setFrequency()}else if(e.key==='Escape'){e.preventDefault();hideDirectEntry()}});
document.addEventListener('keydown',e=>{if(e.key==='Escape'&&document.getElementById('directOverlay').classList.contains('active'))hideDirectEntry()});
applyClientTheme();updateCfgControls();showScreen('operate');reloadAll();connectStateSocket();startStatusFallback();
