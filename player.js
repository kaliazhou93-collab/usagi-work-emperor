(async()=>{
  const decode=s=>Uint8Array.from(atob(s),c=>c.charCodeAt(0));
  const wasm=await WebAssembly.compile(decode(binary));
  const m=await Binjgb({instantiateWasm:(imports,ready)=>ready(new WebAssembly.Instance(wasm,imports))});
  const rom=decode(cartridge), ptr=m._malloc(rom.length);
  m.HEAPU8.set(rom,ptr);
  const e=m._emulator_new_simple(ptr,rom.length,44100,2048,0);
  if(!e)throw Error('游戏包加载失败');
  m._emulator_set_default_joypad_callback(e,m._joypad_new());
  const canvas=document.querySelector('canvas'),ctx=canvas.getContext('2d');
  const pixels=new ImageData(160,144);
  let time=0, manual=false, sound=null, nextSound=0;
  function playSound(){
    if(sound?.state!=='running')return;
    const data=m.HEAPU8.subarray(m._get_audio_buffer_ptr(e));
    const buffer=sound.createBuffer(2,2048,44100);
    for(let c=0;c<2;c++){
      const channel=buffer.getChannelData(c);
      for(let i=0;i<2048;i++)channel[i]=data[2*i+c]/400;
    }
    const out=sound.createBufferSource();out.buffer=buffer;out.connect(sound.destination);
    nextSound=Math.max(nextSound,sound.currentTime+.012);out.start(nextSound);nextSound+=buffer.duration;
  }
  function run(ms){
    const target=m._emulator_get_ticks_f64(e)+Math.round(ms*4194.304);
    let flags;
    do{flags=m._emulator_run_until_f64(e,target);if(flags&2&&!manual)playSound();}while(!(flags&4));
    const p=m._get_frame_buffer_ptr(e);
    pixels.data.set(m.HEAPU8.subarray(p,p+pixels.data.length));
    ctx.putImageData(pixels,0,-8);
  }
  const keys={ArrowLeft:'left',ArrowRight:'right',ArrowUp:'up',ArrowDown:'down',KeyZ:'A',Space:'A',KeyX:'B',Enter:'A'};
  const held=new Map();
  function press(k,on,source){
    if(on){held.set(source,k);if(!sound&&window.AudioContext)sound=new AudioContext();if(sound?.state==='suspended')sound.resume().catch(()=>{});}
    else held.delete(source);
    m['_set_joyp_'+k](e,[...held.values()].includes(k));
  }
  document.addEventListener('keydown',ev=>{
    if(ev.code==='KeyF'&&!ev.repeat){document.fullscreenElement?document.exitFullscreen():document.documentElement.requestFullscreen().catch(()=>{});return;}
    if(keys[ev.code]){ev.preventDefault();if(!ev.repeat)press(keys[ev.code],true,ev.code);}
  });
  document.addEventListener('keyup',ev=>{if(keys[ev.code])press(keys[ev.code],false,ev.code)});
  for(const b of document.querySelectorAll('[data-k]')){
    b.onpointerdown=ev=>{ev.preventDefault();b.setPointerCapture(ev.pointerId);press(b.dataset.k,true,ev.pointerId)};
    b.onlostpointercapture=ev=>press(b.dataset.k,false,ev.pointerId);
  }
  window.addEventListener('blur',()=>{for(const [id,k] of held)press(k,false,id);time=0});
  function loop(now){if(!manual&&!document.hidden)run(time?Math.min(48,now-time):16);time=now;requestAnimationFrame(loop)}
  window.advanceTime=ms=>{manual=true;run(ms)};
  window.render_game_to_text=()=>{
    const s={};for(const [k,a] of Object.entries(symbols))s[k]=m._emulator_read_mem(e,a);
    s.pattern=Array.from({length:Math.min(5,s.length)},(_,i)=>m._emulator_read_mem(e,symbols.pattern+i));
    return JSON.stringify(s);
  };
  document.querySelector('#status').textContent='';requestAnimationFrame(loop);
})().catch(e=>{document.querySelector('#status').textContent='游戏未能打开：'+e.message;console.error(e)});
