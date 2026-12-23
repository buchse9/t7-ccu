#pragma once
// The web page (embedded). German/English, light/dark, ?demo = simulated ride without a device.
#include <Arduino.h>

static const char WEB_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang=de><head><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1">
<title>t7-ccu</title>
<style>
:root{--bg:#0d1014;--card:#171c22;--line:#262d36;--fg:#e8edf2;--dim:#8a96a3;--ok:#2fd06b;--busy:#f2c230;--off:#4a525c;--red:#ff5a5a;--acc:#3d8bff}
@media (prefers-color-scheme: light){:root{--bg:#f3f5f7;--card:#fff;--line:#dde2e8;--fg:#14191f;--dim:#5d6875;--off:#b9c0c8}}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--fg);font:15px/1.4 system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
main{max-width:1000px;margin:0 auto;padding:16px}
header{display:flex;align-items:center;justify-content:space-between;gap:12px;margin-bottom:12px;flex-wrap:wrap}
h1{font-size:20px;margin:0}h1 small{font-weight:400;color:var(--dim);font-size:13px;margin-left:8px}
.lang button{background:none;border:1px solid var(--line);color:var(--dim);border-radius:6px;padding:3px 8px;cursor:pointer}
.lang button.on{color:var(--fg);border-color:var(--acc)}
.banner{background:var(--busy);color:#111;border-radius:10px;padding:10px 14px;margin-bottom:12px;display:none}
.conns{display:grid;grid-template-columns:repeat(auto-fit,minmax(230px,1fr));gap:10px;margin-bottom:14px}
.conn{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:12px 14px;display:flex;align-items:center;gap:12px}
.conn svg{flex:none}.conn .t{flex:1;min-width:0}.conn b{display:block}.conn span{font-size:13px}
.dot{width:12px;height:12px;border-radius:50%;border:2px solid var(--off);flex:none;transition:background .15s}
.dot.on{background:var(--ok);border-color:var(--ok)}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(280px,1fr));gap:10px}
section{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:12px 14px}
h2{font-size:13px;text-transform:uppercase;letter-spacing:.06em;color:var(--dim);margin:0 0 6px}
h2 small{text-transform:none;letter-spacing:0;font-weight:400}
table{width:100%;border-collapse:collapse}td{padding:5px 0;border-top:1px solid var(--line)}tr:first-child td{border-top:0}
td:last-child{text-align:right;font-variant-numeric:tabular-nums;font-weight:600}
.ok{color:var(--ok)}.busy{color:var(--busy)}.off{color:var(--dim)}.red{color:var(--red)}.stale td:last-child{color:var(--dim)}
tr.down td{color:var(--ok)}
details{margin-top:14px;background:var(--card);border:1px solid var(--line);border-radius:12px;padding:12px 14px}
summary{cursor:pointer;font-weight:600}
.set{display:grid;grid-template-columns:repeat(auto-fit,minmax(280px,1fr));gap:14px;margin-top:12px}
.set h3{font-size:14px;margin:0 0 8px}
label{display:block;font-size:13px;color:var(--dim);margin:8px 0 3px}
input,select{width:100%;padding:7px 9px;border-radius:8px;border:1px solid var(--line);background:var(--bg);color:var(--fg);font:inherit}
input[type=checkbox]{width:auto;margin-right:6px}input[type=range]{padding:0}
.chk{display:flex;align-items:center;color:var(--fg);font-size:14px;margin:8px 0}
button.b{margin-top:10px;padding:8px 14px;border-radius:8px;border:0;background:var(--acc);color:#fff;font:inherit;cursor:pointer}
button.b.sec{background:var(--line);color:var(--fg)}button.b.warn{background:var(--red)}
button.b:disabled{opacity:.5;cursor:default}
.dev{display:flex;align-items:center;gap:8px;padding:6px 0;border-top:1px solid var(--line);font-size:14px}.dev:first-child{border-top:0}
.dev input{width:auto}
.msg{font-size:13px;margin-top:8px;min-height:1.2em}
pre{font-size:12px;max-height:220px;overflow:auto;background:var(--bg);border-radius:8px;padding:8px;margin:0;white-space:pre-wrap}
#err{color:var(--red);font-size:13px}
footer{color:var(--dim);font-size:12px;margin-top:14px}
</style></head><body><main>
<header><h1>t7-ccu<small id=meta></small></h1>
 <div class=lang><button data-l=de>DE</button> <button data-l=en>EN</button></div></header>
<div class=banner id=banner></div>
<div class=conns>
 <div class=conn><svg width=28 height=28 viewBox="0 0 24 24" fill=none stroke=currentColor stroke-width=2 id=i1><circle cx=5 cy=17 r=3 /><circle cx=19 cy=17 r=3 /><path d="M5 17l4-6h6l4 6M14 11l1-5h3M10 11v3h4"/></svg>
  <div class=t><b data-t=c_bike></b><span id=s1>–</span></div><div class=dot id=d1></div></div>
 <div class=conn><svg width=28 height=28 viewBox="0 0 24 24" fill=none stroke=currentColor stroke-width=2 id=i2><rect x=3 y=4 width=18 height=13 rx=2 /><path d="M9 21h6M12 17v4"/></svg>
  <div class=t><b data-t=c_tft></b><span id=s2>–</span></div><div class=dot id=d2></div></div>
 <div class=conn><svg width=28 height=28 viewBox="0 0 24 24" fill=none stroke=currentColor stroke-width=2 id=i3><path d="M2 9a15 15 0 0 1 20 0M5 12.5a10 10 0 0 1 14 0M8.5 16a5 5 0 0 1 7 0"/><circle cx=12 cy=19.5 r=1 fill=currentColor /></svg>
  <div class=t><b data-t=c_wifi></b><span id=s3>–</span></div><div class=dot id=d3></div></div>
</div>
<div class=grid>
 <section><h2 data-t=h_ride></h2><table id=ride></table></section>
 <section><h2 data-t=h_engine></h2><table id=engine></table></section>
 <section><h2 data-t=h_keys></h2><table id=keys></table></section>
 <section><h2 data-t=h_air></h2><table id=air></table></section>
 <section><h2 data-t=h_mix></h2><table id=mix></table></section>
 <section><h2 data-t=h_ecu></h2><table id=ecu></table></section>
 <section><h2><span data-t=h_sw></span> <small data-t=h_sw_note></small></h2><table id=sw></table></section>
 <section><h2 data-t=h_sys></h2><table id=sys></table></section>
</div>
<details id=settings><summary data-t=settings></summary>
 <label data-t=s_pw></label><input id=pw type=password autocomplete=current-password>
 <div class=msg id=pwmsg></div>
 <div class=set>
  <div><h3 data-t=s_pair></h3>
   <div class=msg id=pairstate></div>
   <div id=devs></div>
   <label data-t=s_passkey></label><input id=passkey inputmode=numeric maxlength=6 placeholder=000000>
   <button class=b id=bsearch data-t=s_search></button> <button class=b id=bpair data-t=s_pairbtn></button>
   <button class="b sec" id=bforget data-t=s_forget></button>
   <div class=msg id=pairmsg></div></div>
  <div><h3 data-t=s_dev></h3>
   <label data-t=s_lang></label><select id=lang><option value=de>Deutsch</option><option value=en>English</option></select>
   <div class=chk><input type=checkbox id=ccuon><span data-t=s_ccuon></span></div>
   <div class=chk><input type=checkbox id=phone><span data-t=s_phone></span></div>
   <label><span data-t=s_bright></span> <span id=brv></span></label><input type=range id=bright min=5 max=255>
   <label data-t=s_off></label><input type=number id=dispoff min=0 max=3600>
   <label data-t=s_rot></label><select id=rot><option value=0>0°</option><option value=2>180°</option></select>
   <label data-t=s_tz></label><select id=tz><option value="CET-1CEST,M3.5.0,M10.5.0/3">Europe/Berlin (CET)</option><option value="GMT0BST,M3.5.0/1,M10.5.0">Europe/London (GMT)</option><option value="EET-2EEST,M3.5.0/3,M10.5.0/4">Europe/Helsinki (EET)</option><option value="UTC0">UTC</option><option value="EST5EDT,M3.2.0,M11.1.0">America/New_York (EST)</option><option value="PST8PDT,M3.2.0,M11.1.0">America/Los_Angeles (PST)</option><option value="AEST-10AEDT,M10.1.0,M4.1.0/3">Australia/Sydney (AEST)</option></select>
   <button class=b id=bsave data-t=s_save></button><div class=msg id=savemsg></div></div>
  <div><h3 data-t=s_wifi></h3>
   <label>SSID</label><input id=ssid autocomplete=off>
   <label data-t=s_wpass></label><input id=wpass type=password autocomplete=new-password>
   <button class=b id=bwifi data-t=s_wifisave></button><div class=msg id=wifimsg></div>
   <h3 style="margin-top:16px" data-t=s_devpw></h3>
   <label data-t=s_newpw></label><input id=newpw type=password minlength=8 maxlength=16 autocomplete=new-password>
   <button class=b id=bnewpw data-t=s_pwsave></button> <button class="b sec" id=breboot data-t=s_reboot></button>
   <div class=msg id=pwchg></div></div>
  <div><h3 data-t=s_log></h3><pre id=log></pre></div>
 </div>
</details>
<p id=err></p>
<footer><span data-t=foot></span> · <a href="https://github.com/buchse9/t7-ccu" style="color:inherit">github.com/buchse9/t7-ccu</a></footer>
</main><script>
const L={de:{c_bike:'Motorrad · CCU',c_tft:'TFT · Lenkertasten',c_wifi:'WLAN',h_ride:'Fahrt',h_engine:'Motor',h_keys:'Lenkertasten',h_air:'Gas & Luft',h_mix:'Gemisch',h_ecu:'Steuergerät',h_sw:'Schalter',h_sw_note:'(Bremse meldet die T700 nicht)',h_sys:'System',
settings:'Einstellungen',s_pw:'Gerätepasswort (steht auf dem Display unter System)',s_pair:'Motorrad koppeln',s_passkey:'Passkey (6 Ziffern, nur für die Erstkopplung)',s_search:'Suchen',s_pairbtn:'Koppeln',s_forget:'Motorrad vergessen',
s_dev:'Gerät',s_lang:'Sprache',s_ccuon:'Verbindung zum Motorrad',s_phone:'Handy-Emulation (nötig für die Lenkertasten)',s_bright:'Helligkeit',s_off:'Display aus nach (Sekunden, 0 = nie)',s_rot:'Drehung',s_tz:'Zeitzone (Uhrzeit fürs TFT)',s_save:'Speichern',
s_wifi:'WLAN',s_wpass:'Passwort',s_wifisave:'Speichern und neu starten',s_devpw:'Gerätepasswort ändern',s_newpw:'Neues Passwort (8–16 Zeichen)',s_pwsave:'Ändern und neu starten',s_reboot:'Neu starten',s_log:'Ereignisse',
foot:'Ténéré-700-Daten über die CCU',
off:'aus',on:'an',searching:'sucht CCU (Zündung aus?)',connecting:'verbindet …',connected:'verbunden',logged:'angemeldet',notset:'nicht eingerichtet – Einstellungen öffnen',ccuoff:'aus (frei für Y-Connect)',
pairopen:'Kopplung offen – Zündung an, noch {s} s',music:'Musikmodus – Tasten kommen an',nomusic:'kein Musikmodus – am TFT Musik wählen',disc:'getrennt',hotspot:'Setup-Hotspot',
setupbanner:'Einrichtung: zuerst unten unter Einstellungen das WLAN eintragen.',noconn:'Keine Verbindung zum Stick …',
rpm:'Drehzahl',speed:'Tempo',gear:'Gang',mode:'Fahrmodus',odo:'Kilometerstand (ECU)',engine:'Motor läuft seit',age:'Daten von vor',coolant:'Kühlwasser',intake:'Ansaugluft',batt:'Batterie',load:'Motorlast',ign:'Zündzeitpunkt',inj:'Einspritzzeit',isc:'Leerlaufsteller',
grip:'Gasgriff',thr:'Drosselklappe',apsv:'Gasgriff-Sensor',tpsv:'Drosselklappen-Sensor',map:'Saugrohrdruck 1 / 2',baro:'Luftdruck',alt:'Höhe (aus Luftdruck)',tilt:'Kipp-/Öldrucksensor',
o2:'Lambdasonde 1 / 2',o2c:'Lambda-Regelung',trims:'Korrektur kurz 1 / 2',triml:'Korrektur lang 1 / 2',fuelsys:'Kraftstoffsystem',secair:'Sekundärluft',raw:'Rohwert',
dtc:'Fehler (FI)',none:'keine',mil:'km / Zeit seit Fehlerlampe',vin:'Fahrgestellnummer',model:'Modell / Software',ecus:'Betriebszeit ECU',cycles:'Zündzyklen',
tftv:'TFT-Ansicht',total:'Drücke gesamt',k_up:'hoch',k_down:'runter',k_left:'links',k_right:'rechts',k_ok:'OK',
battery:'Akku',charging:'lädt',ssid:'WLAN',signal:'Signal',ip:'IP',ram:'RAM frei',psram:'PSRAM frei',fw:'Firmware',up:'Laufzeit',reset:'Letzter Neustart',
sw:['Hydraulik','Gas','Parken','Override','Bremse','Schaltschalter'],
pw_ok:'Passwort ok',pw_bad:'Passwort falsch',saved:'Gespeichert',restart:'Gespeichert – der Stick startet neu …',nodev:'Noch kein Motorrad gefunden. Zündung an und „Suchen“.',choose:'Bitte ein Motorrad auswählen.',
pair_done:'Gekoppelt ✓',pair_to:'Kopplung abgelaufen – erneut versuchen',pair_idle:'',configured:'Eingerichtet: {n}',forgot:'Motorrad vergessen',fail:'Fehler: {e}'},
en:{c_bike:'Motorcycle · CCU',c_tft:'TFT · handlebar keys',c_wifi:'WiFi',h_ride:'Ride',h_engine:'Engine',h_keys:'Handlebar keys',h_air:'Throttle & air',h_mix:'Mixture',h_ecu:'ECU',h_sw:'Switches',h_sw_note:'(the T700 does not report the brake)',h_sys:'System',
settings:'Settings',s_pw:'Device password (shown on the display under System)',s_pair:'Pair motorcycle',s_passkey:'Passkey (6 digits, first pairing only)',s_search:'Search',s_pairbtn:'Pair',s_forget:'Forget motorcycle',
s_dev:'Device',s_lang:'Language',s_ccuon:'Connection to the motorcycle',s_phone:'Phone emulation (needed for the handlebar keys)',s_bright:'Brightness',s_off:'Display off after (seconds, 0 = never)',s_rot:'Rotation',s_tz:'Time zone (clock for the TFT)',s_save:'Save',
s_wifi:'WiFi',s_wpass:'Password',s_wifisave:'Save and restart',s_devpw:'Change device password',s_newpw:'New password (8–16 characters)',s_pwsave:'Change and restart',s_reboot:'Restart',s_log:'Events',
foot:'Ténéré 700 data via the CCU',
off:'off',on:'on',searching:'searching for the CCU (ignition off?)',connecting:'connecting …',connected:'connected',logged:'logged in',notset:'not set up – open the settings',ccuoff:'off (free for Y-Connect)',
pairopen:'pairing open – ignition on, {s} s left',music:'music screen – keys are coming in',nomusic:'no music screen – select music on the TFT',disc:'disconnected',hotspot:'setup hotspot',
setupbanner:'Setup: first enter your WiFi below under Settings.',noconn:'No connection to the stick …',
rpm:'RPM',speed:'Speed',gear:'Gear',mode:'Riding mode',odo:'Odometer (ECU)',engine:'Engine running for',age:'Data age',coolant:'Coolant',intake:'Intake air',batt:'Battery',load:'Engine load',ign:'Ignition timing',inj:'Injection time',isc:'Idle control valve',
grip:'Throttle grip',thr:'Throttle valve',apsv:'Grip sensor',tpsv:'Throttle valve sensor',map:'Manifold pressure 1 / 2',baro:'Air pressure',alt:'Altitude (from air pressure)',tilt:'Tilt/oil pressure sensor',
o2:'Lambda sensor 1 / 2',o2c:'Lambda control',trims:'Short trim 1 / 2',triml:'Long trim 1 / 2',fuelsys:'Fuel system',secair:'Secondary air',raw:'Raw value',
dtc:'Fault (FI)',none:'none',mil:'km / time since MIL',vin:'VIN',model:'Model / software',ecus:'ECU operating time',cycles:'Ignition cycles',
tftv:'TFT screen',total:'Presses total',k_up:'up',k_down:'down',k_left:'left',k_right:'right',k_ok:'OK',
battery:'Battery',charging:'charging',ssid:'WiFi',signal:'Signal',ip:'IP',ram:'Free RAM',psram:'Free PSRAM',fw:'Firmware',up:'Uptime',reset:'Last reset',
sw:['Hydraulic','Throttle','Parking','Override','Brake','Shift switch'],
pw_ok:'Password ok',pw_bad:'Wrong password',saved:'Saved',restart:'Saved – the stick restarts …',nodev:'No motorcycle found yet. Ignition on and “Search”.',choose:'Please select a motorcycle.',
pair_done:'Paired ✓',pair_to:'Pairing timed out – try again',pair_idle:'',configured:'Set up: {n}',forgot:'Motorcycle forgotten',fail:'Error: {e}'}};
const $=id=>document.getElementById(id);
const DEMO=location.search.includes('demo');
let lang=localStorage.getItem('lang')||(navigator.language||'de').slice(0,2);if(!L[lang])lang='en';
const t=(k,v)=>{let s=L[lang][k]??k;if(v)for(const x in v)s=s.replace('{'+x+'}',v[x]);return s;};
const n=(v,d=0)=>Number(v).toLocaleString(lang==='de'?'de-DE':'en-GB',{minimumFractionDigits:d,maximumFractionDigits:d});
const esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const hex=(v,w=2)=>'0x'+Number(v).toString(16).padStart(w,'0');
function applyLang(){document.documentElement.lang=lang;document.querySelectorAll('[data-t]').forEach(e=>e.textContent=t(e.dataset.t));
 document.querySelectorAll('.lang button').forEach(b=>b.classList.toggle('on',b.dataset.l===lang));}
document.querySelectorAll('.lang button').forEach(b=>b.onclick=()=>{lang=b.dataset.l;localStorage.setItem('lang',lang);applyLang();if(last.s)render(last.s);});
function rows(id,list,cls=''){$(id).className=cls;$(id).innerHTML=list.filter(Boolean).map(r=>`<tr class="${r[2]||''}"><td>${esc(r[0])}</td><td>${r[1]}</td></tr>`).join('');}
function conn(i,text,cls,act){$('s'+i).textContent=text;$('s'+i).className=cls;$('i'+i).setAttribute('class',cls);$('d'+i).classList.toggle('on',act);}
const hms=s=>{s=Math.round(s);const h=Math.floor(s/3600),m=Math.floor(s/60)%60;return h?`${n(h)} h ${m} min`:`${m} min ${s%60} s`;};
const pct=x=>(x>0?'+':'')+n(x,1)+' %';
const last={};
function moved(k,v){const m=last[k]!==undefined&&v!==last[k];last[k]=v;return m;}
function render(s){
 last.s=s;
 const c=s.ccu,w=s.wifi,y=s.sys,v=s.veh,k=s.keys,tf=s.tft,st=v.fresh?'':'stale';
 const banner=$('banner');banner.style.display=w.setup?'block':'none';banner.textContent=t('setupbanner');
 if(w.setup)$('settings').open=true;
 conn(1,c.pair===1?t('pairopen',{s:c.pair_left}):!c.configured?t('notset'):!c.enabled?t('ccuoff'):c.logged_in?t('logged'):c.connected?t('connected'):c.busy?t('connecting'):t('searching'),
  c.pair===1||!c.configured?'busy':!c.enabled?'off':c.logged_in?'ok':c.connected||c.busy?'busy':'off',moved('ccu',c.frames));
 conn(2,!tf.active?'–':tf.music?t('music'):t('nomusic'),!tf.active?'off':tf.music?'ok':'busy',moved('keys',k.total));
 conn(3,w.sta?`${w.ssid} · ${w.rssi} dBm`:w.setup?t('hotspot'):t('disc'),w.sta?'ok':w.setup?'busy':'off',moved('wifi',w.act));
 $('meta').textContent=`v${s.fw}`;
 const alt=v.baro>50?Math.round(44330*(1-Math.pow(v.baro/101.325,1/5.255))):null;
 rows('ride',[[t('rpm'),n(v.rpm)+(lang==='de'?' U/min':' rpm')],[t('speed'),n(v.kmh)+' km/h'],[t('gear'),v.gear||'N'],[t('mode'),v.mode],
  [t('odo'),n(v.km,1)+' km'],[t('engine'),v.rpm?hms(v.engine_s):'–'],[t('age'),v.age_ms?n(v.age_ms/1000,1)+' s':'–']],st);
 rows('engine',[[t('coolant'),v.coolant+' °C',v.coolant>=105?'red':''],[t('intake'),v.intake+' °C'],[t('batt'),n(v.batt,2)+' V'],
  [t('load'),n(v.load,1)+' %'],[t('ign'),v.ign+' °'],[t('inj'),n(v.inj_ms,1)+' ms'],[t('isc'),n(v.isc,1)+' %']],st);
 const AR={128:'↑',64:'↓',32:'←',16:'→',8:'OK'};
 rows('keys',[[t('tftv'),!tf.active?'–':tf.music?t('music').split(' –')[0]:hex(tf.mode),tf.active&&!tf.music?'busy':''],
  ...k.list.map(e=>[t('k_'+e.name),`${AR[e.bit]} · ${n(e.count)}×`,e.down?'down':'']),[t('total'),n(k.total)]]);
 rows('air',[[t('grip'),n(v.grip,1)+' %'],[t('thr'),n(v.throttle,1)+' %'],[t('apsv'),n(v.aps_v,2)+' V'],[t('tpsv'),n(v.tps_v,2)+' V'],
  [t('map'),n(v.map1,1)+' / '+n(v.map2,1)+' kPa'],[t('baro'),n(v.baro,1)+' kPa'],[t('alt'),alt===null?'–':'≈ '+n(alt)+' m'],[t('tilt'),n(v.tilt_v,2)+' V']],st);
 rows('mix',[[t('o2'),n(v.o2_1,2)+' / '+n(v.o2_2,2)+' V'],[t('o2c'),pct(v.o2_ctrl)],[t('trims'),pct(v.trim_s1)+' / '+pct(v.trim_s2)],
  [t('triml'),pct(v.trim_l1)+' / '+pct(v.trim_l2)],[t('fuelsys'),hex(v.fuel_sys)],[t('secair'),v.sec_air]],st);
 rows('ecu',[[t('dtc'),v.dtc_count?v.dtc_count+' · '+hex(v.dtc,4):t('none'),v.dtc_count?'red':''],[t('mil'),v.ecu_info?n(v.km_mil)+' km / '+n(v.time_mil):'–'],
  [t('vin'),esc(v.vin||'–')],[t('model'),v.ecu_info?esc(v.ecu_model)+' / '+esc(v.ecu_sw):'–'],[t('ecus'),v.ecu_info?hms(v.ecu_s):'–'],
  [t('cycles'),v.ecu_info?n(v.ign_cycles):'–'],['F701 / F702 (?)',v.ecu_info?n(v.f701,2)+' / '+n(v.f702,2):'–']]);
 rows('sw',L[lang].sw.map((x,i)=>[x,(v.sw>>i)&1?t('on'):t('off'),(v.sw>>i)&1?'down':'']).concat([[t('raw'),hex(v.sw)]]),st);
 rows('sys',[[t('battery'),`${y.battery} % · ${n(y.mv/1000,2)} V${y.charging?' · '+t('charging'):''}`,y.battery<20?'red':''],
  [t('ssid'),w.sta?esc(w.ssid):'–'],[t('signal'),w.sta?w.rssi+' dBm':'–'],[t('ip'),w.ip||'–'],[t('ram'),`${n(y.heap/1024)} KB`],
  [t('psram'),n(y.psram/1048576,1)+' MB'],[t('fw'),`${s.fw} · ${n(y.app/1048576,2)} / ${n(y.appmax/1048576,1)} MB`],[t('up'),hms(s.up)],[t('reset'),esc(s.reset)]]);
 // settings fields (only fill once, so typing is not overwritten)
 if(!last.filled){last.filled=1;$('lang').value=s.lang;$('ccuon').checked=c.enabled;$('phone').checked=c.phone;$('bright').value=y.brightness;$('brv').textContent=y.brightness;
  $('dispoff').value=y.display_off;$('rot').value=y.rotation;if(y.tz)$('tz').value=y.tz;$('ssid').value=w.ssid||'';}
 const ps=$('pairstate');ps.textContent=c.pair===1?t('pairopen',{s:c.pair_left}):c.pair===2?t('pair_done'):c.pair===3?t('pair_to'):c.configured?t('configured',{n:c.name}):'';
 ps.className='msg '+(c.pair===2?'ok':c.pair===3?'red':c.pair===1?'busy':'');
}
async function tick(){
 if(DEMO){render(demo());return;}
 try{const r=await fetch('/api/status',{cache:'no-store'});render(await r.json());$('err').textContent='';}
 catch(e){$('err').textContent=t('noconn');}
 if($('settings').open){try{const r=await fetch('/api/log',{cache:'no-store'});const j=await r.json();$('log').textContent=j.lines.slice(-20).join('\n');}catch(e){}}
}
// ---------- settings ----------
$('pw').value=sessionStorage.getItem('pw')||'';
async function api(path,body,method='POST'){
 if(DEMO)return {ok:false,error:'demo'};
 const pw=$('pw').value;sessionStorage.setItem('pw',pw);
 const r=await fetch(path,{method,headers:{'X-Password':pw,'Content-Type':'application/json'},body:method==='POST'?JSON.stringify(body||{}):undefined});
 const j=await r.json().catch(()=>({ok:false,error:r.status}));
 $('pwmsg').textContent=r.status===401?t('pw_bad'):'';$('pwmsg').className='msg '+(r.status===401?'red':'');
 return j;
}
const say=(id,ok,text)=>{$(id).textContent=text;$(id).className='msg '+(ok?'ok':'red');};
let scanTimer=null,selected=null;
async function scan(){const j=await api('/api/scan',null,'GET');if(!j.devices)return;
 $('devs').innerHTML=j.devices.length?j.devices.map(d=>`<label class=dev><input type=radio name=dev value="${esc(d.addr)}" data-name="${esc(d.name)}" ${selected===d.addr?'checked':''}> ${esc(d.name)} <span class=off>${d.rssi} dBm</span></label>`).join(''):`<div class=off>${t('nodev')}</div>`;
 document.querySelectorAll('input[name=dev]').forEach(r=>r.onchange=()=>selected=r.value);
 if(j.pair!==1){clearInterval(scanTimer);scanTimer=null;}}
$('bsearch').onclick=async()=>{const j=await api('/api/pair',{});if(j.ok){say('pairmsg',true,'');clearInterval(scanTimer);scanTimer=setInterval(scan,2000);scan();}else say('pairmsg',false,t('fail',{e:j.error}));};
$('bpair').onclick=async()=>{const r=document.querySelector('input[name=dev]:checked');if(!r){say('pairmsg',false,t('choose'));return;}
 const j=await api('/api/pair',{addr:r.value,name:r.dataset.name,passkey:$('passkey').value.trim()});say('pairmsg',j.ok,j.ok?t('saved'):t('fail',{e:j.error}));};
$('bforget').onclick=async()=>{const j=await api('/api/forget',{});say('pairmsg',j.ok,j.ok?t('forgot'):t('fail',{e:j.error}));};
$('bright').oninput=()=>$('brv').textContent=$('bright').value;
$('bsave').onclick=async()=>{const j=await api('/api/settings',{lang:$('lang').value,ccu_enabled:$('ccuon').checked,phone:$('phone').checked,
 brightness:+$('bright').value,display_off:+$('dispoff').value,rotation:+$('rot').value,tz:$('tz').value});say('savemsg',j.ok,j.ok?t('saved'):t('fail',{e:j.error}));
 if(j.ok){lang=$('lang').value;localStorage.setItem('lang',lang);applyLang();}};
$('bwifi').onclick=async()=>{const j=await api('/api/wifi',{ssid:$('ssid').value,pass:$('wpass').value});say('wifimsg',j.ok,j.ok?t('restart'):t('fail',{e:j.error}));};
$('bnewpw').onclick=async()=>{const j=await api('/api/password',{new:$('newpw').value});say('pwchg',j.ok,j.ok?t('restart'):t('fail',{e:j.error}));if(j.ok)sessionStorage.setItem('pw',$('newpw').value);};
$('breboot').onclick=async()=>{const j=await api('/api/reboot',{});say('pwchg',j.ok,j.ok?t('restart'):t('fail',{e:j.error}));};
// ---------- demo: simulated ride ----------
let dt0=Date.now(),dk=0,dkeys=[0,0,0,0,0],dlast=0;
function demo(){const T=(Date.now()-dt0)/1000,ph=T%40,acc=ph<12?ph/12:ph<26?1:ph<32?1-(ph-26)/6:0.15;
 const gear=ph<3?1:ph<7?2:ph<12?3:ph<26?5:ph<30?3:ph<33?2:1;const kmh=Math.round(acc*105+(ph<33?8:0));
 const rpm=Math.round(1400+acc*5200+Math.sin(T*3)*120);const down=(Math.floor(T)%9===4)?[128,64,32,16,8][Math.floor(T/9)%5]:0;
 if(down&&down!==dlast){dkeys[[128,64,32,16,8].indexOf(down)]++;dk++;}dlast=down;
 return {fw:'0.1.0',up:Math.round(T)+3600,reset:'power-on',lang,
  ccu:{configured:true,name:'YCCU_DEMO',enabled:true,phone:true,connected:true,logged_in:true,busy:true,frames:Math.round(T*10),pair:0,pair_left:0},
  tft:{active:true,music:true,mode:24},wifi:{sta:true,setup:false,ssid:'garage',rssi:-58,ip:'192.168.1.50',act:Math.round(T)},
  sys:{heap:142000,minheap:139000,psram:8290000,app:2480000,appmax:3932160,battery:96,mv:4080,charging:true,brightness:90,display_off:60,rotation:0,tz:'CET-1CEST,M3.5.0,M10.5.0/3'},
  veh:{fresh:true,age_ms:80,rpm,kmh,gear,mode:1,km:4123.4+T*kmh/3600,engine_s:T+600,coolant:Math.round(86+acc*9),intake:24,batt:14.1,load:acc*92,
   ign:Math.round(12+acc*20),inj_ms:2+acc*6,isc:acc<0.2?14:0,grip:acc*88,throttle:acc*84,aps_v:0.6+acc*3.4,tps_v:0.6+acc*3.2,map1:38+acc*60,map2:38+acc*60,baro:94.6,
   tilt_v:0.59,o2_1:0.1+0.7*(Math.sin(T*7)>0),o2_2:0,o2_ctrl:Math.sin(T*2)*4,trim_s1:Math.sin(T*1.3)*3,trim_l1:2.3,trim_s2:0,trim_l2:0,fuel_sys:2,sec_air:0,
   sw:acc>0.1?2:0,dtc_count:0,dtc:0,ecu_info:true,vin:'(demo)',ecu_sw:'12345678',ecu_model:'D081',ecu_s:360000+T,ign_cycles:500,km_mil:0,time_mil:0,f701:0,f702:0},
  keys:{total:dk,list:[['up',128],['down',64],['left',32],['right',16],['ok',8]].map((e,i)=>({name:e[0],bit:e[1],down:down===e[1],count:dkeys[i]}))}};}
applyLang();tick();setInterval(tick,DEMO?250:1000);
</script></body></html>)HTML";
