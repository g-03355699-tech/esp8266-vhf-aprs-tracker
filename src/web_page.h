#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="ms"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>APRS Tracker</title>
<style>
body{font-family:system-ui,sans-serif;margin:0;background:#f4f5f7;color:#222}
header{background:#0f6e56;color:#fff;padding:12px 16px}
h1{font-size:18px;margin:0}h2{font-size:16px;margin:0 0 8px}
main{max-width:640px;margin:auto;padding:12px}
.card{background:#fff;border-radius:10px;padding:14px;margin-bottom:12px;box-shadow:0 1px 2px #0001}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:6px 12px;font-size:14px}
.grid b{font-weight:500}
label{display:block;font-size:13px;margin-top:8px;color:#555}
input{width:100%;box-sizing:border-box;padding:7px;border:1px solid #ccc;border-radius:6px;font-size:14px}
input[type=checkbox]{width:auto;margin-right:6px}
.chk{display:flex;align-items:center;margin-top:8px;font-size:14px;color:#222}
.row{display:grid;grid-template-columns:1fr 1fr;gap:8px}
button{background:#0f6e56;color:#fff;border:0;border-radius:6px;padding:9px 14px;font-size:14px;margin:8px 6px 0 0}
button.alt{background:#666}
pre{font-size:12px;white-space:pre-wrap;word-break:break-all;margin:0;max-height:220px;overflow:auto}
#msg{font-size:14px;margin-top:8px}
</style></head><body>
<header><h1>APRS Tracker <span id="ver"></span></h1></header>
<main>
<div class="card"><h2>Status</h2><div class="grid" id="st"></div>
<button onclick="post('/api/beacon')">Hantar beacon sekarang</button>
<button class="alt" onclick="if(confirm('Reboot?'))post('/api/reboot')">Reboot</button></div>

<div class="card"><h2>Log TX</h2><pre id="tx">-</pre></div>
<div class="card"><h2>Log RX</h2><pre id="rx">-</pre></div>

<form class="card" id="f" onsubmit="save(event)"><h2>Tetapan</h2>
<div class="row"><div><label>Callsign</label><input name="callsign" maxlength="6" required></div>
<div><label>SSID (0-15)</label><input name="ssid" type="number" min="0" max="15"></div></div>
<div class="row"><div><label>Jadual simbol (/ atau \)</label><input name="symTable" maxlength="1"></div>
<div><label>Kod simbol (&gt; = kereta)</label><input name="symCode" maxlength="1"></div></div>
<label>Laluan</label><input name="path" maxlength="31">
<label>Komen beacon</label><input name="comment" maxlength="43">
<label class="chk"><input type="checkbox" name="compressed">Format termampat</label>
<label class="chk"><input type="checkbox" name="sendAlt">Hantar ketinggian</label>
<label class="chk"><input type="checkbox" name="battInComment">Voltan bateri dalam komen</label>

<h2 style="margin-top:16px">SmartBeaconing</h2>
<div class="row"><div><label>Kelajuan perlahan (km/j)</label><input name="slowSpeed" type="number"></div>
<div><label>Kadar perlahan (s)</label><input name="slowRate" type="number"></div></div>
<div class="row"><div><label>Kelajuan laju (km/j)</label><input name="fastSpeed" type="number"></div>
<div><label>Kadar laju (s)</label><input name="fastRate" type="number"></div></div>
<div class="row"><div><label>Sudut belok min (°)</label><input name="turnMin" type="number"></div>
<div><label>Turn slope</label><input name="turnSlope" type="number"></div></div>
<div class="row"><div><label>Masa belok min (s)</label><input name="turnTime" type="number"></div>
<div><label>Selang minimum (s, ≥30)</label><input name="minInterval" type="number" min="30"></div></div>

<h2 style="margin-top:16px">Status &amp; bateri</h2>
<label>Teks status</label><input name="statusText" maxlength="47">
<div class="row"><div><label>Selang status (minit, 0=tutup)</label><input name="statusInterval" type="number" min="0"></div>
<div><label>Kalibrasi bateri</label><input name="battCal" type="number" step="0.001"></div></div>
<label class="chk"><input type="checkbox" name="battInStatus">Voltan bateri dalam status</label>

<h2 style="margin-top:16px">Paparan</h2>
<label>Zon masa (jam dari UTC, Malaysia = 8)</label><input name="tzOffset" type="number" min="-12" max="14">

<h2 style="margin-top:16px">Buzzer</h2>
<label class="chk"><input type="checkbox" name="buzzEnabled">Buzzer aktif</label>
<label class="chk"><input type="checkbox" name="buzzTx">Bip bila hantar paket</label>
<label class="chk"><input type="checkbox" name="buzzRx">Bip bila terima paket</label>

<h2 style="margin-top:16px">WiFi &amp; OTA</h2>
<label>SSID WiFi (kosong = mod AP)</label><input name="wifiSsid" maxlength="32">
<label>Kata laluan WiFi (kosong = kekal)</label><input name="wifiPass" type="password" maxlength="64">
<label>Kata laluan AP (kosong = kekal)</label><input name="apPass" type="password" maxlength="64">
<label>Kata laluan OTA (kosong = kekal)</label><input name="otaPass" type="password" maxlength="32">
<button type="submit">Simpan</button> <a href="/update">Kemas kini firmware</a>
<div id="msg"></div></form>
</main>
<script>
const $=id=>document.getElementById(id);
const NUMS=['ssid','slowSpeed','fastSpeed','slowRate','fastRate','turnMin','turnSlope','turnTime','minInterval','statusInterval','battCal','tzOffset'];
function post(u){fetch(u,{method:'POST'}).then(r=>r.text()).then(t=>alert(t))}
function load(){fetch('/api/config').then(r=>r.json()).then(c=>{const f=$('f');
 for(const k in c){const e=f.elements[k];if(!e)continue;if(e.type=='checkbox')e.checked=c[k];else e.value=c[k]}})}
function save(ev){ev.preventDefault();const f=$('f'),o={};
 for(const e of f.elements){if(!e.name)continue;
  o[e.name]=e.type=='checkbox'?e.checked:NUMS.includes(e.name)?Number(e.value):e.value}
 o.callsign=o.callsign.toUpperCase();
 fetch('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(o)})
 .then(async r=>{$('msg').textContent=await r.text();$('msg').style.color=r.ok?'#0f6e56':'#a32d2d'})}
function ago(s){return s<60?s+'s':s<3600?Math.floor(s/60)+'m':Math.floor(s/3600)+'j'}
function poll(){fetch('/api/status').then(r=>r.json()).then(s=>{
 $('ver').textContent='v'+s.version;
 const rows=[['Fix GPS',s.fix?'Ya ('+s.sats+' sat)':'Tiada ('+s.sats+' sat)'],
  ['Lat / Lon',s.fix?s.lat.toFixed(5)+', '+s.lon.toFixed(5):'-'],
  ['Kelajuan',s.speed.toFixed(0)+' km/j, '+s.course+'°'],['Ketinggian',s.alt+' m'],
  ['Bateri',s.batt.toFixed(2)+' V'],['Beacon seterusnya',s.next<0?'-':s.next+' s'],
  ['TX / RX',s.txCount+' / '+s.rxCount],['WiFi',(s.ap?'AP ':'STA ')+s.ip],
  ['RX terakhir',s.lastRx?s.lastRx.call+(s.lastRx.dist>=0?' ('+s.lastRx.dist.toFixed(1)+' km, '+s.lastRx.brg+'°)':''):'-'],
  ['Uptime',ago(s.uptime)]];
 $('st').innerHTML=rows.map(r=>'<span>'+r[0]+'</span><b>'+r[1]+'</b>').join('');
 const esc=t=>t.replace(/[&<>]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;'}[c]));
 $('tx').innerHTML=s.tx.length?s.tx.map(l=>ago(l.age)+' '+esc(l.t)).join('\n'):'-';
 $('rx').innerHTML=s.rx.length?s.rx.map(l=>ago(l.age)+' '+esc(l.t)).join('\n'):'-';
}).catch(()=>{})}
load();poll();setInterval(poll,2000);
</script></body></html>)HTML";
