
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>

// HARDWARE
#define JOY_X 34
#define JOY_Y 35
#define JOY_SW 27

#define CENTER_X 1883
#define CENTER_Y 1841
#define DEADZONE 500

// WIFI ACCESS POINT
const char* ssid = "SolarSystem_Explorer";
const char* password = "Solar1234";

WebServer server(80);
WebSocketsServer webSocket(81);

// JOYSTICK TIMING
unsigned long lastMove = 0;
unsigned long lastPress = 0;
String previousDirection = "CENTER";

const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>PROJECT ORBIT</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
@import url('https://fonts.googleapis.com/css2?family=Orbitron:wght@400;700;900&family=Exo+2:wght@300;400;600&display=swap');
body{
 background:#010812;color:#eaf6ff;
 font-family:'Exo 2',Arial,sans-serif;
 overflow:hidden;width:100vw;height:100vh;
}
canvas{position:fixed;top:0;left:0;width:100%;height:100%;display:block}

/* ── HEADER ── */
#header{
 position:fixed;top:0;left:0;right:0;height:44px;
 display:flex;align-items:center;justify-content:space-between;
 padding:0 20px;z-index:10;
 background:linear-gradient(180deg,rgba(3,10,25,.92) 0%,rgba(3,10,25,.6) 100%);
 border-bottom:1px solid rgba(80,180,255,.12);
}
.brand{
 font-family:'Orbitron',sans-serif;font-weight:700;
 font-size:13px;letter-spacing:4px;color:#5fd4ff;
}
.brand .dot{color:#2a5a7a;margin:0 8px}
.brand .sub{
 font-weight:400;font-size:11px;letter-spacing:3px;color:#3d8ab0;
}
#connection{font-size:10px;letter-spacing:2px;color:#2ecc71;font-family:'Orbitron',sans-serif}

/* ── INFO PANEL (always visible on right) ── */
#panel{
 position:fixed;top:44px;right:0;bottom:36px;
 width:280px;z-index:10;
 background:linear-gradient(180deg,rgba(4,12,28,.95) 0%,rgba(6,16,36,.92) 100%);
 border-left:1px solid rgba(80,180,255,.1);
 overflow-y:auto;padding:0;
 display:flex;flex-direction:column;
}
.panel-section{padding:18px 20px;border-bottom:1px solid rgba(60,140,200,.1)}
.panel-section:last-child{border-bottom:none}
.eyebrow{
 font-family:'Orbitron',sans-serif;
 font-size:9px;letter-spacing:4px;color:#3899c9;
 margin-bottom:10px;
}
#planetIcon{
 width:48px;height:48px;border-radius:50%;
 margin-bottom:12px;
 box-shadow:0 0 20px var(--glow,rgba(100,200,255,.3));
}
#planetName{
 font-family:'Orbitron',sans-serif;font-weight:900;
 font-size:24px;letter-spacing:3px;color:#7de5ff;
 margin-bottom:4px;
}
#planetType{font-size:11px;color:#4a90b8;letter-spacing:1px;margin-bottom:6px}
#planetDesc{font-size:12px;line-height:1.6;color:#8cb8d4}
.stat-grid{display:grid;grid-template-columns:1fr 1fr;gap:0}
.stat{
 padding:10px 0;
 border-bottom:1px solid rgba(40,100,150,.12);
}
.stat:nth-child(odd){padding-right:10px;border-right:1px solid rgba(40,100,150,.12)}
.stat:nth-child(even){padding-left:10px}
.stat-label{font-size:9px;letter-spacing:2px;color:#3a7a9e;font-family:'Orbitron',sans-serif}
.stat-value{font-size:13px;color:#d6eeff;margin-top:3px;font-weight:600}
.fact-box{
 padding:12px 14px;
 background:rgba(10,30,55,.5);
 border-left:2px solid #36bff3;
 border-radius:0 4px 4px 0;
 font-size:11px;line-height:1.65;color:#8ec8e0;
}
.fact-box b{
 display:block;font-size:9px;letter-spacing:3px;
 color:#36bff3;margin-bottom:6px;
 font-family:'Orbitron',sans-serif;
}
.nav-row{
 display:flex;gap:8px;
}
.nav-btn{
 flex:1;text-align:center;
 padding:8px 0;
 background:rgba(20,60,100,.25);
 border:1px solid rgba(80,180,255,.15);
 border-radius:4px;
 color:#5fc8e8;font-size:10px;
 letter-spacing:2px;cursor:pointer;
 font-family:'Orbitron',sans-serif;
 transition:all .2s;
}
.nav-btn:hover{background:rgba(30,90,140,.4);border-color:rgba(80,200,255,.35);color:#fff}

/* ── BOTTOM BAR ── */
#toolbar{
 position:fixed;bottom:0;left:0;right:280px;height:36px;
 display:flex;align-items:center;justify-content:center;gap:4px;
 background:rgba(3,10,25,.88);
 border-top:1px solid rgba(80,180,255,.1);
 z-index:10;
}
#toolbar span{
 font-family:'Orbitron',sans-serif;
 font-size:9px;letter-spacing:1.5px;
 color:#3a7a9e;padding:4px 8px;
 cursor:pointer;transition:all .2s;border-radius:3px;
}
#toolbar span:hover,#toolbar span.active{color:#7de5ff;background:rgba(80,200,255,.08)}
#toolbar .sep{color:#1a3550;cursor:default;background:none;padding:0 2px}
#toolbar .label{cursor:default;color:#2a5a7a}

/* ── BLACK HOLE OVERLAY ── */
#bhOverlay{
 position:fixed;top:54px;left:20px;z-index:10;display:none;
}
#bhOverlay.show{display:block}
#bhOverlay .tag{
 font-family:'Orbitron',sans-serif;
 font-size:9px;letter-spacing:4px;color:#a78bfa;
 background:rgba(100,40,255,.1);border:1px solid rgba(120,60,255,.25);
 padding:5px 12px;display:inline-block;margin-bottom:8px;border-radius:3px;
}
#bhOverlay .big{
 font-family:'Orbitron',sans-serif;font-weight:900;
 font-size:32px;color:rgba(180,160,255,.12);letter-spacing:6px;
}

