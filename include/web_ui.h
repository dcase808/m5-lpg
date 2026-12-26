#pragma once

#include <pgmspace.h>

// Mobile-first Polish Web UI for Dodge Journey 3.6 ERB V6 + STAG 300-6 QMAX PLUS
// Stored in Flash (PROGMEM) - zero external CDN dependencies (100% offline in car)
static const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="pl">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>M5 FuelTrim • 3.6 ERB / STAG QMAX+</title>
<style>
:root{
  --bg:#0b111b;--card:#131c2b;--card2:#1a2538;--bd:#26344d;
  --tx:#f1f5f9;--mut:#94a3b8;
  --ok:#22c55e;--lean:#ef4444;--lean2:#f97316;--rich:#3b82f6;--rich2:#38bdf8;--ol:#eab308;
  --lpg:#10b981;--pb:#f59e0b;
}
*{box-sizing:border-box;margin:0;padding:0;-webkit-tap-highlight-color:transparent}
body{font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;background:var(--bg);color:var(--tx);font-size:15px;line-height:1.35;padding-bottom:72px}
.wrap{max-width:760px;margin:0 auto;padding:10px}
header{position:sticky;top:0;z-index:20;background:rgba(11,17,27,.95);backdrop-filter:blur(8px);border-bottom:1px solid var(--bd);padding:8px 12px;display:flex;align-items:center;justify-content:space-between;gap:8px}
.brand{font-weight:800;font-size:15px;letter-spacing:.3px;display:flex;align-items:center;gap:6px}
.brand small{color:var(--mut);font-weight:600;font-size:11px;display:block}
.hdr-r{display:flex;align-items:center;gap:6px}
.pill{padding:4px 9px;border-radius:999px;font-size:11px;font-weight:800;border:1px solid var(--bd);background:var(--card2);color:var(--mut)}
.pill.ok{background:rgba(34,197,94,.18);color:#86efac;border-color:rgba(34,197,94,.4)}
.pill.rec{background:rgba(239,68,68,.22);color:#fca5a5;border-color:rgba(239,68,68,.5);animation:pulse 1.3s infinite}
.pill.demo{background:rgba(234,179,8,.2);color:#fde047;border-color:rgba(234,179,8,.45)}
@keyframes pulse{0%,100%{opacity:1}50%{opacity:.45}}
.card{background:var(--card);border:1px solid var(--bd);border-radius:14px;padding:12px;margin-bottom:10px}
.card h3{font-size:13px;text-transform:uppercase;letter-spacing:.6px;color:var(--mut);margin-bottom:8px;display:flex;justify-content:space-between;align-items:center}
.banner{border-radius:14px;padding:14px 12px;text-align:center;margin-bottom:10px;border:2px solid var(--bd);background:var(--card2);transition:background .2s,border-color .2s}
.banner .st{font-size:30px;font-weight:900;letter-spacing:.6px}
.banner .sub{font-size:13px;margin-top:4px;opacity:.92}
.banner.s-ok{background:linear-gradient(135deg,#064e3b,#14532d);border-color:var(--ok)}
.banner.s-lean{background:linear-gradient(135deg,#7f1d1d,#9a3412);border-color:var(--lean)}
.banner.s-lean-s{background:linear-gradient(135deg,#7c2d12,#78350f);border-color:var(--lean2)}
.banner.s-rich{background:linear-gradient(135deg,#1e3a8a,#1d4ed8);border-color:var(--rich)}
.banner.s-rich-s{background:linear-gradient(135deg,#0c4a6e,#1e3a8a);border-color:var(--rich2)}
.banner.s-ol{background:linear-gradient(135deg,#713f12,#854d0e);border-color:var(--ol)}
.seg{display:grid;grid-template-columns:1fr 1fr;gap:6px;margin-bottom:10px}
.seg button{padding:11px 8px;border-radius:10px;border:2px solid var(--bd);background:var(--card);color:var(--mut);font-weight:800;font-size:14px;cursor:pointer}
.seg button.act-lpg{background:rgba(16,185,129,.22);border-color:var(--lpg);color:#6ee7b7}
.seg button.act-pb{background:rgba(245,158,11,.22);border-color:var(--pb);color:#fcd34d}
.bar-wrap{position:relative;height:28px;border-radius:14px;background:linear-gradient(90deg,#1d4ed8 0%,#0ea5e9 34%,#16a34a 42%,#16a34a 58%,#f97316 66%,#dc2626 100%);margin:6px 0 4px;border:1px solid rgba(255,255,255,.15)}
.bar-mid{position:absolute;left:50%;top:0;bottom:0;width:2px;background:rgba(255,255,255,.7)}
.mk{position:absolute;top:-4px;width:14px;height:36px;margin-left:-7px;border-radius:5px;border:2px solid #fff;font-size:9px;font-weight:900;display:flex;align-items:center;justify-content:center;color:#000;transition:left .18s}
.mk.b1{background:#f8fafc;z-index:3}
.mk.b2{background:#fde047;z-index:2;top:2px;height:24px}
.bar-lbl{display:flex;justify-content:space-between;font-size:11px;color:var(--mut);font-weight:700}
.banks{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-bottom:10px}
.bank{background:var(--card);border:1px solid var(--bd);border-radius:12px;padding:10px}
.bank .bh{display:flex;justify-content:space-between;align-items:center;font-size:12px;font-weight:800;color:var(--mut);margin-bottom:6px}
.bank .tot{font-size:26px;font-weight:900;line-height:1.1;margin-bottom:6px}
.bank .kv{display:flex;justify-content:space-between;font-size:13px;padding:2px 0;border-top:1px solid rgba(255,255,255,.06)}
.diff-bar{display:flex;justify-content:space-between;align-items:center;padding:8px 10px;border-radius:10px;background:var(--card2);border:1px solid var(--bd);font-size:13px;margin-bottom:10px}
.diff-bar.warn{background:rgba(249,115,22,.18);border-color:var(--lean2);color:#fed7aa}
.grid3{display:grid;grid-template-columns:repeat(3,1fr);gap:7px}
.m{background:var(--card2);border:1px solid var(--bd);border-radius:10px;padding:8px;text-align:center}
.m .k{font-size:11px;color:var(--mut);font-weight:700}
.m .v{font-size:17px;font-weight:800;margin-top:2px}
.m .u{font-size:11px;color:var(--mut)}
.btns{display:flex;flex-wrap:wrap;gap:7px}
.btn{flex:1;min-width:110px;padding:10px 12px;border-radius:10px;border:1px solid var(--bd);background:var(--card2);color:var(--tx);font-weight:700;font-size:13px;cursor:pointer;text-align:center}
.btn.pri{background:#2563eb;border-color:#3b82f6;color:#fff}
.btn.grn{background:#15803d;border-color:#22c55e;color:#fff}
.btn.red{background:#b91c1c;border-color:#ef4444;color:#fff}
.btn.sm{flex:0 0 auto;min-width:auto;padding:6px 10px;font-size:12px}
canvas{width:100%;height:175px;background:#080d16;border-radius:10px;border:1px solid var(--bd);display:block}
.hm-tabs{display:flex;flex-wrap:wrap;gap:5px;margin-bottom:8px}
.hm-tabs button{padding:6px 9px;border-radius:8px;border:1px solid var(--bd);background:var(--card2);color:var(--mut);font-size:12px;font-weight:700;cursor:pointer}
.hm-tabs button.act{background:#2563eb;border-color:#60a5fa;color:#fff}
.tbl-wrap{overflow-x:auto}
table.hm{width:100%;border-collapse:collapse;font-size:12px;text-align:center}
table.hm th,table.hm td{border:1px solid var(--bd);padding:6px 3px}
table.hm th{background:var(--card2);color:var(--mut);font-weight:700;font-size:11px}
table.hm td .n{display:block;font-size:9px;opacity:.75;font-weight:400}
.file-row{display:flex;justify-content:space-between;align-items:center;gap:8px;padding:9px;border:1px solid var(--bd);border-radius:10px;background:var(--card2);margin-bottom:7px;flex-wrap:wrap}
.file-row .fn{font-weight:700;font-size:13px;word-break:break-all}
.file-row .fs{font-size:11px;color:var(--mut)}
.form-row{margin-bottom:10px}
.form-row label{display:block;font-size:12px;color:var(--mut);margin-bottom:4px;font-weight:700}
.form-row input,.form-row select{width:100%;padding:9px 10px;border-radius:8px;border:1px solid var(--bd);background:#090f19;color:var(--tx);font-size:14px}
.chk{display:flex;align-items:center;gap:8px;margin-bottom:10px;font-size:14px}
.chk input{width:18px;height:18px}
nav.bnav{position:fixed;left:0;right:0;bottom:0;z-index:25;background:rgba(15,23,42,.98);border-top:1px solid var(--bd);display:grid;grid-template-columns:repeat(4,1fr)}
nav.bnav button{padding:10px 4px;border:none;background:none;color:var(--mut);font-size:11px;font-weight:800;cursor:pointer}
nav.bnav button.act{color:#60a5fa;border-top:2px solid #3b82f6}
.tab{display:none}
.tab.act{display:block}
.overlay{position:fixed;inset:0;z-index:50;background:rgba(7,11,18,.96);display:flex;align-items:center;justify-content:center;padding:16px}
.login-box{width:100%;max-width:340px;background:var(--card);border:1px solid var(--bd);border-radius:16px;padding:20px}
.login-box h2{font-size:19px;margin-bottom:4px}
.login-box p{font-size:13px;color:var(--mut);margin-bottom:14px}
.err{color:#fca5a5;font-size:13px;margin:6px 0;min-height:18px}
.hint{font-size:12px;color:var(--mut);background:var(--card2);border-left:3px solid #3b82f6;padding:8px 10px;border-radius:6px;margin-top:8px}
.c-ok{color:#4ade80}.c-lean{color:#f87171}.c-rich{color:#60a5fa}.c-ol{color:#facc15}
.hidden{display:none!important}
</style>
</head>
<body>

<div id="loginOv" class="overlay hidden">
  <div class="login-box">
    <h2>M5 FuelTrim • 3.6 ERB</h2>
    <p>Zaloguj sie aby zobaczyc korekty na zywo i pobrac logi jazdy pod STAG 300-6 QMAX+</p>
    <div class="form-row"><label>Uzytkownik</label><input id="lUser" autocomplete="username" value="admin"></div>
    <div class="form-row"><label>Haslo</label><input id="lPass" type="password" autocomplete="current-password"></div>
    <div id="lErr" class="err"></div>
    <button class="btn pri" style="width:100%" onclick="doLogin()">Zaloguj</button>
  </div>
</div>

<header>
  <div class="brand">
    <span>M5 FuelTrim<small>3.6 ERB V6 • STAG QMAX+</small></span>
  </div>
  <div class="hdr-r">
    <span id="pEcu" class="pill">CAN...</span>
    <span id="pRec" class="pill">STOP</span>
    <button id="btnOut" class="btn sm hidden" onclick="doLogout()">Wyloguj</button>
  </div>
</header>

<div class="wrap">

<!-- TAB 1: NA ZYWO -->
<section id="tab-live" class="tab act">
  <div id="banner" class="banner">
    <div id="bState" class="st">LACZENIE...</div>
    <div id="bDetail" class="sub">Oczekiwanie na dane z ECU OBD-II</div>
  </div>

  <div class="seg">
    <button id="btnLpg" class="act-lpg" onclick="setFuel('LPG')">GAZ (LPG)</button>
    <button id="btnPb" onclick="setFuel('PB')">BENZYNA (PB)</button>
  </div>

  <div class="card">
    <h3>Korekta calkowita (STFT + LTFT) <span id="bLoop">--</span></h3>
    <div class="bar-wrap">
      <div class="bar-mid"></div>
      <div id="mkB2" class="mk b2" style="left:50%">2</div>
      <div id="mkB1" class="mk b1" style="left:50%">1</div>
    </div>
    <div class="bar-lbl">
      <span>-25% BOGATO (odejmij)</span>
      <span>0% OK</span>
      <span>+25% UBOGO (dodaj)</span>
    </div>
  </div>

  <div class="banks">
    <div class="bank">
      <div class="bh"><span>BANK 1 (1-3-5)</span><span id="o2b1">O2: --</span></div>
      <div id="tot1" class="tot">--</div>
      <div class="kv"><span>STFT 1</span><strong id="stft1">--</strong></div>
      <div class="kv"><span>LTFT 1</span><strong id="ltft1">--</strong></div>
    </div>
    <div class="bank">
      <div class="bh"><span>BANK 2 (2-4-6)</span><span id="o2b2">O2: --</span></div>
      <div id="tot2" class="tot">--</div>
      <div class="kv"><span>STFT 2</span><strong id="stft2">--</strong></div>
      <div class="kv"><span>LTFT 2</span><strong id="ltft2">--</strong></div>
    </div>
  </div>

  <div id="diffBox" class="diff-bar">
    <span>Asymetria bankow (B1 − B2):</span>
    <strong id="bDiff">--</strong>
  </div>

  <div class="card">
    <h3>Parametry silnika 3.6 ERB <span id="canInfo">--</span></h3>
    <div class="grid3">
      <div class="m"><div class="k">MAP (STAG)</div><div class="v" id="vMapBar">--</div><div class="u" id="vMapKpa">-- kPa</div></div>
      <div class="m"><div class="k">Obroty</div><div class="v" id="vRpm">--</div><div class="u">RPM</div></div>
      <div class="m"><div class="k">Temp. plynu</div><div class="v" id="vEct">--</div><div class="u">&deg;C</div></div>
      <div class="m"><div class="k">Obciazenie</div><div class="v" id="vLoad">--</div><div class="u">%</div></div>
      <div class="m"><div class="k">Przepustnica</div><div class="v" id="vThr">--</div><div class="u">%</div></div>
      <div class="m"><div class="k">Predkosc</div><div class="v" id="vSpd">--</div><div class="u">km/h</div></div>
    </div>
  </div>

  <div class="card">
    <h3>Wykres na zywo (B1 bialy, B2 zolty, STFT1 szary)</h3>
    <canvas id="liveChart" width="680" height="175"></canvas>
  </div>

  <div class="card">
    <h3>Sterowanie zapisem i testem</h3>
    <div class="btns">
      <button id="btnRec" class="btn grn" onclick="toggleLog()">Start zapisu CSV</button>
      <button id="btnDemo" class="btn" onclick="toggleDemo()">Tryb DEMO 3.6</button>
      <button class="btn" onclick="resetStats()">Zeruj mape</button>
    </div>
    <div id="logMeta" style="font-size:12px;color:var(--mut);margin-top:8px">Pamiec: --</div>
  </div>
</section>

<!-- TAB 2: MAPA 3D STAG -->
<section id="tab-map" class="tab">
  <div class="card">
    <h3>Mapa korekt RPM &times; MAP (STAG 300-6 QMAX+)</h3>
    <div class="hm-tabs" id="liveHmTabs">
      <button class="act" onclick="setHmView('lpg1',this)">LPG Bank 1</button>
      <button onclick="setHmView('lpg2',this)">LPG Bank 2</button>
      <button onclick="setHmView('diff',this)">Asymetria B1-B2</button>
      <button onclick="setHmView('lpg_pb',this)">LPG − PB</button>
      <button onclick="setHmView('pb1',this)">PB wzorzec</button>
    </div>
    <div class="tbl-wrap" id="liveHmBox">Brak probek (przejedz kawalek w petli zamknietej)...</div>
    <div class="btns" style="margin-top:10px">
      <button class="btn pri" onclick="exportLiveStagCsv()">Pobierz tabele STAG (.csv)</button>
      <button class="btn" onclick="resetStats()">Zeruj mape</button>
    </div>
    <div class="hint">
      <strong>Jak ustawic STAG 300-6 QMAX PLUS:</strong><br>
      &bull; Wartosc <strong class="c-lean">+10% (czerwona)</strong> = <strong>UBOGO</strong> &rarr; w STAG podnies mnoznik / komorke mapy 3D (RPM &times; MAP) o ok. <strong>+10%</strong>.<br>
      &bull; Wartosc <strong class="c-rich">-10% (niebieska)</strong> = <strong>BOGATO</strong> &rarr; w STAG obniz mnoznik / komorke mapy 3D o ok. <strong>-10%</strong>.<br>
      &bull; Duza roznica <strong>B1 − B2 (&gt;5%)</strong> &rarr; sprawdz korekcje bankow / wtryskiwacze na listwach Bank 1 (cyl. 1-3-5) vs Bank 2 (2-4-6).
    </div>
  </div>
</section>

<!-- TAB 3: PLIKI I ANALIZA -->
<section id="tab-files" class="tab">
  <div class="card">
    <h3>Pliki logow jazdy (CSV) <span id="stInfo">--</span></h3>
    <div class="btns" style="margin-bottom:10px">
      <button class="btn pri" onclick="loadFiles()">Odswiez liste</button>
      <button id="btnRec2" class="btn grn" onclick="toggleLog()">Start / Stop zapisu</button>
    </div>
    <div id="filesList">Ladowanie listy plikow...</div>
  </div>

  <div id="anaCard" class="card hidden">
    <h3>Analiza jazdy pod STAG: <span id="anaName">--</span></h3>
    <div class="hm-tabs" id="anaFuelTabs">
      <button class="act" onclick="setAnaFilter('ALL',this)">Wszystkie</button>
      <button onclick="setAnaFilter('LPG',this)">Tylko LPG</button>
      <button onclick="setAnaFilter('PB',this)">Tylko PB</button>
    </div>
    <div class="grid3" id="anaKpi" style="margin-bottom:10px"></div>
    <canvas id="anaChart" width="680" height="175" style="margin-bottom:10px"></canvas>
    <div class="hm-tabs" id="anaHmTabs">
      <button class="act" onclick="setAnaHm('b1',this)">Bank 1 (RPM&times;MAP)</button>
      <button onclick="setAnaHm('b2',this)">Bank 2 (RPM&times;MAP)</button>
      <button onclick="setAnaHm('bdiff',this)">Asymetria B1-B2</button>
      <button onclick="setAnaHm('lpgpb',this)">Roznica LPG − PB</button>
    </div>
    <div class="tbl-wrap" id="anaHmBox"></div>
    <div class="btns" style="margin-top:10px">
      <button class="btn pri" onclick="exportAnalyzedStagCsv()">Pobierz raport mapy STAG (.csv)</button>
    </div>
  </div>
</section>

<!-- TAB 4: USTAWIENIA -->
<section id="tab-cfg" class="tab">
  <div class="card">
    <h3>Magistrala CAN (OBD-II) i progi</h3>
    <div class="form-row">
      <label>Predkosc CAN (Dodge Journey 3.6 ERB = 500 kbps)</label>
      <select id="cBaud">
        <option value="0">Auto (500k &rarr; 250k)</option>
        <option value="1">500 kbps (Standard OBD-II / Dodge)</option>
        <option value="2">250 kbps</option>
        <option value="3">125 kbps</option>
      </select>
    </div>
    <div class="form-row">
      <label>Adresowanie CAN ID (Dodge 3.6 ERB = 11-bit)</label>
      <select id="cId">
        <option value="0">Auto (11-bit &rarr; 29-bit)</option>
        <option value="1">11-bit (0x7E0 / 0x7DF)</option>
        <option value="2">29-bit (0x18DB33F1)</option>
      </select>
    </div>
    <label class="chk"><input type="checkbox" id="cSwap"> Zamien piny CAN TX/RX (domyslnie Grove: TX=G2, RX=G1)</label>
    <div class="grid3" style="grid-template-columns:1fr 1fr">
      <div class="form-row"><label>Prog OK (&plusmn;%)</label><input id="cOk" type="number" step="0.5" min="2" max="15"></div>
      <div class="form-row"><label>Prog alarmu (&plusmn;%)</label><input id="cWarn" type="number" step="0.5" min="5" max="30"></div>
    </div>
    <div class="form-row">
      <label>Czestotliwosc zapisu CSV</label>
      <select id="cInt">
        <option value="200">200 ms (5 Hz - zalecane)</option>
        <option value="500">500 ms (2 Hz)</option>
        <option value="1000">1000 ms (1 Hz)</option>
      </select>
    </div>
    <label class="chk"><input type="checkbox" id="cAutoLog"> Auto-start zapisu po wykryciu silnika</label>
    <label class="chk"><input type="checkbox" id="cBuz"> Sygnal dzwiekowy Cardputera przy mocnym ubogo</label>
  </div>

  <div class="card">
    <h3>WiFi AP i logowanie z telefonu</h3>
    <div class="form-row"><label>Nazwa sieci WiFi (SSID)</label><input id="cSsid" maxlength="32"></div>
    <div class="form-row"><label>Haslo WiFi (min. 8 znakow)</label><input id="cApPass" maxlength="64"></div>
    <label class="chk"><input type="checkbox" id="cAuth"> Wymagaj logowania w przegladarce</label>
    <div class="grid3" style="grid-template-columns:1fr 1fr">
      <div class="form-row"><label>Login WWW</label><input id="cUser" maxlength="24"></div>
      <div class="form-row"><label>Haslo WWW</label><input id="cPass" maxlength="32"></div>
    </div>
    <div id="cfgMsg" style="font-size:13px;margin:6px 0;min-height:18px"></div>
    <button class="btn pri" style="width:100%" onclick="saveSettings()">Zapisz ustawienia</button>
  </div>
</section>

</div>

<nav class="bnav">
  <button class="act" onclick="showTab('live',this)">NA ZYWO</button>
  <button onclick="showTab('map',this)">MAPA STAG</button>
  <button onclick="showTab('files',this)">PLIKI / LOGI</button>
  <button onclick="showTab('cfg',this)">USTAWIENIA</button>
</nav>

<script>
const RPM_LABELS=['<1000','1000-1800','1800-2600','2600-3500','3500-4500','>4500'];
const MAP_LABELS=['<0.30','0.30-0.45','0.45-0.60','0.60-0.75','0.75-0.90','>0.90'];
let S={authed:false,authEnabled:true,tab:'live',logging:false,demo:false,hmView:'lpg1',hmData:null,hist:[],anaRows:[],anaFilter:'ALL',anaHm:'b1',anaName:''};

function $(id){return document.getElementById(id);}
function fmtSign(v,d=1){if(v===null||v===undefined||Number.isNaN(v))return '--';return (v>0?'+':'')+Number(v).toFixed(d)+'%';}
function clsTrim(v){if(v===null||v===undefined)return '';if(v>=5)return 'c-lean';if(v<=-5)return 'c-rich';return 'c-ok';}

function cellBg(v,isDiff){
  if(v===null||Number.isNaN(v))return 'transparent';
  const a=Math.abs(v);
  if(isDiff){
    if(a>=8)return 'rgba(239,68,68,.42)';
    if(a>=5)return 'rgba(249,115,22,.35)';
    return 'rgba(34,197,94,.22)';
  }
  if(v>=10)return 'rgba(239,68,68,.55)';
  if(v>5)return 'rgba(249,115,22,.40)';
  if(v<=-10)return 'rgba(37,99,235,.55)';
  if(v<-5)return 'rgba(14,165,233,.38)';
  return 'rgba(34,197,94,.28)';
}

function showTab(name,btn){
  S.tab=name;
  document.querySelectorAll('.tab').forEach(el=>el.classList.remove('act'));
  $('tab-'+name).classList.add('act');
  document.querySelectorAll('nav.bnav button').forEach(b=>b.classList.remove('act'));
  if(btn)btn.classList.add('act');
  if(name==='map')fetchHeatmap();
  if(name==='files')loadFiles();
  if(name==='cfg')loadSettings();
}

async function api(url,opts){
  const r=await fetch(url,opts);
  if(r.status===401){
    S.authed=false;
    $('loginOv').classList.remove('hidden');
    throw new Error('401');
  }
  return r;
}

async function postForm(url,obj){
  const body=new URLSearchParams(obj).toString();
  return api(url,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body});
}

async function checkAuth(){
  try{
    const r=await fetch('/api/auth');
    const j=await r.json();
    S.authEnabled=!!j.authEnabled;
    S.authed=!!j.authenticated||!S.authEnabled;
    $('btnOut').classList.toggle('hidden',!S.authEnabled||!S.authed);
    $('loginOv').classList.toggle('hidden',S.authed);
    if(S.authed){
      syncTime();
      pollLive();
      fetchHistory();
    }
  }catch(e){}
}

async function doLogin(){
  $('lErr').textContent='';
  try{
    const r=await fetch('/api/login',{
      method:'POST',
      headers:{'Content-Type':'application/x-www-form-urlencoded'},
      body:new URLSearchParams({user:$('lUser').value,pass:$('lPass').value}).toString()
    });
    if(!r.ok){$('lErr').textContent='Bledny login lub haslo';return;}
    S.authed=true;
    $('loginOv').classList.add('hidden');
    $('btnOut').classList.remove('hidden');
    syncTime();
    pollLive();
    fetchHistory();
  }catch(e){$('lErr').textContent='Blad polaczenia z urzadzeniem';}
}

async function doLogout(){
  try{await fetch('/api/logout',{method:'POST'});}catch(e){}
  S.authed=false;
  $('loginOv').classList.remove('hidden');
}

function syncTime(){
  const ep=Math.floor(Date.now()/1000);
  postForm('/api/time',{epoch:String(ep)}).catch(()=>{});
}

function bannerClass(st){
  if(st===6)return 'banner s-lean';
  if(st===5)return 'banner s-lean-s';
  if(st===4)return 'banner s-ok';
  if(st===3)return 'banner s-rich-s';
  if(st===2)return 'banner s-rich';
  if(st===1)return 'banner s-ol';
  return 'banner';
}

function trimToPctPos(v){
  const c=Math.max(-25,Math.min(25,v||0));
  return 50+(c/25)*48;
}

async function pollLive(){
  if(!S.authed)return;
  try{
    const r=await api('/api/live');
    const d=await r.json();
    S.logging=!!d.log.on;
    S.demo=!!d.demo;

    const pEcu=$('pEcu');
    if(d.demo){pEcu.textContent='DEMO 3.6';pEcu.className='pill demo';}
    else if(d.ecu){pEcu.textContent='ECU '+d.baud+'k';pEcu.className='pill ok';}
    else{pEcu.textContent='BRAK CAN';pEcu.className='pill';}

    const pRec=$('pRec');
    pRec.textContent=d.log.on?('REC '+d.log.rows):'STOP';
    pRec.className=d.log.on?'pill rec':'pill';

    $('banner').className=bannerClass(d.mix.st);
    $('bState').textContent=d.mix.lbl;
    $('bDetail').textContent=d.mix.det;
    $('bLoop').textContent=d.eng.fs1||'--';

    $('btnLpg').className=(d.fuel==='LPG')?'act-lpg':'';
    $('btnPb').className=(d.fuel==='PB')?'act-pb':'';

    $('mkB1').style.left=trimToPctPos(d.b1.has?d.b1.tot:0)+'%';
    $('mkB2').style.left=trimToPctPos(d.b2.has?d.b2.tot:(d.b1.has?d.b1.tot:0))+'%';
    $('mkB2').classList.toggle('hidden',!d.b2.has);

    $('tot1').textContent=d.b1.has?fmtSign(d.b1.tot):'--';
    $('tot1').className='tot '+(d.b1.has?clsTrim(d.b1.tot):'');
    $('stft1').textContent=d.b1.has?fmtSign(d.b1.stft):'--';
    $('ltft1').textContent=d.b1.has?fmtSign(d.b1.ltft):'--';
    $('o2b1').textContent=d.b1.hasO2?('O2: '+d.b1.o2.toFixed(2)+'V'):'O2: --';

    $('tot2').textContent=d.b2.has?fmtSign(d.b2.tot):'--';
    $('tot2').className='tot '+(d.b2.has?clsTrim(d.b2.tot):'');
    $('stft2').textContent=d.b2.has?fmtSign(d.b2.stft):'--';
    $('ltft2').textContent=d.b2.has?fmtSign(d.b2.ltft):'--';
    $('o2b2').textContent=d.b2.hasO2?('O2: '+d.b2.o2.toFixed(2)+'V'):'O2: --';

    const db=$('diffBox');
    if(d.b1.has&&d.b2.has){
      $('bDiff').textContent=fmtSign(d.mix.bDiff)+(d.mix.imb?' (UWAGA!)':'');
      db.className=d.mix.imb?'diff-bar warn':'diff-bar';
    }else{
      $('bDiff').textContent='--';
      db.className='diff-bar';
    }

    $('vMapBar').textContent=d.eng.hasMap?d.eng.mapBar.toFixed(2)+' bar':'--';
    $('vMapKpa').textContent=d.eng.hasMap?(Math.round(d.eng.mapKpa)+' kPa'):'-- kPa';
    $('vRpm').textContent=d.eng.hasRpm?Math.round(d.eng.rpm):'--';
    $('vEct').textContent=d.eng.hasEct?Math.round(d.eng.ect):'--';
    $('vLoad').textContent=d.eng.hasLoad?d.eng.load.toFixed(0):'--';
    $('vThr').textContent=d.eng.hasThr?d.eng.thr.toFixed(0):'--';
    $('vSpd').textContent=d.eng.hasSpd?Math.round(d.eng.spd):'--';
    $('canInfo').textContent='RX:'+d.sys.rx+' TX:'+d.sys.tx+' Bat:'+d.sys.batt+'%';

    $('btnRec').textContent=d.log.on?'Zatrzymaj zapis':'Start zapisu CSV';
    $('btnRec').className=d.log.on?'btn red':'btn grn';
    $('btnDemo').className=d.demo?'btn pri':'btn';

    const freeMB=(d.log.freeKB/1024).toFixed(1);
    $('logMeta').textContent=d.log.backend+' | Wolne: '+freeMB+' MB'+(d.log.on?(' | Plik: '+d.log.file+' ('+d.log.rows+' wierszy)'):'')+(d.log.err?(' | '+d.log.err):'');
  }catch(e){}
}

async function fetchHistory(){
  if(!S.authed)return;
  try{
    const r=await api('/api/history');
    S.hist=await r.json();
    drawChart('liveChart',S.hist.map(p=>({t1:p[2]/10,t2:p[3]/10,s1:p[0]/10})));
  }catch(e){}
}

function drawChart(canvasId,pts){
  const cv=$(canvasId);
  if(!cv)return;
  const ctx=cv.getContext('2d');
  const W=cv.width,H=cv.height;
  ctx.clearRect(0,0,W,H);
  const padL=36,padR=8,padT=10,padB=16,pw=W-padL-padR,ph=H-padT-padB;
  const yOf=v=>padT+ph*(1-(Math.max(-25,Math.min(25,v))+25)/50);

  // +/-5% green zone
  ctx.fillStyle='rgba(34,197,94,0.12)';
  ctx.fillRect(padL,yOf(5),pw,yOf(-5)-yOf(5));

  // Grid lines
  ctx.font='11px sans-serif';
  ctx.fillStyle='#94a3b8';
  [-20,-10,-5,0,5,10,20].forEach(g=>{
    const y=yOf(g);
    ctx.strokeStyle=(g===0)?'rgba(255,255,255,.35)':'rgba(148,163,184,.16)';
    ctx.beginPath();ctx.moveTo(padL,y);ctx.lineTo(W-padR,y);ctx.stroke();
    if(g%10===0||g===0)ctx.fillText((g>0?'+':'')+g+'%',2,y+4);
  });

  if(!pts||pts.length<2)return;
  const plot=(key,color,lw)=>{
    ctx.strokeStyle=color;ctx.lineWidth=lw;ctx.beginPath();
    let started=false;
    for(let i=0;i<pts.length;i++){
      const v=pts[i][key];
      if(v===null||v===undefined||Number.isNaN(v)){started=false;continue;}
      const x=padL+(i/(pts.length-1))*pw,y=yOf(v);
      if(!started){ctx.moveTo(x,y);started=true;}else ctx.lineTo(x,y);
    }
    ctx.stroke();
  };
  plot('s1','rgba(148,163,184,0.55)',1.3);
  plot('t2','#facc15',2);
  plot('t1','#f8fafc',2.3);
}

function renderHeatmap(containerId,grid,isDiff){
  let h='<table class="hm"><thead><tr><th>RPM \\ MAP [bar]</th>';
  MAP_LABELS.forEach(m=>h+='<th>'+m+'</th>');
  h+='</tr></thead><tbody>';
  for(let r=0;r<6;r++){
    h+='<tr><th>'+RPM_LABELS[r]+'</th>';
    for(let c=0;c<6;c++){
      const cell=grid[r][c];
      if(!cell||cell.n===0){
        h+='<td style="color:#475569">--</td>';
      }else{
        const bg=cellBg(cell.v,isDiff);
        h+='<td style="background:'+bg+';font-weight:800">'+(cell.v>0?'+':'')+cell.v.toFixed(1)+'%<span class="n">n='+cell.n+'</span></td>';
      }
    }
    h+='</tr>';
  }
  h+='</tbody></table>';
  $(containerId).innerHTML=h;
}

function buildLiveGrid(view){
  const g=[];
  for(let r=0;r<6;r++){
    const row=[];
    for(let c=0;c<6;c++){
      const L=S.hmData.lpg[r][c], P=S.hmData.pb[r][c];
      let v=null,n=0;
      if(view==='lpg1'){n=L[1];v=n?L[0]:null;}
      else if(view==='lpg2'){n=L[3];v=n?L[2]:null;}
      else if(view==='diff'){n=Math.min(L[1],L[3]);v=n?(L[0]-L[2]):null;}
      else if(view==='lpg_pb'){n=Math.min(L[1],P[1]);v=n?(L[0]-P[0]):null;}
      else if(view==='pb1'){n=P[1];v=n?P[0]:null;}
      row.push({v,n});
    }
    g.push(row);
  }
  return g;
}

async function fetchHeatmap(){
  if(!S.authed)return;
  try{
    const r=await api('/api/heatmap');
    S.hmData=await r.json();
    renderHeatmap('liveHmBox',buildLiveGrid(S.hmView),S.hmView==='diff');
  }catch(e){}
}

function setHmView(v,btn){
  S.hmView=v;
  document.querySelectorAll('#liveHmTabs button').forEach(b=>b.classList.remove('act'));
  if(btn)btn.classList.add('act');
  if(S.hmData)renderHeatmap('liveHmBox',buildLiveGrid(S.hmView),S.hmView==='diff');
}

function downloadText(filename,text){
  const blob=new Blob([text],{type:'text/csv;charset=utf-8'});
  const a=document.createElement('a');
  a.href=URL.createObjectURL(blob);a.download=filename;
  document.body.appendChild(a);a.click();document.body.removeChild(a);
}

function formatStagMapCsv(title,gridB1,gridB2){
  let out='# '+title+'\n';
  out+='# Wartosc dodatnia (+) = UBOGO -> w STAG podnies mnoznik/mape 3D o tyle %\n';
  out+='# Wartosc ujemna (-) = BOGATO -> w STAG obniz mnoznik/mape 3D o tyle %\n\n';
  const emit=(label,g)=>{
    out+=label+'\nRPM\\MAP_bar;'+MAP_LABELS.join(';')+'\n';
    for(let r=0;r<6;r++){
      const vals=[];
      for(let c=0;c<6;c++){
        const cell=g[r][c];
        vals.push(cell&&cell.n>0?((cell.v>0?'+':'')+cell.v.toFixed(1)+'% (n='+cell.n+')'):'');
      }
      out+=RPM_LABELS[r]+';'+vals.join(';')+'\n';
    }
    out+='\n';
  };
  emit('BANK 1 (cyl. 1-3-5)',gridB1);
  emit('BANK 2 (cyl. 2-4-6)',gridB2);
  return out;
}

function exportLiveStagCsv(){
  if(!S.hmData)return;
  const g1=buildLiveGrid('lpg1'), g2=buildLiveGrid('lpg2');
  downloadText('mapa_stag_live.csv',formatStagMapCsv('Mapa STAG 300-6 QMAX+ (Live LPG)',g1,g2));
}

async function setFuel(m){await postForm('/api/fuel',{mode:m});pollLive();}
async function toggleLog(){await postForm(S.logging?'/api/log/stop':'/api/log/start',{});pollLive();if(S.tab==='files')loadFiles();}
async function toggleDemo(){await postForm('/api/demo',{enabled:S.demo?'0':'1'});pollLive();}
async function resetStats(){await postForm('/api/stats/reset',{});fetchHeatmap();fetchHistory();}

async function loadFiles(){
  if(!S.authed)return;
  try{
    const r=await api('/api/files');
    const j=await r.json();
    $('stInfo').textContent=j.backend+' ('+(j.freeKB/1024).toFixed(1)+' / '+(j.totalKB/1024).toFixed(1)+' MB wolne)';
    const box=$('filesList');
    if(!j.files.length){box.innerHTML='<p style="color:var(--mut)">Brak zapisanych plikow jazdy.</p>';return;}
    box.innerHTML=j.files.map(f=>`
      <div class="file-row">
        <div>
          <div class="fn">${f.name} ${f.active?'<span class="pill rec">AKTYWNY</span>':''}</div>
          <div class="fs">${(f.size/1024).toFixed(1)} KB</div>
        </div>
        <div class="btns" style="flex:0 0 auto">
          <a class="btn sm pri" style="text-decoration:none" href="/api/files/download?name=${encodeURIComponent(f.name)}">Pobierz</a>
          <button class="btn sm grn" onclick="analyzeFile('${f.name}')">Analizuj</button>
          ${f.active?'':`<button class="btn sm red" onclick="delFile('${f.name}')">Usun</button>`}
        </div>
      </div>`).join('');
  }catch(e){}
}

async function delFile(name){
  if(!confirm('Usunac plik '+name+'?'))return;
  const r=await postForm('/api/files/delete',{name});
  if(!r.ok){alert(await r.text());}
  loadFiles();
}

function rpmBin(rpm){if(rpm<1000)return 0;if(rpm<1800)return 1;if(rpm<2600)return 2;if(rpm<3500)return 3;if(rpm<4500)return 4;return 5;}
function mapBin(kpa){if(kpa<30)return 0;if(kpa<45)return 1;if(kpa<60)return 2;if(kpa<75)return 3;if(kpa<90)return 4;return 5;}

function parseDriveCsv(text){
  const lines=text.trim().split(/\r?\n/);
  if(lines.length<2)return [];
  const hdr=lines[0].split(',');
  const idx=k=>hdr.indexOf(k);
  const iFuel=idx('fuel_mode'),iRpm=idx('rpm'),iMap=idx('map_kpa'),iLoad=idx('load_pct'),
        iT1=idx('total1_pct'),iT2=idx('total2_pct'),iS1=idx('stft1_pct'),
        iO1=idx('o2_b1s1_v'),iO2=idx('o2_b2s1_v'),iSt=idx('mixture_state'),iFs=idx('fuel_status1');
  const rows=[];
  for(let i=1;i<lines.length;i++){
    const c=lines[i].split(',');
    if(c.length<8)continue;
    const pf=j=>(j>=0&&c[j]!==''&&c[j]!==undefined)?parseFloat(c[j]):null;
    rows.push({
      fuel:iFuel>=0?(c[iFuel]||'LPG'):'LPG',
      rpm:pf(iRpm),map:pf(iMap),load:pf(iLoad),
      t1:pf(iT1),t2:pf(iT2),s1:pf(iS1),
      o1:pf(iO1),o2:pf(iO2),
      st:iSt>=0?c[iSt]:'',fs:iFs>=0?c[iFs]:''
    });
  }
  return rows;
}

function computeCsvMaps(rows,fuelFilter){
  const mk=()=>Array.from({length:6},()=>Array.from({length:6},()=>({s:0,n:0})));
  const b1=mk(),b2=mk(),lpg1=mk(),pb1=mk();
  let rich=0,ok=0,lean=0,sum1=0,n1=0,sum2=0,n2=0,maxImb=0,minWotO2=null;
  const chartPts=[];
  const step=Math.max(1,Math.floor(rows.length/240));
  rows.forEach((r,i)=>{
    const closed=!r.fs||r.fs==='CLOSED'||r.fs==='CL-BLAD';
    const mapVal=r.map!==null?r.map:r.load;
    if(closed&&r.rpm!==null&&r.rpm>400&&mapVal!==null&&r.t1!==null){
      const rb=rpmBin(r.rpm),mb=mapBin(mapVal);
      if(r.fuel==='PB'){pb1[rb][mb].s+=r.t1;pb1[rb][mb].n++;}
      else{lpg1[rb][mb].s+=r.t1;lpg1[rb][mb].n++;}
    }
    if(fuelFilter!=='ALL'&&r.fuel!==fuelFilter)return;
    if(i%step===0)chartPts.push({t1:r.t1,t2:r.t2,s1:r.s1});
    if(r.st.includes('BOGATO'))rich++;
    else if(r.st.includes('UBOGO'))lean++;
    else if(r.st==='OK')ok++;
    if(closed&&r.t1!==null){sum1+=r.t1;n1++;}
    if(closed&&r.t2!==null){sum2+=r.t2;n2++;}
    if(closed&&r.t1!==null&&r.t2!==null){
      const d=Math.abs(r.t1-r.t2);if(d>maxImb)maxImb=d;
    }
    if(r.fs==='OL-OBC'&&mapVal!==null&&mapVal>=75){
      [r.o1,r.o2].forEach(ov=>{if(ov!==null&&(minWotO2===null||ov<minWotO2))minWotO2=ov;});
    }
    if(closed&&r.rpm!==null&&r.rpm>400&&mapVal!==null){
      const rb=rpmBin(r.rpm),mb=mapBin(mapVal);
      if(r.t1!==null){b1[rb][mb].s+=r.t1;b1[rb][mb].n++;}
      if(r.t2!==null){b2[rb][mb].s+=r.t2;b2[rb][mb].n++;}
    }
  });
  const fin=m=>m.map(row=>row.map(c=>({v:c.n?c.s/c.n:null,n:c.n})));
  const g1=fin(b1),g2=fin(b2),gl=fin(lpg1),gp=fin(pb1);
  const gDiff=g1.map((row,r)=>row.map((c,col)=>({
    v:(c.n&&g2[r][col].n)?(c.v-g2[r][col].v):null,n:Math.min(c.n,g2[r][col].n)
  })));
  const gLpgPb=gl.map((row,r)=>row.map((c,col)=>({
    v:(c.n&&gp[r][col].n)?(c.v-gp[r][col].v):null,n:Math.min(c.n,gp[r][col].n)
  })));
  return {g1,g2,gDiff,gLpgPb,chartPts,rich,ok,lean,
          avg1:n1?sum1/n1:null,avg2:n2?sum2/n2:null,maxImb,minWotO2,total:rich+ok+lean};
}

let lastAna=null;
async function analyzeFile(name){
  $('anaCard').classList.remove('hidden');
  $('anaName').textContent=name+' (wczytywanie...)';
  try{
    const r=await api('/api/files/download?inline=1&name='+encodeURIComponent(name));
    const txt=await r.text();
    S.anaName=name;
    S.anaRows=parseDriveCsv(txt);
    $('anaName').textContent=name+' ('+S.anaRows.length+' wierszy)';
    renderAnalysis();
    $('anaCard').scrollIntoView({behavior:'smooth'});
  }catch(e){$('anaName').textContent='Blad odczytu pliku';}
}

function setAnaFilter(f,btn){
  S.anaFilter=f;
  document.querySelectorAll('#anaFuelTabs button').forEach(b=>b.classList.remove('act'));
  if(btn)btn.classList.add('act');
  renderAnalysis();
}
function setAnaHm(h,btn){
  S.anaHm=h;
  document.querySelectorAll('#anaHmTabs button').forEach(b=>b.classList.remove('act'));
  if(btn)btn.classList.add('act');
  renderAnalysis();
}

function renderAnalysis(){
  const a=computeCsvMaps(S.anaRows,S.anaFilter);
  lastAna=a;
  const pct=x=>a.total?Math.round(x*100/a.total)+'%':'--';
  $('anaKpi').innerHTML=`
    <div class="m"><div class="k">Sr. Bank 1</div><div class="v ${clsTrim(a.avg1)}">${fmtSign(a.avg1)}</div></div>
    <div class="m"><div class="k">Sr. Bank 2</div><div class="v ${clsTrim(a.avg2)}">${fmtSign(a.avg2)}</div></div>
    <div class="m"><div class="k">Max B1−B2</div><div class="v">${a.maxImb.toFixed(1)}%</div></div>
    <div class="m"><div class="k">BOGATO</div><div class="v c-rich">${pct(a.rich)}</div></div>
    <div class="m"><div class="k">OK (&plusmn;5%)</div><div class="v c-ok">${pct(a.ok)}</div></div>
    <div class="m"><div class="k">UBOGO / O2 but</div><div class="v c-lean">${pct(a.lean)}${a.minWotO2!==null?' / '+a.minWotO2.toFixed(2)+'V':''}</div></div>
  `;
  drawChart('anaChart',a.chartPts);
  const mapObj=S.anaHm==='b1'?a.g1:S.anaHm==='b2'?a.g2:S.anaHm==='bdiff'?a.gDiff:a.gLpgPb;
  renderHeatmap('anaHmBox',mapObj,S.anaHm==='bdiff');
}

function exportAnalyzedStagCsv(){
  if(!lastAna)return;
  const base=(S.anaName||'log').replace(/\.csv$/i,'');
  downloadText(base+'_STAG_mapa.csv',formatStagMapCsv('Analiza STAG 300-6 QMAX+ z pliku '+S.anaName,lastAna.g1,lastAna.g2));
}

async function loadSettings(){
  if(!S.authed)return;
  try{
    const r=await api('/api/settings');
    const c=await r.json();
    $('cBaud').value=String(c.canBaud);
    $('cId').value=String(c.canId);
    $('cSwap').checked=!!c.swapPins;
    $('cOk').value=c.okThr;
    $('cWarn').value=c.warnThr;
    $('cInt').value=String(c.logMs);
    $('cAutoLog').checked=!!c.autoLog;
    $('cBuz').checked=!!c.buzzer;
    $('cSsid').value=c.ssid;
    $('cApPass').value=c.apPass;
    $('cAuth').checked=!!c.authEn;
    $('cUser').value=c.webUser;
    $('cPass').value='';
    $('cfgMsg').textContent='';
  }catch(e){}
}

async function saveSettings(){
  $('cfgMsg').textContent='Zapisywanie...';
  try{
    const p={
      canBaud:$('cBaud').value,canId:$('cId').value,swapPins:$('cSwap').checked?'1':'0',
      okThr:$('cOk').value,warnThr:$('cWarn').value,logMs:$('cInt').value,
      autoLog:$('cAutoLog').checked?'1':'0',buzzer:$('cBuz').checked?'1':'0',
      ssid:$('cSsid').value,apPass:$('cApPass').value,authEn:$('cAuth').checked?'1':'0',
      webUser:$('cUser').value
    };
    if($('cPass').value.length>0)p.webPass=$('cPass').value;
    const r=await postForm('/api/settings',p);
    $('cfgMsg').textContent=await r.text();
    $('cfgMsg').style.color=r.ok?'#4ade80':'#f87171';
  }catch(e){$('cfgMsg').textContent='Blad zapisu';}
}

setInterval(()=>{if(S.authed)pollLive();},350);
setInterval(()=>{if(S.authed&&S.tab==='live')fetchHistory();},1500);
setInterval(()=>{if(S.authed&&S.tab==='map')fetchHeatmap();},2000);
checkAuth();
</script>
</body>
</html>
)rawliteral";
