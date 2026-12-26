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
.wrap{max-width:780px;margin:0 auto;padding:10px}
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
.card h3{font-size:13px;text-transform:uppercase;letter-spacing:.5px;color:var(--mut);margin-bottom:8px;display:flex;justify-content:space-between;align-items:center;gap:6px;flex-wrap:wrap}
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
.m{background:var(--card2);border:1px solid var(--bd);border-radius:10px;padding:7px;text-align:center}
.m .k{font-size:11px;color:var(--mut);font-weight:700}
.m .v{font-size:16px;font-weight:800;margin-top:2px}
.m .u{font-size:11px;color:var(--mut)}
.btns{display:flex;flex-wrap:wrap;gap:7px}
.btn{flex:1;min-width:110px;padding:10px 12px;border-radius:10px;border:1px solid var(--bd);background:var(--card2);color:var(--tx);font-weight:700;font-size:13px;cursor:pointer;text-align:center}
.btn.pri{background:#2563eb;border-color:#3b82f6;color:#fff}
.btn.grn{background:#15803d;border-color:#22c55e;color:#fff}
.btn.red{background:#b91c1c;border-color:#ef4444;color:#fff}
.btn.sm{flex:0 0 auto;min-width:auto;padding:6px 10px;font-size:12px}
canvas{width:100%;height:175px;background:#080d16;border-radius:10px;border:1px solid var(--bd);display:block}
.hm-tabs{display:flex;flex-wrap:wrap;gap:5px;margin-bottom:8px}
.hm-tabs button{padding:6px 8px;border-radius:8px;border:1px solid var(--bd);background:var(--card2);color:var(--mut);font-size:11px;font-weight:800;cursor:pointer}
.hm-tabs button.act{background:#2563eb;border-color:#60a5fa;color:#fff}
.tbl-wrap{overflow-x:auto}
table.hm{width:100%;min-width:560px;border-collapse:collapse;font-size:12px;text-align:center}
table.hm th,table.hm td{border:1px solid var(--bd);padding:6px 3px}
table.hm th{background:var(--card2);color:var(--mut);font-weight:700;font-size:11px}
table.hm td .n{display:block;font-size:9px;opacity:.8;font-weight:500}
table.hm td.low{opacity:.48;border:1px dashed #64748b;font-weight:600}
.flt-bar{font-size:11px;color:var(--mut);background:#0c1320;border:1px solid var(--bd);border-radius:8px;padding:6px 8px;margin-bottom:8px;display:flex;justify-content:space-between;flex-wrap:wrap;gap:6px}
.sum-box{font-size:12px;background:var(--card2);border:1px solid var(--bd);border-radius:10px;padding:9px 10px;margin-top:8px}
.sum-box b{color:#fff}
.file-row{display:flex;justify-content:space-between;align-items:center;gap:8px;padding:9px;border:1px solid var(--bd);border-radius:10px;background:var(--card2);margin-bottom:7px;flex-wrap:wrap}
.file-row .fn{font-weight:700;font-size:13px;word-break:break-all}
.file-row .fs{font-size:11px;color:var(--mut)}
.dtc-row{display:flex;align-items:flex-start;gap:10px;padding:9px;border:1px solid var(--bd);border-radius:10px;background:var(--card2);margin-bottom:6px}
.dtc-code{font-family:monospace;font-size:15px;font-weight:900;padding:3px 8px;border-radius:6px;background:rgba(239,68,68,.24);color:#fca5a5;border:1px solid rgba(239,68,68,.5)}
.dtc-code.pend{background:rgba(234,179,8,.2);color:#fde047;border-color:rgba(234,179,8,.5)}
.form-row{margin-bottom:10px}
.form-row label{display:block;font-size:12px;color:var(--mut);margin-bottom:4px;font-weight:700}
.form-row input,.form-row select{width:100%;padding:9px 10px;border-radius:8px;border:1px solid var(--bd);background:#090f19;color:var(--tx);font-size:14px}
.chk{display:flex;align-items:center;gap:8px;margin-bottom:10px;font-size:13px}
.chk input{width:18px;height:18px;flex-shrink:0}
nav.bnav{position:fixed;left:0;right:0;bottom:0;z-index:25;background:rgba(15,23,42,.98);border-top:1px solid var(--bd);display:grid;grid-template-columns:repeat(5,1fr)}
nav.bnav button{padding:10px 2px;border:none;background:none;color:var(--mut);font-size:11px;font-weight:800;cursor:pointer}
nav.bnav button.act{color:#60a5fa;border-top:2px solid #3b82f6}
.tab{display:none}
.tab.act{display:block}
.hint{font-size:12px;color:var(--mut);background:var(--card2);border-left:3px solid #3b82f6;padding:8px 10px;border-radius:6px;margin-top:8px}
.c-ok{color:#4ade80}.c-lean{color:#f87171}.c-rich{color:#60a5fa}.c-ol{color:#facc15}
.hidden{display:none!important}
</style>
</head>
<body>

<header>
  <div class="brand">
    <span>M5 FuelTrim<small>3.6 ERB V6 • STAG QMAX+</small></span>
  </div>
  <div class="hdr-r">
    <span id="pEcu" class="pill">CAN...</span>
    <span id="pRec" class="pill">STOP</span>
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
      <div class="m"><div class="k">Zaplon (0x0E)</div><div class="v" id="vTim">--</div><div class="u">&deg; BTDC</div></div>
      <div class="m"><div class="k">Napiecie PCM</div><div class="v" id="vVolt">--</div><div class="u">V</div></div>
      <div class="m"><div class="k">Petla / Filtr</div><div class="v" id="vFltAcc">0</div><div class="u">probek mapy</div></div>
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
    <h3>Mapa 3D RPM &times; MAP (STAG 300-6 QMAX+) <span id="liveCov">--</span></h3>
    <div class="flt-bar" id="liveFltBar">Filtr: Closed Loop + bez ham. siln. + &ge;80&deg;C + stan ustalony</div>
    <div class="hm-tabs" id="liveHmTabs">
      <button class="act" onclick="setHmView('lpg1',this)">LPG B1</button>
      <button onclick="setHmView('lpg2',this)">LPG B2</button>
      <button onclick="setHmView('lpg_pb1',this)">LPG&minus;PB B1</button>
      <button onclick="setHmView('lpg_pb2',this)">LPG&minus;PB B2</button>
      <button onclick="setHmView('pb1',this)">PB B1</button>
      <button onclick="setHmView('pb2',this)">PB B2</button>
      <button onclick="setHmView('diff',this)">B1&minus;B2 (LPG)</button>
      <button onclick="setHmView('diff_pb',this)">B1&minus;B2 (vs PB)</button>
    </div>
    <div class="tbl-wrap" id="liveHmBox">Brak probek (przejedz kawalek na rozgrzanym silniku w petli zamknietej)...</div>
    <div id="liveSummary" class="sum-box hidden"></div>
    <div class="btns" style="margin-top:10px">
      <button class="btn pri" onclick="exportLiveStagCsv()">Pobierz wszystkie tabele STAG (.csv)</button>
      <button class="btn" onclick="resetStats()">Zeruj mape</button>
    </div>
    <div class="hint">
      <strong>Jak czytac mape pod STAG 300-6 QMAX PLUS:</strong><br>
      &bull; <strong class="c-lean">+10% (czerwona)</strong> = <strong>UBOGO</strong> &rarr; w STAG podnies mnoznik / komorke 3D o ok. <strong>+10%</strong>.<br>
      &bull; <strong class="c-rich">-10% (niebieska)</strong> = <strong>BOGATO</strong> &rarr; w STAG obniz mnoznik / komorke 3D o ok. <strong>-10%</strong>.<br>
      &bull; Komorki <strong>wyszarzone (ramka przerywana)</strong> maja mniej niz <strong>15 probek</strong> &mdash; nie stroimy na nich.<br>
      &bull; Probki z <strong>Open Loop (but)</strong> + 1.5 s po powrocie oraz <strong>hamowania silnikiem</strong> sa automatycznie odrzucane.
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

  <div class="card">
    <h3>Porownaj 2 osobne pliki (PB vs LPG)</h3>
    <div class="grid3" style="grid-template-columns:1fr 1fr;margin-bottom:8px">
      <div class="form-row" style="margin:0"><label>Plik bazowy (PB)</label><select id="cmpPb"></select></div>
      <div class="form-row" style="margin:0"><label>Plik jazdy (LPG)</label><select id="cmpLpg"></select></div>
    </div>
    <button class="btn pri" style="width:100%" onclick="compareTwoFiles()">Porownaj PB vs LPG (obie mapy B1 i B2)</button>
  </div>

  <div id="anaCard" class="card hidden">
    <h3>Analiza pod STAG: <span id="anaName">--</span></h3>
    <label class="chk" style="margin-bottom:6px">
      <input type="checkbox" id="anaFiltChk" checked onchange="renderAnalysis()">
      Filtr STAG (bez hamowania silnikiem, zimnego &lt;<span id="anaMinEct">80</span>&deg;C i stanow przejsciowych; Open Loop zawsze odrzucany)
    </label>
    <div class="flt-bar" id="anaFltBar">--</div>
    <div class="grid3" id="anaKpi" style="margin-bottom:10px"></div>
    <canvas id="anaChart" width="680" height="175" style="margin-bottom:10px"></canvas>
    <div class="hm-tabs" id="anaHmTabs">
      <button class="act" onclick="setAnaHm('lpg1',this)">LPG B1</button>
      <button onclick="setAnaHm('lpg2',this)">LPG B2</button>
      <button onclick="setAnaHm('lpg_pb1',this)">LPG&minus;PB B1</button>
      <button onclick="setAnaHm('lpg_pb2',this)">LPG&minus;PB B2</button>
      <button onclick="setAnaHm('pb1',this)">PB B1</button>
      <button onclick="setAnaHm('pb2',this)">PB B2</button>
      <button onclick="setAnaHm('diff',this)">B1&minus;B2 (LPG)</button>
      <button onclick="setAnaHm('diff_pb',this)">B1&minus;B2 (vs PB)</button>
    </div>
    <div class="tbl-wrap" id="anaHmBox"></div>
    <div id="anaSummary" class="sum-box hidden"></div>
    <div class="btns" style="margin-top:10px">
      <button class="btn pri" onclick="exportAnalyzedStagCsv()">Pobierz raport map STAG (.csv)</button>
    </div>
  </div>
</section>

<!-- TAB 4: BLEDY DTC -->
<section id="tab-dtc" class="tab">
  <div class="card">
    <h3>Bledy ECU / DTC (OBD-II Mode 03 / 07 / 04)</h3>
    <div class="btns" style="margin-bottom:10px">
      <button class="btn pri" onclick="readDtc()">Odczytaj bledy</button>
      <button class="btn red" onclick="clearDtc()">Skasuj bledy (Mode 04)</button>
    </div>
    <div id="dtcMsg" class="flt-bar">Kliknij Odczytaj aby zeskanowac sterownik silnika</div>
    <h3 style="margin-top:10px">Bledy zapisane (Mode 03)</h3>
    <div id="dtcStored"><p style="color:var(--mut);font-size:13px">Brak danych</p></div>
    <h3 style="margin-top:12px">Bledy oczekujace (Mode 07)</h3>
    <div id="dtcPending"><p style="color:var(--mut);font-size:13px">Brak danych</p></div>
    <div class="hint">
      Typowe bledy LPG w 3.6 ERB: <strong>P0171/P0174</strong> (ubogo B1/B2), <strong>P0172/P0175</strong> (bogato B1/B2), <strong>P0301&ndash;P0306</strong> (wypadanie zaplonu na cylindrze). Kasowanie wymaga wlaczonego zaplonu.
    </div>
  </div>
</section>

<!-- TAB 5: USTAWIENIA -->
<section id="tab-cfg" class="tab">
  <div class="card">
    <h3>Magistrala CAN (OBD-II) i filtr STAG</h3>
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
    <label class="chk"><input type="checkbox" id="cTurbo"> Tryb Turbo OBD (wyzsze Hz dla korekt / MAP / O2)</label>
    <label class="chk"><input type="checkbox" id="cStagFilt"> Filtr mapy STAG (odrzucaj hamowanie silnikiem, zimny silnik i przejsciowe)</label>
    <div class="grid3">
      <div class="form-row"><label>Min. temp (&deg;C)</label><input id="cMinEct" type="number" min="40" max="100"></div>
      <div class="form-row"><label>Prog OK (&plusmn;%)</label><input id="cOk" type="number" step="0.5" min="2" max="15"></div>
      <div class="form-row"><label>Alarm (&plusmn;%)</label><input id="cWarn" type="number" step="0.5" min="5" max="30"></div>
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
    <h3>Siec WiFi (otwarta, bez hasla)</h3>
    <div class="form-row"><label>Nazwa sieci WiFi (SSID)</label><input id="cSsid" maxlength="32"></div>
    <div id="cfgMsg" style="font-size:13px;margin:6px 0;min-height:18px"></div>
    <button class="btn pri" style="width:100%" onclick="saveSettings()">Zapisz ustawienia</button>
  </div>
</section>

</div>

<nav class="bnav">
  <button class="act" onclick="showTab('live',this)">NA ZYWO</button>
  <button onclick="showTab('map',this)">MAPA STAG</button>
  <button onclick="showTab('files',this)">PLIKI</button>
  <button onclick="showTab('dtc',this)">DTC</button>
  <button onclick="showTab('cfg',this)">USTAW.</button>
</nav>

<script>
// Same grid points as the STAG map; keep in sync with HEATMAP_* in fuel_trim.h
const RPM_BINS=12,MAP_BINS=10;
const RPM_LABELS=Array.from({length:RPM_BINS},(_,i)=>String((i+1)*500));
const MAP_LABELS=Array.from({length:MAP_BINS},(_,i)=>((i+1)/10).toFixed(1));
const MIN_RELIABLE_SAMPLES=15;

let S={
  tab:'live',logging:false,demo:false,
  hmView:'lpg1',hmData:null,hist:[],
  filesCache:[],
  anaLpgRows:[],anaPbRows:null,anaHm:'lpg1',anaName:'',anaTwoFile:false,
  dtcTimer:null,minEct:80
};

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
  if(name==='dtc')fetchDtc();
  if(name==='cfg')loadSettings();
}

async function api(url,opts){return fetch(url,opts);}
async function postForm(url,obj){
  return api(url,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(obj).toString()});
}
function syncTime(){postForm('/api/time',{epoch:String(Math.floor(Date.now()/1000)),tz:String(-new Date().getTimezoneOffset())}).catch(()=>{});}

function bannerClass(st){
  if(st===6)return 'banner s-lean';
  if(st===5)return 'banner s-lean-s';
  if(st===4)return 'banner s-ok';
  if(st===3)return 'banner s-rich-s';
  if(st===2)return 'banner s-rich';
  if(st===1)return 'banner s-ol';
  return 'banner';
}
function trimToPctPos(v){return 50+(Math.max(-25,Math.min(25,v||0))/25)*48;}

async function pollLive(){
  try{
    const r=await api('/api/live');
    const d=await r.json();
    S.logging=!!d.log.on;
    S.demo=!!d.demo;

    const pEcu=$('pEcu');
    if(d.demo){pEcu.textContent='DEMO 3.6';pEcu.className='pill demo';}
    else if(d.ecu){pEcu.textContent='ECU '+d.baud+'k'+(d.sys.turbo?' T':'');pEcu.className='pill ok';}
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
      $('bDiff').textContent='--';db.className='diff-bar';
    }

    $('vMapBar').textContent=d.eng.hasMap?d.eng.mapBar.toFixed(2)+' bar':'--';
    $('vMapKpa').textContent=d.eng.hasMap?(Math.round(d.eng.mapKpa)+' kPa'):'-- kPa';
    $('vRpm').textContent=d.eng.hasRpm?Math.round(d.eng.rpm):'--';
    $('vEct').textContent=d.eng.hasEct?Math.round(d.eng.ect):'--';
    $('vLoad').textContent=d.eng.hasLoad?d.eng.load.toFixed(0):'--';
    $('vThr').textContent=d.eng.hasThr?d.eng.thr.toFixed(0):'--';
    $('vSpd').textContent=d.eng.hasSpd?Math.round(d.eng.spd):'--';
    $('vTim').textContent=d.eng.hasTim?d.eng.tim.toFixed(1):'--';
    $('vVolt').textContent=d.eng.hasVolt?d.eng.volt.toFixed(2):'--';
    $('vFltAcc').textContent=String(d.flt.acc||0);
    $('canInfo').textContent='RX:'+d.sys.rx+' TX:'+d.sys.tx+' Bat:'+d.sys.batt+'%';

    $('btnRec').textContent=d.log.on?'Zatrzymaj zapis':'Start zapisu CSV';
    $('btnRec').className=d.log.on?'btn red':'btn grn';
    $('btnDemo').className=d.demo?'btn pri':'btn';

    const freeMB=(d.log.freeKB/1024).toFixed(1);
    $('logMeta').textContent=d.log.backend+' | Wolne: '+freeMB+' MB'+(d.log.on?(' | Plik: '+d.log.file+' ('+d.log.rows+' wierszy)'):'')+(d.log.err?(' | '+d.log.err):'');
  }catch(e){}
}

async function fetchHistory(){
  try{
    const r=await api('/api/history');
    S.hist=await r.json();
    drawChart('liveChart',S.hist.map(p=>({t1:p[2]/10,t2:p[3]/10,s1:p[0]/10})));
  }catch(e){}
}

function drawChart(canvasId,pts){
  const cv=$(canvasId);if(!cv)return;
  const ctx=cv.getContext('2d');
  const W=cv.width,H=cv.height;
  ctx.clearRect(0,0,W,H);
  const padL=36,padR=8,padT=10,padB=16,pw=W-padL-padR,ph=H-padT-padB;
  const yOf=v=>padT+ph*(1-(Math.max(-25,Math.min(25,v))+25)/50);

  ctx.fillStyle='rgba(34,197,94,0.12)';
  ctx.fillRect(padL,yOf(5),pw,yOf(-5)-yOf(5));
  ctx.font='11px sans-serif';ctx.fillStyle='#94a3b8';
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

// ============================================================================
// Dual-bank Map Builders (LPG B1/B2, PB B1/B2, LPG-PB B1/B2, Asymmetry)
// ============================================================================

function deriveAllViews(lpgRaw,pbRaw){
  // lpgRaw / pbRaw: RPM_BINS x MAP_BINS of {b1, n1, b2, n2}
  const mapGrid=fn=>Array.from({length:RPM_BINS},(_,r)=>Array.from({length:MAP_BINS},(_,c)=>fn(lpgRaw[r][c],pbRaw[r][c],r,c)));
  const lpg1=mapGrid(L=>({v:L.n1?L.b1:null,n:L.n1}));
  const lpg2=mapGrid(L=>({v:L.n2?L.b2:null,n:L.n2}));
  const pb1 =mapGrid((_,P)=>({v:P.n1?P.b1:null,n:P.n1}));
  const pb2 =mapGrid((_,P)=>({v:P.n2?P.b2:null,n:P.n2}));
  const lpg_pb1=mapGrid((L,P)=>{const n=Math.min(L.n1,P.n1);return {v:n?(L.b1-P.b1):null,n};});
  const lpg_pb2=mapGrid((L,P)=>{const n=Math.min(L.n2,P.n2);return {v:n?(L.b2-P.b2):null,n};});
  const diff=mapGrid(L=>{const n=Math.min(L.n1,L.n2);return {v:n?(L.b1-L.b2):null,n};});
  const diff_pb=mapGrid((L,P)=>{
    const n=Math.min(L.n1,L.n2,P.n1,P.n2);
    return {v:n?((L.b1-P.b1)-(L.b2-P.b2)):null,n};
  });
  return {lpg1,lpg2,pb1,pb2,lpg_pb1,lpg_pb2,diff,diff_pb};
}

function renderHeatmap(containerId,grid,isDiff){
  let reliable=0,any=0;
  let h='<table class="hm"><thead><tr><th>RPM \\ MAP [bar]</th>';
  MAP_LABELS.forEach(m=>h+='<th>'+m+'</th>');
  h+='</tr></thead><tbody>';
  for(let r=RPM_BINS-1;r>=0;r--){ // Highest RPM on top, like in STAG
    h+='<tr><th>'+RPM_LABELS[r]+'</th>';
    for(let c=0;c<MAP_BINS;c++){
      const cell=grid[r][c];
      if(!cell||cell.n===0){
        h+='<td style="color:#475569">--</td>';
      }else{
        any++;
        const isLow=cell.n<MIN_RELIABLE_SAMPLES;
        if(!isLow)reliable++;
        const bg=cellBg(cell.v,isDiff);
        h+='<td class="'+(isLow?'low':'')+'" style="background:'+bg+';font-weight:'+(isLow?'600':'800')+'">'
          +(cell.v>0?'+':'')+cell.v.toFixed(1)+'%<span class="n">n='+cell.n+'</span></td>';
      }
    }
    h+='</tr>';
  }
  h+='</tbody></table>';
  $(containerId).innerHTML=h;
  return {reliable,any};
}

function buildStagSummaryHtml(views,activeView){
  const target=views[activeView];
  // Compute weighted bank balance (B2 - B1 -> positive means Bank 2 is leaner than Bank 1 -> add % to Bank 2)
  let sumDiff=0,wDiff=0,sumAdjDiff=0,wAdj=0;
  const worst=[];
  for(let r=0;r<RPM_BINS;r++){
    for(let c=0;c<MAP_BINS;c++){
      const d=views.diff[r][c];
      if(d.n>=5&&d.v!==null){sumDiff+=(-d.v)*d.n;wDiff+=d.n;}
      const dp=views.diff_pb[r][c];
      if(dp.n>=5&&dp.v!==null){sumAdjDiff+=(-dp.v)*dp.n;wAdj+=dp.n;}
      const tc=target[r][c];
      if(tc&&tc.n>=5&&tc.v!==null&&Math.abs(tc.v)>5){
        worst.push({r,c,v:tc.v,n:tc.n,rel:tc.n>=MIN_RELIABLE_SAMPLES});
      }
    }
  }
  if(!wDiff&&!worst.length)return '';
  worst.sort((a,b)=>(b.rel-a.rel)||(Math.abs(b.v)-Math.abs(a.v)));
  const lines=[];
  if(wAdj>0){
    const avg=sumAdjDiff/wAdj;
    const hint=Math.abs(avg)<3?'banki rowne wzgledem PB':(avg>0?('podnies korekcje Bank 2 o ok. +'+avg.toFixed(1)+'%'):('obniz korekcje Bank 2 o ok. '+avg.toFixed(1)+'%'));
    lines.push('<b>Korekcja bankow (LPG&minus;PB):</b> B2 wzgledem B1 = <b>'+fmtSign(avg)+'</b> &rarr; '+hint);
  }else if(wDiff>0){
    const avg=sumDiff/wDiff;
    const hint=Math.abs(avg)<3?'banki w normie':(avg>0?('Bank 2 ubozszy o '+avg.toFixed(1)+'% &rarr; sprawdz korekcje B2/listwe'):('Bank 1 ubozszy o '+Math.abs(avg).toFixed(1)+'% &rarr; sprawdz korekcje B1/listwe'));
    lines.push('<b>Balans bankow (LPG):</b> B2 wzgledem B1 = <b>'+fmtSign(avg)+'</b> &rarr; '+hint);
  }
  if(worst.length){
    const top=worst.slice(0,3).map(x=>RPM_LABELS[x.r]+' / '+MAP_LABELS[x.c]+'b: <b>'+fmtSign(x.v)+'</b> (n='+x.n+(x.rel?'':'!')+')');
    lines.push('<b>Najwieksze odchyly (widok aktywny):</b> '+top.join(' &bull; '));
  }
  return lines.join('<br>');
}

function liveApiToRaw(arr){
  return arr.map(row=>row.map(c=>({b1:c[0],n1:c[1],b2:c[2],n2:c[3]})));
}

function renderLiveMap(){
  if(!S.hmData)return;
  const views=deriveAllViews(liveApiToRaw(S.hmData.lpg),liveApiToRaw(S.hmData.pb));
  const isDiff=(S.hmView==='diff'||S.hmView==='diff_pb');
  const cov=renderHeatmap('liveHmBox',views[S.hmView],isDiff);
  $('liveCov').textContent='Pewne (>=15): '+cov.reliable+'/'+(RPM_BINS*MAP_BINS);
  const f=S.hmData.flt||{acc:0,ol:0,dfco:0,cold:0,tr:0};
  $('liveFltBar').innerHTML='<span>Przyjeto: <strong>'+f.acc+'</strong></span><span>Odrzucono: OL='+f.ol+' | Ham.siln='+f.dfco+' | Zimny='+f.cold+' | Przejsc='+f.tr+'</span>';
  const sumHtml=buildStagSummaryHtml(views,S.hmView);
  $('liveSummary').innerHTML=sumHtml;
  $('liveSummary').classList.toggle('hidden',!sumHtml);
}

async function fetchHeatmap(){
  try{
    const r=await api('/api/heatmap');
    S.hmData=await r.json();
    renderLiveMap();
  }catch(e){}
}

function setHmView(v,btn){
  S.hmView=v;
  document.querySelectorAll('#liveHmTabs button').forEach(b=>b.classList.remove('act'));
  if(btn)btn.classList.add('act');
  renderLiveMap();
}

function downloadText(filename,text){
  const blob=new Blob([text],{type:'text/csv;charset=utf-8'});
  const a=document.createElement('a');
  a.href=URL.createObjectURL(blob);a.download=filename;
  document.body.appendChild(a);a.click();document.body.removeChild(a);
}

function formatStagMapCsv(title,views){
  let out='# '+title+'\n';
  out+='# (+) = UBOGO -> w STAG 300-6 QMAX+ podnies mnoznik/mape 3D o tyle %\n';
  out+='# (-) = BOGATO -> w STAG 300-6 QMAX+ obniz mnoznik/mape 3D o tyle %\n';
  out+='# Uwaga: komorki oznaczone * maja mniej niz '+MIN_RELIABLE_SAMPLES+' probek\n\n';
  const emit=(label,g)=>{
    out+=label+'\nRPM\\MAP_bar;'+MAP_LABELS.map(m=>m.replace('.',',')).join(';')+'\n';
    for(let r=RPM_BINS-1;r>=0;r--){
      const vals=[];
      for(let c=0;c<MAP_BINS;c++){
        const cell=g[r][c];
        vals.push(cell&&cell.n>0?((cell.v>0?'+':'')+cell.v.toFixed(1)+'% (n='+cell.n+(cell.n<MIN_RELIABLE_SAMPLES?'*':'')+')'):'');
      }
      out+=RPM_LABELS[r]+';'+vals.join(';')+'\n';
    }
    out+='\n';
  };
  emit('LPG - BANK 1 (cyl. 1-3-5)',views.lpg1);
  emit('LPG - BANK 2 (cyl. 2-4-6)',views.lpg2);
  emit('ROZNICA LPG - PB - BANK 1 (cyl. 1-3-5)',views.lpg_pb1);
  emit('ROZNICA LPG - PB - BANK 2 (cyl. 2-4-6)',views.lpg_pb2);
  emit('PB WZORZEC - BANK 1 (cyl. 1-3-5)',views.pb1);
  emit('PB WZORZEC - BANK 2 (cyl. 2-4-6)',views.pb2);
  emit('ASYMETRIA BANKOW B1 - B2 (LPG)',views.diff);
  return out;
}

function exportLiveStagCsv(){
  if(!S.hmData)return;
  const views=deriveAllViews(liveApiToRaw(S.hmData.lpg),liveApiToRaw(S.hmData.pb));
  downloadText('mapa_stag_live.csv',formatStagMapCsv('Mapa STAG 300-6 QMAX+ (Live)',views));
}

async function setFuel(m){await postForm('/api/fuel',{mode:m});pollLive();}
async function toggleLog(){await postForm(S.logging?'/api/log/stop':'/api/log/start',{});pollLive();if(S.tab==='files')loadFiles();}
async function toggleDemo(){await postForm('/api/demo',{enabled:S.demo?'0':'1'});pollLive();}
async function resetStats(){await postForm('/api/stats/reset',{});fetchHeatmap();fetchHistory();}

// ============================================================================
// Files, 2-File PB vs LPG Comparator & Strict Filtered CSV Analyzer
// ============================================================================

async function loadFiles(){
  try{
    const r=await api('/api/files');
    const j=await r.json();
    S.filesCache=j.files||[];
    $('stInfo').textContent=j.backend+' ('+(j.freeKB/1024).toFixed(1)+' / '+(j.totalKB/1024).toFixed(1)+' MB wolne)';
    const box=$('filesList');
    const opts=S.filesCache.map(f=>`<option value="${f.name}">${f.name} (${(f.size/1024).toFixed(1)} KB)</option>`).join('');
    $('cmpPb').innerHTML=opts||'<option value="">-- brak plikow --</option>';
    $('cmpLpg').innerHTML=opts||'<option value="">-- brak plikow --</option>';
    if(S.filesCache.length>=2)$('cmpPb').selectedIndex=1;

    if(!S.filesCache.length){box.innerHTML='<p style="color:var(--mut)">Brak zapisanych plikow jazdy.</p>';return;}
    box.innerHTML=S.filesCache.map(f=>`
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
  if(!r.ok)alert(await r.text());
  loadFiles();
}

function nearestBin(v,step,bins){return Math.max(0,Math.min(bins-1,Math.floor(v/step+0.5)-1));}
function rpmBin(rpm){return nearestBin(rpm,500,RPM_BINS);}
function mapBin(kpa){return nearestBin(kpa,10,MAP_BINS);}

function parseDriveCsv(text){
  const lines=text.trim().split(/\r?\n/);
  if(lines.length<2)return [];
  const hdr=lines[0].split(',');
  const idx=k=>hdr.indexOf(k);
  const iMs=idx('elapsed_ms'),iFuel=idx('fuel_mode'),iRpm=idx('rpm'),iMap=idx('map_kpa'),iLoad=idx('load_pct'),
        iSpd=idx('speed_kmh'),iThr=idx('throttle_pct'),iEct=idx('coolant_c'),
        iT1=idx('total1_pct'),iT2=idx('total2_pct'),iS1=idx('stft1_pct'),iS2=idx('stft2_pct'),
        iO1=idx('o2_b1s1_v'),iO2=idx('o2_b2s1_v'),iSt=idx('mixture_state'),
        iFs1=idx('fuel_status1'),iFs2=idx('fuel_status2');
  const rows=[];
  for(let i=1;i<lines.length;i++){
    const c=lines[i].split(',');
    if(c.length<8)continue;
    const pf=j=>(j>=0&&c[j]!==''&&c[j]!==undefined)?parseFloat(c[j]):null;
    rows.push({
      ms:pf(iMs),fuel:iFuel>=0?(c[iFuel]||'LPG'):'LPG',
      rpm:pf(iRpm),map:pf(iMap),load:pf(iLoad),spd:pf(iSpd),thr:pf(iThr),ect:pf(iEct),
      t1:pf(iT1),t2:pf(iT2),s1:pf(iS1),s2:pf(iS2),
      o1:pf(iO1),o2:pf(iO2),
      st:iSt>=0?c[iSt]:'',fs1:iFs1>=0?c[iFs1]:'',fs2:iFs2>=0?c[iFs2]:''
    });
  }
  // Logs from firmware <=1.1.0 may start with a wrapped (~2^32) elapsed_ms
  if(rows.length>1&&rows[0].ms!==null&&rows[1].ms!==null&&rows[0].ms>rows[1].ms)rows[0].ms=0;
  return rows;
}

function isRowStrictClosed(r){
  const cl=s=>!s||s==='CLOSED'||s==='CL-BLAD';
  if(r.fs1&&!cl(r.fs1))return false;
  if(r.fs2&&!cl(r.fs2))return false;
  if(r.thr!==null&&r.thr>=82&&r.s1!==null&&Math.abs(r.s1)<0.01&&(r.s2===null||Math.abs(r.s2)<0.01))return false;
  return true;
}

function isRowDfco(r){
  if(r.rpm!==null&&r.rpm>1100&&r.map!==null&&r.map<=26)return true;
  if(r.rpm!==null&&r.rpm>1200&&r.spd!==null&&r.spd>10&&r.load!==null&&r.load<14)return true;
  return false;
}

function accumulateRowsIntoGrid(rows,grid,opts,forcedFuel,metrics){
  let lastNonClosedMs=null,prev=null;
  const step=Math.max(1,Math.floor(rows.length/240));
  rows.forEach((r,i)=>{
    const mapVal=r.map!==null?r.map:r.load;
    if(metrics&&i%step===0)metrics.chartPts.push({t1:r.t1,t2:r.t2,s1:r.s1});
    const fuelTag=(forcedFuel||r.fuel)==='PB'?'PB':'LPG';
    const fm=metrics.fuel[fuelTag];
    if(r.fs1==='OL-OBC'&&mapVal!==null&&mapVal>=75){
      [r.o1,r.o2].forEach(ov=>{if(ov!==null&&(fm.minWotO2===null||ov<fm.minWotO2))fm.minWotO2=ov;});
    }

    const ms=(r.ms!==null)?r.ms:(i*200);
    const closed=isRowStrictClosed(r);
    if(!closed){
      lastNonClosedMs=ms;
      metrics.flt.ol++;
      prev={ms,map:r.map,thr:r.thr};
      return;
    }
    if(opts.stagFilter&&isRowDfco(r)){
      lastNonClosedMs=ms;
      metrics.flt.dfco++;
      prev={ms,map:r.map,thr:r.thr};
      return;
    }
    if(lastNonClosedMs!==null&&(ms-lastNonClosedMs)<1500){
      metrics.flt.ol++;
      prev={ms,map:r.map,thr:r.thr};
      return;
    }
    if(opts.stagFilter&&r.ect!==null&&r.ect<opts.minEct){
      metrics.flt.cold++;
      prev={ms,map:r.map,thr:r.thr};
      return;
    }
    if(opts.stagFilter&&prev){
      const dt=(ms-prev.ms)/1000;
      if(dt>=0.05&&dt<=2.5){
        const dm=(r.map!==null&&prev.map!==null)?Math.abs(r.map-prev.map)/dt:0;
        const dth=(r.thr!==null&&prev.thr!==null)?Math.abs(r.thr-prev.thr)/dt:0;
        if(dm>8||dth>10){
          metrics.flt.tr++;
          prev={ms,map:r.map,thr:r.thr};
          return;
        }
      }
    }
    prev={ms,map:r.map,thr:r.thr};

    const targetGrid=(fuelTag==='PB')?grid.pb:grid.lpg;
    if(r.rpm!==null&&r.rpm>400&&mapVal!==null){
      const rb=rpmBin(r.rpm),mb=mapBin(mapVal);
      if(r.t1!==null){targetGrid[rb][mb].s1+=r.t1;targetGrid[rb][mb].n1++;}
      if(r.t2!==null){targetGrid[rb][mb].s2+=r.t2;targetGrid[rb][mb].n2++;}
      metrics.flt.acc++;
    }
    // KPIs are kept per fuel: averaging PB and LPG together would be meaningless
    if(r.st.includes('BOGATO'))fm.rich++;
    else if(r.st.includes('UBOGO'))fm.lean++;
    else if(r.st==='OK')fm.ok++;
    if(r.t1!==null){fm.sum1+=r.t1;fm.n1++;}
    if(r.t2!==null){fm.sum2+=r.t2;fm.n2++;}
    if(r.t1!==null&&r.t2!==null){
      const d=Math.abs(r.t1-r.t2);if(d>fm.maxImb)fm.maxImb=d;
    }
  });
}

function computeAnalysis(lpgRows,pbRows,stagFilter,minEct){
  const mk=()=>Array.from({length:RPM_BINS},()=>Array.from({length:MAP_BINS},()=>({s1:0,n1:0,s2:0,n2:0})));
  const grids={lpg:mk(),pb:mk()};
  const mkFuel=()=>({rich:0,ok:0,lean:0,sum1:0,n1:0,sum2:0,n2:0,maxImb:0,minWotO2:null});
  const metrics={chartPts:[],fuel:{LPG:mkFuel(),PB:mkFuel()},
                 flt:{acc:0,ol:0,dfco:0,cold:0,tr:0}};
  const opts={stagFilter,minEct:minEct||80};
  if(pbRows){
    accumulateRowsIntoGrid(pbRows,grids,opts,'PB',metrics);
    metrics.chartPts=[];
    accumulateRowsIntoGrid(lpgRows,grids,opts,'LPG',metrics);
  }else{
    accumulateRowsIntoGrid(lpgRows,grids,opts,null,metrics);
  }
  const fin=g=>g.map(row=>row.map(c=>({b1:c.n1?c.s1/c.n1:0,n1:c.n1,b2:c.n2?c.s2/c.n2:0,n2:c.n2})));
  const views=deriveAllViews(fin(grids.lpg),fin(grids.pb));
  const kpi=f=>({
    n:f.n1+f.n2,rich:f.rich,ok:f.ok,lean:f.lean,total:f.rich+f.ok+f.lean,
    avg1:f.n1?f.sum1/f.n1:null,avg2:f.n2?f.sum2/f.n2:null,
    maxImb:f.maxImb,minWotO2:f.minWotO2
  });
  return {views,chartPts:metrics.chartPts,flt:metrics.flt,lpg:kpi(metrics.fuel.LPG),pb:kpi(metrics.fuel.PB)};
}

let lastAna=null;
// Never leave the previous file's result (or its export) under a new name
function clearAnalysis(msg){
  lastAna=null;S.anaLpgRows=[];S.anaPbRows=null;
  ['anaFltBar','anaKpi','anaHmBox','anaSummary'].forEach(id=>{$(id).innerHTML='';});
  $('anaSummary').classList.add('hidden');
  drawChart('anaChart',[]);
  $('anaName').textContent=msg;
}
async function fetchCsvRows(name){
  const r=await api('/api/files/download?inline=1&name='+encodeURIComponent(name));
  if(!r.ok)throw new Error('HTTP '+r.status);
  return parseDriveCsv(await r.text());
}
async function analyzeFile(name){
  $('anaCard').classList.remove('hidden');
  clearAnalysis(name+' (wczytywanie...)');
  try{
    const rows=await fetchCsvRows(name);
    if(!rows.length){clearAnalysis(name+' - plik nie zawiera danych');return;}
    S.anaLpgRows=rows;
    S.anaPbRows=null;
    S.anaTwoFile=false;
    S.anaName=name;
    $('anaName').textContent=name+' ('+S.anaLpgRows.length+' wierszy)';
    renderAnalysis();
    $('anaCard').scrollIntoView({behavior:'smooth'});
  }catch(e){clearAnalysis('Blad odczytu pliku '+name);}
}

async function compareTwoFiles(){
  const pbName=$('cmpPb').value,lpgName=$('cmpLpg').value;
  if(!pbName||!lpgName){alert('Wybierz oba pliki (PB i LPG)');return;}
  $('anaCard').classList.remove('hidden');
  clearAnalysis('Wczytywanie '+pbName+' vs '+lpgName+'...');
  try{
    const pbRows=await fetchCsvRows(pbName),lpgRows=await fetchCsvRows(lpgName);
    if(!pbRows.length||!lpgRows.length){
      clearAnalysis((pbRows.length?lpgName:pbName)+' - plik nie zawiera danych');return;
    }
    S.anaPbRows=pbRows;
    S.anaLpgRows=lpgRows;
    S.anaTwoFile=true;
    S.anaName=lpgName+'_vs_'+pbName;
    $('anaName').textContent='LPG: '+lpgName+' vs PB: '+pbName;
    // Switch directly to LPG-PB B1 tab
    S.anaHm='lpg_pb1';
    document.querySelectorAll('#anaHmTabs button').forEach(b=>b.classList.toggle('act',b.textContent.includes('PB B1')&&b.textContent.includes('LPG')));
    renderAnalysis();
    $('anaCard').scrollIntoView({behavior:'smooth'});
  }catch(e){clearAnalysis('Blad wczytywania plikow');}
}

function setAnaHm(h,btn){
  S.anaHm=h;
  document.querySelectorAll('#anaHmTabs button').forEach(b=>b.classList.remove('act'));
  if(btn)btn.classList.add('act');
  renderAnalysis();
}

function renderAnalysis(){
  if(!S.anaLpgRows.length)return;
  const useFilt=$('anaFiltChk').checked;
  const a=computeAnalysis(S.anaLpgRows,S.anaPbRows,useFilt,S.minEct);
  $('anaMinEct').textContent=S.minEct;
  lastAna=a;
  const f=a.flt;
  const isDiff=(S.anaHm==='diff'||S.anaHm==='diff_pb');
  const cov=renderHeatmap('anaHmBox',a.views[S.anaHm],isDiff);
  $('anaFltBar').innerHTML='<span>Przyjeto: <strong>'+f.acc+'</strong> (Pewne komorki: '+cov.reliable+'/'+(RPM_BINS*MAP_BINS)+')</span>'
    +'<span>Odrzucono: OL='+f.ol+' | Ham.siln='+f.dfco+' | Zimny='+f.cold+' | Przejsc='+f.tr+'</span>';
  const fuelName=a.lpg.n?'LPG':'PB',k=a.lpg.n?a.lpg:a.pb;
  const pct=x=>k.total?Math.round(x*100/k.total)+'%':'--';
  const avgTile=(f,b,v)=>`<div class="m"><div class="k">Sr. ${f} Bank ${b} (CL)</div><div class="v ${clsTrim(v)}">${fmtSign(v)}</div></div>`;
  $('anaKpi').innerHTML=`
    ${avgTile(fuelName,1,k.avg1)}${avgTile(fuelName,2,k.avg2)}
    ${(a.lpg.n&&a.pb.n)?avgTile('PB',1,a.pb.avg1)+avgTile('PB',2,a.pb.avg2):''}
    <div class="m"><div class="k">Max B1&minus;B2 (${fuelName})</div><div class="v">${k.maxImb.toFixed(1)}%</div></div>
    <div class="m"><div class="k">BOGATO (${fuelName})</div><div class="v c-rich">${pct(k.rich)}</div></div>
    <div class="m"><div class="k">OK (&plusmn;5%)</div><div class="v c-ok">${pct(k.ok)}</div></div>
    <div class="m"><div class="k">UBOGO / min O2 but</div><div class="v c-lean">${pct(k.lean)}${k.minWotO2!==null?' / '+k.minWotO2.toFixed(2)+'V':''}</div></div>
  `;
  drawChart('anaChart',a.chartPts);
  const sumHtml=buildStagSummaryHtml(a.views,S.anaHm);
  $('anaSummary').innerHTML=sumHtml;
  $('anaSummary').classList.toggle('hidden',!sumHtml);
}

function exportAnalyzedStagCsv(){
  if(!lastAna)return;
  const base=(S.anaName||'log').replace(/\.csv/gi,'');
  downloadText(base+'_STAG_mapy.csv',formatStagMapCsv('Analiza STAG 300-6 QMAX+ ('+S.anaName+')',lastAna.views));
}

// ============================================================================
// OBD-II DTC (Mode 03 / 07 / 04)
// ============================================================================

async function fetchDtc(){
  try{
    const r=await api('/api/dtc');
    const j=await r.json();
    $('dtcMsg').textContent=j.msg||'--';
    const renderList=(elId,arr,isPend,ok)=>{
      if(j.busy){$(elId).innerHTML='<p style="color:var(--mut);font-size:13px">Odczyt...</p>';return;}
      if(!j.hasRes){$(elId).innerHTML='<p style="color:var(--mut);font-size:13px">Kliknij Odczytaj bledy</p>';return;}
      if(!ok){$(elId).innerHTML='<p class="c-lean" style="font-size:13px;font-weight:700">Nie odczytano - ECU nie odpowiedzialo (to NIE znaczy, ze brak bledow)</p>';return;}
      if(!arr.length){$(elId).innerHTML='<p class="c-ok" style="font-size:13px;font-weight:700">Brak bledow</p>';return;}
      $(elId).innerHTML=arr.map(x=>`<div class="dtc-row"><span class="dtc-code ${isPend?'pend':''}">${x.c}</span><div>${x.d}</div></div>`).join('');
    };
    renderList('dtcStored',j.stored||[],false,j.stOk);
    renderList('dtcPending',j.pending||[],true,j.pdOk);
    if(j.busy){
      clearTimeout(S.dtcTimer);
      S.dtcTimer=setTimeout(fetchDtc,350);
    }
  }catch(e){}
}

async function readDtc(){
  $('dtcMsg').textContent='Wysylam zapytanie Mode 03 / 07...';
  await postForm('/api/dtc/read',{});
  setTimeout(fetchDtc,250);
}

async function clearDtc(){
  if(!confirm('Skasowac wszystkie bledy DTC w ECU (Mode 04)? Spowoduje to tez zgaszenie Check Engine i wyzerowanie monitorow gotowosci.'))return;
  $('dtcMsg').textContent='Wysylam kasowanie Mode 04...';
  await postForm('/api/dtc/clear',{});
  setTimeout(fetchDtc,300);
}

// ============================================================================
// Settings
// ============================================================================

async function loadSettings(){
  try{
    const r=await api('/api/settings');
    const c=await r.json();
    $('cBaud').value=String(c.canBaud);
    $('cId').value=String(c.canId);
    $('cSwap').checked=!!c.swapPins;
    $('cTurbo').checked=!!c.turboObd;
    $('cStagFilt').checked=!!c.stagFilt;
    $('cMinEct').value=c.minEct;S.minEct=c.minEct;
    $('cOk').value=c.okThr;
    $('cWarn').value=c.warnThr;
    $('cInt').value=String(c.logMs);
    $('cAutoLog').checked=!!c.autoLog;
    $('cBuz').checked=!!c.buzzer;
    $('cSsid').value=c.ssid;
    $('cfgMsg').textContent='';
  }catch(e){}
}

async function saveSettings(){
  $('cfgMsg').textContent='Zapisywanie...';
  try{
    const p={
      canBaud:$('cBaud').value,canId:$('cId').value,swapPins:$('cSwap').checked?'1':'0',
      turboObd:$('cTurbo').checked?'1':'0',stagFilt:$('cStagFilt').checked?'1':'0',
      minEct:$('cMinEct').value,okThr:$('cOk').value,warnThr:$('cWarn').value,
      logMs:$('cInt').value,autoLog:$('cAutoLog').checked?'1':'0',
      buzzer:$('cBuz').checked?'1':'0',ssid:$('cSsid').value
    };
    const r=await postForm('/api/settings',p);
    $('cfgMsg').textContent=await r.text();
    $('cfgMsg').style.color=r.ok?'#4ade80':'#f87171';
    if(r.ok)S.minEct=Math.min(100,Math.max(40,parseInt(p.minEct,10)||80));
  }catch(e){$('cfgMsg').textContent='Blad zapisu';}
}

setInterval(()=>{pollLive();},350);
setInterval(()=>{if(S.tab==='live')fetchHistory();},1500);
setInterval(()=>{if(S.tab==='map')fetchHeatmap();},2000);
setInterval(syncTime,60000);
syncTime();
loadSettings();
pollLive();
fetchHistory();
</script>
</body>
</html>
)rawliteral";
