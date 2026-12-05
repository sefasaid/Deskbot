// DeskBot face renderer for the 3D builder: a copy of the one in docs/designer/index.html
// (itself a port of firmware/deskbot/face_render.cpp). Keep them in step.
"use strict";
// ---------------------------------------------------------------- built-in expressions (firmware anim.cpp)
const IDS=["neutral","happy","laugh","sad","angry","surprised","love","sleepy","thinking","listening","confused","wink","scared","excited","dizzy","smug","shy","crying","bored","dead"];
const KINDS=["normal","heart","chevron","closedArc","closedLine","caret","star","spiral","cross"];
const LCD=0xE4F1FF;
const eye=(w,h,kind="normal",dy=0,brow=0,browAngle=0)=>({w,h,kind,dy,brow,browAngle});
function builtin(id){
  const dot=eye(30,30);
  const p={eyes:[dot,{...dot}],mouth:{w:62,curve:0,open:0,round:0,x:0,tilt:0,wave:0},blush:0,sweat:0,tears:0};
  const m=p.mouth,both=e=>{p.eyes=[e,{...e}]};
  switch(id){
    case"happy":m.w=56;m.curve=1;break;
    case"laugh":both(eye(34,20,"caret",2));m.w=92;m.curve=.15;m.open=.9;break;
    case"sad":both(eye(24,24,"normal",6,1,-18));m.w=40;m.curve=-.9;p.sweat=1;break;
    case"angry":both(eye(28,28,"normal",4,1,20));m.w=84;m.open=.35;break;
    case"surprised":both(eye(34,34,"normal",-3));m.w=24;m.round=1;m.open=.75;break;
    case"love":both(eye(40,40,"heart"));m.w=50;m.curve=1;break;
    case"sleepy":both(eye(40,8,"normal",6));m.w=30;m.curve=.7;break;
    case"thinking":p.eyes[1]=eye(34,16,"closedArc",2);m.w=32;m.x=22;break;
    case"listening":both(eye(34,34,"normal",-2));m.w=0;break;
    case"confused":p.eyes=[eye(30,30,"normal",-3),eye(22,22,"normal",4,1,-10)];m.w=60;m.tilt=.6;m.x=-4;p.sweat=.8;break;
    case"wink":p.eyes[1]=eye(34,20,"caret",2);m.w=54;m.curve=1;break;
    case"scared":both(eye(18,18,"normal",-4,.8,-14));m.w=36;m.curve=-.4;m.open=.8;p.sweat=1;break;
    case"excited":both(eye(42,42,"star",-2));m.w=80;m.curve=.2;m.open=.75;break;
    case"dizzy":both(eye(36,36,"spiral"));m.w=58;m.wave=1;break;
    case"smug":both(eye(36,12,"normal",2));m.w=50;m.tilt=.8;m.curve=.45;m.x=8;break;
    case"shy":both(eye(26,26,"normal",6));m.w=30;m.wave=.6;p.blush=1;break;
    case"crying":both(eye(34,30,"chevron",2));m.w=46;m.curve=-.4;m.open=.45;p.tears=1;break;
    case"bored":both(eye(32,13,"normal",6));m.w=34;m.x=18;break;
    case"dead":both(eye(30,30,"cross"));m.w=44;break;
  }
  return p;
}
const clone=o=>JSON.parse(JSON.stringify(o));
const same=(a,b)=>JSON.stringify(a)===JSON.stringify(b);

