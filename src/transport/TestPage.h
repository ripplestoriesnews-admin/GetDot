// Pagina de pruebas de la fase 1. Hace de app TPV (el "cerebro": calcula
// propina, pagos y pendiente) y de pagina de pago simulada.
#pragma once
#include <Arduino.h>

static const char TEST_PAGE[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="es"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>DOT · pruebas</title>
<style>
*{box-sizing:border-box}
body{font-family:system-ui,-apple-system,sans-serif;max-width:480px;margin:0 auto;padding:12px;background:#f2f2f2;color:#1a1a1a}
h1{font-size:20px;margin:4px 0 12px}
h2{font-size:13px;margin:0 0 8px;text-transform:uppercase;letter-spacing:.05em;color:#666}
section{background:#fff;border-radius:10px;padding:12px;margin-bottom:12px}
label{display:flex;justify-content:space-between;align-items:center;margin:6px 0;gap:8px}
input,textarea{font-size:16px;padding:6px;border:1px solid #ccc;border-radius:6px}
label input{width:55%}
button{font-size:16px;padding:12px;border:0;border-radius:8px;background:#1a1a1a;color:#fff;width:100%;margin-top:8px;cursor:pointer}
button.sec{background:#e4e4e4;color:#1a1a1a}
button:active{opacity:.7}
.row{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:8px}
.row button{margin-top:0}
.info{font-size:14px;color:#444;margin-top:6px;white-space:pre-line;line-height:1.5}
#alert{display:none;background:#c62828;color:#fff;font-size:20px;font-weight:600;text-align:center;padding:16px;border-radius:10px;margin-bottom:12px}
#log{font:12px ui-monospace,Menlo,monospace;white-space:pre-wrap;word-break:break-all;max-height:240px;overflow:auto;margin:0}
textarea{width:100%;font:13px ui-monospace,Menlo,monospace}
</style></head><body>
<h1>DOT · página de pruebas</h1>
<div id="alert"></div>

<section><h2>Estado del DOT</h2><div id="st" class="info">Conectando…</div></section>

<section><h2>Cuenta (app TPV)</h2>
<label>Mesa <input id="mesa" value="12"></label>
<label>Personas <input id="pers" type="number" min="1" value="4"></label>
<label>Importe (€) <input id="imp" type="number" step="0.01" min="0" value="26.95"></label>
<label>Propina (%) <input id="prop" type="number" min="0" value="10"></label>
<label>URL de pago <input id="url" value="https://example.com/pagar"></label>
<div id="sum" class="info"></div>
<button id="bCharge">Enviar cobro al DOT</button>
</section>

<section><h2>Pagos (página de pago)</h2>
<div id="pay" class="info">No hay cuenta abierta</div>
<label>Importe pagado (€) <input id="pago" type="number" step="0.01" min="0"></label>
<div class="row"><button id="bPay">Registrar pago</button><button id="bPer" class="sec">Paga 1 persona</button></div>
<button id="bDone" class="sec">Pagar todo lo pendiente</button>
</section>

<section><h2>Camarero</h2>
<div class="row"><button id="bSim" class="sec">Simular botón del DOT</button><button id="bAck">Voy para allá</button></div>
</section>

<section><h2>Flujo y reposo</h2>
<button id="bFlow">Simular flujo completo</button>
<div class="row"><button id="bReset" class="sec">Reposo</button><button id="bStop" class="sec">Parar flujo</button></div>
</section>

<section><h2>Eventos</h2><pre id="log"></pre></section>

<section><h2>JSON manual</h2>
<textarea id="raw" rows="4">{"type":"reset"}</textarea>
<button id="bRaw" class="sec">Enviar JSON</button>
</section>

<script>
const $=id=>document.getElementById(id);
const eur=c=>(c/100).toLocaleString('es-ES',{minimumFractionDigits:2,maximumFractionDigits:2,useGrouping:true})+' €';
let dot='dot01',waiterKey=3,ord=null,seq=null,actx=null;

function log(t){$('log').textContent=new Date().toLocaleTimeString()+'  '+t+'\n'+$('log').textContent;}

async function send(o){
  log('→ '+JSON.stringify(o));
  try{
    const r=await fetch('/cmd',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(o)});
    const j=await r.json();
    if(!j.ok)log('✗ '+j.error);
    return j.ok;
  }catch(e){log('✗ Sin respuesta del DOT: '+e);return false;}
}

// ---- Cuenta: la app TPV es la que calcula ----
function calc(){
  const base=Math.round((parseFloat($('imp').value)||0)*100);
  const pct=Math.max(0,+$('prop').value||0);
  const tip=Math.round(base*pct/100),total=base+tip;
  const n=Math.max(1,Math.floor(+$('pers').value||1));
  return {base,pct,tip,total,n,per:Math.ceil(total/n)};
}
function showSum(){const c=calc();$('sum').textContent=`Total con propina: ${eur(c.total)}\n${c.n} personas · ${eur(c.per)} cada una`;}
['imp','prop','pers'].forEach(i=>$(i).addEventListener('input',showSum));
showSum();

const newId=()=>Math.random().toString(36).slice(2,6).toUpperCase();
const qrUrl=id=>$('url').value+'?o='+encodeURIComponent(id)+'&d='+encodeURIComponent(dot);

function payInfo(){
  $('pay').textContent=ord
    ?`Pedido ${ord.id}\nPagado ${eur(ord.paid)} de ${eur(ord.total)} · pendiente ${eur(ord.total-ord.paid)}`
    :'No hay cuenta abierta';
}

async function charge(){
  const c=calc(),id=newId(),table=$('mesa').value.trim()||'1';
  const detail=[c.tip?`Propina: ${eur(c.tip)}`:'Sin propina'];
  if(c.n>1)detail.push(`${c.n} personas · ${eur(c.per)}`);
  ord={id,total:c.total,paid:0,per:c.per};
  payInfo();
  return send({type:'show_charge',order:id,table,title:'Total a pagar',total:c.total,detail,qr:qrUrl(id),footer:'Pedido '+id});
}

async function pay(cents){
  if(!ord){log('Primero envía un cobro');return false;}
  cents=Math.min(cents,ord.total-ord.paid);
  if(cents<=0)return false;
  ord.paid+=cents;
  const o=ord;payInfo();
  if(o.paid>=o.total){ord=null;setTimeout(payInfo,1500);return send({type:'payment_done',order:o.id,amount:o.total});}
  return send({type:'payment_update',order:o.id,total:o.total,paid:o.paid,pending:o.total-o.paid});
}

$('bCharge').onclick=charge;
$('bPay').onclick=()=>pay(Math.round((parseFloat($('pago').value)||0)*100));
$('bPer').onclick=()=>ord&&pay(ord.per);
$('bDone').onclick=()=>ord&&pay(ord.total-ord.paid);
$('bSim').onclick=()=>send({type:'debug_button',key:waiterKey});
$('bAck').onclick=()=>{hideAlert();send({type:'waiter_ack'});};
$('bReset').onclick=()=>{ord=null;payInfo();send({type:'reset',table:$('mesa').value.trim()||'1'});};
$('bRaw').onclick=()=>{let o;try{o=JSON.parse($('raw').value);}catch(e){log('JSON no válido: '+e.message);return;}send(o);};

// ---- Flujo completo: cobro → paga una persona → pagan el resto ----
let flowId=0;
async function runFlow(){
  const my=++flowId;
  const step=ms=>new Promise(r=>setTimeout(()=>r(my===flowId),ms));
  log('Flujo: cobro');
  if(!await charge())return;
  if(!await step(9000))return;
  log('Flujo: paga una persona');
  await pay(ord.per);
  if(!await step(9000))return;
  log('Flujo: pagan el resto');
  await pay(ord.total-ord.paid);
}
$('bFlow').onclick=runFlow;
$('bStop').onclick=()=>{flowId++;log('Flujo parado');};

// ---- Avisos ----
function unlockAudio(){try{actx=actx||new (window.AudioContext||window.webkitAudioContext)();}catch(e){}}
document.addEventListener('click',unlockAudio,{once:true});
function beep(){
  try{
    if(!actx)return;
    [0,0.25].forEach(t=>{const o=actx.createOscillator(),g=actx.createGain();
      o.frequency.value=880;g.gain.value=0.2;o.connect(g);g.connect(actx.destination);
      o.start(actx.currentTime+t);o.stop(actx.currentTime+t+0.15);});
  }catch(e){}
}
function showAlert(t){const a=$('alert');a.textContent=t;a.style.display='block';}
function hideAlert(){$('alert').style.display='none';}
$('alert').onclick=hideAlert;

function onEvt(e){
  if(e.type==='waiter_call'){
    showAlert(`Mesa ${e.table} llama al camarero`);
    if(navigator.vibrate)navigator.vibrate([200,100,200]);
    beep();
    log('🔔 Mesa '+e.table+' llama al camarero');
  }else if(e.type==='button'){
    log(`Botón KEY${e.key}${e.long?' (pulsación larga)':''}`);
  }else log('← '+JSON.stringify(e));
}

function fmtUp(s){const h=Math.floor(s/3600),m=Math.floor(s%3600/60);return h?`${h} h ${m} min`:`${m} min ${s%60} s`;}
function showStatus(s){
  dot=s.dot;waiterKey=s.waiterKey||waiterKey;
  $('st').textContent=`Estado: ${s.state} · Mesa ${s.table}${s.order?' · Pedido '+s.order:''}\n`+
    `IP ${s.ip} · WiFi ${s.rssi} dBm · transporte ${s.transport}\n`+
    `RAM libre ${s.heap} B · encendido hace ${fmtUp(s.uptime)}`;
}

async function poll(){
  try{
    const r=await fetch('/evt?since='+(seq===null?0:seq));
    const j=await r.json();
    if(j.status)showStatus(j.status);
    if(seq!==null&&j.seq>=seq)j.events.forEach(onEvt);
    else if(seq!==null)log('El DOT se ha reiniciado');
    seq=j.seq;
  }catch(e){$('st').textContent='Sin respuesta del DOT';}
  setTimeout(poll,700);
}
poll();
</script></body></html>
)rawliteral";
