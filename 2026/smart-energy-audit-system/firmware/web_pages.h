/*
 * web_pages.h — HTML pages served by ESP32 WebServer
 * Smart Energy Audit System | ESP32 + PZEM-004T
 * 
 * Contains:
 *   - login_html  → served at GET /login
 *   - index_html  → served at GET /  (main dashboard)
 */

#ifndef WEB_PAGES_H
#define WEB_PAGES_H

// ================================================================
// LOGIN PAGE
// ================================================================
const char login_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8"/>
<meta name="viewport" content="width=device-width,initial-scale=1"/>
<title>EnergyPro — Login</title>
<style>
  :root{--bg:#070b14;--panel:#0d1424;--panel-border:#1c2740;--cyan:#43d8ff;--green:#34d399;--red:#f0556b;--text:#e7ecf7;--muted:#7d8aa6;}
  *{box-sizing:border-box;margin:0;padding:0;}
  body{background:radial-gradient(circle at 8% 15%,rgba(56,180,210,0.10),transparent 35%),radial-gradient(circle at 95% 60%,rgba(180,60,200,0.12),transparent 40%),var(--bg);color:var(--text);font-family:'Segoe UI',system-ui,sans-serif;min-height:100vh;display:flex;align-items:center;justify-content:center;}
  .card{background:var(--panel);border:1px solid var(--panel-border);border-radius:16px;padding:40px 36px;width:340px;text-align:center;}
  .logo{width:54px;height:54px;border-radius:14px;background:linear-gradient(135deg,#6c63ff,#e84fc0);display:flex;align-items:center;justify-content:center;font-size:26px;margin:0 auto 16px;}
  h2{font-size:1.3rem;margin-bottom:4px;}
  h2 span{color:var(--cyan);}
  p{color:var(--muted);font-size:.85rem;margin-bottom:28px;}
  label{display:block;text-align:left;color:var(--muted);font-size:.8rem;margin-bottom:5px;}
  input{width:100%;padding:11px 14px;border-radius:8px;border:1px solid var(--panel-border);background:#0a1120;color:var(--text);font-size:.95rem;margin-bottom:16px;font-family:inherit;}
  input:focus{outline:none;border-color:var(--cyan);}
  button{width:100%;padding:12px;border-radius:8px;border:none;background:linear-gradient(135deg,var(--cyan),#7c6ef0);color:#06121f;font-size:1rem;font-weight:700;cursor:pointer;}
  .err{color:var(--red);font-size:.82rem;margin-bottom:14px;}
</style>
</head>
<body>
<div class="card">
  <div class="logo">⚡</div>
  <h2>EnergyPro <span>Smart Meter</span></h2>
  <p>Sign in to access your dashboard</p>
  <form method="POST" action="/login">
    <label>Username</label>
    <input type="text" name="username" placeholder="admin" required/>
    <label>Password</label>
    <input type="password" name="password" placeholder="••••••••" required/>
    <button type="submit">⚡ Sign In</button>
  </form>
</div>
</body>
</html>
)rawliteral";


// ================================================================
// MAIN DASHBOARD PAGE  (dashboard.html → ESP32 PROGMEM)
// USE_MOCK is set to false — talks to real /data /recharge etc.
// ================================================================
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<title>EnergyPro Smart Meter</title>
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<style>
  :root{
    --bg:#070b14;
    --panel:#0d1424;
    --panel-border:#1c2740;
    --cyan:#43d8ff;
    --magenta:#d946c9;
    --yellow:#f5b84a;
    --green:#34d399;
    --red:#f0556b;
    --text:#e7ecf7;
    --muted:#7d8aa6;
  }
  *{box-sizing:border-box;margin:0;padding:0;}
  body{
    background:
      radial-gradient(circle at 8% 15%, rgba(56,180,210,0.10), transparent 35%),
      radial-gradient(circle at 95% 60%, rgba(180,60,200,0.12), transparent 40%),
      var(--bg);
    color:var(--text);
    font-family:'Segoe UI', system-ui, -apple-system, sans-serif;
    min-height:100vh;
    padding:24px;
  }
  .mono{font-family:'Consolas','Courier New',monospace;}
  .wrap{max-width:1600px;margin:0 auto;display:flex;flex-direction:column;gap:18px;}
  .header{background:rgba(13,20,36,0.85);border:1px solid var(--panel-border);border-radius:16px;padding:18px 28px;display:flex;align-items:center;justify-content:space-between;}
  .header-left{display:flex;align-items:center;gap:14px;}
  .logo{width:46px;height:46px;border-radius:12px;background:linear-gradient(135deg,#6c63ff,#e84fc0);display:flex;align-items:center;justify-content:center;font-size:22px;position:relative;}
  .logo::after{content:"";position:absolute;top:-3px;right:-3px;width:10px;height:10px;border-radius:50%;background:var(--green);box-shadow:0 0 8px var(--green);}
  .title h1{font-size:21px;font-weight:600;}
  .title h1 span{color:var(--cyan);font-weight:700;}
  .title p{font-size:11px;letter-spacing:1px;color:var(--muted);margin-top:2px;}
  .header-right{display:flex;align-items:center;gap:18px;text-align:right;}
  .live-pill{display:flex;align-items:center;gap:6px;background:rgba(52,211,153,0.12);color:var(--green);border:1px solid rgba(52,211,153,0.35);padding:6px 14px;border-radius:999px;font-size:12px;font-weight:600;}
  .live-pill .dot{width:7px;height:7px;border-radius:50%;background:var(--green);box-shadow:0 0 6px var(--green);}
  .clock{font-size:20px;font-weight:600;}
  .uptime{font-size:11px;color:var(--muted);margin-top:2px;}
  .grid4{display:grid;grid-template-columns:repeat(4,1fr);gap:18px;}
  .card{background:var(--panel);border:1px solid var(--panel-border);border-radius:16px;padding:20px;display:flex;flex-direction:column;gap:14px;min-height:200px;}
  .card-top{display:flex;justify-content:space-between;align-items:center;}
  .card-top .label{font-size:12px;letter-spacing:1.5px;color:var(--muted);}
  .card-top .tag{font-size:10px;letter-spacing:1px;color:var(--cyan);}
  .gauge-area{display:flex;flex-direction:column;align-items:center;gap:4px;flex:1;justify-content:center;}
  .gauge-area .value{font-size:30px;font-weight:700;}
  .gauge-area .unit{font-size:11px;letter-spacing:2px;color:var(--muted);}
  .minmax{display:flex;justify-content:space-between;font-size:11px;color:var(--muted);}
  svg.gauge{width:140px;height:80px;}
  .telemetry{background:var(--panel);border:1px solid var(--panel-border);border-radius:16px;padding:22px 28px;}
  .tele-head{display:flex;justify-content:space-between;align-items:flex-start;margin-bottom:14px;}
  .tele-head h2{font-size:16px;font-weight:600;}
  .tele-head p{font-size:11px;color:var(--muted);margin-top:2px;}
  .legend{display:flex;gap:18px;font-size:12px;color:var(--muted);}
  .legend span{display:flex;align-items:center;gap:6px;}
  .legend i{width:8px;height:8px;border-radius:50%;display:inline-block;}
  .chart-box{height:170px;}
  .grid2{display:grid;grid-template-columns:2fr 1.4fr;gap:18px;}
  .panel{background:var(--panel);border:1px solid var(--panel-border);border-radius:16px;padding:24px;}
  .bal-head{display:flex;justify-content:space-between;align-items:flex-start;}
  .bal-head .label{font-size:12px;letter-spacing:1.5px;color:var(--muted);}
  .bal-head .sub{font-size:11px;color:var(--muted);margin-top:2px;}
  .active-pill{background:rgba(67,216,255,0.12);color:var(--cyan);border:1px solid rgba(67,216,255,0.35);padding:5px 12px;border-radius:999px;font-size:11px;font-weight:600;display:flex;align-items:center;gap:6px;}
  .active-pill .dot{width:6px;height:6px;border-radius:50%;background:var(--cyan);}
  .balance-value{font-size:48px;font-weight:700;margin:18px 0 22px;display:flex;align-items:baseline;gap:6px;}
  .balance-value .rs{font-size:26px;color:var(--muted);font-weight:500;}
  .balance-value .int{color:var(--text);}
  .balance-value .dec{background:linear-gradient(90deg,var(--cyan),#7dd3fc);-webkit-background-clip:text;background-clip:text;color:transparent;}
  .recharge-row{display:flex;gap:12px;margin-bottom:14px;}
  .recharge-row input{flex:1;background:#0a1120;border:1px solid var(--panel-border);border-radius:10px;padding:13px 16px;color:var(--text);font-size:14px;font-family:inherit;}
  .recharge-row input::placeholder{color:var(--muted);}
  .recharge-row button{background:linear-gradient(135deg,var(--cyan),#7c6ef0);border:none;border-radius:10px;padding:0 24px;color:#06121f;font-weight:700;font-size:14px;cursor:pointer;white-space:nowrap;}
  .quick-amounts{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;}
  .quick-amounts button{background:#0a1120;border:1px solid var(--panel-border);border-radius:10px;padding:11px 0;color:var(--text);font-size:13px;cursor:pointer;font-family:inherit;}
  .quick-amounts button:hover{border-color:var(--cyan);color:var(--cyan);}
  .control-head{display:flex;justify-content:space-between;align-items:center;margin-bottom:18px;}
  .control-head h2{font-size:16px;font-weight:600;}
  .control-head .system{font-size:10px;letter-spacing:1px;color:var(--muted);}
  .relay-row{display:flex;justify-content:space-between;align-items:center;background:#0a1120;border:1px solid var(--panel-border);border-radius:12px;padding:16px 18px;margin-bottom:14px;}
  .relay-row .name{font-weight:600;font-size:14px;}
  .relay-row .sub{font-size:11px;color:var(--muted);margin-top:2px;}
  .switch{width:54px;height:30px;border-radius:999px;background:#1c2740;position:relative;cursor:pointer;transition:.2s;}
  .switch.on{background:linear-gradient(135deg,#1b8fae,#0e2233);}
  .switch .knob{position:absolute;top:3px;left:3px;width:24px;height:24px;border-radius:50%;background:#dfe9f5;transition:.2s;}
  .switch.on .knob{left:27px;background:var(--cyan);box-shadow:0 0 10px var(--cyan);}
  .status-grid{display:grid;grid-template-columns:1fr 1fr;gap:10px;}
  .status-pill{background:rgba(52,211,153,0.10);border:1px solid rgba(52,211,153,0.3);color:var(--green);border-radius:999px;padding:9px 14px;font-size:11.5px;font-weight:600;display:flex;align-items:center;gap:8px;}
  .status-pill.bad{background:rgba(240,85,107,0.10);border-color:rgba(240,85,107,0.35);color:var(--red);}
  .status-pill i{width:6px;height:6px;border-radius:50%;background:currentColor;}
  .advanced{background:var(--panel);border:1px solid var(--panel-border);border-radius:16px;padding:18px 28px;cursor:pointer;}
  .advanced-head{display:flex;justify-content:space-between;align-items:center;}
  .advanced-left{display:flex;align-items:center;gap:14px;}
  .gear{width:34px;height:34px;border-radius:10px;background:#0a1120;border:1px solid var(--panel-border);display:flex;align-items:center;justify-content:center;color:var(--cyan);font-size:16px;}
  .advanced-left h3{font-size:14px;font-weight:600;}
  .advanced-left p{font-size:11px;color:var(--muted);margin-top:2px;}
  .chevron{transition:.2s;color:var(--muted);}
  .advanced.open .chevron{transform:rotate(180deg);}
  .advanced-body{max-height:0;overflow:hidden;transition:max-height .25s ease;}
  .advanced.open .advanced-body{max-height:300px;margin-top:18px;}
  .settings-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:14px;}
  .setting-field label{font-size:11px;color:var(--muted);display:block;margin-bottom:6px;}
  .setting-field input{width:100%;background:#0a1120;border:1px solid var(--panel-border);border-radius:8px;padding:10px 12px;color:var(--text);font-size:13px;font-family:inherit;}
  .settings-save{margin-top:16px;background:linear-gradient(135deg,var(--cyan),#7c6ef0);border:none;border-radius:10px;padding:11px 22px;color:#06121f;font-weight:700;font-size:13px;cursor:pointer;}
  footer{display:flex;justify-content:space-between;font-size:11px;color:var(--muted);padding:6px 6px;}
  footer .accent{color:var(--cyan);}
  @media(max-width:1100px){.grid4{grid-template-columns:repeat(2,1fr);}.grid2{grid-template-columns:1fr;}.settings-grid{grid-template-columns:1fr 1fr;}}
  @media(max-width:600px){.grid4{grid-template-columns:1fr;}.header{flex-direction:column;align-items:flex-start;gap:14px;}.header-right{align-self:flex-end;}.settings-grid{grid-template-columns:1fr;}}
</style>
</head>
<body>
<div class="wrap">
  <div class="header">
    <div class="header-left">
      <div class="logo">&#x26A1;</div>
      <div class="title">
        <h1>EnergyPro <span>Smart Meter</span></h1>
        <p>IOT ENERGY MONITOR &middot; ESP32</p>
      </div>
    </div>
    <div class="header-right">
      <div class="live-pill"><span class="dot"></span><span id="liveLabel">LIVE</span></div>
      <div>
        <div class="clock mono" id="clock">--:--:--</div>
        <div class="uptime mono" id="uptime">UPTIME 00:00:00</div>
      </div>
    </div>
  </div>

  <div class="grid4">
    <div class="card">
      <div class="card-top"><span class="label">VOLTAGE</span><span class="tag">RMS</span></div>
      <div class="gauge-area">
        <svg class="gauge" id="gaugeVoltage" viewBox="0 0 140 80"></svg>
        <div class="value mono" id="vVoltage">0.0</div>
        <div class="unit">VOLTS</div>
      </div>
      <div class="minmax mono"><span>min <span id="vVoltageMin">0.0</span></span><span>max <span id="vVoltageMax">0.0</span></span></div>
    </div>
    <div class="card">
      <div class="card-top"><span class="label">CURRENT</span><span class="tag" style="color:var(--magenta)">LINE</span></div>
      <div class="gauge-area">
        <svg class="gauge" id="gaugeCurrent" viewBox="0 0 140 80"></svg>
        <div class="value mono" id="vCurrent">0.000</div>
        <div class="unit">AMPS</div>
      </div>
      <div class="minmax mono"><span>min <span id="vCurrentMin">0.00</span></span><span>max <span id="vCurrentMax">0.00</span></span></div>
    </div>
    <div class="card">
      <div class="card-top"><span class="label">POWER</span><span class="tag" style="color:var(--yellow)">LIVE</span></div>
      <div class="gauge-area">
        <svg class="gauge" id="gaugePower" viewBox="0 0 140 80"></svg>
        <div class="value mono" id="vPower">0.0</div>
        <div class="unit">WATTS</div>
      </div>
      <div class="minmax mono"><span>min <span id="vPowerMin">0.0</span></span><span>max <span id="vPowerMax">0.0</span></span></div>
    </div>
    <div class="card">
      <div class="card-top"><span class="label">ENERGY</span><span class="tag" style="color:var(--green)">TOTAL</span></div>
      <div class="gauge-area">
        <svg class="gauge" id="gaugeEnergy" viewBox="0 0 140 80"></svg>
        <div class="value mono" id="vEnergy">0.00</div>
        <div class="unit">kWh</div>
      </div>
      <div class="minmax mono"><span>cost &#x20B9;<span id="vCost">0.00</span></span><span>tariff &#x20B9;<span id="vTariff">8.50</span>/kWh</span></div>
    </div>
  </div>

  <div class="telemetry">
    <div class="tele-head">
      <div><h2>Live Telemetry</h2><p>Last 30 samples &middot; refreshed every 2 s</p></div>
      <div class="legend">
        <span><i style="background:var(--cyan)"></i>Voltage</span>
        <span><i style="background:var(--magenta)"></i>Current</span>
        <span><i style="background:var(--yellow)"></i>Power</span>
        <span><i style="background:var(--green)"></i>Energy</span>
      </div>
    </div>
    <div class="chart-box">
      <svg id="teleChart" width="100%" height="100%" viewBox="0 0 1500 170" preserveAspectRatio="none"></svg>
    </div>
  </div>

  <div class="grid2">
    <div class="panel">
      <div class="bal-head">
        <div>
          <div class="label">PREPAID BALANCE</div>
          <div class="sub">Last recharge &middot; <span id="lastRecharge">&#x2014;</span></div>
        </div>
        <div class="active-pill" id="balancePill"><span class="dot"></span><span id="balancePillText">ACTIVE</span></div>
      </div>
      <div class="balance-value mono">
        <span class="rs">&#x20B9;</span><span class="int" id="balInt">0</span><span class="dec">.<span id="balDec">00</span></span>
      </div>
      <div class="recharge-row">
        <input type="number" id="rechargeInput" placeholder="&#x20B9; Quick recharge amount" min="0">
        <button id="payNowBtn">&#x26A1; Pay Now</button>
      </div>
      <div class="quick-amounts">
        <button data-amt="100">+&#x20B9;100</button>
        <button data-amt="200">+&#x20B9;200</button>
        <button data-amt="500">+&#x20B9;500</button>
        <button data-amt="1000">+&#x20B9;1000</button>
      </div>
    </div>
    <div class="panel">
      <div class="control-head">
        <h2>Control Center</h2>
        <span class="system">SYSTEM</span>
      </div>
      <div class="relay-row">
        <div>
          <div class="name">Main Power</div>
          <div class="sub">RELAY &middot; <span id="relayLabel">OFF</span></div>
        </div>
        <div class="switch" id="relaySwitch"><div class="knob"></div></div>
      </div>
      <div class="status-grid">
        <div class="status-pill" id="pillWifi"><i></i><span>WIFI CONNECTED</span></div>
        <div class="status-pill" id="pillPzem"><i></i><span>PZEM ACTIVE</span></div>
        <div class="status-pill" id="pillFault"><i></i><span>NO FAULTS</span></div>
        <div class="status-pill" id="pillTheft"><i></i><span>ANTI-THEFT OK</span></div>
      </div>
    </div>
  </div>

  <div class="advanced" id="advancedPanel">
    <div class="advanced-head">
      <div class="advanced-left">
        <div class="gear">&#x2699;</div>
        <div><h3>Advanced Settings</h3><p>Thresholds &amp; tariff configuration</p></div>
      </div>
      <div class="chevron">&#x25BE;</div>
    </div>
    <div class="advanced-body">
      <div class="settings-grid">
        <div class="setting-field"><label>Over Voltage Limit (V)</label><input type="number" id="setOverVoltage" step="0.1"></div>
        <div class="setting-field"><label>Over Current Limit (A)</label><input type="number" id="setOverCurrent" step="0.1"></div>
        <div class="setting-field"><label>Theft Current Threshold (A)</label><input type="number" id="setTheftCurrent" step="0.001"></div>
        <div class="setting-field"><label>Minimum Balance (Rs)</label><input type="number" id="setMinBalance" step="0.1"></div>
        <div class="setting-field"><label>Cost per kWh (Rs)</label><input type="number" id="setCostPerKWh" step="0.1"></div>
      </div>
      <button class="settings-save" id="saveSettingsBtn">Save Settings</button>
    </div>
  </div>

  <footer>
    <span>Device &middot; ESP32-EP-A1B2</span>
    <span>Firmware v1.4.2 &middot; &#xa9; <span class="accent">EnergyPro</span></span>
  </footer>
</div>

<script>
/* ===================== CONFIG ===================== */
// USE_MOCK = false → talks to real ESP32 endpoints
const USE_MOCK = false;
const ENDPOINTS = {
  data:          "/data",
  recharge:      "/recharge",
  setRelay:      "/setRelay",
  setThresholds: "/setThresholds"
};

/* ===================== STATE ===================== */
let history = [];
let mins = {voltage:Infinity, current:Infinity, power:Infinity};
let maxs = {voltage:-Infinity, current:-Infinity, power:-Infinity};
let bootTime = Date.now();
let lastRechargeLabel = "&#x2014;";

/* ===================== CLOCK / UPTIME ===================== */
function pad(n){return n.toString().padStart(2,"0");}
function tickClock(){
  const now = new Date();
  document.getElementById("clock").textContent =
    pad(now.getHours())+":"+pad(now.getMinutes())+":"+pad(now.getSeconds());
  const upSec = Math.floor((Date.now()-bootTime)/1000);
  const h=Math.floor(upSec/3600), m=Math.floor((upSec%3600)/60), s=upSec%60;
  document.getElementById("uptime").textContent="UPTIME "+pad(h)+":"+pad(m)+":"+pad(s);
}
setInterval(tickClock,1000); tickClock();

/* ===================== GAUGE DRAWING ===================== */
function drawGauge(svgId, value, max, color){
  const svg=document.getElementById(svgId);
  const cx=70,cy=70,r=56;
  const pct=Math.max(0,Math.min(1,value/max));
  const startAngle=Math.PI;
  const endAngle=Math.PI-Math.PI*pct;
  const x1=cx+r*Math.cos(startAngle),y1=cy+r*Math.sin(startAngle);
  const x2=cx+r*Math.cos(endAngle),y2=cy+r*Math.sin(endAngle);
  const largeArc=pct>0.5?1:0;
  const bgPath="M "+(cx-r)+" "+cy+" A "+r+" "+r+" 0 1 1 "+(cx+r)+" "+cy;
  const fgPath=pct>0?"M "+x1+" "+y1+" A "+r+" "+r+" 0 "+largeArc+" 1 "+x2+" "+y2:"";
  svg.innerHTML='<path d="'+bgPath+'" fill="none" stroke="#1c2740" stroke-width="10" stroke-linecap="round"/>'
    +(fgPath?'<path d="'+fgPath+'" fill="none" stroke="'+color+'" stroke-width="10" stroke-linecap="round"/>':"");
}

/* ===================== CHART DRAWING ===================== */
function drawChart(){
  const svg=document.getElementById("teleChart");
  const w=1500,h=170,p=10;
  if(history.length<2){svg.innerHTML="";return;}
  function buildPath(key,maxVal){
    return history.map((pt,i)=>{
      const x=p+(i/(history.length-1))*(w-2*p);
      const norm=maxVal>0?pt[key]/maxVal:0;
      const y=h-p-norm*(h-2*p);
      return (i===0?"M":"L")+" "+x.toFixed(1)+" "+y.toFixed(1);
    }).join(" ");
  }
  const maxV=Math.max(...history.map(p=>p.voltage),1);
  const maxC=Math.max(...history.map(p=>p.current),0.1);
  const maxP=Math.max(...history.map(p=>p.power),1);
  const maxE=Math.max(...history.map(p=>p.energy),0.1);
  svg.innerHTML='<g opacity="0.15">'
    +[0,1,2,3,4].map(i=>'<line x1="0" y1="'+(i*h/4)+'" x2="'+w+'" y2="'+(i*h/4)+'" stroke="#5a6a8c" stroke-dasharray="3 5"/>').join("")
    +'</g>'
    +'<path d="'+buildPath("voltage",maxV)+'" fill="none" stroke="#43d8ff" stroke-width="2"/>'
    +'<path d="'+buildPath("current",maxC)+'" fill="none" stroke="#d946c9" stroke-width="2"/>'
    +'<path d="'+buildPath("power",maxP)+'" fill="none" stroke="#f5b84a" stroke-width="2"/>'
    +'<path d="'+buildPath("energy",maxE)+'" fill="none" stroke="#34d399" stroke-width="2"/>';
}

/* ===================== UI UPDATE ===================== */
function updateUI(d){
  if(!d.isValid) d.voltage=d.current=d.power=0;
  mins.voltage=Math.min(mins.voltage,d.voltage); maxs.voltage=Math.max(maxs.voltage,d.voltage);
  mins.current=Math.min(mins.current,d.current); maxs.current=Math.max(maxs.current,d.current);
  mins.power=Math.min(mins.power,d.power);       maxs.power=Math.max(maxs.power,d.power);

  drawGauge("gaugeVoltage",d.voltage,260,"#f5b84a");
  drawGauge("gaugeCurrent",d.current,d.overCurrentThreshold||10,"#d946c9");
  drawGauge("gaugePower",d.power,3000,"#f5b84a");
  drawGauge("gaugeEnergy",d.energy,Math.max(d.energy*1.2,10),"#34d399");

  document.getElementById("vVoltage").textContent=d.voltage.toFixed(1);
  document.getElementById("vCurrent").textContent=d.current.toFixed(3);
  document.getElementById("vPower").textContent=d.power.toFixed(1);
  document.getElementById("vEnergy").textContent=d.energy.toFixed(2);
  document.getElementById("vVoltageMin").textContent=isFinite(mins.voltage)?mins.voltage.toFixed(1):"—";
  document.getElementById("vVoltageMax").textContent=isFinite(maxs.voltage)?maxs.voltage.toFixed(1):"—";
  document.getElementById("vCurrentMin").textContent=isFinite(mins.current)?mins.current.toFixed(2):"—";
  document.getElementById("vCurrentMax").textContent=isFinite(maxs.current)?maxs.current.toFixed(2):"—";
  document.getElementById("vPowerMin").textContent=isFinite(mins.power)?mins.power.toFixed(1):"—";
  document.getElementById("vPowerMax").textContent=isFinite(maxs.power)?maxs.power.toFixed(1):"—";
  document.getElementById("vCost").textContent=(d.energy*(d.costPerKWh||8.5)).toFixed(2);
  document.getElementById("vTariff").textContent=(d.costPerKWh||8.5).toFixed(2);

  const balStr=d.balance.toFixed(2).split(".");
  document.getElementById("balInt").textContent=balStr[0];
  document.getElementById("balDec").textContent=balStr[1];
  document.getElementById("lastRecharge").textContent=lastRechargeLabel;

  const balPill=document.getElementById("balancePill");
  if(d.balance<=(d.minimumBalance||0)){
    balPill.style.cssText="color:var(--red);border-color:rgba(240,85,107,0.35);background:rgba(240,85,107,0.10);";
    document.getElementById("balancePillText").textContent="LOW BALANCE";
  } else {
    balPill.removeAttribute("style");
    document.getElementById("balancePillText").textContent="ACTIVE";
  }

  const sw=document.getElementById("relaySwitch");
  sw.classList.toggle("on",d.relayState);
  document.getElementById("relayLabel").textContent=d.relayState?"ON":"OFF";

  setPill("pillWifi",true,"WIFI CONNECTED","WIFI DISCONNECTED");
  setPill("pillPzem",d.isValid!==false,"PZEM ACTIVE","PZEM OFFLINE");
  setPill("pillFault",!d.faultDetected,"NO FAULTS","FAULT DETECTED");
  setPill("pillTheft",!d.theftDetected,"ANTI-THEFT OK","THEFT DETECTED");

  if(!document.activeElement||document.activeElement.tagName!=="INPUT"){
    document.getElementById("setOverVoltage").value=d.overVoltageThreshold??"";
    document.getElementById("setOverCurrent").value=d.overCurrentThreshold??"";
    document.getElementById("setTheftCurrent").value=d.theftCurrentThreshold??"";
    document.getElementById("setMinBalance").value=d.minimumBalance??"";
    document.getElementById("setCostPerKWh").value=d.costPerKWh??"";
  }

  history.push({voltage:d.voltage,current:d.current,power:d.power,energy:d.energy});
  if(history.length>30) history.shift();
  drawChart();
}

function setPill(id,ok,okText,badText){
  const el=document.getElementById(id);
  el.classList.toggle("bad",!ok);
  el.querySelector("span").textContent=ok?okText:badText;
}

/* ===================== DATA FETCH ===================== */
async function fetchData(){
  try{
    const res=await fetch(ENDPOINTS.data,{credentials:"include"});
    if(!res.ok) throw new Error("HTTP "+res.status);
    const d=await res.json();
    updateUI(d);
    document.getElementById("liveLabel").textContent="LIVE";
  } catch(e){
    document.getElementById("liveLabel").textContent="OFFLINE";
    console.error("fetch failed",e);
  }
}
fetchData();
setInterval(fetchData,2000);

/* ===================== RECHARGE ===================== */
async function doRecharge(amount){
  if(!amount||amount<=0) return;
  try{
    const res=await fetch(ENDPOINTS.recharge,{
      method:"POST",
      headers:{"Content-Type":"application/x-www-form-urlencoded"},
      credentials:"include",
      body:"amount="+encodeURIComponent(amount)
    });
    const j=await res.json();
    if(j.success){lastRechargeLabel="just now";fetchData();}
    else alert("Recharge failed.");
  } catch(e){console.error("recharge failed",e);}
}
document.getElementById("payNowBtn").addEventListener("click",()=>{
  const v=parseFloat(document.getElementById("rechargeInput").value);
  doRecharge(v);
  document.getElementById("rechargeInput").value="";
});
document.querySelectorAll(".quick-amounts button").forEach(btn=>{
  btn.addEventListener("click",()=>doRecharge(parseFloat(btn.dataset.amt)));
});

/* ===================== RELAY TOGGLE ===================== */
let relayOn=true;
document.getElementById("relaySwitch").addEventListener("click",async()=>{
  relayOn=!relayOn;
  try{
    const res=await fetch(ENDPOINTS.setRelay,{
      method:"POST",
      headers:{"Content-Type":"application/x-www-form-urlencoded"},
      credentials:"include",
      body:"state="+(relayOn?1:0)+"&override=1"
    });
    const j=await res.json();
    if(!j.success) relayOn=!relayOn;
    fetchData();
  } catch(e){console.error("relay failed",e);relayOn=!relayOn;}
});

/* ===================== ADVANCED SETTINGS ===================== */
document.querySelector(".advanced-head").addEventListener("click",()=>{
  document.getElementById("advancedPanel").classList.toggle("open");
});
document.getElementById("saveSettingsBtn").addEventListener("click",async(e)=>{
  e.stopPropagation();
  const payload={
    overVoltage:parseFloat(document.getElementById("setOverVoltage").value),
    overCurrent:parseFloat(document.getElementById("setOverCurrent").value),
    theftCurrent:parseFloat(document.getElementById("setTheftCurrent").value),
    minBalance:parseFloat(document.getElementById("setMinBalance").value),
    costPerKWh:parseFloat(document.getElementById("setCostPerKWh").value)
  };
  try{
    const res=await fetch(ENDPOINTS.setThresholds,{
      method:"POST",
      headers:{"Content-Type":"application/json"},
      credentials:"include",
      body:JSON.stringify(payload)
    });
    const j=await res.json();
    if(j.success) alert("Settings saved successfully.");
    else alert("Failed to save settings.");
  } catch(e){console.error("save failed",e);}
});
document.getElementById("setOverVoltage").addEventListener("click",e=>e.stopPropagation());
</script>
</body>
</html>
)rawliteral";

#endif // WEB_PAGES_H
