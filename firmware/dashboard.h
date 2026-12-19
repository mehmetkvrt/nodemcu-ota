#pragma once
static const char dashboard[] PROGMEM = R"PAGE(<!doctype html>
<html lang="tr"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Kurt Ev</title>
<meta name="apple-mobile-web-app-title" content="Kurt Ev">
<link rel="apple-touch-icon" sizes="180x180" href="/apple-touch-icon.png">
<link rel="icon" type="image/png" sizes="180x180" href="/apple-touch-icon.png">
<style>
:root{color-scheme:dark;--bg:#101c22;--card:#192b33;--ink:#f0f6f5;--muted:#abc1c8;--a:#78e4c8;--b:#ffc98c;--line:#ffffff19}
.light{color-scheme:light;--bg:#edf3ef;--card:#fff;--ink:#182c32;--muted:#526971;--a:#006f60;--b:#995214;--line:#16323420}
*{box-sizing:border-box}body{background:var(--bg);color:var(--ink);font:16px/1.5 system-ui;margin:auto;padding:24px 14px 60px;max-width:940px;font-variant-numeric:tabular-nums}
header,nav,.row{display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:8px}main{display:grid;grid-template-columns:1fr 1fr;gap:12px}
article,section,details{background:var(--card);padding:clamp(14px,3vw,24px);border-radius:20px;margin-top:14px;border:1px solid var(--line)}
h1,h2,p{margin:0 0 10px}h1{font-size:30px;letter-spacing:-1px}h2,summary{font-size:18px;font-weight:650}
small,label,p,pre{color:var(--muted)}pre{font:inherit;white-space:pre-wrap;overflow-wrap:anywhere}
strong{display:block;font-size:clamp(26px,6vw,56px);letter-spacing:-1px;font-weight:600;color:var(--a)}article+article strong{color:var(--b)}
meter,canvas,progress{width:100%}canvas{height:190px;display:block}
button,select,input,a{border-radius:10px;color:var(--ink);background:var(--bg);padding:10px;border:1px solid var(--line);font:inherit;text-decoration:none;max-width:100%}
button,a,summary{cursor:pointer}button:hover,a:hover{border-color:var(--a)}label{display:inline-block;margin:8px}input[type=number]{width:82px}
#status{color:var(--a)}#alert{color:var(--b)}[hidden]{display:none!important}
@media(prefers-reduced-motion:no-preference){strong{animation:enter .6s} @keyframes enter{from{opacity:0;transform:translateY(6px)}}}
</style>
<header><div><small id="device">NODEMCU</small><h1>Oda takibi</h1></div><div><small id="clock"></small> <button id="theme">Tema</button></div></header>
<div class="row"><span id="status" role="status">Bağlanıyor…</span><span id="alert"></span></div>
<main>
<article><small>Sıcaklık</small><strong id="temp">—</strong><meter id="tm" min="-10" max="45"></meter><small id="ts"></small></article>
<article><small>Bağıl nem</small><strong id="hum">—</strong><meter id="hm" max="100"></meter><small id="hs"></small></article>
</main>
<section><h2 id="score">Ortam özeti</h2><p id="dew"></p><p id="weather"></p><small id="source" hidden>Dış hava tahmini · <a href="https://open-meteo.com/" target="_blank" rel="noreferrer">Open-Meteo</a></small></section>
<section id="plot"><nav><h2>Son 24 saat</h2><select id="metric"><option value="1">Sıcaklık °C</option><option value="2">Nem %</option><option value="3">Wi-Fi dBm</option><option value="4">Boş RAM · bayt</option></select></nav>
<canvas id="chart"></canvas><nav><small id="coverage"></small><div><button id="csv">CSV</button> <button id="json">JSON</button></div></nav></section>
<section id="analysis"><h2>Odanın eğilimi</h2><pre id="trend"></pre><p id="ac"></p><button id="start">Soğutma ölçümünü başlat</button>
<details><summary>Saatlik oda profili</summary><pre id="profile"></pre></details></section>
<details open id="system"><summary>Sistem ve bağlantı</summary><pre id="health"></pre><pre id="network"></pre>
<details><summary>Olaylar ve güncellemeler</summary><pre id="events"></pre></details></details>
<details><summary>Görünüm ve kalibrasyon</summary><p>Bu tarayıcıdaki ölçüm ve tahminlere uygulanır. Değerler kaydedilir.</p>
<label>°C düzeltme <input type="number" min="-10" max="10" step=".1" id="dt"></label>
<label>Nem düzeltme <input type="number" min="-20" max="20" step=".1" id="dh"></label>
<div id="prefs"></div></details>
<details><summary>Yönetim</summary><p>Yönetim işlemleri kartın kullanıcı adı ve parolasını ister. HTTP üzerinden yalnız güvenilir ağda kullanın.</p>
<nav id="local"><a id="homeLink">Kart panelini aç</a><a id="otaLink">Web OTA</a></nav>
<div id="board" hidden><nav><button id="check">Kontrol et ve güncelle</button><button id="restart">Yeniden başlat</button><a href="/update">Web OTA</a></nav>
<p>İmzalı yazılım yükleme</p><input id="binary" type="file" accept=".bin"><button id="upload">Yükle</button><progress id="progress" max="100" value="0"></progress><span id="message"></span></div></details>
<script>
const $=id=>document.getElementById(id), set=(id,x)=>$(id).textContent=x, now=()=>Date.now()/1000,
fmt=x=>Number(x).toLocaleString('tr-TR',{maximumFractionDigits:1,minimumFractionDigits:1}),
time=x=>new Date(x*1000).toLocaleTimeString('tr-TR',{hour:'2-digit',minute:'2-digit'}),
avg=a=>a.reduce((x,y)=>x+y,0)/a.length, clamp=(x,l,h)=>Math.max(l,Math.min(h,x));
let data={},raw=[],rows=[],live=null,last=0,log=[],profile=[],ac=JSON.parse(localStorage.ac||'null');
const temp=x=>x+Number($('dt').value),hum=x=>clamp(x+Number($('dh').value),0,100);
function dew(t,h){
 if(h<=0)return null;
 const a=Math.log(h/100)+17.62*t/(243.12+t);
 return 243.12*a/(17.62-a)
}
function clock(){
 set('clock',new Date().toLocaleString('tr-TR'));
 document.documentElement.classList.toggle('light',localStorage.theme?localStorage.theme==='light':new Date().getHours()>=7&&new Date().getHours()<19)
}
$('theme').onclick=()=>{localStorage.theme=document.documentElement.classList.contains('light')?'dark':'light';clock();draw()};
clock();setInterval(clock,1000);
for(const id of ['dt','dh']){
 $(id).value=localStorage[id]||0;
 $(id).onchange=()=>{if(!$(id).checkValidity())$(id).value=0;localStorage[id]=$(id).value;render()}
}
for(const [id,title] of [['plot','Grafikler'],['analysis','Analiz'],['system','Sistem']]){
 const label=document.createElement('label'),input=document.createElement('input');
 input.type='checkbox';input.checked=localStorage[id]!=='off';
 input.onchange=()=>{localStorage[id]=input.checked?'on':'off';$(id).hidden=!input.checked;draw()};
 $(id).hidden=!input.checked;label.append(input,title);$('prefs').append(label)
}
function draw(){
 const c=$('chart'),w=c.clientWidth;if(!w)return;
 c.width=w*2;c.height=380;const ctx=c.getContext('2d');ctx.scale(2,2);
 const style=getComputedStyle(document.documentElement),k=+$('metric').value;
 ctx.fillStyle=style.getPropertyValue('--muted');ctx.font='12px system-ui';
 const a=rows.filter(r=>r[k]!=null);
 if(!a.length){ctx.fillText('İlk kayıt bekleniyor',10,90);return}
 const values=a.map(r=>r[k]),lo=Math.min(...values)-.5,hi=Math.max(...values)+.5,end=now(),span=86400;
 ctx.strokeStyle=style.getPropertyValue('--line');
 for(let i=0;i<4;i++){let y=16+i*46;ctx.fillText(fmt(hi-(hi-lo)*i/3),0,y+4);ctx.beginPath();ctx.moveTo(55,y);ctx.lineTo(w,y);ctx.stroke()}
 for(let i=0;i<4;i++)ctx.fillText(time(end-span+i*span/3),52+(w-96)*i/3,183);
 ctx.fillStyle=ctx.strokeStyle=style.getPropertyValue(k===2?'--b':'--a');ctx.lineWidth=2;
 let prev=0;ctx.beginPath();
 for(const r of a){const x=w-6-(end-r[0])*(w-61)/span,y=16+(hi-r[k])*138/(hi-lo);
 if(r[0]-prev>(data.pc?110:350))ctx.moveTo(x,y);else ctx.lineTo(x,y);ctx.fillRect(x-1.5,y-1.5,3,3);prev=r[0]}
 ctx.stroke()
}
$('metric').onchange=draw;window.onresize=draw;
function stats(id,a){
 set(id,a.length?'Bugün · '+fmt(Math.min(...a))+' – '+fmt(Math.max(...a))+' · Ort. '+fmt(avg(a)):'Bugün kayıt yok')
}
function render(){
 rows=raw.map(([s,t,h,r,m])=>[s,t==null?null:temp(t),h==null?null:hum(h),r,m]);
 let good=rows.filter(r=>r[1]!=null),today=good.filter(r=>r[0]>=new Date().setHours(0,0,0,0)/1000);
 stats('ts',today.map(r=>r[1]));stats('hs',today.map(r=>r[2]));
 set('coverage',good.length+' geçerli kayıt · '+(data.pc?'PC arşivi':'RAM'));draw();
 set('events',log.map(([s,x])=>new Date(s*1000).toLocaleString('tr-TR')+' · '+x).join('\n')||'Henüz olay yok');
 set('profile',profile.map(([hour,t,h])=>hour+':00   '+fmt(temp(t))+' °C   %'+fmt(hum(h))).join('\n')||'Veri bekleniyor');
 const d=live,ok=d?.state==='ok';
 set('status',!d?'Karta ulaşılamıyor':ok?'Son okuma · '+time(data.seen||now()):'Sensör verisi yok');
 set('device',d?'NODEMCU   /   V'+d.version+'   /   '+d.ip:'NODEMCU');
 set('health',d?d.ssid+' · '+d.rssi+' dBm · '+d.cpu+' MHz\nBoş RAM '+Math.floor(d.heap/1024)+' KiB · Flash '+d.flash/1048576+' MiB · OTA alanı '+Math.floor(d.space/1024)+' KiB\nÇalışma '+Math.floor(d.seconds/86400)+' gün '+Math.floor(d.seconds/3600)%24+' sa '+Math.floor(d.seconds/60)%60+' dk · OTA '+d.ota+(d.reset?'\nAçılış '+d.reset+' · Wi-Fi kopması '+d.drops+' · Sensör hatası '+d.faults:''):'—');
 set('network',data.pc?'PC → GitHub '+(data.internet==null?'bekliyor':data.internet?'erişilebilir':'erişilemiyor')+'\n'+Object.entries(data.devices).map(([ip,v])=>ip+' · '+(v?'yanıt verdi':'yanıt yok')).join('\n')+(data.error?'\nServis uyarısı · '+data.error:''):'');
 $('start').disabled=!ok;$('source').hidden=true;
 if(!ok){for(const id of ['temp','hum','score','dew','trend','alert','weather','ac'])set(id,'—');$('tm').value=$('hm').value=0;return}
 const t=temp(d.t),h=hum(d.h),dp=dew(t,h);
 set('temp',fmt(t)+' °C');set('hum','%'+fmt(h));$('tm').value=t;$('hm').value=h;
 set('score','Konfor '+Math.round(clamp(100-Math.abs(t-22)*5-Math.abs(h-50),0,100))+'/100 · '+(h>65?'Nemli':h<35?'Kuru':'Orta nem'));
 set('dew','Çiy noktası '+(dp===null?'belirsiz':fmt(dp)+' °C')+' · '+(h>70?'Yüksek nem sürerse küf riski artabilir.':'Yüzey sıcaklığı bilinmiyor.')+'\n Uyku aralığı (18–22 °C, %40–60) '+(t>=18&&t<=22&&h>=40&&h<=60?'içinde':'dışında'));
 let out=data.weather;
 if(out&&now()-out[2]<4000){
 $('source').hidden=false;set('weather','Dışarıda '+fmt(out[0])+' °C · %'+out[1]+' · İçerisi '+fmt(Math.abs(t-out[0]))+' °C daha '+(t>=out[0]?'sıcak':'soğuk')+'. '+(h>60&&dew(...out)<dp?'Kısa havalandırma nemi azaltabilir.':''))
 }else set('weather',data.pc?'Dış hava verisi bekleniyor':'');
 const old=good.find(r=>now()-r[0]<=1000&&now()-r[0]>=600);
 let sudden=false;
 if(old){
 let minutes=(now()-old[0])/60,rate=(t-old[1])/minutes,hr=(h-old[2])/minutes;
 sudden=Math.abs(rate)>.12;
 set('trend','Son '+Math.round(minutes)+' dk · '+fmt(rate*60)+' °C/sa · '+fmt(hr*60)+' nem puanı/sa\n30 dk tahmini '+fmt(t+30*rate)+' °C · Eğilim sürerse\n'+(rate<0?'Soğuma '+fmt(-rate*60)+' °C/sa':'Sıcaklık sabit veya artıyor')+(sudden&&Math.abs(hr)>.25?'\nPencere açılmış olabilir.':''))
 }else set('trend','Eğilim için 10–16 dakika önceki bir ölçüm gerekiyor.');
 set('alert',sudden?'Hızlı sıcaklık değişimi':t<18||t>28||h<30||h>70?'Eşik aşıldı':'');
 if(ac)set('ac',fmt((now()-ac[0])/60)+' dk içinde '+fmt(ac[1]-t)+' °C düşüş')
}
$('start').onclick=()=>{
 if(ac){ac=null;localStorage.removeItem('ac');$('start').textContent='Yeni ölçüm başlat'}
 else{ac=[now(),temp(live.t)];localStorage.ac=JSON.stringify(ac);$('start').textContent='Ölçümü bitir'}render()
};
if(ac)$('start').textContent='Ölçümü bitir';
for(const type of ['csv','json'])$(type).onclick=()=>{
 const text=type==='json'?JSON.stringify({columns:['unix','C','RH','dBm','bytes'],rows}):'unix,C,RH,dBm,bytes\n'+rows.map(r=>r.join(',')).join('\n');
 const link=document.createElement('a');link.href=URL.createObjectURL(new Blob([text]));link.download='oda.'+type;link.click();setTimeout(()=>URL.revokeObjectURL(link.href),2000)
};
let busy=false;
for(const id of ['restart','check'])$(id).onclick=async()=>{
 if(!confirm(id==='restart'?'Yeniden başlatılsın mı?':'Yeni imzalı sürüm varsa yüklensin mi?'))return;
 try{const r=await fetch('/'+id,{method:'POST',headers:{'X-Restart':'1'}});if(!r.ok)throw Error();set('message','İstek alındı')}
 catch{set('message','İstek doğrulanamadı')}
};
$('upload').onclick=()=>{
 const file=$('binary').files[0];if(!file||busy||!confirm('İmzalı yazılım yüklensin mi?'))return;
 const form=new FormData(),req=new XMLHttpRequest();form.append('firmware',file);busy=true;
 req.open('POST','/update');req.upload.onprogress=e=>{if(e.lengthComputable)$('progress').value=e.loaded*100/e.total};
 req.onloadend=()=>{busy=false;set('message',req.status===200&&!/error|failed/i.test(req.responseText)?'Aktarım tamamlandı. Kart sürümünü kontrol edin.':'Yükleme doğrulanamadı')};
 req.send(form)
};
async function read(path){
 const controller=new AbortController(),timer=setTimeout(()=>controller.abort(),7000);
 try{const r=await fetch(path,{signal:controller.signal,cache:'no-store'});if(!r.ok)throw Error();return await r.json()}finally{clearTimeout(timer)}
}
async function refresh(){
 try{
 if(busy)return;
 data=await read('/api/status');
 live=data.pc?(now()-data.seen<40?data.live:null):data;
 if(data.pc && live && /^([0-9]{1,3}\.){3}[0-9]{1,3}$/.test(live.ip)){
   $('homeLink').href='http://'+live.ip+'/'; $('otaLink').href='http://'+live.ip+'/update';
 }
 $('board').hidden=!!data.pc;$('local').hidden=!data.pc;
 if(now()-last>30){
 const history=await read('/api/history');
 if(data.pc){raw=history.rows;log=history.events;profile=history.profile}
 else{
 raw=history.map(([age,t,h,r,m])=>[Math.round(now()-age),t===-999?null:t/10,t===-999?null:h,r,m]);
 profile=[];for(let i=0;i<24;i++){const a=raw.filter(x=>x[1]!=null&&new Date(x[0]*1000).getHours()===i);if(a.length)profile.push([i,avg(a.map(x=>x[1])),avg(a.map(x=>x[2]))])}
 log=JSON.parse(localStorage.events||'[]');const msg='V'+live.version+' · '+live.ota+' · '+live.reset+' · Kopma '+live.drops+' · Hata '+live.faults;
 if(log[0]?.[1]!==msg){log.unshift([Math.floor(now()),msg]);log=log.slice(0,60);localStorage.events=JSON.stringify(log)}
 }
 last=now()
 }
 }catch{live=null}finally{setTimeout(refresh,5000);if(!busy)render()}
}
refresh();
</script></html>)PAGE";
