// ALLEY CAT - The Street (complete build)
(function(){
"use strict";
var c=document.getElementById("c"),x=c.getContext("2d"),W,H;
function resize(){W=window.innerWidth;H=window.innerHeight;c.width=W;c.height=H;}
resize();window.addEventListener("resize",resize);
var T=32,G=2200,CO=120,RO=30;
var st="title",ke={},dt=0,lt=0;
var px=80,py=400,vx=0,vy=0,og=false,ow=false,wd=0,cl=false,fc=1;
var mo=0,tr="cold",ngt=0,cor=false,nm=[],aT=0;
var tl=[],en=[],cx=0,cy=0,dQ=[],dI=0;
(function(){var s=document.getElementById("slots");for(var i=0;i<9;i++){var d=document.createElement("div");d.className="s";s.appendChild(d);}})();

function gen(){
for(var i=0;i<CO;i++){tl[i]=[];for(var j=0;j<RO;j++)tl[i][j]=0;}
for(var i=0;i<CO;i++){if(i<50)tl[i][24]=1;else if(i<55)tl[i][25]=1;else if(i<75)tl[i][24]=1;else if(i<80){tl[i][26]=1;tl[i][25]=1;}else tl[i][24]=1;}
for(var j=14;j<24;j++)tl[8][j]=1;
[[3,20],[4,20],[5,20],[3,19],[4,19],[5,19],[12,18],[13,18],[14,18],[15,18],[16,18],[20,21],[21,21],[22,21],[25,20],[26,20],[25,19]].forEach(function(a){tl[a[0]][a[1]]=1;});
[30,31,32,33,34,35].forEach(function(x,i){tl[x][23-i]=1;});
for(var x=35;x<=40;x++){tl[x][18]=1;tl[x][17]=1;}
for(var j=10;j<24;j++){tl[42][j]=1;tl[50][j]=1;}
for(var j=8;j<24;j++)tl[58][j]=1;
for(var x=43;x<=49;x++)tl[x][15]=1;
for(var x=51;x<=57;x++)tl[x][12]=1;
for(var x=45;x<=47;x++){tl[x][20]=1;tl[x][19]=1;}
for(var x=43;x<=49;x++)tl[x][9]=1;
for(var x=72;x<=76;x++)tl[x][24]=1;
[[67,21],[68,21],[70,19],[71,19],[72,19],[74,18],[75,18],[76,18],[78,20],[79,20]].forEach(function(a){tl[a[0]][a[1]]=1;});
for(var j=14;j<24;j++)tl[80][j]=1;
for(var x=82;x<=86;x++)tl[x][16]=1;
[88,89,90,91,92].forEach(function(x,i){tl[x][23-i]=1;});
for(var x=93;x<=100;x++){tl[x][18]=1;tl[x][17]=1;}
for(var y=12;y<18;y++){for(var x=100;x<=108;x++){if(y<17||(x>=102&&x<=106))tl[x][y]=2;}}
tl[104][17]=0;tl[104][16]=0;
}

function spE(){en=[];
var d=[[280,740,250,350],[550,740,520,620],[900,740,860,960],[1300,500,1260,1380],[1700,740,1660,1760],[2100,740,2060,2160],[2500,580,2460,2580],[2800,500,2750,2870],[3000,740,2960,3060],[3100,400,3060,3160]];
for(var i=0;i<d.length;i++){en.push({x:d[i][0],y:d[i][1],vx:0,sp:80,p1:d[i][2],p2:d[i][3],al:false,dr:1});}}

function col(){
og=false;ow=false;wd=0;
var x2=px-12,y2=py-14,w2=24,h2=28;
var sx=Math.floor(x2/T)-1,ex=Math.floor((x2+w2)/T)+1;
var sy=Math.floor(y2/T)-1,ey=Math.floor((y2+h2)/T)+1;
for(var ty=sy;ty<=ey;ty++){for(var tx=sx;tx<=ex;tx++){
if(tx<0||tx>=CO||ty<0||ty>=RO)continue;
if(tl[tx][ty]===0)continue;
var tX=tx*T,tY=ty*T;
if(x2+w2<=tX||x2>=tX+T||y2+h2<=tY||y2>=tY+T)continue;
var ol=x2+w2-tX,or2=tX+T-x2,ot=y2+h2-tY,ob=tY+T-y2;
var m=Math.min(ol,or2,ot,ob);
if(m===ob){py=tY-h2/2;vy=0;og=true;}
else if(m===ot){py=tY+T+h2/2;vy=0;}
else if(m===ol){px=tX-w2/2;vx=0;if(!og){ow=true;wd=-1;}}
else if(m===or2){px=tX+T+w2/2;vx=0;if(!og){ow=true;wd=1;}}}}
if(px<10){px=10;vx=0;}
if(px>CO*T-10){px=CO*T-10;vx=0;}
if(py>RO*T+200){px=80;py=400;vx=0;vy=0;mo=0;tr="cold";cor=false;}
if(cl&&!ow)cl=false;}

var D=[{s:"Alley",t:"They call this The Bricks. I been running these roofs since the collar."},{s:"Alley",t:"Nine diamonds. One empty. What belongs in the slot they left open?"},{s:"???",t:"How many do you think there are?"},{s:"???",t:"They took books out. Names that did not fit their story."},{s:"???",t:"People call me Nine. But names are like books."},{s:"Alley",t:"Move fast. Do not forget what you are running toward."}];
function startD(){dQ=D.slice();dI=0;st="dialogue";shD(dQ[0]);}
function shD(d){document.getElementById("dsp").textContent=d.s;document.getElementById("dtx").textContent=d.t;document.getElementById("dlg").className="";}
function advD(){dI++;if(dI>=dQ.length){document.getElementById("dlg").className="hide";st="playing";return;}shD(dQ[dI]);}

function upd(){
if(st==="dialogue")return;
var md=0;
if(ke["ArrowLeft"]||ke["KeyA"])md=-1;
if(ke["ArrowRight"]||ke["KeyD"])md=1;
if(md!==0)fc=md;
if(!og)ngt+=dt;else ngt=0;
var spd=(ke["ShiftLeft"]||ke["ShiftRight"])?480:280;
if(md!==0){var a=900;if(!og&&!cl)a*=0.5;if(cl)a*=0.4;vx+=md*a*dt;}
if(og)vx*=0.88;else vx*=0.96;
vx=Math.max(-spd,Math.min(spd,vx));
if(ke["Space"]||ke["ArrowUp"]||ke["KeyW"]){
if(og){vy=-560-mo*0.12;og=false;}
else if(cl||ow){var d=wd||-fc;vx=d*380;vy=-480;cl=false;ow=false;mo=Math.min(100,mo+10);}}
if((ke["KeyE"]||ke["KeyC"])&&ow&&!og&&!cl){cl=true;vy=0;}
if(!(ke["KeyE"]||ke["KeyC"])&&cl)cl=false;
if(cl){vy+=100*dt;vy=Math.max(-50,Math.min(50,vy));}else vy+=2200*dt;
px+=vx*dt;py+=vy*dt;
col();
if(og)mo=Math.max(0,mo-35*dt);else mo=Math.min(100,mo+(Math.abs(vx)/280)*45*dt);
if(mo>=80)tr="sailing";else if(mo>=55)tr="hot";else if(mo>=25)tr="warm";else tr="cold";
cor=(tr==="cold"&&!ow&&ngt>1.5&&Math.abs(vx)<30);
for(var i=0;i<en.length;i++){var e=en[i];if(Math.abs(e.x-px)<40&&Math.abs(e.y-py)<30&&tr==="cold"){cor=true;break;}}
for(var i=0;i<en.length;i++){var e=en[i];var dx=Math.abs(e.x-px);if(dx<200){e.al=true;e.vx=(px<e.x?-1:1)*e.sp*1.5;}else{e.al=false;if(e.x<=e.p1)e.dr=1;if(e.x>=e.p2)e.dr=-1;e.vx=e.dr*e.sp;}e.x+=e.vx*dt;}
cx+=(px-cx)*0.08;cy+=(py-50-cy)*0.08;
aT+=dt;
if(px>105*T)st="complete";
// UI update
var ss=document.querySelectorAll(".s");ss.forEach(function(s,i){s.className="s";if(i<nm.length)s.classList.add("f");});
document.getElementById("cn").textContent=nm.length>0?nm.join(" "):"---";
var cr={sailing:"#e8b15e",hot:"#c8641e",warm:"#5a7a80",cold:"#5a6570"};
document.getElementById("mf").style.width=mo+"%";document.getElementById("mf").style.background=cr[tr]||"#5a6570";
document.getElementById("mt").textContent=tr.toUpperCase();document.getElementById("mt").style.color=cr[tr]||"#5a6570";
var rd="Unreadable";if(cor)rd="Cornered";else if(tr==="cold"&&ngt>3)rd="Dangerous";else if(nm.length>2)rd="Legend";else if(nm.length>1)rd="Useful";else if(nm.length>0)rd="Known";
document.getElementById("rv").textContent=rd;
document.getElementById("cor").className=cor?"":"hide";}

function drw(){
x.fillStyle="#0f1519";x.fillRect(0,0,W,H);
x.save();x.translate(W/2-cx,H/2-cy);
var sTX=Math.max(0,Math.floor((cx-W/2)/T)-1),eTX=Math.min(CO,Math.floor((cx+W/2)/T)+1);
var sTY=Math.max(0,Math.floor((cy-H/2)/T)-1),eTY=Math.min(RO,Math.floor((cy+H/2)/T)+1);
for(var tx=sTX;tx<eTX;tx++){for(var ty=sTY;ty<eTY;ty++){
var t=tl[tx][ty];if(t===1){x.fillStyle="#2a3640";x.fillRect(tx*T,ty*T,T,T);x.strokeStyle="#1a232a";x.lineWidth=0.5;x.strokeRect(tx*T,ty*T,T,T);}
else if(t===2){x.fillStyle="#3a2a1a";x.fillRect(tx*T,ty*T,T,T);}}}
for(var i=0;i<en.length;i++){var e=en[i];x.fillStyle=e.al?"#4a2020":"#3a3030";x.fillRect(e.x-16,e.y-12,32,28);
x.fillStyle=e.al?"#5a2828":"#4a3838";x.beginPath();x.ellipse(e.x+(e.vx>0?8:-8),e.y-16,14,12,0,0,Math.PI*2);x.fill();
x.fillStyle="#ff4422";x.beginPath();x.ellipse(e.x+(e.vx>0?12:-12),e.y-18,4,4,0,0,Math.PI*2);x.fill();
x.beginPath();x.ellipse(e.x+(e.vx>0?6:-6),e.y-18,4,4,0,0,Math.PI*2);x.fill();}
// Church
if(px>95*T){var cx2=103*T,cy2=12*T;x.fillStyle="#3a2a1a";x.fillRect(cx2-T,cy2,T*5,T*5);
x.strokeStyle="#e8b15e";x.lineWidth=2;var cxm=cx2+T*2.5;x.beginPath();x.moveTo(cxm,cy2-10);x.lineTo(cxm,cy2-28);x.sroke();
x.beginPath();x.moveTo(cxm-7,cy2-20);x.lineTo(cxm+7,cy2-20);x.sTroke();
x.fillStyle="#1a1210";x.fillRect(cx2-T-4,cy2-T-2,T*5+8,T-4);x.fillStyle="#e8b15e";x.font="8px sans-serif";x.textAlign="center";x.fillText("MISFIT MINISRIES",cx2+T*2.5,cy2-T/2);}
// Player
x.fillStyle="#2c1a0e";x.beginPath();x.ellipse(px,py,14,16,0,0,Math.PI*2);x.fill();
x.restore();
// HUD
x.fillStyle="rgba(0,0,0,0.6)";x.fillRect(8,8,180,50);
x.fillStyle="#8496a0";x.font="10px sans-serif";x.textAlign="left";
x.fillText("ALLEY CAT | "+(tr.toUpperCase()),12,22);
x.fillText("Momentum: "+Math.floor(mo)+"% | Cornered: "+cor,12,38);
x.fillText("Names: "+(nm.length>0?nm.join(", "):"none"),12,54);
// Overlays
if(st==="title"){x.fillStyle="rgba(12,17,20,0.9)";x.fillRect(0,0,W,H);x.fillStyle="#e8b15e";x.font="bold 48px sans-serif";x.textAlign="center";x.fillText("ALLEY CAT",W/2,H/2-40);x.fillStyle="#8496a0";x.font="16px sans-serif";x.fillText("Eight Lives Wasted - One Soul Saved",W/2,H/2+5);x.fillStyle="#5a6570";x.font="12px sans-serif";x.fillText("Press SPACE or ENTER to begin",W/2,H/2+40);}
if(st==="complete"){x.fillStyle="rgba(12,17,20,0.85)";x.fillRect(0,0,W,H);x.fillStyle="#e8b15e";x.font="24px sans-serif";x.textAlign="center";x.fillText("LEVEL COMPLETE",W/2,H/2-20);x.fillStyle="#8496a0";x.font="13px sans-serif";x.fillText("81 books. 9 lives. 1 empty setting.",W/2,H/2+10);x.font="11px sans-serif";x.fillText("[Press SPACE for The Block]",W/2,H/2+35);}}

function l(t){dt=Math.min((t-lt)/1000,0.05);lt=t;if(st==="playing"||st==="dialogue")upd();drw();requestAnimationFrame(l);}
lt=performance.now();
gen();spE();

document.addEventListener("keydown",function(e){
ke[e.code]=true;
if((e.code==="Space"||e.code==="Enter")&&st==="title"){
document.getElementById("ti").className="hide";st="playing";startD();}
if(e.code==="Space"&&st==="dialogue")advD();
if((e.code==="Space"||e.code==="Enter")&&st==="complete"){
nm.push("Player");st="title";document.getElementById("ti").className="";
document.querySelector("#ti .m").textContent="THE B LOCK";
document.querySelector("#ti .s").textContent="The full story is yours";
}});
document.addEventListener("keyup",function(e){ke[e.cod]=false;});

requestAnimationFrame(l);
})();