/* ── COORDINATES ── */
#coords{
 position:fixed;top:54px;right:290px;
 font-family:'Orbitron',sans-serif;font-size:9px;
 letter-spacing:2px;color:#2a5a7a;z-index:10;
}

/* ── MOBILE ── */
@media(max-width:700px){
 #panel{
  position:fixed;top:auto;right:0;left:0;bottom:36px;
  width:100%;height:180px;
  border-left:none;border-top:1px solid rgba(80,180,255,.1);
  flex-direction:row;flex-wrap:wrap;overflow-y:auto;
 }
 .panel-section{padding:10px 14px}
 #planetName{font-size:18px}
 .stat-grid{grid-template-columns:1fr 1fr}
 #toolbar{right:0}
 #coords{display:none}
}
</style>
</head>
<body>

<div id="header">
 <div class="brand">
  PROJECT ORBIT
  <span class="dot">·</span>
  <span class="sub">SOLAR SYSTEM EXPLORER</span>
 </div>
 <div id="connection">● CONNECTING</div>
</div>

<canvas id="space"></canvas>

<div id="bhOverlay">
 <div class="tag">EVENT HORIZON DETECTED</div>
 <div class="big">Black Hole</div>
</div>

<div id="coords">X: 000 | Y: 000 | SCALE: 0.65</div>

<!-- ── INFO PANEL ── -->
<aside id="panel">
 <div class="panel-section">
  <div class="eyebrow">SELECTED BODY</div>
  <canvas id="planetIcon" width="96" height="96"></canvas>
  <div id="planetName">EARTH</div>
  <div id="planetType">TERRESTRIAL PLANET</div>
  <div id="planetDesc">Our home planet and the only known world supporting life.</div>
 </div>

 <div class="panel-section">
  <div class="eyebrow">DATA</div>
  <div class="stat-grid" id="stats"></div>
 </div>

 <div class="panel-section">
  <div class="fact-box" id="factBox">
   <b>DID YOU KNOW?</b>
   <span id="factText">Earth's surface is covered mostly by water.</span>
  </div>
 </div>

 <div class="panel-section">
  <div class="eyebrow">NAVIGATE</div>
  <div class="nav-row">
   <div class="nav-btn" onclick="selectNext(-1)">&#9664; PREV</div>
   <div class="nav-btn" onclick="selectNext(1)">NEXT &#9654;</div>
  </div>
 </div>
</aside>

<!-- ── BOTTOM TOOLBAR ── -->
<div id="toolbar">
 <span class="label">JOY: PAN</span>
 <span class="sep">|</span>
 <span class="label">BTN: NEXT</span>
 <span class="sep">|</span>
 <span id="meteorBtn" onclick="toggleMeteor()">METEOR</span>
 <span class="sep">·</span>
 <span id="blackBtn" onclick="toggleBlackHole()">BLACK HOLE</span>
 <span class="sep">·</span>
 <span id="slowBtn" onclick="toggleSlow()">SLOW</span>
 <span class="sep">·</span>
 <span onclick="resetView()">RESET</span>
 <span class="sep">·</span>
 <span onclick="zoom(1.2)">ZOOM +</span>
 <span class="sep">·</span>
 <span onclick="zoom(.83)">ZOOM -</span>
