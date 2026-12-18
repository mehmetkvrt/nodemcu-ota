#pragma once
static const char dashboard[] PROGMEM = R"PAGE(<!doctype html>
<html lang="tr"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>NodeMCU · Ortam</title>
<style>
body{background:#101827;color:#eef5ff;font:16px system-ui;margin:5vh auto;padding:0 16px;max-width:620px}
section,article{background:#1d293c;padding:18px;border-radius:16px;margin-bottom:14px}
main,footer,div{display:flex;gap:12px;justify-content:space-between}
article{flex:1}strong{display:block;font-size:clamp(24px,6vw,40px);color:#65dace}
div{padding:7px 0;flex-wrap:wrap}span{overflow-wrap:anywhere}
p,small{color:#aec3db}button,a{font:inherit;color:white;padding:12px;border:0;border-radius:10px;cursor:pointer;text-decoration:none;background:#245ac3;text-align:center}
button{background:#793545}footer{flex-wrap:wrap}
</style>
<small>ESP8266-Kontrol · <span id="version">…</span></small><h1>Ortam takibi</h1>
<p id="state" role="status">Bağlanıyor…</p>
<main><article>Sıcaklık<strong id="t">—</strong></article><article>Nem<strong id="h">—</strong></article></main>
<section>
<div>Çalışma süresi <span id="up"></span></div>
<div>Wi-Fi <span id="wifi"></span></div>
<div>IP adresi <span id="ip"></span></div>
<div>İşlemci <span id="cpu"></span></div>
<div>Boş RAM <span id="heap"></span></div>
<div>Flash <span id="flash"></span></div>
<div>Boş yazılım alanı <span id="space"></span></div>
</section>
<section><div>GitHub OTA <span id="ota"></span></div>
<button id="check">Kontrol et ve güncelle</button></section>
<footer><a href="/update">Yazılımı güncelle</a><button id="restart">Yeniden başlat</button></footer>
<noscript>Canlı veriler için JavaScript gerekli.</noscript>
<script>
const set=(id,value)=>document.getElementById(id).textContent=value;
async function refresh(){
 const controller=new AbortController();
 const timer=setTimeout(()=>controller.abort(),4500);
 try{
  const response=await fetch('/api/status',{signal:controller.signal,cache:'no-store'});
  if(!response.ok)throw Error();
  const d=await response.json(),s=d.seconds,ok=d.state==='ok';
  set('state',ok?'Son okuma · '+new Date().toLocaleTimeString('tr-TR'):
    d.state==='waiting'?'İlk ölçüm bekleniyor':'DHT22 okunamadı');
  set('t',ok?d.t.toFixed(1)+' °C':'—');
  set('h',ok?'%'+d.h.toFixed(1):'—');
  set('up',Math.floor(s/86400)+' gün '+Math.floor(s/3600)%24+' sa '+Math.floor(s/60)%60+' dk');
  set('wifi',d.ssid+' · '+d.rssi+' dBm');
  set('version','V'+d.version);set('ota',d.ota);
  set('ip',d.ip);set('cpu',d.cpu+' MHz');
  for(const k of ['heap','flash','space'])set(k,Math.floor(d[k]/1024)+' KiB');
 }catch{
  set('state','Cihaza erişilemiyor. Yeniden deneniyor…');
  for(const k of ['t','h','up','wifi','ip','cpu','heap','flash','space'])set(k,'—');
 }finally{clearTimeout(timer);setTimeout(refresh,3000)}
}
document.getElementById('restart').onclick=async()=>{
 if(!confirm('Cihaz yeniden başlatılsın mı?'))return;
 try{
  const r=await fetch('/restart',{method:'POST',headers:{'X-Restart':'1'}});
  if(!r.ok)throw Error();
  set('state','Yeniden başlatılıyor…');
 }catch{alert('Yeniden başlatma doğrulanamadı. Bağlantıyı ve web parolasını kontrol edin.')}
};
document.getElementById("check").onclick=async()=>{
 if(!confirm("Yeni imzalı sürüm varsa yüklensin mi?"))return;
 try{
  const r=await fetch("/check",{method:"POST",headers:{"X-Restart":"1"}});
  if(!r.ok)throw Error();
  set("ota","Kontrol bekleniyor");
 }catch{alert("Güncelleme isteği kabul edilmedi.")}
};
refresh();
</script></html>)PAGE";
