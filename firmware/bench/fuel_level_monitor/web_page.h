// Copyright (c) 2026 Ahmed Yousef Saeed Khalifa
// SPDX-License-Identifier: LicenseRef-PolyForm-Strict-1.0.0
//
// Fuel level page. Self-contained: no CDN, works without internet.
#pragma once

#include <Arduino.h>

const char WEB_PAGE[] PROGMEM = R"=====(
<!DOCTYPE HTML><html lang="en">
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Truck Fuel Monitor</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:'Segoe UI',Tahoma,sans-serif;background:linear-gradient(135deg,#0f172a,#1e293b);color:#e2e8f0;min-height:100vh;padding:20px}
.header{text-align:center;margin-bottom:24px;padding:24px;background:rgba(255,255,255,.04);border:1px solid rgba(255,255,255,.08);border-radius:14px}
.header h1{font-size:1.8rem;margin-bottom:6px;letter-spacing:.5px}
.header p{color:#94a3b8;font-size:.9rem}
.live-dot{display:inline-block;width:8px;height:8px;background:#22c55e;border-radius:50%;margin-right:6px;animation:blink 1.5s infinite}
@keyframes blink{50%{opacity:.3}}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:18px;max-width:1200px;margin:0 auto}
.card{background:rgba(255,255,255,.04);border:1px solid rgba(255,255,255,.08);border-radius:14px;padding:22px}
.card-title{font-size:.78rem;text-transform:uppercase;letter-spacing:1.2px;color:#94a3b8;margin-bottom:18px;font-weight:600}
.title-row{display:flex;justify-content:space-between;align-items:center;margin-bottom:18px}
.title-row .card-title{margin-bottom:0}
.clear-btn{background:#7f1d1d;color:#fecaca;border:1px solid #ef4444;padding:7px 14px;border-radius:8px;font-weight:600;font-size:.75rem;letter-spacing:.8px;text-transform:uppercase;cursor:pointer;transition:all .2s}
.clear-btn:hover{background:#991b1b;color:#fff}
.clear-btn:active{transform:scale(.97)}
.gauge-wrap{display:flex;justify-content:center;align-items:center}
.gauge{position:relative;width:240px;height:240px}
.gauge svg{transform:rotate(-90deg)}
.gauge-bg{stroke:rgba(255,255,255,.08)}
.gauge-fg{stroke:#22c55e;transition:stroke-dashoffset .6s ease,stroke .4s ease;filter:drop-shadow(0 0 8px currentColor)}
.gauge-text{position:absolute;top:50%;left:50%;transform:translate(-50%,-50%);text-align:center;width:100%}
.gauge-percent{font-size:3.2rem;font-weight:700;line-height:1}
.gauge-liters{color:#94a3b8;font-size:1rem;margin-top:6px}
.status-wrap{text-align:center;margin-top:18px}
.status{display:inline-block;padding:9px 20px;border-radius:24px;font-weight:700;font-size:.85rem;letter-spacing:1px;text-transform:uppercase}
.status-NORMAL{background:#14532d;color:#86efac;border:1px solid #22c55e}
.status-THEFT_ALERT{background:#7f1d1d;color:#fecaca;border:1px solid #ef4444;animation:pulse 1s infinite}
.status-REFUELING{background:#1e3a8a;color:#bfdbfe;border:1px solid #3b82f6}
.status-LOW_FUEL{background:#713f12;color:#fde68a;border:1px solid #f59e0b}
@keyframes pulse{0%,100%{box-shadow:0 0 0 0 rgba(239,68,68,.7)}50%{box-shadow:0 0 0 12px rgba(239,68,68,0)}}
.stats{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.stat{background:rgba(255,255,255,.03);padding:14px;border-radius:10px;border:1px solid rgba(255,255,255,.05)}
.stat-label{color:#94a3b8;font-size:.7rem;text-transform:uppercase;letter-spacing:.8px;font-weight:600}
.stat-value{font-size:1.5rem;font-weight:700;margin-top:6px}
.stat-value.danger{color:#f87171}
.stat-value.info{color:#60a5fa}
.events{max-height:280px;overflow-y:auto}
.events::-webkit-scrollbar{width:6px}
.events::-webkit-scrollbar-thumb{background:rgba(255,255,255,.15);border-radius:3px}
.event{padding:11px 13px;border-left:3px solid #22c55e;background:rgba(255,255,255,.03);border-radius:6px;margin-bottom:8px;font-size:.85rem}
.event.THEFT{border-color:#ef4444;background:rgba(239,68,68,.08)}
.event.REFUEL{border-color:#3b82f6;background:rgba(59,130,246,.08)}
.event.LOW_FUEL{border-color:#f59e0b;background:rgba(245,158,11,.08)}
.event-head{display:flex;justify-content:space-between;align-items:center;margin-bottom:4px}
.event-type{font-weight:700;letter-spacing:.5px;font-size:.75rem}
.event-time{color:#94a3b8;font-size:.72rem}
.event-msg{color:#cbd5e1}
.empty{color:#64748b;text-align:center;padding:30px;font-size:.85rem}
canvas{width:100%;height:180px;background:rgba(0,0,0,.25);border-radius:8px;border:1px solid rgba(255,255,255,.05)}
.chart-card{grid-column:span 2}
@media(max-width:768px){.grid{grid-template-columns:1fr}.chart-card{grid-column:span 1}}
</style>
</head>
<body>
<div class="header">
<h1>Truck Fuel Monitor</h1>
<p><span class="live-dot"></span>Real-time fuel level &amp; theft detection</p>
</div>
<div class="grid">

<div class="card">
<div class="card-title">Fuel Level</div>
<div class="gauge-wrap">
<div class="gauge">
<svg width="240" height="240">
<circle class="gauge-bg" cx="120" cy="120" r="100" stroke-width="16" fill="none"/>
<circle id="gFg" class="gauge-fg" cx="120" cy="120" r="100" stroke-width="16" fill="none" stroke-linecap="round"/>
</svg>
<div class="gauge-text">
<div id="pct" class="gauge-percent">--</div>
<div id="liters" class="gauge-liters">-- L</div>
</div>
</div>
</div>
<div class="status-wrap"><span id="status" class="status status-NORMAL">NORMAL</span></div>
</div>

<div class="card">
<div class="card-title">Telemetry</div>
<div class="stats">
<div class="stat"><div class="stat-label">Raw ADC</div><div id="raw" class="stat-value">--</div></div>
<div class="stat"><div class="stat-label">Tank Capacity</div><div id="capacity" class="stat-value">--</div></div>
<div class="stat"><div class="stat-label">Theft Events</div><div id="theftCount" class="stat-value danger">0</div></div>
<div class="stat"><div class="stat-label">Total Stolen</div><div id="stolen" class="stat-value danger">0.0 L</div></div>
<div class="stat"><div class="stat-label">Refuel Events</div><div id="refuelCount" class="stat-value info">0</div></div>
<div class="stat"><div class="stat-label">Uptime</div><div id="uptime" class="stat-value">--</div></div>
</div>
</div>

<div class="card chart-card">
<div class="card-title">Fuel Level Trend (last 2 minutes)</div>
<canvas id="chart"></canvas>
</div>

<div class="card chart-card">
<div class="title-row">
<div class="card-title">Event Log</div>
<button id="clearBtn" class="clear-btn">Clear Data</button>
</div>
<div id="events" class="events"><div class="empty">No events yet</div></div>
</div>

</div>
<script>
const gFg=document.getElementById('gFg');
const R=100,CIRC=2*Math.PI*R;
gFg.setAttribute('stroke-dasharray',CIRC);
gFg.setAttribute('stroke-dashoffset',CIRC);

let chartData=[];
const cv=document.getElementById('chart');
const ctx=cv.getContext('2d');

function drawChart(){
  const w=cv.width=cv.offsetWidth*window.devicePixelRatio;
  const h=cv.height=cv.offsetHeight*window.devicePixelRatio;
  cv.style.width=cv.offsetWidth+'px';
  ctx.clearRect(0,0,w,h);
  ctx.strokeStyle='rgba(255,255,255,.05)';
  ctx.lineWidth=1;
  for(let i=0;i<=4;i++){
    const y=(h/4)*i;
    ctx.beginPath();ctx.moveTo(0,y);ctx.lineTo(w,y);ctx.stroke();
  }
  if(chartData.length<2)return;
  ctx.beginPath();
  ctx.moveTo(0,h);
  chartData.forEach((v,i)=>{
    const x=chartData.length===1?w/2:(i/(chartData.length-1))*w;
    const y=h-(v/100)*h;
    ctx.lineTo(x,y);
  });
  ctx.lineTo(w,h);ctx.closePath();
  const grad=ctx.createLinearGradient(0,0,0,h);
  grad.addColorStop(0,'rgba(34,197,94,.35)');
  grad.addColorStop(1,'rgba(34,197,94,0)');
  ctx.fillStyle=grad;ctx.fill();
  ctx.beginPath();
  chartData.forEach((v,i)=>{
    const x=chartData.length===1?w/2:(i/(chartData.length-1))*w;
    const y=h-(v/100)*h;
    if(i===0)ctx.moveTo(x,y);else ctx.lineTo(x,y);
  });
  ctx.strokeStyle='#22c55e';ctx.lineWidth=2.5;ctx.stroke();
}

function fmtTime(s){
  const h=Math.floor(s/3600),m=Math.floor((s%3600)/60),sec=s%60;
  return `${String(h).padStart(2,'0')}:${String(m).padStart(2,'0')}:${String(sec).padStart(2,'0')}`;
}
function ago(s){
  if(s<60)return s+'s ago';
  if(s<3600)return Math.floor(s/60)+'m '+(s%60)+'s ago';
  return Math.floor(s/3600)+'h '+Math.floor((s%3600)/60)+'m ago';
}

function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    document.getElementById('pct').textContent=d.pct.toFixed(1)+'%';
    document.getElementById('liters').textContent=d.liters.toFixed(1)+' L';
    document.getElementById('raw').textContent=d.raw;
    document.getElementById('capacity').textContent=d.capacity.toFixed(0)+' L';
    document.getElementById('theftCount').textContent=d.theftCount;
    document.getElementById('stolen').textContent=d.stolenL.toFixed(1)+' L';
    document.getElementById('refuelCount').textContent=d.refuelCount;
    document.getElementById('uptime').textContent=fmtTime(d.uptime);
    const offset=CIRC-(Math.max(0,Math.min(100,d.pct))/100)*CIRC;
    gFg.setAttribute('stroke-dashoffset',offset);
    let color='#22c55e';
    if(d.pct<15)color='#ef4444';
    else if(d.pct<30)color='#f59e0b';
    gFg.setAttribute('stroke',color);
    const st=document.getElementById('status');
    st.className='status status-'+d.status;
    st.textContent=d.status.replace('_',' ');
    chartData=d.history;
    drawChart();
    const ev=document.getElementById('events');
    if(d.events.length===0){
      ev.innerHTML='<div class="empty">No events yet</div>';
    }else{
      ev.innerHTML=d.events.map(e=>`
        <div class="event ${e.type}">
          <div class="event-head"><span class="event-type">${e.type.replace('_',' ')}</span><span class="event-time">${ago(e.t)}</span></div>
          <div class="event-msg">${e.msg}</div>
        </div>`).join('');
    }
  }).catch(()=>{});
}
setInterval(update,1000);update();
window.addEventListener('resize',drawChart);

document.getElementById('clearBtn').addEventListener('click',()=>{
  if(!confirm('Clear all theft events, refuel events, history, and stolen total?'))return;
  fetch('/clear',{method:'POST'}).then(()=>update());
});
</script>
</body></html>
)=====";