</div>

<script>
const canvas=document.getElementById("space");
const ctx=canvas.getContext("2d");
const iconCanvas=document.getElementById("planetIcon");
const iconCtx=iconCanvas.getContext("2d");

/* ── BODIES: Sun + 8 planets ── */
const bodies=[
 {
  name:"Sun",color:"#ffcc33",size:28,orbit:0,
  type:"G-TYPE MAIN SEQUENCE STAR",
  diameter:"1,391,000 km",distance:"—",
  year:"—",day:"25.4 Earth days (equator)",
  gravity:"274 m/s²",moons:"—",
  temperature:"5,500°C surface",
  atmosphere:"Hydrogen & helium plasma",
  description:"The star at the center of our solar system. It contains 99.86% of all mass in the system and powers all life on Earth through nuclear fusion.",
  fact:"The Sun converts about 600 million tons of hydrogen into helium every second through nuclear fusion. Light from the Sun takes 8 minutes 20 seconds to reach Earth."
 },
 {
  name:"Mercury",color:"#b5b0a8",size:6,orbit:70,
  type:"TERRESTRIAL PLANET",
  diameter:"4,879 km",distance:"57.9 million km",
  year:"88 Earth days",day:"58.6 Earth days",
  gravity:"3.7 m/s²",moons:"0",
  temperature:"167°C average",
  atmosphere:"Extremely thin exosphere",
  description:"The smallest planet and closest to the Sun. Despite its proximity, it is not the hottest planet — that title belongs to Venus.",
  fact:"Mercury has extreme temperature swings — from 430°C during the day to -180°C at night. Its surface is covered in craters, much like our Moon."
 },
 {
  name:"Venus",color:"#e8b04a",size:10,orbit:115,
  type:"TERRESTRIAL PLANET",
  diameter:"12,104 km",distance:"108.2 million km",
  year:"225 Earth days",day:"243 Earth days",
  gravity:"8.87 m/s²",moons:"0",
  temperature:"465°C average",
  atmosphere:"Dense carbon dioxide",
  description:"A rocky world shrouded in thick sulphuric acid clouds with a runaway greenhouse effect making it the hottest planet in our solar system.",
  fact:"Venus spins backwards compared to most planets — the Sun rises in the west and sets in the east. A day on Venus is longer than its year."
 },
 {
  name:"Earth",color:"#4dabf7",size:11,orbit:168,
  type:"TERRESTRIAL PLANET",
  diameter:"12,742 km",distance:"149.6 million km",
  year:"365.25 days",day:"24 hours",
  gravity:"9.81 m/s²",moons:"1",
  temperature:"15°C average",
  atmosphere:"Nitrogen & oxygen",
  description:"Our home — the only known planet to harbor life. It has liquid water on its surface and a protective magnetic field shielding it from solar radiation.",
  fact:"About 71% of Earth's surface is covered by water. Earth's magnetic field, generated by its molten iron core, shields all life from harmful solar winds."
 },
 {
  name:"Mars",color:"#e8623a",size:8,orbit:220,
  type:"TERRESTRIAL PLANET",
  diameter:"6,779 km",distance:"227.9 million km",
  year:"687 Earth days",day:"24.6 hours",
  gravity:"3.71 m/s²",moons:"2",
  temperature:"-65°C average",
  atmosphere:"Thin carbon dioxide",
  description:"The Red Planet — a cold desert world with the tallest volcano and deepest canyon in the solar system. Evidence suggests it once had flowing water.",
  fact:"Olympus Mons on Mars is 21 km tall — nearly 2.5 times the height of Mount Everest. Mars has two small moons: Phobos and Deimos."
 },
 {
  name:"Jupiter",color:"#d4a574",size:24,orbit:300,
  type:"GAS GIANT",
  diameter:"139,820 km",distance:"778.5 million km",
  year:"11.86 Earth years",day:"9.9 hours",
  gravity:"24.79 m/s²",moons:"95",
  temperature:"-110°C cloud tops",
  atmosphere:"Hydrogen & helium",
  description:"The largest planet in our solar system — a gas giant with no solid surface. Its powerful gravity has shaped the entire solar system and deflects asteroids away from Earth.",
  fact:"Jupiter's Great Red Spot is a storm larger than Earth that has been raging for at least 350 years. Jupiter has the shortest day of any planet despite its enormous size."
 },
 {
  name:"Saturn",color:"#e8d48a",size:20,orbit:380,
  type:"GAS GIANT",
  diameter:"116,460 km",distance:"1.43 billion km",
  year:"29.45 Earth years",day:"10.7 hours",
  gravity:"10.44 m/s²",moons:"274",
  temperature:"-140°C cloud tops",
  atmosphere:"Hydrogen & helium",
  description:"Famous for its spectacular ring system made of billions of ice and rock particles. Saturn is the least dense planet — it would float in water if you could find a tub big enough.",
  fact:"Saturn has 274 known moons — the most of any planet. Its rings span up to 282,000 km wide but are only about 10 meters thick in most places."
 },
 {
  name:"Uranus",color:"#72d4db",size:16,orbit:450,
  type:"ICE GIANT",
  diameter:"50,724 km",distance:"2.87 billion km",
  year:"84 Earth years",day:"17.2 hours",
  gravity:"8.69 m/s²",moons:"28",
  temperature:"-195°C average",
  atmosphere:"Hydrogen, helium & methane",
  description:"An ice giant with a blue-green color caused by methane in its atmosphere. Uniquely, it rotates on its side with an axial tilt of 98 degrees.",
  fact:"Uranus rolls around the Sun almost completely on its side, likely due to a massive ancient collision. Each pole gets around 42 years of continuous sunlight followed by 42 years of darkness."
 },
 {
  name:"Neptune",color:"#4169e1",size:15,orbit:520,
  type:"ICE GIANT",
  diameter:"49,244 km",distance:"4.5 billion km",
  year:"165 Earth years",day:"16.1 hours",
  gravity:"11.15 m/s²",moons:"16",
  temperature:"-200°C average",
  atmosphere:"Hydrogen, helium & methane",
  description:"The farthest planet from the Sun — a frigid ice giant with the strongest sustained winds in the solar system, reaching speeds over 2,000 km/h.",
  fact:"Neptune was the first planet discovered by mathematical prediction rather than direct observation. Its largest moon Triton orbits backwards and is slowly spiraling inward."
 }
];

