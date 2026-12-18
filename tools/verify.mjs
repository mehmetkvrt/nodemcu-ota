import { readFileSync as read } from 'node:fs';
import { createHash, verify } from 'node:crypto';
import assert from 'node:assert/strict';
const [dir,tag]=process.argv.slice(2);
const key=read('tools/public.pem','utf8').trim().replaceAll('\r','');
assert(read('firmware/trust.h','utf8').replaceAll('\r','').includes(key));
const version=Number(/VERSION\s*=\s*(\d+);/.exec(read('firmware/version.h','utf8'))[1]);
assert(version>=5 && version<=0xffffffff && tag==='v'+version);
const image=read(dir+'/firmware.bin'), manifest=read(dir+'/manifest.bin');
function validate(m,b){
  assert.equal(m.length,300);
  assert.equal(m.toString('ascii',0,4),'NMC1');
  assert.equal(m.readUInt32LE(4),version);
  assert.equal(m.readUInt32LE(8),b.length);
  assert(verify('sha256',m.subarray(0,44),key,m.subarray(44)));
  assert(b[0]===0xe9 && b.length>260 && b.length<=1048576);
  assert.equal(b.readUInt32LE(b.length-4),256);
  const body=b.subarray(0,-260);
  assert(createHash('sha256').update(body).digest().equals(m.subarray(12,44)));
  assert(verify('sha256',body,key,b.subarray(-260,-4)));
}
validate(manifest,image);
for(const [source,index] of [[manifest,4],[manifest,44],[image,32],[image,image.length-5]]){
  const changed=Buffer.from(source);
  changed[index]^=1;
  assert.throws(()=>source===image?validate(manifest,changed):validate(changed,image));
}
assert.throws(()=>validate(manifest,image.subarray(0,-1)));
console.log(tag,'verified; modified version, signatures, image and truncation rejected');
