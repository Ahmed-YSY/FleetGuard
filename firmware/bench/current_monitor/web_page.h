// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// Current log page. Self-contained: no CDN, works without internet.
#pragma once

#include <Arduino.h>

const char WEB_PAGE[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Battery Charge Monitor</title>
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

  /* STATUS BAR */
  .sb{display:flex;justify-content:space-between;align-items:center;
      width:100%;max-width:920px;background:var(--panel);
      border:1px solid var(--border);border-radius:8px;
      padding:8px 16px;margin-bottom:14px;font-size:.82rem;flex-wrap:wrap;gap:6px}
  .dot{width:9px;height:9px;border-radius:50%;background:var(--danger);
       display:inline-block;margin-right:6px;vertical-align:middle}
  .dot.ok{background:var(--ok);box-shadow:0 0 7px var(--ok)}
  .hi{color:var(--accent)}

  /* GAUGES */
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

  /* WAVEFORM */
  .cc{width:100%;max-width:920px;background:var(--panel);
      border:1px solid var(--border);border-radius:10px;
      padding:14px 16px;margin-bottom:14px}
  .ct{font-size:.6rem;letter-spacing:.18em;text-transform:uppercase;
      color:var(--dim);margin-bottom:8px}
  canvas{width:100%!important;height:170px!important;display:block;cursor:crosshair}

  /* HISTORY */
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

<h1>&#9889; Battery Charge Monitor</h1>

<div class="sb">
  <span><span class="dot" id="dot"></span><span id="cs" style="color:var(--dim)">Connecting&#8230;</span></span>
  <span>Run&nbsp;time:&nbsp;<span class="hi" id="rt">00:00:00</span></span>
  <span>Accumulated:&nbsp;<span class="hi" id="ah">0.0000</span>&nbsp;Ah</span>
</div>

<div class="gauges">
  <div class="g">
    <div class="gl">Bus Voltage</div>
    <div class="gv" id="gV" style="color:var(--accent)">---</div>
    <div class="gu">Volts</div>
    <div class="gbar"><div class="gfill" id="bV" style="width:0%;background:var(--accent)"></div></div>
  </div>
  <div class="g">
    <div class="gl">Live Current</div>
    <div class="gv" id="gI" style="color:var(--warn)">---</div>
    <div class="gu">Amperes</div>
    <div class="gbar"><div class="gfill" id="bI" style="width:0%;background:var(--warn)"></div></div>
  </div>
  <div class="g">
    <div class="gl">Live Power</div>
    <div class="gv" id="gP" style="color:var(--ok)">---</div>
    <div class="gu">Watts</div>
    <div class="gbar"><div class="gfill" id="bP" style="width:0%;background:var(--ok)"></div></div>
  </div>
  <div class="g">
    <div class="gl">Peak Current</div>
    <div class="gv" id="gPk" style="color:var(--danger)">---</div>
    <div class="gu">Amperes</div>
    <div class="gbar"><div class="gfill" id="bPk" style="width:0%;background:var(--danger)"></div></div>
  </div>
</div>

<div class="cc">
  <div class="ct">Real-time current waveform &mdash; last 200 samples &middot; 100 ms/pt</div>
  <canvas id="cv"></canvas>
</div>

<div class="cc">
  <div class="ct">Average current trend &mdash; whole run &middot; <span id="trRes">1 min</span>/pt &middot; <span id="trDur">0m</span></div>
  <canvas id="cv2"></canvas>
</div>

<div class="hc">
  <div class="ht">
    <span>1-Minute History Log</span>
    <a class="dl" href="/download">&#128229; CSV</a>
  </div>
  <table>
    <thead><tr>
      <th>Min</th><th>Voltage V</th><th>Avg A</th><th>Power W</th><th>Ah</th><th>Peak A</th>
    </tr></thead>
    <tbody id="hb"></tbody>
  </table>
</div>

<script>
// =====================================================
//  BUILT-IN CANVAS WAVEFORM  (no Chart.js needed)
// =====================================================
const WLEN = 200;
const buf  = new Float32Array(WLEN).fill(0);
let   wMax = 2.0;   // auto-scale ceiling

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

  // grid lines
  ctx.strokeStyle = 'rgba(30,37,51,0.9)';
  ctx.lineWidth   = 1;
  for(let i=1;i<4;i++){
    const y = (H/4)*i;
    ctx.beginPath(); ctx.moveTo(0,y); ctx.lineTo(W,y); ctx.stroke();
  }

  // y-axis labels
  ctx.fillStyle = '#4a5568';
  ctx.font      = (11*devicePixelRatio)+'px monospace';
  ctx.textAlign = 'left';
  for(let i=0;i<=4;i++){
    const v = wMax*(1 - i/4);
    const y = (H/4)*i + 3*devicePixelRatio;
    ctx.fillText(v.toFixed(2)+'A', 4*devicePixelRatio, y);
  }

  // waveform fill + stroke
  const step = W / (WLEN - 1);
  ctx.beginPath();
  for(let i=0;i<WLEN;i++){
    const x = i * step;
    const y = H - (buf[i] / wMax) * H * 0.92 - H*0.02;
    i===0 ? ctx.moveTo(x,y) : ctx.lineTo(x,y);
  }
  ctx.strokeStyle = '#ff9100';
  ctx.lineWidth   = 1.8 * devicePixelRatio;
  ctx.stroke();

  // fill under
  ctx.lineTo(W, H); ctx.lineTo(0, H); ctx.closePath();
  ctx.fillStyle = 'rgba(255,145,0,0.07)';
  ctx.fill();
}