const TOTAL=bodies.length; // 9 (Sun + 8 planets)
let selected=3; // start on Earth
let scale=.65,targetScale=.65;
let panX=0,panY=0,targetX=0,targetY=0;
let focusX=0,focusY=0,targetFocusX=0,targetFocusY=0;
let lastPositions=[];
let meteorMode=false,blackHole=false,slowMode=false;
let stars=[],meteors=[];
let dragging=false,lastMouseX=0,lastMouseY=0,lastPointerDown=0;
let speedMul=1;

function resize(){
 const dpr=Math.min(window.devicePixelRatio||1,2);
 canvas.width=window.innerWidth*dpr;
 canvas.height=window.innerHeight*dpr;
 ctx.setTransform(dpr,0,0,dpr,0,0);
 stars=[];
 for(let i=0;i<400;i++){
  stars.push({
   x:Math.random()*window.innerWidth,
   y:Math.random()*window.innerHeight,
   r:Math.random()*1.8+.2,
   a:Math.random()*.6+.15,
   speed:Math.random()*.3+.03,
   tw:Math.random()*6.28
  });
 }
}
window.addEventListener("resize",resize);
resize();

/* ── Draw mini planet icon in the panel ── */
function drawIcon(body){
 const c=iconCtx,w=96,h=96;
 c.clearRect(0,0,w,h);
 const cx=w/2,cy=h/2;

 if(body.name==="Sun"){
  // Sun icon
  let g=c.createRadialGradient(cx,cy,0,cx,cy,36);
  g.addColorStop(0,"#fff");
  g.addColorStop(.2,"#fff8c0");
  g.addColorStop(.5,"#ffcc33");
  g.addColorStop(.8,"#ff9900");
  g.addColorStop(1,"rgba(255,120,0,0)");
  c.fillStyle=g;c.beginPath();c.arc(cx,cy,36,0,Math.PI*2);c.fill();
  c.fillStyle="#fff";c.beginPath();c.arc(cx,cy,10,0,Math.PI*2);c.fill();
 } else {
  // Planet glow
  let g=c.createRadialGradient(cx,cy,8,cx,cy,34);
  g.addColorStop(0,body.color);
  g.addColorStop(1,"rgba(0,0,0,0)");
  c.globalAlpha=.25;c.fillStyle=g;
  c.beginPath();c.arc(cx,cy,34,0,Math.PI*2);c.fill();
  c.globalAlpha=1;

  // Planet sphere
  let pg=c.createRadialGradient(cx-6,cy-6,2,cx,cy,20);
  pg.addColorStop(0,lighten(body.color,.35));
  pg.addColorStop(.6,body.color);
  pg.addColorStop(1,darken(body.color,.35));
  c.fillStyle=pg;c.beginPath();c.arc(cx,cy,20,0,Math.PI*2);c.fill();

  // Saturn rings
  if(body.name==="Saturn"){
   c.beginPath();c.ellipse(cx,cy,32,8,-.2,0,Math.PI*2);
   c.strokeStyle="rgba(230,210,160,.6)";c.lineWidth=3;c.stroke();
  }
 }
 // Set glow CSS var
 iconCanvas.style.setProperty("--glow",body.color+"66");
}

