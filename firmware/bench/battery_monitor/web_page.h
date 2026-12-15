// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// Battery log page. Self-contained: no CDN, works without internet.
#pragma once

#include <Arduino.h>

const char WEB_PAGE[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Battery Voltage Monitor</title>
<style>
  :root{
    --bg:#0a0c10;--panel:#12161e;--border:#1e2533;
    --accent:#00e5ff;--warn:#ff9100;--danger:#ff1744;--ok:#00e676;
    --txt:#c8d6e5;--dim:#4a5568;
  }
  *{box-sizing:border-box;margin:0;padding:0}
  body{background:var(--bg);color:var(--txt);
       font-family:monospace;
       min-height:100vh;padding:16px;
       display:flex;flex-direction:column;align-items:center}

  h1{font-size:1.1rem;letter-spacing:.3em;color:var(--accent);
     text-transform:uppercase;margin:8px 0 18px;opacity:.9}

  .sb{display:flex;justify-content:space-between;align-items:center;
      width:100%;max-width:920px;background:var(--panel);
      border:1px solid var(--border);border-radius:8px;
      padding:8px 16px;margin-bottom:14px;font-size:.82rem;flex-wrap:wrap;gap:6px}
  .dot{width:9px;height:9px;border-radius:50%;background:var(--danger);
       display:inline-block;margin-right:6px;vertical-align:middle}
  .dot.ok{background:var(--ok);box-shadow:0 0 7px var(--ok)}
  .hi{color:var(--accent)}

  .gauges{display:grid;grid-template-columns:repeat(auto-fit,minmax(160px,1fr));
          gap:12px;width:100%;max-width:920px;margin-bottom:14px}
  .g{background:var(--panel);border:1px solid var(--border);border-radius:10px;
     padding:16px 12px;text-align:center}
  .gl{font-size:.6rem;letter-spacing:.18em;text-transform:uppercase;
      color:var(--dim);margin-bottom:8px}
  .gv{font-size:2.1rem;font-weight:700;line-height:1;transition:color .25s}
  .gu{font-size:.65rem;color:var(--dim);margin-top:4px;letter-spacing:.1em}
  .gbar{height:3px;border-radius:2px;background:var(--border);margin-top:10px;overflow:hidden}
  .gfill{height:100%;border-radius:2px;transition:width .12s linear,background .3s}

  .cc{width:100%;max-width:920px;background:var(--panel);
      border:1px solid var(--border);border-radius:10px;
      padding:14px 16px;margin-bottom:14px}
  .ct{font-size:.6rem;letter-spacing:.18em;text-transform:uppercase;
      color:var(--dim);margin-bottom:8px}
  canvas{width:100%!important;height:170px!important;display:block;cursor:crosshair}

  .hc{width:100%;max-width:920px;background:var(--panel);
      border:1px solid var(--border);border-radius:10px;
      padding:14px 16px;margin-bottom:14px}
  .ht{font-size:.6rem;letter-spacing:.18em;text-transform:uppercase;
      color:var(--dim);margin-bottom:10px;
      display:flex;justify-content:space-between;align-items:center}
  a.dl{font-size:.7rem;color:var(--ok);text-decoration:none;
       border:1px solid var(--ok);padding:3px 10px;border-radius:4px}
  a.dl:hover{background:var(--ok);color:#000}
  table{width:100%;border-collapse:collapse;font-size:.77rem}
  th{color:var(--dim);font-weight:400;letter-spacing:.1em;
     text-transform:uppercase;padding:5px 8px;
     border-bottom:1px solid var(--border);text-align:right}
  th:first-child{text-align:center}
  td{padding:4px 8px;border-bottom:1px solid rgba(30,37,51,.6);
     text-align:right;color:var(--txt)}
  td:first-child{text-align:center;color:var(--dim)}
  tr:hover td{background:rgba(0,229,255,.04)}
</style>
</head>
<body>

<h1>&#9889; Battery Voltage Monitor</h1>

<div class="sb">
  <span><span class="dot" id="dot"></span><span id="cs" style="color:var(--dim)">Connecting&#8230;</span></span>
  <span>Time:&nbsp;<span class="hi" id="rt">00:00:00</span></span>
  <span>Status:&nbsp;<span class="hi" id="st">&mdash;</span></span>
</div>

<div class="gauges">
  <div class="g">
    <div class="gl">Battery Voltage</div>
    <div class="gv" id="gV" style="color:var(--accent)">---</div>
    <div class="gu">Volts</div>
    <div class="gbar"><div class="gfill" id="bV" style="width:0%;background:var(--accent)"></div></div>
  </div>
  <div class="g">
    <div class="gl">State of Charge</div>
    <div class="gv" id="gP" style="color:var(--ok)">---</div>
    <div class="gu">Percent</div>
    <div class="gbar"><div class="gfill" id="bP" style="width:0%;background:var(--ok)"></div></div>
  </div>
  <div class="g">
    <div class="gl">Charge Rate</div>
    <div class="gv" id="gCr" style="color:var(--warn)">---</div>
    <div class="gu">% / hour</div>
    <div class="gbar"><div class="gfill" id="bCr" style="width:0%;background:var(--warn)"></div></div>
  </div>
  <div class="g">
    <div class="gl">Lowest Charge</div>
    <div class="gv" id="gLo" style="color:var(--danger)">---</div>
    <div class="gu">Percent</div>
    <div class="gbar"><div class="gfill" id="bLo" style="width:0%;background:var(--danger)"></div></div>
  </div>
</div>

<div class="cc">
  <div class="ct">Battery voltage &mdash; whole run &middot; <span id="trRes">5 min</span>/pt &middot; <span id="trDur">0m</span></div>
  <canvas id="cv2"></canvas>
</div>

<div class="cc">
  <div class="ct">Battery voltage &mdash; last 200 samples &middot; 500 ms/pt</div>
  <canvas id="cv"></canvas>
</div>

<div class="hc">
  <div class="ht">
    <span>5-Minute History Log</span>
    <span>
      <a class="dl" href="/download">&#128229; CSV</a>
      <a class="dl" id="fix" href="#" style="color:var(--accent);border-color:var(--accent)">Smooth view</a>
      <a class="dl" id="clr" href="#" style="color:var(--danger);border-color:var(--danger)">Clear</a>
    </span>
  </div>
  <table>
    <thead><tr>
      <th>Min</th><th>Voltage V</th><th>Charge %</th><th>Rate %/h</th><th>Low %</th>
    </tr></thead>
    <tbody id="hb"></tbody>
  </table>
</div>

<script>
// =====================================================
//  VOLTAGE WAVEFORM (fixed 3.0–4.3 V window)
// =====================================================
const WLEN  = 200;
const buf   = new Float32Array(WLEN).fill(0);
const VWMIN = 3.0, VWMAX = 4.3;

const cv  = document.getElementById('cv');
const ctx = cv.getContext('2d');

function resizeCv(){
  cv.width  = cv.offsetWidth  * devicePixelRatio;
  cv.height = cv.offsetHeight * devicePixelRatio;
}
resizeCv();
window.addEventListener('resize', function(){
  resizeCv(); resizeCv2(); drawTrend();
});

function drawWave(){
  const W = cv.width, H = cv.height;
  ctx.clearRect(0,0,W,H);

  ctx.strokeStyle = 'rgba(30,37,51,0.9)';
  ctx.lineWidth   = 1;
  for(let i=1;i<4;i++){
    const y = (H/4)*i;
    ctx.beginPath(); ctx.moveTo(0,y); ctx.lineTo(W,y); ctx.stroke();
  }

  ctx.fillStyle = '#4a5568';
  ctx.font      = (11*devicePixelRatio)+'px monospace';
  ctx.textAlign = 'left';
  for(let i=0;i<=4;i++){
    const v = VWMAX - (VWMAX-VWMIN)*(i/4);
    const y = (H/4)*i + 3*devicePixelRatio;
    ctx.fillText(v.toFixed(2)+'V', 4*devicePixelRatio, y);
  }

  const step = W / (WLEN - 1);
  ctx.beginPath();
  for(let i=0;i<WLEN;i++){
    const x = i * step;
    let f = (buf[i] - VWMIN) / (VWMAX - VWMIN);
    f = Math.max(0, Math.min(1, f));
    const y = H - f * H * 0.92 - H*0.02;
    i===0 ? ctx.moveTo(x,y) : ctx.lineTo(x,y);
  }
  ctx.strokeStyle = '#00e5ff';
  ctx.lineWidth   = 1.8 * devicePixelRatio;
  ctx.stroke();

  ctx.lineTo(W, H); ctx.lineTo(0, H); ctx.closePath();
  ctx.fillStyle = 'rgba(0,229,255,0.07)';
  ctx.fill();
}

function pushWave(v){
  buf.copyWithin(0, 1);
  buf[WLEN-1] = v;
  drawWave();
}

drawWave();
setInterval(drawWave, 500);

// =====================================================
//  VOLTAGE TREND (auto-scaled, auto-resolution)
// =====================================================
const cv2  = document.getElementById('cv2');
const ctx2 = cv2.getContext('2d');
const TR_TARGET = 240;
const MPR = 5;           // minutes per history record (match HISTORY_SAVE_MS on the ESP)
let   trend = [];
let   smooth = false;

function resizeCv2(){
  cv2.width  = cv2.offsetWidth  * devicePixelRatio;
  cv2.height = cv2.offsetHeight * devicePixelRatio;
}
resizeCv2();

function fmtMin(m){
  if(m < 60) return m + 'm';
  const h = Math.floor(m/60), mm = m % 60;
  return h + 'h' + (mm ? (' ' + mm + 'm') : '');
}

function bucketize(){
  const src = smooth ? median7(trend) : trend;
  const n = src.length;
  const per = Math.max(1, Math.ceil(n / TR_TARGET));
  const pts = [];
  for(let s=0; s<n; s+=per){
    let sum = 0, c = 0;
    for(let k=s; k<s+per && k<n; k++){ sum += src[k]; c++; }
    pts.push(sum / c);
  }
  return { pts: pts, per: per };
}

function drawTrend(){
  const W = cv2.width, H = cv2.height;
  ctx2.clearRect(0,0,W,H);

  ctx2.strokeStyle = 'rgba(30,37,51,0.9)';
  ctx2.lineWidth   = 1;
  for(let i=1;i<4;i++){
    const y = (H/4)*i;
    ctx2.beginPath(); ctx2.moveTo(0,y); ctx2.lineTo(W,y); ctx2.stroke();
  }
  ctx2.font = (11*devicePixelRatio)+'px monospace';

  const n = trend.length;
  if(n === 0){
    ctx2.fillStyle = '#4a5568';
    ctx2.textAlign = 'center';
    ctx2.fillText('waiting for the first 5-minute record…', W/2, H/2);
    return;
  }

  const b = bucketize(), pts = b.pts, m = pts.length;

  // auto-scale the voltage axis to the data (+padding) so the swings show
  let lo = Infinity, hi = -Infinity;
  for(let i=0;i<m;i++){ if(pts[i]<lo) lo=pts[i]; if(pts[i]>hi) hi=pts[i]; }
  let span = hi - lo; if(span < 0.05) span = 0.05;
  const vLo = lo - span*0.15, vHi = hi + span*0.15;

  ctx2.fillStyle = '#4a5568';
  ctx2.textAlign = 'left';
  for(let i=0;i<=4;i++){
    const v = vHi - (vHi-vLo)*(i/4);
    const y = (H/4)*i + 3*devicePixelRatio;
    ctx2.fillText(v.toFixed(3)+'V', 4*devicePixelRatio, y);
  }

  const xAt = function(i){ return (m===1) ? W/2 : (i/(m-1))*W; };
  const yAt = function(v){ return H - ((v-vLo)/(vHi-vLo))*H*0.92 - H*0.02; };

  ctx2.beginPath();
  for(let i=0;i<m;i++){
    const x = xAt(i), y = yAt(pts[i]);
    i===0 ? ctx2.moveTo(x,y) : ctx2.lineTo(x,y);
  }
  ctx2.strokeStyle = '#00e5ff';
  ctx2.lineWidth   = 1.8 * devicePixelRatio;
  ctx2.stroke();
  ctx2.lineTo(xAt(m-1), H); ctx2.lineTo(xAt(0), H); ctx2.closePath();
  ctx2.fillStyle = 'rgba(0,229,255,0.07)';
  ctx2.fill();

  if(m <= 120){
    ctx2.fillStyle = '#00e5ff';
    for(let i=0;i<m;i++){
      ctx2.beginPath();
      ctx2.arc(xAt(i), yAt(pts[i]), 2.2*devicePixelRatio, 0, 6.2832);
      ctx2.fill();
    }
  }

  ctx2.fillStyle = '#4a5568';
  ctx2.textAlign = 'left';
  ctx2.fillText('0m', 4*devicePixelRatio, H - 4*devicePixelRatio);
  ctx2.textAlign = 'right';
  ctx2.fillText(fmtMin(n*MPR), W - 4*devicePixelRatio, H - 4*devicePixelRatio);
  if(n > 3){
    ctx2.textAlign = 'center';
    ctx2.fillText(fmtMin(Math.round(n/2)*MPR), W/2, H - 4*devicePixelRatio);
  }

  document.getElementById('trRes').textContent = (b.per*MPR) + ' min';
  document.getElementById('trDur').textContent = fmtMin(n*MPR);
}

function setTrend(arr){ trend = arr.slice(); drawTrend(); }
function pushTrend(v){  trend.push(v);       drawTrend(); }

drawTrend();

// =====================================================
//  GAUGE HELPER (bar uses |value| so negative rate still shows)
// =====================================================
function setGauge(id, bid, val, max, decimals, color){
  document.getElementById(id).textContent  = val.toFixed(decimals);
  document.getElementById(id).style.color  = color;
  const pct = Math.min(100, Math.max(0, (Math.abs(val)/max)*100)).toFixed(1);
  document.getElementById(bid).style.width      = pct + '%';
  document.getElementById(bid).style.background = color;
}

// =====================================================
//  HISTORY TABLE
// =====================================================
function addRow(d){
  const tb = document.getElementById('hb');
  const tr = document.createElement('tr');
  tr.innerHTML =
    '<td>'+d.min+'</td><td>'+d.v.toFixed(3)+'</td><td>'+d.p.toFixed(1)+'</td>'+
    '<td>'+d.cr.toFixed(2)+'</td><td>'+d.lo.toFixed(1)+'</td>';
  tb.prepend(tr);
  while(tb.rows.length > 100) tb.deleteRow(tb.rows.length-1);
}

// =====================================================
//  WEBSOCKET
// =====================================================
const dot = document.getElementById('dot');
const cs  = document.getElementById('cs');
let   ws, wsOk = false, reconnTimer = null, watchdog = null;

function resync(){
  fetch('/histjson').then(function(r){ return r.json(); })
    .then(function(arr){
      document.getElementById('hb').innerHTML = '';
      arr.slice(-100).forEach(addRow);            // only render the latest 100 rows
      setTrend(arr.map(function(d){ return d.v; }));
    }).catch(function(){});
  fetch('/wavejson').then(function(r){ return r.json(); })
    .then(function(arr){
      if(!arr || !arr.length) return;
      buf.fill(0);
      var n = Math.min(arr.length, WLEN);
      for(var k=0;k<n;k++){ buf[WLEN - n + k] = arr[arr.length - n + k]; }
      drawWave();
    }).catch(function(){});
}

function scheduleReconnect(){
  clearTimeout(reconnTimer);
  reconnTimer = setTimeout(connect, 2000);
}

function connect(){
  clearTimeout(reconnTimer);
  clearTimeout(watchdog);
  if(ws){ try{ ws.onclose = null; ws.onerror = null; ws.close(); }catch(e){} }

  ws = new WebSocket('ws://' + location.hostname + ':81/');

  watchdog = setTimeout(function(){
    if(!wsOk){ try{ ws.close(); }catch(e){} }
  }, 5000);

  ws.onopen = function(){
    wsOk = true;
    clearTimeout(watchdog);
    dot.className = 'dot ok';
    cs.textContent = 'LIVE';
    cs.style.color = 'var(--ok)';
    resync();
  };

  ws.onclose = function(){
    wsOk = false;
    clearTimeout(watchdog);
    dot.className = 'dot';
    cs.textContent = 'Reconnecting…';
    cs.style.color = 'var(--warn)';
    scheduleReconnect();
  };

  ws.onerror = function(){ try{ ws.close(); }catch(e){} };

  ws.onmessage = function(e){
    var d;
    try{ d = JSON.parse(e.data); } catch(ex){ return; }

    if(d.t === 'live'){
      document.getElementById('rt').textContent = d.rt;
      var se = document.getElementById('st');

      if(d.ok === 0){
        se.textContent = 'Sensor offline'; se.style.color = 'var(--danger)';
      } else {
        var st  = d.cr > 0.5 ? 'Charging' : d.cr < -0.5 ? 'Discharging' : 'Idle';
        var stc = d.cr > 0.5 ? 'var(--ok)' : d.cr < -0.5 ? 'var(--warn)' : 'var(--dim)';
        se.textContent = st; se.style.color = stc;

        var pc = d.p > 50 ? 'var(--ok)' : d.p > 20 ? 'var(--warn)' : 'var(--danger)';
        setGauge('gV',  'bV',  d.v,  4.3, 3, 'var(--accent)');
        setGauge('gP',  'bP',  d.p,  100, 1, pc);
        setGauge('gCr', 'bCr', d.cr,  10, 2, stc);
        setGauge('gLo', 'bLo', d.lo, 100, 1, 'var(--danger)');

        pushWave(d.v);
      }
    }

    if(d.t === 'hist'){
      addRow(d);
      pushTrend(d.v);
    }
  };
}

connect();

document.addEventListener('visibilitychange', function(){
  if(!document.hidden && !wsOk) connect();
});
window.addEventListener('online', function(){ if(!wsOk) connect(); });
window.addEventListener('focus',  function(){ if(!wsOk) connect(); });

document.getElementById('clr').addEventListener('click', function(e){
  e.preventDefault();
  if(!confirm('Erase the saved log from flash?')) return;
  fetch('/clear', {method:'POST'}).then(function(){
    document.getElementById('hb').innerHTML = '';
    trend = []; drawTrend();
  }).catch(function(){});
});

// Median filter over 7 records, for the graph only. The log, the table and the
// CSV keep the measured values.
function median7(a){
  return a.map(function(_, i){
    const w = a.slice(Math.max(0, i-3), i+4).sort(function(x,y){ return x-y; });
    return w[Math.floor(w.length/2)];
  });
}
document.getElementById('fix').addEventListener('click', function(e){
  e.preventDefault();
  smooth = !smooth;
  this.textContent = smooth ? 'Raw view' : 'Smooth view';
  drawTrend();
});
});
</script>
</body>
</html>
)=====";