function pushWave(v){
  if(v > wMax) wMax = Math.ceil(v * 1.3 * 10) / 10;
  buf.copyWithin(0, 1);
  buf[WLEN-1] = v;
  drawWave();
}

// Initial blank draw
drawWave();
setInterval(drawWave, 200);  // redraw even if no data yet

// =====================================================
//  FULL-RUN AVERAGE TREND  (auto-resolution, never scrolls off)
//  Keeps every 1-min average for the whole run, then averages
//  them down to <=240 evenly-spaced points so an 8 h+ run stays
//  a clean readable line. Resolution coarsens on its own as the
//  run grows:  <=4 h → 1 min/pt, 8 h → 2 min/pt, 50 h → 13 min/pt.
// =====================================================
const cv2  = document.getElementById('cv2');
const ctx2 = cv2.getContext('2d');
const TR_TARGET = 240;   // max points actually drawn
let   trend = [];        // raw per-minute avg current, oldest → newest
let   tMax  = 0.2;       // y auto-scale ceiling (A)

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

// Average the raw minutes into <= TR_TARGET equal-time buckets.
function bucketize(){
  const n = trend.length;
  const per = Math.max(1, Math.ceil(n / TR_TARGET));  // minutes/point
  const pts = [];
  for(let s=0; s<n; s+=per){
    let sum = 0, c = 0;
    for(let k=s; k<s+per && k<n; k++){ sum += trend[k]; c++; }
    pts.push(sum / c);
  }
  return { pts: pts, per: per };
}

function drawTrend(){
  const W = cv2.width, H = cv2.height;
  ctx2.clearRect(0,0,W,H);

  // grid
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
    ctx2.fillText('waiting for first 1-minute average…', W/2, H/2);
    return;
  }

  const b = bucketize(), pts = b.pts, m = pts.length;

  // y scale from the SMOOTHED data so the line fills the chart
  let mx = 0;
  for(let i=0;i<m;i++) if(pts[i] > mx) mx = pts[i];
  tMax = Math.max(0.2, Math.ceil(mx * 1.25 * 10) / 10);

  // y-axis labels
  ctx2.fillStyle = '#4a5568';
  ctx2.textAlign = 'left';
  for(let i=0;i<=4;i++){
    const v = tMax*(1 - i/4);
    const y = (H/4)*i + 3*devicePixelRatio;
    ctx2.fillText(v.toFixed(2)+'A', 4*devicePixelRatio, y);
  }

  // x spreads the ENTIRE run across the canvas — points compress
  // and auto-average coarser instead of scrolling away.
  const xAt = function(i){ return (m===1) ? W/2 : (i/(m-1))*W; };
  const yAt = function(v){ return H - (v/tMax)*H*0.92 - H*0.02; };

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

  // dots while sparse enough to stay readable
  if(m <= 120){
    ctx2.fillStyle = '#00e5ff';
    for(let i=0;i<m;i++){
      ctx2.beginPath();
      ctx2.arc(xAt(i), yAt(pts[i]), 2.2*devicePixelRatio, 0, 6.2832);
      ctx2.fill();
    }
  }

  // x time labels (real run time: start / mid / end)
  ctx2.fillStyle = '#4a5568';
  ctx2.textAlign = 'left';
  ctx2.fillText('0m', 4*devicePixelRatio, H - 4*devicePixelRatio);
  ctx2.textAlign = 'right';
  ctx2.fillText(fmtMin(n), W - 4*devicePixelRatio, H - 4*devicePixelRatio);
  if(n > 3){
    ctx2.textAlign = 'center';
    ctx2.fillText(fmtMin(Math.round(n/2)), W/2, H - 4*devicePixelRatio);
  }

  // header readout: current auto-resolution + run length
  document.getElementById('trRes').textContent = b.per + ' min';
  document.getElementById('trDur').textContent = fmtMin(n);
}