/* ── Update info panel ── */
function updatePanel(){
 const b=bodies[selected];
 drawIcon(b);
 document.getElementById("planetName").textContent=b.name.toUpperCase();
 document.getElementById("planetType").textContent=b.type;
 document.getElementById("planetDesc").textContent=b.description;
 document.getElementById("factText").textContent=b.fact;

 const stats=[
  ["DIAMETER",b.diameter],["DISTANCE",b.distance],
  ["ORBIT",b.year],["DAY LENGTH",b.day],
  ["GRAVITY",b.gravity],["MOONS",b.moons],
  ["TEMPERATURE",b.temperature],["ATMOSPHERE",b.atmosphere]
 ];
 document.getElementById("stats").innerHTML=stats.map(
  s=>`<div class="stat"><div class="stat-label">${s[0]}</div><div class="stat-value">${s[1]}</div></div>`
 ).join("");
}

/* ── Selection ── */
function selectPlanet(i){
 selected=((i%TOTAL)+TOTAL)%TOTAL;
 updatePanel();
 // Camera follows selected body
 if(selected===0){
  // Sun is at center
  targetFocusX=0;targetFocusY=0;
 } else {
  const pos=lastPositions[selected];
  if(pos){
   targetFocusX=-pos.x*scale;
   targetFocusY=-pos.y*scale;
  }
 }
}
function selectNext(dir){selectPlanet(selected+dir)}

function zoom(v){targetScale=Math.max(.18,Math.min(3,targetScale*v))}
function resetView(){
 targetScale=.65;targetX=0;targetY=0;targetFocusX=0;targetFocusY=0;
}

function toggleMeteor(){
 meteorMode=!meteorMode;
 document.getElementById("meteorBtn").classList.toggle("active",meteorMode);
}
function toggleBlackHole(){
 blackHole=!blackHole;
 document.getElementById("blackBtn").classList.toggle("active",blackHole);
 document.getElementById("bhOverlay").classList.toggle("show",blackHole);
}
function toggleSlow(){
 slowMode=!slowMode;
 document.getElementById("slowBtn").classList.toggle("active",slowMode);
 speedMul=slowMode?.2:1;
}

/* ── STARFIELD ── */
function drawStars(w,h,t){
 for(let i=0;i<stars.length;i++){
  const s=stars[i];
  s.y+=s.speed;
  if(s.y>h){s.y=0;s.x=Math.random()*w;}
  ctx.globalAlpha=s.a*(.55+.45*Math.sin(t*.0015+s.tw));
  ctx.fillStyle="#fff";
  ctx.beginPath();ctx.arc(s.x,s.y,s.r,0,6.283);ctx.fill();
 }
 ctx.globalAlpha=1;
}

