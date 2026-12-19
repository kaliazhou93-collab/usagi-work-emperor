const assert=require('node:assert/strict'), fs=require('node:fs'),path=require('node:path');
const root=path.resolve(__dirname,'..'), data=fs.readFileSync(path.join(root,'emulator/payload.js'),'utf8');
const symbols=JSON.parse(data.match(/const symbols=(.*);/)[1]);
(async()=>{
 const wasm=new WebAssembly.Module(fs.readFileSync(path.join(root,'emulator/binjgb.wasm')));
 const m=await require(path.join(root,'emulator/binjgb.js'))({instantiateWasm:(i,cb)=>cb(new WebAssembly.Instance(wasm,i))});
 const rom=fs.readFileSync(path.join(root,'usagi.gbc')),p=m._malloc(rom.length);m.HEAPU8.set(rom,p);
 assert.deepEqual(Buffer.from(data.match(/const cartridge="([^"]+)"/)[1],'base64'),rom);
 const e=m._emulator_new_simple(p,rom.length,44100,2048,0);
 m._emulator_set_default_joypad_callback(e,m._joypad_new());
 function frames(n){const t=m._emulator_get_ticks_f64(e)+70224*n;let f;do{f=m._emulator_run_until_f64(e,t)}while(!(f&4))}
 const read=(k,ofs=0)=>m._emulator_read_mem(e,symbols[k]+ofs);
 function tap(k){m['_set_joyp_'+k](e,true);frames(2);m['_set_joyp_'+k](e,false);frames(5)}
 function until(fn){for(let i=0;i<480;i++){if(fn())return;frames(1)}throw Error('timed out on stage '+(read('level')+1)+' phase '+read('phase'))}
 const phase=()=>read('phase'), movements=['left','right','up','down'];
 function deliver(){
   // Explore by physical inputs. A blocked move leaves the courier in place.
   function seek(target){
     const seen=new Set();
     function visit(){let start=read('player');if(start===target)return true;seen.add(start);
       for(let k=0;k<4;k++){
         const n=start+[-1,1,-5,5][k];if(n<0||n>=15||k<2&&Math.floor(n/5)!==Math.floor(start/5)||seen.has(n))continue;
         tap(movements[k]);if(read('player')!==n)continue;
         if(visit())return true;
         tap(movements[k^1]);
       }return false;
     }assert(visit(),'delivery route');
   }
   if(read('keypos')!==255)seek(read('keypos'));seek(read('goal'));
 }
 frames(120);tap('B');assert.equal(phase(),1);frames(20);
 tap('B');assert.equal(phase(),0);frames(20);
 for(let skip=0;skip<3;skip++){
   tap('A');frames(20);
   for(let i=0;i<skip;i++){assert.equal(phase(),12);tap('A');frames(20);}
   assert.equal(phase(),12);tap('B');frames(20);assert.equal(phase(),1);
   tap('B');frames(20);assert.equal(phase(),0);
 }
 tap('A');frames(20);
 for(let i=0;i<3;i++){assert.equal(phase(),12);tap('A');frames(20);}
 assert.equal(phase(),1);assert.equal(read('level'),0);
 for(let stage=0;stage<12;stage++){
   assert.equal(read('level'),stage);tap('A');frames(15);
   tap([4,8,9].includes(stage)?'up':'B');assert.equal(phase(),7);
   frames(10);tap('B');assert.equal(phase(),1);frames(15);
   tap('right');frames(15);
 }
 assert.equal(read('level'),0);tap('A');frames(18);assert.equal(phase(),2);
 tap('B');assert.equal(phase(),7);tap('A');assert.equal(phase(),2);
 // Fail three deliberately early/late orders and restart the first shift.
 for(let i=0;i<3;i++){frames(12);tap(read('sauce')?'left':'right');assert.equal(phase(),i===2?8:4);tap('A')}
 assert.equal(read('hearts'),3);
 let won=0;
 for(let stage=0;stage<12;stage++){
   assert.equal(read('level'),stage);
   frames(14);if(phase()===1)tap('A');
   for(let order=0;order<10;order++){
     assert.equal(phase(),2);
     frames(12);const job=read('job');
     if(job===0){
       if(!read('seasoned'))tap(read('sauce')?'right':'left');
       do{until(()=>Math.abs(read('needle')-read('zone'))<4);tap(stage===4&&!read('half')?'B':'A')}while(phase()===2);
     }else if(job===1){
       const good=stage===10?read('kind')===3:read('kind')!==2;
       const lane=good?read('lane'):(read('lane')+1)%4;
       while(read('player')!==lane)tap(read('player')<lane?'right':'left');
       until(()=>phase()!==2);
     }else if(job===2){
       const seq=Array.from({length:read('length')},(_,i)=>movements[read('pattern',i)]);
       until(()=>!read('preview'));if(stage===6)seq.reverse();seq.forEach(tap);
     }else if(job===3)deliver();
     else{until(()=>read('needle')>=99);tap(read('beat')?'B':'A')}
     if(stage===0 && order===2){
       assert.equal(phase(),9);frames(25);tap('A');assert.equal(phase(),10);
       frames(25);tap('A');assert.equal(phase(),11);frames(110);
       assert.equal(phase(),2);assert.equal(read('level'),1);won++;break;
     }
     if(stage===9&&phase()===2){won++;continue;}
     assert([3,5].includes(phase()),'stage '+stage+' / '+order+' got '+phase());
     won++;frames(12);if(phase()===5){tap('A');break;}tap('A');
   }
 }
 assert.equal(phase(),6);frames(20);tap('A');assert.equal(phase(),1);assert.equal(read('level'),0);assert.equal(won,46);
 console.log('ROM passed all 12 stages, '+won+' orders, pause, failure, retry, coronation and replay.');
})().catch(e=>{console.error(e.stack);process.exitCode=1});
