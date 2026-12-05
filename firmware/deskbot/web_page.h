// The robot's own settings page (served at http://deskbot.local and in the setup access point).
// Plain HTML + JS, talks to /api/*. Secrets are write-only: the page never receives them back.
#pragma once
#include <pgmspace.h>

const char SETTINGS_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="tr"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>DeskBot</title>
<style>
:root{--bg:#05080b;--panel:#0c1218;--line:#1d2731;--ink:#e4f1ff;--sub:#8597a8;--acc:#9fd8ff;--warn:#ffb86b;--bad:#ff6b6b}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.45 system-ui,-apple-system,Segoe UI,sans-serif}
.wrap{max-width:640px;margin:auto;padding:20px 16px 120px}
header{display:flex;align-items:center;gap:14px;margin:6px 0 18px}
.face{width:74px;height:40px;border-radius:9px;background:#000;position:relative;box-shadow:0 0 0 1px var(--line)}
.face i{position:absolute;top:11px;width:12px;height:12px;border-radius:50%;background:var(--ink);box-shadow:0 0 8px var(--acc)}
.face i:first-child{left:17px}.face i:last-child{right:17px}
h1{font-size:24px;margin:0}header p{margin:2px 0 0;color:var(--sub);font-size:14px}
.lang{margin-left:auto;display:flex;border:1px solid var(--line);border-radius:10px;overflow:hidden}
.lang button{background:none;border:0;color:var(--sub);padding:8px 12px;font:inherit;cursor:pointer}
.lang button.on{background:var(--line);color:var(--ink)}
section{background:var(--panel);border:1px solid var(--line);border-radius:16px;padding:18px;margin:14px 0}
h2{font-size:17px;margin:0 0 4px}section>p{margin:0 0 10px;color:var(--sub);font-size:14px}
label{display:block;margin:14px 0 6px;color:var(--sub);font-size:14px}
input,select{width:100%;padding:11px 12px;border-radius:10px;border:1px solid var(--line);background:#060a0e;color:var(--ink);font:inherit}
input:focus,select:focus,button:focus-visible{outline:2px solid var(--acc);outline-offset:1px}
input[type=range]{padding:0;accent-color:var(--acc)}
input[type=color]{height:44px;padding:4px;width:64px}
.row{display:flex;gap:10px;align-items:center}.row>*{flex:1}
.sw{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:10px 0;border-top:1px solid var(--line)}
.sw:first-of-type{border-top:0}.sw span small{display:block;color:var(--sub);font-size:13px}
.sw input{width:auto;transform:scale(1.35);accent-color:var(--acc)}
.chips{display:flex;flex-wrap:wrap;gap:8px;margin-top:8px}
.chip{border:1px solid var(--line);background:#060a0e;color:var(--ink);border-radius:999px;padding:7px 12px;font:inherit;font-size:14px;cursor:pointer;display:flex;align-items:center;gap:7px}
.chip b{width:12px;height:12px;border-radius:50%;display:inline-block}
.chip.on{border-color:var(--acc)}
.btn{border:0;border-radius:12px;padding:12px 16px;font:inherit;font-weight:650;cursor:pointer;background:var(--line);color:var(--ink)}
.btn.main{background:var(--acc);color:#001522}.btn.small{padding:8px 12px;font-size:14px}
.ok{color:var(--acc)}.warn{color:var(--warn)}.bad{color:var(--bad)}
.note{font-size:13px;color:var(--sub);margin-top:6px}
.bar{position:fixed;left:0;right:0;bottom:0;background:rgba(5,8,11,.92);backdrop-filter:blur(8px);border-top:1px solid var(--line)}
.bar .wrap{padding:12px 16px;display:flex;gap:12px;align-items:center}
.bar .btn.main{flex:0 0 auto;min-width:150px}#msg{font-size:14px}
.emos{display:grid;grid-template-columns:repeat(auto-fill,minmax(96px,1fr));gap:6px;margin-top:10px}
.emos button{padding:8px 6px;font-size:13px}
@media (prefers-reduced-motion:no-preference){.face i{animation:bl 5s infinite}@keyframes bl{0%,95%,100%{transform:scaleY(1)}97%{transform:scaleY(.15)}}}
</style></head><body><div class="wrap">
<header><div class="face" aria-hidden="true"><i></i><i></i></div>
<div><h1 id="title">DeskBot</h1><p id="status">…</p></div>
<div class="lang" role="group" aria-label="Language"><button data-l="tr">TR</button><button data-l="en">EN</button></div></header>

<section><h2 data-t="robot">Robot</h2>
<label for="name" data-t="name">Adı</label><input id="name" maxlength="20" autocomplete="off">
<p class="note" data-t="nameHint">Seslenince bu adı dinler. Günlük konuşmada az geçen, en az iki heceli bir ad seç.</p>
<label for="voice" data-t="voice">Ses</label><select id="voice"></select>
<label for="volume"><span data-t="volume">Ses düzeyi</span> <b id="volumeV"></b></label><input id="volume" type="range" min="0" max="100">
<label for="brightness"><span data-t="brightness">Ekran parlaklığı</span> <b id="brightnessV"></b></label><input id="brightness" type="range" min="10" max="255">
<div class="sw"><span data-t="handsFree">Hep dinlesin<small>Adını söyleyince cevap verir. Kapalıyken sadece düğmeyle.</small></span><input type="checkbox" id="handsFree"></div>
<div class="sw"><span data-t="imu">Hareket tepkileri<small>Sallayınca başı döner, devrilince yardım ister.</small></span><input type="checkbox" id="imuReactions"></div>
</section>

<section><h2 data-t="claude">Claude API anahtarı</h2>
<p data-t="claudeHint">Anahtar sadece bu robotta saklanır ve sunucuya şifreli bağlantıyla gider; sunucu bu robotun konuşmalarını senin hesabınla yapar. Kaydettikten sonra bu sayfada bir daha gösterilmez.</p>
<input id="apiKey" type="password" autocomplete="off" spellcheck="false" placeholder="sk-ant-…">
<div class="row" style="margin-top:8px"><span id="apiKeyState" class="note"></span><label class="sw" style="justify-content:flex-end;border:0;margin:0;flex:0 0 auto"><span data-t="clearKey">Anahtarı sil</span><input type="checkbox" id="clearApiKey"></label></div>
<p class="note" data-t="keyWhere">Anahtarı console.anthropic.com → API Keys sayfasından alabilirsin. Harcama sınırı koymanı öneririz.</p>
</section>

<section><h2 data-t="face">Yüz</h2>
<p id="packState" class="note"></p>
<label data-t="color">Renk</label>
<div class="chips" id="colors"></div>
<div class="sw"><span data-t="grid">LCD ızgarası<small>Gerçek bir ekran gibi ince nokta deseni.</small></span><input type="checkbox" id="lcdGrid"></div>
<div class="sw"><span data-t="glow">Parıltı<small>Şekillerin etrafındaki yumuşak ışık.</small></span><input type="checkbox" id="glow"></div>
<div class="sw"><span data-t="tricks">Kendi kendine oyunlar<small>Boşta sağa sola bakar, zıplar, göz kısar.</small></span><input type="checkbox" id="idleTricks"></div>
<div class="sw"><span data-t="motion">Duygu hareketleri<small>Gülerken zıplar, korkunca titrer, başı dönünce sallanır.</small></span><input type="checkbox" id="motion"></div>
<label data-t="pack">Yüz paketi</label>
<div class="row"><a id="designerLink" class="btn small" href="/designer" data-t="openDesigner" style="text-align:center;text-decoration:none">Tasarımcıyı aç</a>
<label class="btn small" style="margin:0;text-align:center;color:var(--ink)"><span data-t="upload">Dosya yükle</span><input id="packFile" type="file" accept=".json,application/json" hidden></label></div>
<div class="row" style="margin-top:8px"><a class="btn small" href="/api/face" data-t="download" style="text-align:center;text-decoration:none">İndir</a><button class="btn small" id="packReset" data-t="reset">Varsayılana dön</button></div>
<label data-t="try">Robotta dene</label><div class="emos" id="emos"></div>
</section>

<section><h2 data-t="conn">Bağlantı</h2>
<p data-t="connHint">Değiştirirsen robot yeniden başlar.</p>
<label for="ssid">Wi-Fi</label><div class="row"><input id="ssid" list="nets" autocomplete="off"><button class="btn small" id="scan" style="flex:0 0 auto" data-t="scan">Ağları tara</button></div><datalist id="nets"></datalist>
<label for="pass" data-t="wifiPass">Wi-Fi şifresi</label><input id="pass" type="password" autocomplete="off">
<label for="host" data-t="host">Sunucu adresi</label><input id="host" autocomplete="off" spellcheck="false">
<p class="note" data-t="hostHint">Boş bırakırsan aynı ağdaki server.py otomatik bulunur. 443 = şifreli (bulut sunucusu).</p>
<label for="port">Port</label><input id="port" inputmode="numeric">
<label for="token" data-t="token">Sunucu erişim anahtarı (DESKBOT_TOKEN)</label><input id="token" type="password" autocomplete="off">
<p id="tokenState" class="note"></p>
</section>

<section><h2 data-t="sec">Bu sayfanın şifresi</h2>
<p data-t="secHint">Aynı ağdaki herkes bu sayfayı açabilir. Şifre koyarsan kullanıcı adı "deskbot" olur. Unutursan: açılışta düğmeye 3 saniye bas (Wi-Fi ve şifre sıfırlanır).</p>
<input id="adminPass" type="password" autocomplete="new-password">
<div class="row" style="margin-top:8px"><span id="adminState" class="note"></span><label class="sw" style="justify-content:flex-end;border:0;margin:0;flex:0 0 auto"><span data-t="clearPass">Şifreyi kaldır</span><input type="checkbox" id="clearAdminPass"></label></div>
<button class="btn small" id="restart" style="margin-top:14px" data-t="restart">Yeniden başlat</button>
</section>
</div>
<div class="bar"><div class="wrap"><button class="btn main" id="save" data-t="save">Kaydet</button><span id="msg" role="status"></span></div></div>
<script>
const T={tr:{},en:{robot:"Robot",name:"Name",nameHint:"It listens for this name. Pick a word of two or more syllables that rarely comes up in conversation.",voice:"Voice",volume:"Volume",brightness:"Screen brightness",handsFree:"Always listening<small>Answers when you say its name. Off: only with the button.</small>",imu:"Motion reactions<small>Gets dizzy when shaken, asks for help when knocked over.</small>",claude:"Claude API key",claudeHint:"The key is stored only on this robot and travels to the server over an encrypted connection; the server talks to Claude for this robot with your account. After saving it is never shown on this page again.",clearKey:"Delete key",keyWhere:"Get a key at console.anthropic.com → API Keys. Setting a spend limit there is a good idea.",face:"Face",color:"Colour",grid:"LCD grid<small>Fine dot pattern, like a real screen.</small>",glow:"Glow<small>Soft light around every shape.</small>",tricks:"Idle tricks<small>Glances around, hops and squints when nothing happens.</small>",motion:"Emotion motion<small>Bounces when laughing, trembles when scared, sways when dizzy.</small>",pack:"Face pack",openDesigner:"Open designer",upload:"Upload file",download:"Download",reset:"Back to default",try:"Try on the robot",conn:"Connection",connHint:"Changing these restarts the robot.",scan:"Scan",wifiPass:"Wi-Fi password",host:"Server address",hostHint:"Leave empty to find server.py on this network automatically. 443 = encrypted (cloud server).",token:"Server access key (DESKBOT_TOKEN)",sec:"Password for this page",secHint:"Anyone on this network can open this page. With a password the user name is \"deskbot\". Forgot it: hold the button for 3 seconds at power-on (resets Wi-Fi and the password).",clearPass:"Remove password",restart:"Restart",save:"Save"}};
const S={tr:{saved:"Kaydedildi.",restarting:"Kaydedildi, robot yeniden başlıyor…",err:"Kaydedilemedi: ",keySet:"✓ Kayıtlı bir anahtar var. Değiştirmek için yenisini yaz.",keyNone:"Anahtar yok: sunucunun kendi anahtarı kullanılır (varsa).",tokSet:"✓ Kayıtlı. Değiştirmek için yaz.",tokNone:"Yok.",admSet:"✓ Şifre var.",admNone:"Şifre yok.",pack:"Paket: ",builtin:"Yerleşik yüzler",packOk:"Yüz paketi yüklendi: ",online:"sunucuya bağlı",offline:"sunucu yok",def:"Varsayılan",setup:"İlk kurulum"},
en:{saved:"Saved.",restarting:"Saved, the robot is restarting…",err:"Could not save: ",keySet:"✓ A key is saved. Type a new one to replace it.",keyNone:"No key: the server's own key is used (if it has one).",tokSet:"✓ Saved. Type to change.",tokNone:"None.",admSet:"✓ Password set.",admNone:"No password.",pack:"Pack: ",builtin:"Built-in faces",packOk:"Face pack loaded: ",online:"connected to server",offline:"no server",def:"Default",setup:"First setup"}};
const VOICES={tr:[["","Emel (varsayılan)"],["tr-TR-AhmetNeural","Ahmet"]],en:[["","Aria (default)"],["en-US-GuyNeural","Guy"],["en-US-JennyNeural","Jenny"],["en-GB-SoniaNeural","Sonia (UK)"],["en-GB-RyanNeural","Ryan (UK)"]]};
const COLORS=[["","#e4f1ff","def"],["#E4F1FF","#e4f1ff","Ice"],["#FFB347","#ffb347","Amber"],["#7CFF9B","#7cff9b","Phosphor"],["#7FE7FF","#7fe7ff","Cyan"],["#FF8FC7","#ff8fc7","Pink"],["#C9A7FF","#c9a7ff","Lilac"]];
const EMO=["neutral","happy","laugh","sad","angry","surprised","love","sleepy","thinking","listening","confused","wink","scared","excited","dizzy","smug","shy","crying","bored","dead"];
const $=id=>document.getElementById(id);let st={},lang="tr",color="";
document.querySelectorAll("[data-t]").forEach(e=>T.tr[e.dataset.t]=e.innerHTML);
function tr(){document.documentElement.lang=lang;document.querySelectorAll("[data-t]").forEach(e=>e.innerHTML=T[lang][e.dataset.t]||T.tr[e.dataset.t]);
document.querySelectorAll(".lang button").forEach(b=>b.classList.toggle("on",b.dataset.l==lang));
const v=$("voice"),cur=v.value||st.voice||"";v.innerHTML="";VOICES[lang].forEach(([id,n])=>v.add(new Option(n,id)));v.value=VOICES[lang].some(x=>x[0]==cur)?cur:"";
paint()}
function paint(){const s=S[lang];$("apiKeyState").textContent=st.apiKeySet?s.keySet:s.keyNone;$("tokenState").textContent=st.tokenSet?s.tokSet:s.tokNone;$("adminState").textContent=st.adminPassSet?s.admSet:s.admNone;
$("packState").textContent=s.pack+(st.facePack||s.builtin);$("status").textContent=st.apMode?s.setup+" · "+st.ip:st.ip+" · "+(st.server?s.online:s.offline)+" · v"+st.fw;
$("colors").innerHTML="";COLORS.forEach(([v,sw,n])=>{const b=document.createElement("button");b.className="chip"+(v.toUpperCase()==color.toUpperCase()?" on":"");b.innerHTML="<b style='background:"+sw+"'></b>"+(S[lang][n]||n);b.onclick=()=>{color=v;paint()};$("colors").append(b)});
const c=document.createElement("input");c.type="color";c.value=color||"#e4f1ff";c.setAttribute("aria-label","colour");c.oninput=()=>{color=c.value.toUpperCase()};$("colors").append(c)}
function rng(id){$(id+"V").textContent=$(id).value}
async function api(p,o){const r=await fetch(p,o);const j=r.status==204?{}:await r.json().catch(()=>({}));if(!r.ok)throw new Error(j.error||r.status);return j}
async function load(){st=await api("/api/settings");lang=st.lang||"tr";color=st.faceColor||"";
["name","volume","brightness","ssid","host","port"].forEach(k=>$(k).value=st[k]??"");["handsFree","imuReactions","lcdGrid","glow","idleTricks","motion"].forEach(k=>$(k).checked=!!st[k]);
$("title").textContent=st.name||"DeskBot";rng("volume");rng("brightness");if(!st.designer)$("designerLink").href="https://sefasaid.github.io/Deskbot/designer/";tr();if(st.apMode)scan()}
async function scan(){try{const j=await api("/api/scan");$("nets").innerHTML="";j.networks.forEach(n=>$("nets").append(new Option(n.ssid)))}catch(e){}}
async function save(){const b={name:$("name").value,lang,voice:$("voice").value,volume:+$("volume").value,brightness:+$("brightness").value,faceColor:color,ssid:$("ssid").value,host:$("host").value,port:+$("port").value||0,apiKey:$("apiKey").value,token:$("token").value,pass:$("pass").value,adminPass:$("adminPass").value,clearApiKey:$("clearApiKey").checked,clearAdminPass:$("clearAdminPass").checked};
["handsFree","imuReactions","lcdGrid","glow","idleTricks","motion"].forEach(k=>b[k]=$(k).checked);
$("msg").className="";$("msg").textContent="…";try{const j=await api("/api/settings",{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(b)});
["apiKey","token","pass","adminPass"].forEach(k=>$(k).value="");["clearApiKey","clearAdminPass"].forEach(k=>$(k).checked=false);
$("msg").className="ok";$("msg").textContent=j.restart?S[lang].restarting:S[lang].saved;if(!j.restart)load()}catch(e){$("msg").className="bad";$("msg").textContent=S[lang].err+e.message}}
document.querySelectorAll(".lang button").forEach(b=>b.onclick=()=>{lang=b.dataset.l;tr()});
["volume","brightness"].forEach(id=>$(id).oninput=()=>rng(id));
$("save").onclick=save;$("scan").onclick=scan;
$("restart").onclick=()=>api("/api/restart",{method:"POST"}).then(()=>{$("msg").textContent="…"});
$("packFile").onchange=async e=>{const f=e.target.files[0];if(!f)return;try{const j=await api("/api/face",{method:"POST",headers:{"Content-Type":"application/json"},body:await f.text()});$("msg").className="ok";$("msg").textContent=S[lang].packOk+j.name;load()}catch(x){$("msg").className="bad";$("msg").textContent=S[lang].err+x.message}e.target.value=""};
$("packReset").onclick=()=>api("/api/face/reset",{method:"POST"}).then(load);
EMO.forEach(id=>{const b=document.createElement("button");b.className="btn small";b.textContent=id;b.onclick=()=>api("/api/preview?emotion="+id,{method:"POST"});$("emos").append(b)});
load().catch(e=>{$("status").textContent=e.message});
</script></body></html>)HTML";