/* ── SUN ── */
function drawSun(t){
 // Layered corona glow
 for(let i=7;i>=0;i--){
  const r=24+i*15;
  ctx.beginPath();ctx.arc(0,0,r,0,6.283);
  ctx.fillStyle=`rgba(255,${150+i*14},${10+i*5},${(.025+(.11-i*.012)).toFixed(3)})`;
  ctx.fill();
 }
 // Core radial
 let g=ctx.createRadialGradient(0,0,0,0,0,120);
 g.addColorStop(0,"#ffffff");
 g.addColorStop(.06,"#fffde0");
 g.addColorStop(.12,"#ffdd70");
 g.addColorStop(.28,"rgba(255,180,40,.55)");
 g.addColorStop(.5,"rgba(255,130,15,.2)");
 g.addColorStop(.8,"rgba(255,90,5,.05)");
 g.addColorStop(1,"rgba(255,60,0,0)");
 ctx.fillStyle=g;ctx.beginPath();ctx.arc(0,0,120,0,6.283);ctx.fill();
 // White-hot center
 let c2=ctx.createRadialGradient(0,0,0,0,0,24);
 c2.addColorStop(0,"#ffffff");c2.addColorStop(.5,"#fff8d0");c2.addColorStop(1,"#ffcc33");
 ctx.fillStyle=c2;ctx.beginPath();ctx.arc(0,0,24,0,6.283);ctx.fill();

 // Sun label if selected
 if(selected===0){
  const pulse=Math.sin(t*.003)*3;
  ctx.beginPath();ctx.arc(0,0,38+pulse,0,6.283);
  ctx.strokeStyle="rgba(255,220,80,.5)";ctx.lineWidth=1.5;ctx.stroke();
  ctx.beginPath();ctx.arc(0,0,48+pulse,0,6.283);
  ctx.strokeStyle="rgba(255,220,80,.18)";ctx.lineWidth=1;ctx.stroke();
 }
}

/* ── BLACK HOLE ── */
function drawBlackHole(t){
 for(let i=5;i>=0;i--){
  ctx.beginPath();
  ctx.ellipse(0,0,75+i*16,27+i*6,-.12+Math.sin(t*.0004)*.04,0,6.283);
  ctx.strokeStyle=`rgba(${195+i*12},${140+i*18},${35+i*8},${(.08+i*.06).toFixed(2)})`;
  ctx.lineWidth=7-i;ctx.stroke();
 }
 ctx.beginPath();ctx.ellipse(0,0,58,21,-.12,0,6.283);
 ctx.strokeStyle="rgba(255,200,60,.45)";ctx.lineWidth=2.5;ctx.stroke();
 let g=ctx.createRadialGradient(0,0,0,0,0,55);
 g.addColorStop(0,"#000");g.addColorStop(.5,"#060018");
 g.addColorStop(.8,"rgba(80,30,180,.25)");g.addColorStop(1,"rgba(50,10,120,0)");
 ctx.fillStyle=g;ctx.beginPath();ctx.arc(0,0,55,0,6.283);ctx.fill();
 ctx.fillStyle="#000";ctx.beginPath();ctx.arc(0,0,20,0,6.283);ctx.fill();

 if(selected===0){
  const pulse=Math.sin(t*.003)*3;
  ctx.beginPath();ctx.arc(0,0,38+pulse,0,6.283);
  ctx.strokeStyle="rgba(160,120,255,.4)";ctx.lineWidth=1.5;ctx.stroke();
 }
}

