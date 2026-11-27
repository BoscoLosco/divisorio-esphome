#pragma once
// Generato da web/index.html - non modificare a mano.
namespace esphome {
namespace divisorio {
static const char DIVISORIO_PAGE[] = R"DIVPAGE(<!DOCTYPE html>
<html lang="it">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Divisorio a listelli – simulatore</title>
<style>
  html,body{margin:0;height:100%;background:#15171a;color:#e8e6e1;font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;overflow:hidden}
  #c{position:fixed;inset:0;width:100%;height:100%;display:block}
  #panel{position:fixed;left:12px;right:12px;bottom:12px;display:flex;flex-wrap:wrap;gap:10px 18px;align-items:center;
    background:rgba(20,22,26,.78);backdrop-filter:blur(8px);border:1px solid rgba(255,255,255,.08);border-radius:12px;padding:12px 14px;font-size:13px}
  .grp{display:flex;gap:6px;align-items:center;flex-wrap:wrap}
  button{background:#2a2e35;color:#e8e6e1;border:1px solid #3a3f48;border-radius:8px;padding:6px 10px;font-size:13px;cursor:pointer}
  button.on{background:#c9a36b;color:#1b1406;border-color:#c9a36b}
  button.warn{background:#5a2323;border-color:#7a3030}
  label{display:flex;gap:6px;align-items:center;color:#b9b6ae;transition:opacity .2s}
  .sec{display:flex;flex-direction:column;gap:5px;padding-right:16px;border-right:1px solid rgba(255,255,255,.08)}
  .sec:last-child{border-right:none}
  .sec .t{font-size:11px;letter-spacing:.04em;text-transform:uppercase;color:#8d8a82}
  .sec.pv .t{color:#6f8fa3}
  .sub{color:#9c9a92;margin-left:6px}
  .dis{opacity:.28;pointer-events:none}
  #tgl{position:fixed;right:12px;bottom:12px;z-index:5;font-size:12px;padding:4px 10px;opacity:.85}
  body.hidep #panel{display:none}
  #panel{padding-right:110px}
  select{background:#2a2e35;color:#e8e6e1;border:1px solid #3a3f48;border-radius:8px;padding:6px 8px;font-size:13px}
  input[type=color]{width:38px;height:30px;border:none;background:none;padding:0}
  input[type=range]{width:110px}
  #status{position:fixed;top:12px;left:12px;font-size:12px;padding:6px 10px;border-radius:8px;background:rgba(20,22,26,.7);border:1px solid rgba(255,255,255,.08)}
  #status b{color:#c9a36b}
  #angles{position:fixed;top:12px;right:12px;font:11px ui-monospace,Menlo,monospace;color:#9c9a92;background:rgba(20,22,26,.7);padding:6px 10px;border-radius:8px;max-width:46vw}
</style>
<script type="importmap">
{"imports":{"three":"https://cdn.jsdelivr.net/npm/three@0.160.0/build/three.module.js",
"three/addons/":"https://cdn.jsdelivr.net/npm/three@0.160.0/examples/jsm/"}}
</script>
</head>
<body>
<canvas id="c"></canvas>
<div id="status">Avvio…</div>
<div id="angles"></div>
<button id="tgl" title="Mostra/nascondi comandi">▾ Comandi</button>
<div id="panel">
  <div class="sec"><div class="t">Movimento</div>
    <div class="grp" id="modes">
      <button data-m="Chiuso">Chiuso</button><button data-m="Aperto">Aperto</button>
      <button data-m="Onda">Onda</button><button data-m="Onda viaggiante">Onda viaggiante</button>
      <button data-m="Manuale">Manuale</button>
    </div></div>
  <div class="sec"><div class="t">Regolazioni <span id="hint"></span></div>
    <div class="grp">
      <label id="lSpeed">Velocità <input id="speed" type="range" min="1" max="30" step="1" value="6"><span id="speedv">6</span>/min</label>
      <label id="lAmp">Ampiezza <input id="amp" type="range" min="0" max="100" step="5" value="100"><span id="ampv">100</span>%</label>
      <label id="lAng">Angolo <input id="ang" type="range" min="0" max="90" step="1" value="45"><span id="angv">45</span>°</label>
    </div></div>
  <div class="sec"><div class="t">Benvenuto</div>
    <div class="grp">
      <select id="wfx"><option value="0">Da sinistra</option><option value="1" selected>Dal centro</option><option value="2">Dai lati</option><option value="3">Domino</option><option value="4">Respiro</option><option value="5">Casuale</option></select>
      <button id="welcome">▶ Avvia</button><button id="stop" class="warn">Stop</button>
    </div></div>
  <div class="sec"><div class="t">Luce LED</div>
    <div class="grp">
      <input id="ledc" type="color" value="#ffb46b" title="Colore">
      <label>Luminosità <input id="ledb" type="range" min="0" max="100" value="70"></label>
    </div></div>
  <div class="sec pv"><div class="t">Solo anteprima</div>
    <div class="grp" id="wallc">
      <button id="room">Sera</button>
      <span class="sub">Cassonetto <span id="cassv">130</span></span>
      <button data-h="0.13">130</button><button data-h="0.10">100</button><button data-h="0.09">90</button>
      <span class="sub">Muretto</span>
      <button data-c="#b8c6cd">Attuale</button><button data-c="#4a5460" class="on">S 7010-B</button><button data-c="#3b4e66">S 7020-B</button><button data-c="#4a5558">S 7010-B10G</button>
    </div></div>
</div>
<script type="module">
import * as THREE from 'three';
import {OrbitControls} from 'three/addons/controls/OrbitControls.js';
import {RectAreaLightUniformsLib} from 'three/addons/lights/RectAreaLightUniformsLib.js';

// ---------------- geometria reale (metri) ----------------
const N=24, W=2.47, H_CEIL=2.77, H_WALL=1.25, WALL_T=0.104, CAP_T=0.028, CAP_W=0.15, CASS_H=0.13;
const SL_W=0.08, SL_T=0.018, SL_L=1.33, PITCH=W/N, SL_Y0=H_WALL+CAP_T+0.006;
const PILLAR_W=0.129, PILLAR_D=0.104;

// ---------------- motore (identico al firmware) ----------------
const eng={mode:'Onda',speed:6,amp:100,manual:45,cycles:1.5,phase:0,welcome:false,wt0:0,wfx:1,frozen:false,
  a:new Array(N).fill(0),v:new Array(N).fill(0),maxSpeed:60,maxAcc:240};
function baseWave(i,ph){const amp=45*eng.amp/100;return 45-amp*Math.cos(2*Math.PI*(eng.cycles*i/(N-1)-ph));}
// effetti Benvenuto: identici al firmware (divisorio.cpp)
const WDUR=[5,4,4,5,6,4];
const sm=x=>{x=Math.min(1,Math.max(0,x));return x*x*(3-2*x);};
function slatHash(i){let h=(i+1)>>>0; h^=h>>>16; h=Math.imul(h,0x85ebca6b)>>>0; h^=h>>>13; h=Math.imul(h,0xc2b2ae35)>>>0; h^=h>>>16; return (h&0xFFFFFF)/16777216;}
function welcomeBump(i,el){
  const c=(N-1)/2,w=2.5,dur=WDUR[eng.wfx];
  switch(eng.wfx){
    case 0:{const p=el/dur*(N+2*w)-w,d=(i-p)/w;return Math.exp(-d*d);}
    case 1: case 2:{let dist=Math.abs(i-c); if(eng.wfx===2) dist=c-dist; const p=el/dur*(c+2*w)-w,d=(dist-p)/w; return Math.exp(-d*d);}
    case 3:{const o=el/2*N,cl=(el-2.8)/2*N; return sm(o-i)*(1-sm(cl-i));}
    case 4: return 0.5-0.5*Math.cos(2*Math.PI*el/3);
    default:{const ti=slatHash(i)*2.6,d=(el-ti-0.6)/0.45; return Math.exp(-d*d);}
  }
}
function target(i,now){
  let t={'Chiuso':0,'Aperto':90,'Onda':baseWave(i,0),'Onda viaggiante':baseWave(i,eng.phase),'Manuale':eng.manual}[eng.mode];
  if(eng.welcome){const opp=t<45?90:0; t=t+(opp-t)*welcomeBump(i,(now-eng.wt0)/1000);} // a contrasto: si vede da qualsiasi modalità
  return Math.min(90,Math.max(0,t));
}
function step(dt,now){
  if(eng.mode==='Onda viaggiante'&&!eng.frozen) eng.phase+=eng.speed/60*dt;
  if(eng.welcome&&now-eng.wt0>WDUR[eng.wfx]*1000+500) eng.welcome=false;
  if(eng.frozen) return;
  for(let i=0;i<N;i++){
    const err=target(i,now)-eng.a[i];
    let vd=Math.max(-eng.maxSpeed,Math.min(eng.maxSpeed,err*4));
    const dvm=eng.maxAcc*dt; let dv=Math.max(-dvm,Math.min(dvm,vd-eng.v[i]));
    eng.v[i]+=dv; eng.a[i]+=eng.v[i]*dt;
  }
}

const $=id=>document.getElementById(id);
// ---------------- sorgente dati: ESP32 o locale ----------------
let remote=false, remoteLed=null, lastOk=0;
async function poll(){
  try{
    const r=await fetch('/divisorio/state',{cache:'no-store'});
    if(!r.ok) throw 0;
    const j=await r.json();
    remote=true; lastOk=performance.now();
    remoteLed=j.led;
    // il motore locale gira a 60 fps con i parametri del firmware; gli angoli reali lo correggono
    eng.mode=j.mode; eng.speed=j.sp; eng.amp=j.am; eng.manual=j.ma; eng.frozen=j.fr;
    if(Math.abs(eng.phase-j.ph)>0.05) eng.phase=j.ph; else eng.phase+=(j.ph-eng.phase)*0.3;
    if(typeof j.wf==='number'){eng.wfx=j.wf; if(document.activeElement!==$('wfx')) $('wfx').value=j.wf;}
    if(j.wa>=0){ if(!eng.welcome){eng.welcome=true; eng.wt0=performance.now()-j.wa;} } else eng.welcome=false;
    for(let i=0;i<N&&i<j.a.length;i++) eng.a[i]+=(j.a[i]-eng.a[i])*0.35;
    uiMode(j.mode); syncSliders(j);
  }catch(e){ if(performance.now()-lastOk>2000) remote=false; }
  setTimeout(poll, remote?150:2000);
}
poll();
function send(params){
  if(!remote) return false;
  fetch('/divisorio/set?'+new URLSearchParams(params)).catch(()=>{});
  return true;
}

// ---------------- scena ----------------
const canvas=document.getElementById('c');
const renderer=new THREE.WebGLRenderer({canvas,antialias:true});
renderer.setPixelRatio(Math.min(devicePixelRatio,2));
renderer.outputColorSpace=THREE.SRGBColorSpace;
renderer.toneMapping=THREE.ACESFilmicToneMapping; renderer.toneMappingExposure=1.0;
renderer.shadowMap.enabled=true; renderer.shadowMap.type=THREE.PCFSoftShadowMap;
RectAreaLightUniformsLib.init();
const scene=new THREE.Scene(); scene.background=new THREE.Color(0x1d1f22);
const camera=new THREE.PerspectiveCamera(38,1,0.05,50);
camera.position.set(W/2,1.45,5.4);
const controls=new OrbitControls(camera,canvas);
controls.target.set(W/2,1.42,0); controls.enableDamping=true;
controls.minDistance=1.2; controls.maxDistance=7; controls.maxPolarAngle=Math.PI*0.62;
controls.update();

// texture legno procedurale (rovere spazzolato)
function woodTexture(w,h,horizontal){
  const c=document.createElement('canvas'); c.width=w; c.height=h; const g=c.getContext('2d');
  g.fillStyle='#a8865f'; g.fillRect(0,0,w,h);
  const lines=Math.round((horizontal?h:w)/3.2);
  for(let k=0;k<lines;k++){
    const pos=(k+Math.random()*0.8)*(horizontal?h:w)/lines;
    const dark=Math.random()<0.3; const a=dark?0.22+Math.random()*0.22:0.06+Math.random()*0.1;
    g.strokeStyle=dark?`rgba(92,62,36,${a})`:`rgba(214,186,146,${a})`;
    g.lineWidth=dark?1+Math.random()*2.2:0.6+Math.random();
    g.beginPath(); const len=horizontal?w:h; const amp=1+Math.random()*3; const fr=0.004+Math.random()*0.01; const ph=Math.random()*9;
    for(let s=0;s<=len;s+=6){const o=Math.sin(s*fr+ph)*amp;
      if(horizontal){s?g.lineTo(s,pos+o):g.moveTo(s,pos+o);} else {s?g.lineTo(pos+o,s):g.moveTo(pos+o,s);} }
    g.stroke();
  }
  // nodi leggeri
  for(let n=0;n<3;n++){const x=Math.random()*w,y=Math.random()*h;const r=g.createRadialGradient(x,y,0,x,y,10+Math.random()*14);
    r.addColorStop(0,'rgba(60,35,15,.45)');r.addColorStop(1,'rgba(60,35,15,0)');g.fillStyle=r;g.fillRect(x-30,y-30,60,60);}
  const t=new THREE.CanvasTexture(c); t.colorSpace=THREE.SRGBColorSpace; t.anisotropy=8; return t;
}
function roughFromWood(tex){return tex;}

const mWall=new THREE.MeshStandardMaterial({color:0xdcdbe7,roughness:0.95}); // bianco lilla come le pareti in foto
const mBlue=new THREE.MeshStandardMaterial({color:0x4a5460,roughness:0.92}); // NCS S 7010-B (indicativo)
const mFloor=new THREE.MeshStandardMaterial({color:0xe2d8c9,roughness:0.45});
const mRug=new THREE.MeshStandardMaterial({color:0x7fa3b3,roughness:1});
const mBlack=new THREE.MeshStandardMaterial({color:0x111111,roughness:0.5});
const mWhite=new THREE.MeshStandardMaterial({color:0xf4f4f2,roughness:0.4});

function box(w,h,d,mat,x,y,z,cast=true,recv=true){const m=new THREE.Mesh(new THREE.BoxGeometry(w,h,d),mat);m.position.set(x,y,z);m.castShadow=cast;m.receiveShadow=recv;scene.add(m);return m;}

// stanza
const floor=new THREE.Mesh(new THREE.PlaneGeometry(14,12),mFloor); floor.rotation.x=-Math.PI/2; floor.position.set(W/2,0,0); floor.receiveShadow=true; scene.add(floor);
const ceil=new THREE.Mesh(new THREE.PlaneGeometry(14,12),new THREE.MeshStandardMaterial({color:0xf4f2ee,roughness:1,emissive:0x5a5852})); ceil.rotation.x=Math.PI/2; ceil.position.set(W/2,H_CEIL,0); scene.add(ceil);
box(12,H_CEIL,0.1,mWall,W/2,H_CEIL/2,-4.2,false,true);              // parete di fondo (soggiorno, lontana)
box(0.15,H_CEIL,9,mWall,W+0.075,H_CEIL/2,0,true,true);               // parete laterale destra
box(0.025,0.04,9,mWhite,W-0.0125,H_CEIL-0.02,0,false,true);          // cornice a soffitto
box(PILLAR_W,H_CEIL,PILLAR_D,mBlue,-PILLAR_W/2,H_CEIL/2,0); // pilastro: stesso colore del muretto
const rug=new THREE.Mesh(new THREE.PlaneGeometry(4.5,3.2),mRug); rug.rotation.x=-Math.PI/2; rug.position.set(W/2-0.6,0.003,-2.0); rug.receiveShadow=true; scene.add(rug); // tappeto soggiorno

// muretto blu
box(W,H_WALL,WALL_T,mBlue,W/2,H_WALL/2,0);
// presa Vimar Arké: placca nera 3 moduli + presa bianca (lato pranzo, centro muretto)
box(0.122,0.082,0.009,mBlack,1.24,1.09,WALL_T/2+0.0045,false,true);
box(0.066,0.046,0.008,mWhite,1.24,1.09,WALL_T/2+0.009,false,true);
const mHole=new THREE.MeshStandardMaterial({color:0x222222,roughness:0.6});
box(0.005,0.005,0.004,mHole,1.226,1.09,WALL_T/2+0.0132,false,false);
box(0.005,0.005,0.004,mHole,1.254,1.09,WALL_T/2+0.0132,false,false);

// legno
const texCap=woodTexture(1024,64,true); texCap.wrapS=texCap.wrapT=THREE.RepeatWrapping;
const mCap=new THREE.MeshStandardMaterial({map:texCap,roughness:0.75});
box(W,CAP_T,CAP_W,mCap,W/2,H_WALL+CAP_T/2,0);
let cassH=CASS_H;
const cass=box(W,CASS_H,CAP_W,mCap,W/2,H_CEIL-CASS_H/2,0);

// listelli
const slats=[], pins=[];
for(let i=0;i<N;i++){
  const tex=woodTexture(128,1024,false);
  const mat=new THREE.MeshStandardMaterial({map:tex,roughness:0.78});
  const g=new THREE.BoxGeometry(SL_W,SL_L,SL_T);
  const m=new THREE.Mesh(g,mat); m.castShadow=true; m.receiveShadow=true;
  m.position.set(PITCH*(i+0.5),SL_Y0+SL_L/2,0); scene.add(m); slats.push(m);
  const pin=new THREE.Mesh(new THREE.CylinderGeometry(0.004,0.004,0.02,10),new THREE.MeshStandardMaterial({color:0x9a9a9a,metalness:0.9,roughness:0.3}));
  pin.position.set(PITCH*(i+0.5),H_CEIL-CASS_H-0.01,0); scene.add(pin); pins.push(pin);
}

// strip LED continue nei profili da incasso + luci
const ledMat=new THREE.MeshStandardMaterial({color:0x000000,emissive:0xffb46b,emissiveIntensity:2});
const ledF=box(W-0.04,0.004,0.012,ledMat,W/2,0,0.055,false,false);
const ledB=box(W-0.04,0.004,0.012,ledMat,W/2,0,-0.055,false,false);
const rectF=new THREE.RectAreaLight(0xffb46b,6,W-0.04,0.02); scene.add(rectF);
const rectB=new THREE.RectAreaLight(0xffb46b,6,W-0.04,0.02); scene.add(rectB);
// tante sorgenti deboli e ravvicinate = luce uniforme lungo tutta la strip (niente "faretti")
const ledSpots=[]; const NS=10;
for(let k=0;k<NS;k++){
  for(const z of [0.055,-0.055]){
    const s=new THREE.SpotLight(0xffb46b,0,2.6,Math.PI/2.05,1.0,1.8);
    s.userData.x=0.06+k*(W-0.12)/(NS-1); s.userData.z=z; scene.add(s,s.target); ledSpots.push(s);
  }
}
// una sola luce direzionale dall'alto, del colore dei LED, per le ombre dei listelli
const ledDir=new THREE.DirectionalLight(0xffb46b,0); ledDir.castShadow=true;
ledDir.shadow.mapSize.set(2048,1024); Object.assign(ledDir.shadow.camera,{left:-1.4,right:1.4,top:0.6,bottom:-0.6,near:0.05,far:3});
ledDir.shadow.bias=-0.0005; scene.add(ledDir,ledDir.target);

function setCass(h){
  cassH=h; const yb=H_CEIL-h;
  cass.scale.y=h/CASS_H; cass.position.y=H_CEIL-h/2;
  const L=yb-0.02-SL_Y0;
  slats.forEach(m=>{m.scale.y=L/SL_L; m.position.y=SL_Y0+L/2;});
  pins.forEach(p=>p.position.y=yb-0.01);
  ledF.position.y=ledB.position.y=yb-0.002;
  rectF.position.set(W/2,yb-0.005,0.055); rectF.lookAt(W/2,0,0.055);
  rectB.position.set(W/2,yb-0.005,-0.055); rectB.lookAt(W/2,0,-0.055);
  ledSpots.forEach(s=>{s.position.set(s.userData.x,yb-0.01,s.userData.z); s.target.position.set(s.userData.x,0,s.userData.z*0.4);});
  ledDir.position.set(W/2,yb-0.02,0.25); ledDir.target.position.set(W/2,H_WALL,0.0);
  const lab=document.getElementById('cassv'); if(lab) lab.textContent=Math.round(h*1000);
}
setCass(CASS_H);

// luce ambiente
const hemi=new THREE.HemisphereLight(0xdfe6f0,0x6b5d4c,0.9); scene.add(hemi);
const sun=new THREE.DirectionalLight(0xfff1e0,1.6); sun.position.set(-3,4,5); sun.castShadow=true;
sun.shadow.mapSize.set(2048,2048); Object.assign(sun.shadow.camera,{left:-3,right:3,top:3,bottom:-1,near:0.5,far:15}); sun.shadow.bias=-0.0003; scene.add(sun);
let evening=false;
function applyRoom(){
  hemi.intensity=evening?0.4:1.5; sun.intensity=evening?0.0:1.9;
  scene.background.set(evening?0x0b0c0e:0x1d1f22); renderer.toneMappingExposure=evening?1.25:1.0;
  document.getElementById('room').textContent=evening?'Giorno':'Sera';
}
applyRoom();

// ---------------- LED ----------------
let localLed={c:new THREE.Color('#ffb46b'),b:0.7};
function ledFromState(){
  if(remote&&remoteLed){
    const [r,g,b,cw,ww]=remoteLed;
    const col=new THREE.Color(r+cw+ww*1.0, g+cw+ww*0.72, b+cw+ww*0.42);
    const bri=Math.max(col.r,col.g,col.b);
    if(bri>0) col.multiplyScalar(1/bri);
    return {c:col,b:Math.min(1,bri)};
  }
  return localLed;
}
function applyLed(){
  const {c,b}=ledFromState();
  ledMat.emissive.copy(c); ledMat.emissiveIntensity=b>0?1.5+3*b:0;
  rectF.color.copy(c); rectB.color.copy(c); rectF.intensity=rectB.intensity=(evening?10:6)*b;
  ledSpots.forEach(s=>{s.color.copy(c); s.intensity=(evening?1.45:0.72)*b;});
  ledDir.color.copy(c); ledDir.intensity=(evening?0.7:0.25)*b;
}

// ---------------- UI ----------------
function syncSliders(j){
  for(const [id,v] of [['speed',j.sp],['amp',j.am],['ang',j.ma]]){const el=$(id); if(document.activeElement!==el){el.value=v; $(id+'v').textContent=Math.round(v);}}
}
function uiMode(m){
  document.querySelectorAll('#modes button').forEach(b=>b.classList.toggle('on',b.dataset.m===m)); eng.mode=m;
  const on={lSpeed:m==='Onda viaggiante', lAmp:m==='Onda'||m==='Onda viaggiante', lAng:m==='Manuale'};
  for(const id in on){$(id).classList.toggle('dis',!on[id]); $(id).querySelector('input').disabled=!on[id];}
  $('hint').textContent={'Chiuso':'– nessuna','Aperto':'– nessuna','Onda':'– ampiezza','Onda viaggiante':'– velocità, ampiezza','Manuale':'– angolo'}[m]||'';
}
document.querySelectorAll('#modes button').forEach(b=>b.onclick=()=>{ if(!send({mode:b.dataset.m})){eng.mode=b.dataset.m; eng.frozen=false;} uiMode(b.dataset.m);});
$('wfx').onchange=e=>{eng.wfx=+e.target.value; send({fx:e.target.value});};
$('welcome').onclick=()=>{ eng.wfx=+$('wfx').value; if(!send({fx:$('wfx').value,welcome:1})){eng.welcome=true; eng.wt0=performance.now();} };
$('stop').onclick=()=>{ if(!send({stop:1})){eng.frozen=true; eng.welcome=false; eng.v.fill(0);} };
$('speed').oninput=e=>{$('speedv').textContent=e.target.value; if(!send({speed:e.target.value})) eng.speed=+e.target.value;};
$('amp').oninput=e=>{$('ampv').textContent=e.target.value; if(!send({amp:e.target.value})) eng.amp=+e.target.value;};
$('ang').oninput=e=>{$('angv').textContent=e.target.value; if(!send({angle:e.target.value})) eng.manual=+e.target.value;};
$('ledc').oninput=e=>{localLed.c=new THREE.Color(e.target.value);};
$('ledb').oninput=e=>{localLed.b=e.target.value/100;};
$('room').onclick=()=>{evening=!evening; applyRoom();};
document.querySelectorAll('#wallc button[data-h]').forEach(b=>b.onclick=()=>setCass(+b.dataset.h));
document.querySelectorAll('#wallc button[data-c]').forEach(b=>b.onclick=()=>{mBlue.color.set(b.dataset.c);document.querySelectorAll('#wallc button[data-c]').forEach(x=>x.classList.toggle('on',x===b));});
uiMode(eng.mode);
$('tgl').onclick=()=>{document.body.classList.toggle('hidep'); $('tgl').textContent=document.body.classList.contains('hidep')?'▴ Comandi':'▾ Comandi';};

// ---------------- loop ----------------
function resize(){const w=innerWidth,h=innerHeight; renderer.setSize(w,h,false); camera.aspect=w/h; camera.updateProjectionMatrix();}
addEventListener('resize',resize); resize();
let last=performance.now(), shown=new Array(N).fill(0), angTick=0;
function frame(now){
  const dt=Math.min(0.1,(now-last)/1000); last=now;
  step(dt,now); const src=eng.a;
  for(let i=0;i<N;i++){ shown[i]+= (src[i]-shown[i])*Math.min(1,dt*18); slats[i].rotation.y=-shown[i]*Math.PI/180; }
  applyLed();
  controls.update(); renderer.render(scene,camera);
  if(now-angTick>250){angTick=now;
    $('status').innerHTML=remote?'Collegato all’<b>ESP32</b> – angoli dal firmware':'<b>Simulazione locale</b> – stesso motore del firmware';
    $('angles').textContent=shown.map(a=>Math.round(a)).join(' ');}
  requestAnimationFrame(frame);
}
requestAnimationFrame(frame);
</script>
</body>
</html>
)DIVPAGE";
}  // namespace divisorio
}  // namespace esphome