function setTrend(arr){      // full rebuild — used on (re)connect
  trend = arr.slice();
  drawTrend();
}
function pushTrend(v){       // one freshly completed minute
  trend.push(v);
  drawTrend();
}

drawTrend();  // initial empty state

// =====================================================
//  GAUGE HELPERS
// =====================================================
function setGauge(id, bid, val, max, decimals, color){
  document.getElementById(id).textContent = val.toFixed(decimals);
  document.getElementById(id).style.color = color;
  const pct = Math.min(100, Math.max(0, (val/max)*100)).toFixed(1);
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
    '<td>'+d.min+'</td><td>'+d.v.toFixed(2)+'</td><td>'+d.a.toFixed(4)+'</td>'+
    '<td>'+d.p.toFixed(2)+'</td><td>'+d.ah.toFixed(4)+'</td><td>'+d.pk.toFixed(4)+'</td>';
  tb.prepend(tr);
  // keep table max 100 rows for memory
  while(tb.rows.length > 100) tb.deleteRow(tb.rows.length-1);
}

// =====================================================
//  WEBSOCKET
// =====================================================
const dot = document.getElementById('dot');
const cs  = document.getElementById('cs');
let   ws, wsOk = false, reconnTimer = null, watchdog = null;

// Pull a fresh snapshot of the table + graph so a tab that was
// disconnected (WiFi switch, sleep) catches up on what it missed
// instead of showing a stale/blank chart and a gapped log.
function resync(){
  fetch('/histjson').then(function(r){ return r.json(); })
    .then(function(arr){
      document.getElementById('hb').innerHTML = '';
      arr.forEach(addRow);
      setTrend(arr.map(function(d){ return d.a; }));
    }).catch(function(){});
  fetch('/wavejson').then(function(r){ return r.json(); })
    .then(function(arr){
      if(!arr || !arr.length) return;
      buf.fill(0);
      var n = Math.min(arr.length, WLEN);
      for(var k=0;k<n;k++){
        var val = arr[arr.length - n + k];
        buf[WLEN - n + k] = val;
        if(val > wMax) wMax = Math.ceil(val * 1.3 * 10) / 10;
      }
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
  // Drop any previous socket without letting its onclose queue
  // a second reconnect (avoids stacked connection attempts).
  if(ws){ try{ ws.onclose = null; ws.onerror = null; ws.close(); }catch(e){} }

  ws = new WebSocket('ws://' + location.hostname + ':81/');

  // If the handshake stalls (dead/zombie server slot), force it
  // closed and retry instead of hanging on CONNECTING forever.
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
      document.getElementById('ah').textContent = d.ah.toFixed(4);

      var ic = d.i > 1.5 ? 'var(--danger)' : d.i > 0.3 ? 'var(--warn)' : 'var(--ok)';
      setGauge('gV',  'bV',  d.v,  20, 2,  'var(--accent)');
      setGauge('gI',  'bI',  d.i,   2, 4,  ic);
      setGauge('gP',  'bP',  d.p,  40, 2,  'var(--ok)');
      setGauge('gPk', 'bPk', d.pk,  2, 4,  'var(--danger)');

      pushWave(d.i);
    }

    if(d.t === 'hist'){
      addRow(d);
      pushTrend(d.a);
    }
  };
}

connect();

// Mobile browsers freeze background timers, so the auto-reconnect
// can stay stalled after you leave and return. Kick it immediately
// when the tab is shown again or the network comes back.
document.addEventListener('visibilitychange', function(){
  if(!document.hidden && !wsOk) connect();
});
window.addEventListener('online',  function(){ if(!wsOk) connect(); });
window.addEventListener('focus',   function(){ if(!wsOk) connect(); });
</script>
</body>
</html>
)=====";