/* ── MAIN DRAW LOOP ── */
function draw(){
 const w=window.innerWidth,h=window.innerHeight;
 ctx.clearRect(0,0,w,h);
 const t=Date.now();

 drawStars(w,h,t);

 scale+=(targetScale-scale)*.08;
 panX+=(targetX-panX)*.1;
 panY+=(targetY-panY)*.1;
 focusX+=(targetFocusX-focusX)*.06;
 focusY+=(targetFocusY-focusY)*.06;

 ctx.save();
 ctx.translate(w/2+panX+focusX,h/2+panY+focusY);
 ctx.scale(scale,scale);

 // Sun or Black Hole at center
 if(blackHole) drawBlackHole(t);
 else drawSun(t);

 // Store positions: index 0 = Sun (at 0,0)
 lastPositions=[{x:0,y:0}];

 // Draw planets (bodies index 1..8)
 for(let i=1;i<TOTAL;i++){
  const p=bodies[i];
  const angle=t*speedMul/(p.orbit*55)+i*.7;
  const x=Math.cos(angle)*p.orbit;
  const y=Math.sin(angle)*p.orbit*.5;
  lastPositions.push({x,y});

  // Orbital path
  ctx.beginPath();
  ctx.ellipse(0,0,p.orbit,p.orbit*.5,0,0,6.283);
  ctx.setLineDash([4,10]);
  ctx.strokeStyle=i===selected?"rgba(70,200,255,.45)":"rgba(60,120,170,.15)";
  ctx.lineWidth=1;ctx.stroke();ctx.setLineDash([]);

  // Selection highlight
  if(i===selected){
   const pulse=Math.sin(t*.003)*3;
   const sg=ctx.createRadialGradient(x,y,p.size,x,y,p.size+50+pulse);
   sg.addColorStop(0,`rgba(${hexRgb(p.color)},.22)`);
   sg.addColorStop(.6,`rgba(${hexRgb(p.color)},.06)`);
   sg.addColorStop(1,"rgba(0,0,0,0)");
   ctx.fillStyle=sg;ctx.beginPath();ctx.arc(x,y,p.size+50+pulse,0,6.283);ctx.fill();
   ctx.beginPath();ctx.arc(x,y,p.size+18+pulse,0,6.283);
   ctx.strokeStyle="rgba(100,220,255,.55)";ctx.lineWidth=1.5;ctx.stroke();
   ctx.beginPath();ctx.arc(x,y,p.size+26+pulse,0,6.283);
   ctx.strokeStyle="rgba(100,220,255,.18)";ctx.lineWidth=1;ctx.stroke();
  }

  // Planet sphere (3D gradient)
  ctx.shadowColor=p.color;ctx.shadowBlur=i===selected?28:10;
  const pg=ctx.createRadialGradient(x-p.size*.3,y-p.size*.3,p.size*.08,x,y,p.size);
  pg.addColorStop(0,lighten(p.color,.32));pg.addColorStop(.65,p.color);pg.addColorStop(1,darken(p.color,.32));
  ctx.fillStyle=pg;ctx.beginPath();ctx.arc(x,y,p.size,0,6.283);ctx.fill();
  ctx.shadowBlur=0;

  // Saturn rings
  if(p.name==="Saturn"){
   ctx.save();ctx.translate(x,y);ctx.rotate(-.2);
   ctx.beginPath();ctx.ellipse(0,0,p.size*1.85,p.size*.35,0,0,6.283);
   ctx.strokeStyle="rgba(230,210,160,.5)";ctx.lineWidth=4;ctx.stroke();
   ctx.beginPath();ctx.ellipse(0,0,p.size*1.5,p.size*.28,0,0,6.283);
   ctx.strokeStyle="rgba(200,180,130,.3)";ctx.lineWidth=2.5;ctx.stroke();
   ctx.restore();
  }

  // Label
  ctx.fillStyle=i===selected?"#8aeaff":"#7ba8c4";
  ctx.font=i===selected?"bold 12px 'Exo 2',sans-serif":"11px 'Exo 2',sans-serif";
  ctx.textAlign="center";
  ctx.fillText(p.name,x,y+p.size+16);
  ctx.textAlign="start";
 }

 ctx.restore();

 // Meteor shower
 if(meteorMode){
  if(Math.random()<.22){
   meteors.push({
    x:Math.random()*w,y:-10,
    vx:2.5+Math.random()*4,vy:5+Math.random()*7,
    life:1
   });
  }
  for(let i=meteors.length-1;i>=0;i--){
   const m=meteors[i];
   m.x+=m.vx;m.y+=m.vy;m.life-=.013;
   if(m.life<=0||m.y>h+60){meteors.splice(i,1);continue;}
   const a=m.life;
   ctx.beginPath();ctx.arc(m.x,m.y,1.5,0,6.283);
   ctx.fillStyle=`rgba(180,220,255,${a})`;ctx.fill();
   ctx.strokeStyle=`rgba(120,190,255,${a*.6})`;ctx.lineWidth=1.5;
   ctx.beginPath();ctx.moveTo(m.x,m.y);ctx.lineTo(m.x-m.vx*5,m.y-m.vy*5);ctx.stroke();
  }
 }

 // Coordinates HUD
 document.getElementById("coords").textContent=
  "X: "+Math.round(panX)+" | Y: "+Math.round(panY)+" | SCALE: "+scale.toFixed(2);

 requestAnimationFrame(draw);
}

/* ── COLOR HELPERS ── */
function hexRgb(h){
 return parseInt(h.slice(1,3),16)+","+parseInt(h.slice(3,5),16)+","+parseInt(h.slice(5,7),16);
}
function lighten(h,a){
 let r=parseInt(h.slice(1,3),16),g=parseInt(h.slice(3,5),16),b=parseInt(h.slice(5,7),16);
 return `rgb(${Math.min(255,r+255*a|0)},${Math.min(255,g+255*a|0)},${Math.min(255,b+255*a|0)})`;
}
function darken(h,a){
 let r=parseInt(h.slice(1,3),16),g=parseInt(h.slice(3,5),16),b=parseInt(h.slice(5,7),16);
 return `rgb(${Math.max(0,r-255*a|0)},${Math.max(0,g-255*a|0)},${Math.max(0,b-255*a|0)})`;
}

