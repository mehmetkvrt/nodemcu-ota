import vm from 'node:vm';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const src=readFileSync('firmware/dashboard.h','utf8').split('<script>')[1].split('</script>')[0];
const now=Date.now()/1000;
for (const mode of ['pc','offline','error','card']){
 const dom={},el=()=>({append(){},clientWidth:400,value:'1',getContext:()=>new Proxy({},{get:()=>()=>{}})});
 const ctx={document:{documentElement:{classList:{toggle(){}}},getElementById:id=>dom[id]??=el(),createElement:el},
  localStorage:{},window:{},getComputedStyle:()=>({getPropertyValue:()=>''}),setTimeout(){},clearTimeout(){},setInterval(){},AbortController};
 const d={state:mode==='error'?'error':'ok',version:6,t:22,h:50,heap:35000,seconds:700,reset:'start',drops:0,faults:0};
 const pc=mode!=='card';
 ctx.fetch=async path=>({ok:mode!=='offline',json:async()=>path.endsWith('history')?
 (pc?{rows:[[now-800,24,56,-50,33000]],events:[],profile:[]}:[[800,240,56,-50,33000]]):
 (pc?{pc,live:d,seen:now,weather:[10,70,now],devices:{}}:d)});
 await vm.runInNewContext(src,ctx);
 assert.equal(dom.temp.textContent,mode==='error'||mode==='offline'?'—':'22,0 °C');
 if(mode==='pc'||mode==='card')assert.match(dom.trend.textContent,/30 dk/);
 console.log(mode,'ok');
}