// ---------------------------------------------------------------- renderer (port of firmware face_render.cpp)
const W=320,H=172,EYE_Y=68,EYE_DX=70,MOUTH_Y=116;
let X;   // current 2D context
const rgb=(c,k)=>`rgb(${((c>>16)&255)*k|0},${((c>>8)&255)*k|0},${(c&255)*k|0})`;
function circle(x,y,r,c){X.fillStyle=c;X.beginPath();X.arc(x,y,Math.max(r,0),0,6.2832);X.fill()}
function tri(a,b,d,e,f,g,c){X.fillStyle=c;X.beginPath();X.moveTo(a,b);X.lineTo(d,e);X.lineTo(f,g);X.fill()}
function wline(x0,y0,x1,y1,w,c){X.strokeStyle=c;X.lineWidth=Math.max(w,.1);X.lineCap="round";X.beginPath();X.moveTo(x0,y0);X.lineTo(x1,y1);X.stroke()}
function rrect(x,y,w,h,r,c){if(w<=0||h<=0)return;X.fillStyle=c;X.beginPath();X.roundRect(x,y,w,h,Math.max(0,Math.min(r,w/2,h/2)));X.fill()}
function heart(cx,cy,size,c){const r=size*.29;circle(cx-r*.95,cy-size*.12,r,c);circle(cx+r*.95,cy-size*.12,r,c);tri(cx-size*.54,cy-size*.02,cx+size*.54,cy-size*.02,cx,cy+size*.48,c)}
function eyeShape(e,cx,cy,left,k,g,c,t){
  cy+=e.dy*k;const w=e.w*k,h=e.h*k,th=7*k+2*g;
  switch(e.kind){
    case"heart":return heart(cx,cy,w*(1+.06*Math.sin(t*.012))+2*g,c);
    case"caret":{const hw=w*.45,hh=h*.45;wline(cx-hw,cy+hh,cx,cy-hh,th,c);wline(cx,cy-hh,cx+hw,cy+hh,th,c);return}
    case"chevron":{const d=left?1:-1,hw=w*.36,hh=h*.42;wline(cx-d*hw,cy-hh,cx+d*hw,cy,th,c);wline(cx+d*hw,cy,cx-d*hw,cy+hh,th,c);return}
    case"closedArc":{const hw=w*.45,hh=h*.5;let px=0,py=0;for(let i=0;i<=10;i++){const u=-1+i/5,x=cx+u*hw,y=cy+hh*(1-u*u)-hh*.5;if(i)wline(px,py,x,y,th,c);px=x;py=y}return}
    case"closedLine":return wline(cx-w*.45,cy,cx+w*.45,cy,th,c);
    case"star":{const ro=(w/2)*(1+.08*Math.sin(t*.015))+g*1.4,ri=ro*.45,rot=-1.5708+Math.sin(t*.004)*.15;
      for(let i=0;i<5;i++){const a0=rot+i*1.2566,a1=a0+.6283,a2=a0-.6283;tri(cx+Math.cos(a0)*ro,cy+Math.sin(a0)*ro,cx+Math.cos(a1)*ri,cy+Math.sin(a1)*ri,cx+Math.cos(a2)*ri,cy+Math.sin(a2)*ri,c)}
      circle(cx,cy,ri+1,c);return}
    case"spiral":{const rot=t*.009*(left?1:-1);let px=cx,py=cy;for(let i=1;i<=40;i++){const u=i/40,a=rot+u*13.8,r=(.12+.88*u)*w*.55,x=cx+Math.cos(a)*r,y=cy+Math.sin(a)*r;wline(px,py,x,y,3.2*k+g,c);px=x;py=y}return}
    case"cross":{const hw=w*.38;wline(cx-hw,cy-hw,cx+hw,cy+hw,th,c);wline(cx-hw,cy+hw,cx+hw,cy-hw,th,c);return}
  }
  const ww=w+2*g,hh=h+2*g;rrect(cx-ww/2,cy-hh/2,ww,hh,Math.min(ww,hh)/2,c);
}
function brow(e,cx,cy,left,k,g,c){
  if(e.brow<.05)return;
  const len=40*k*e.brow,y=cy+e.dy*k-e.h*k/2-13*k,dy=Math.tan(e.browAngle*Math.PI/180)*len/2,inner=left?1:-1;
  wline(cx-inner*len/2,y-dy,cx+inner*len/2,y+dy,6*k+2*g,c);
}
function mouthShape(f,cx,cy,k,g,c){
  const p=f.p,m=p.mouth;cx+=m.x*k;
  if(f.emo==="listening"&&f.talk<.05){
    for(let i=0;i<5;i++){const ph=f.t*.02+i*1.7,lvl=.2+f.mic*(.6+.4*Math.sin(ph))*(1-Math.abs(i-2)*.18),bh=(8+lvl*30)*k+2*g,bw=8*k+2*g;rrect(cx+(i-2)*15*k-bw/2,cy-bh/2,bw,bh,bw/2,c)}
    return;
  }
  if(m.w<2)return;
  const hw=m.w*k/2;
  if(m.round>.5){const w=m.w*k+2*g,h=(16+m.open*26)*k+2*g;return rrect(cx-w/2,cy-h/2+4*k,w,h,w/2,c)}
  if(Math.abs(m.curve)<.08&&Math.abs(m.tilt)<.08&&m.wave<.05){const w=m.w*k+2*g,h=12*k+m.open*28*k+2*g;return rrect(cx-w/2,cy-h/2,w,h,Math.min(h/2,12*k+g),c)}
  const N=20,xs=[],top=[],bot=[],curve=m.curve*13*k,open=m.open*32*k,o=Math.min(1,open/(14*k)),half=4.5*k+g;
  for(let i=0;i<=N;i++){const u=-1+2*i/N;xs.push(cx+u*hw);
    const line=cy-curve*u*u+curve*.5-m.tilt*9*k*u+m.wave*4.5*k*Math.sin(u*9.42+f.t*.012);
    const flat=cy-curve*.12*u*u-m.tilt*5*k*u,mid=line+(flat-line)*o,depth=open*Math.sqrt(Math.max(0,1-Math.pow(Math.abs(u),2.4)));
    if(m.curve>=0){top.push(mid-half);bot.push(mid+half+depth)}else{top.push(mid-half-depth);bot.push(mid+half)}}
  X.fillStyle=c;X.beginPath();X.moveTo(xs[0],top[0]);for(let i=1;i<=N;i++)X.lineTo(xs[i],top[i]);for(let i=N;i>=0;i--)X.lineTo(xs[i],bot[i]);X.closePath();X.fill();
  circle(xs[0],(top[0]+bot[0])/2,half,c);circle(xs[N],(top[N]+bot[N])/2,half,c);
}
function blushLines(cx,cy,k,a,g,c){if(a<.05)return;for(let i=-1;i<=1;i++){const x=cx+i*9*k;wline(x-3*k,cy+5*k,x+3*k,cy-5*k,(3.5*k+2*g)*a,c)}}
function tears(cx,cy,k,a,t,g,c){if(a<.05)return;for(let i=0;i<2;i++){const ph=(t/900+i*.5)%1,y=cy+ph*46*k,r=(3.5+1.5*(1-ph))*k*a+g;circle(cx,y,r,c);tri(cx-r*.9,y-r*.3,cx+r*.9,y-r*.3,cx,y-r*2.4,c)}}
function sweatDrop(x,y,k,a,g,c){if(a<.05)return;const r=6.5*k*a+g;circle(x,y,r,c);tri(x-r*.95,y-r*.3,x+r*.95,y-r*.3,x,y-r*2.6,c)}
function extras(f,ox,oy,c){
  const t=f.t;
  if(f.emo==="thinking")for(let i=0;i<3;i++){const a=.5+.5*Math.sin(t*.006-i*1.1);circle(262+i*14+ox*.3,30+oy*.3,3.5,rgb(c,.25+.75*a))}
  if(f.emo==="sleepy"){X.font="bold 18px ui-rounded,system-ui";X.textAlign="center";X.textBaseline="middle";for(let i=0;i<3;i++){const ph=(t/2600+i/3)%1;X.fillStyle=rgb(c,1-ph);X.fillText("z",250+ph*28+i*4,52-ph*34)}}
  if(f.emo==="confused"){X.font="bold 26px ui-rounded,system-ui";X.textAlign="center";X.textBaseline="middle";X.fillStyle=rgb(c,.8);X.fillText("?",266+Math.sin(t*.005)*3,32+oy*.3)}
}
function lcdGrid(ctx){
  const img=ctx.getImageData(0,0,W,H),d=img.data;
  for(let y=0;y<H;y++)for(let x=0;x<W;x++){if(y%3!==2&&x%3!==2)continue;const i=(y*W+x)*4;d[i]=d[i]*.75;d[i+1]=d[i+1]*.75;d[i+2]=d[i+2]*.75}
  ctx.putImageData(img,0,0);
}
function drawFace(ctx,f,opt){
  X=ctx;X.fillStyle="#000";X.fillRect(0,0,W,H);
  const p=f.p,ox=f.lookX+f.jx,oy=f.lookY+f.breath+f.jy,k=f.pop,ex=EYE_DX*k,cx=W/2+ox,ey=EYE_Y+oy,my=MOUTH_Y+oy*.6+(k-1)*20,col=f.color;
  const grow=[7,4.5,2,0],gain=[.05,.09,.17,1];
  for(let pass=opt.glow?0:3;pass<4;pass++){
    const g=grow[pass],c=rgb(col,gain[pass]);
    for(let i=0;i<2;i++){const x=cx+(i?ex:-ex);eyeShape(p.eyes[i],x,ey,i===0,k,g,c,f.t);brow(p.eyes[i],x,ey,i===0,k,g,c)}
    mouthShape(f,cx-ox*.5,my,k,g,c);
    sweatDrop(cx-ex-28*k,ey+10,k,p.sweat,g,c);
    blushLines(cx-ex-22*k,ey+34*k,k,p.blush,g,c);blushLines(cx+ex+22*k,ey+34*k,k,p.blush,g,c);
    tears(cx-ex,ey+14*k,k,p.tears,f.t,g,c);tears(cx+ex,ey+14*k,k,p.tears,f.t+430,g,c);
  }
  extras(f,ox,oy,col);
  if(opt.grid)lcdGrid(ctx);
}