/* ── MOUSE / TOUCH ── */
canvas.addEventListener("click",e=>{
 if(Date.now()-lastPointerDown>300)return;
 const cx=window.innerWidth/2+panX+focusX;
 const cy=window.innerHeight/2+panY+focusY;
 const mx=(e.clientX-cx)/scale,my=(e.clientY-cy)/scale;
 let nearest=-1,dist=Infinity;
 lastPositions.forEach((p,i)=>{
  const d=Math.hypot(mx-p.x,my-p.y);
  if(d<dist){dist=d;nearest=i;}
 });
 if(nearest>=0&&dist<45) selectPlanet(nearest);
});
canvas.addEventListener("pointerdown",e=>{
 dragging=true;lastPointerDown=Date.now();
 lastMouseX=e.clientX;lastMouseY=e.clientY;
 canvas.setPointerCapture(e.pointerId);
});
canvas.addEventListener("pointermove",e=>{
 if(!dragging)return;
 targetX+=e.clientX-lastMouseX;targetY+=e.clientY-lastMouseY;
 lastMouseX=e.clientX;lastMouseY=e.clientY;
});
canvas.addEventListener("pointerup",()=>dragging=false);
canvas.addEventListener("pointercancel",()=>dragging=false);
canvas.addEventListener("wheel",e=>{e.preventDefault();zoom(e.deltaY<0?1.12:.89)},{passive:false});

/* ── KEYBOARD ── */
window.addEventListener("keydown",e=>{
 if(e.key==="ArrowRight")targetX-=30;
 if(e.key==="ArrowLeft")targetX+=30;
 if(e.key==="ArrowUp")targetY+=30;
 if(e.key==="ArrowDown")targetY-=30;
 if(e.key==="+"||e.key==="=")zoom(1.15);
 if(e.key==="-")zoom(.87);
 if(e.key===" "){e.preventDefault();selectNext(1);}
 if(e.key==="r")resetView();
 if(e.key==="m")toggleMeteor();
 if(e.key==="b")toggleBlackHole();
 if(e.key==="s")toggleSlow();
});

/* ── WEBSOCKET (ESP32) ── */
let socket;
function connect(){
 socket=new WebSocket("ws://"+location.hostname+":81/");
 socket.onopen=()=>{
  document.getElementById("connection").textContent="● ESP32 ONLINE";
  document.getElementById("connection").style.color="#2ecc71";
 };
 socket.onclose=()=>{
  document.getElementById("connection").textContent="● RECONNECTING";
  document.getElementById("connection").style.color="#e74c3c";
  setTimeout(connect,1500);
 };
 socket.onmessage=e=>{
  const cmd=e.data;
  // Joystick moves the whole view (panning)
  if(cmd==="UP")    targetY+=40;
  if(cmd==="DOWN")  targetY-=40;
  if(cmd==="LEFT")  targetX+=40;
  if(cmd==="RIGHT") targetX-=40;
  // Button press cycles to next body (Sun -> Mercury -> ... -> Neptune -> Sun)
  if(cmd==="SELECT") selectNext(1);
 };
}

connect();
selectPlanet(selected);
draw();
</script>
</body>
</html>
)rawliteral";

// SETUP
void setup() {
  Serial.begin(115200);

  pinMode(JOY_SW, INPUT_PULLUP);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid,password);

  Serial.println("\nPROJECT ORBIT");
  Serial.print("WiFi IP: ");
  Serial.println(WiFi.softAPIP());

  server.on("/",[](){
    server.send_P(200,"text/html",webpage);
  });

  server.begin();
  webSocket.begin();

  Serial.println("Webpage server ready");
  Serial.println("WebSocket server ready");
}

// LOOP
void loop() {
  server.handleClient();
  webSocket.loop();

  int x=analogRead(JOY_X);
  int y=analogRead(JOY_Y);

  String direction="CENTER";

  if(y<CENTER_Y-DEADZONE)
    direction="UP";
  else if(y>CENTER_Y+DEADZONE)
    direction="DOWN";
  else if(x<CENTER_X-DEADZONE)
    direction="LEFT";
  else if(x>CENTER_X+DEADZONE)
    direction="RIGHT";

  // Smooth repeat for navigation
  if(direction!="CENTER"){
    unsigned long interval=
      (direction=="UP"||direction=="DOWN")?45:45;

    if(direction!=previousDirection ||
       millis()-lastMove>interval){

      webSocket.broadcastTXT(direction);
      lastMove=millis();
    }
  }

  previousDirection=direction;

  // Button press cycles planets
  if(digitalRead(JOY_SW)==LOW){
    if(millis()-lastPress>350){
      webSocket.broadcastTXT("SELECT");
      lastPress=millis();
    }
  }

  delay(10);
}
