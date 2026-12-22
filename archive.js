// Store already compressed assets directly. Member sizes fit 32 bits, offsets need ZIP64.
const expeditionZip = (() => {
  const encoder = new TextEncoder();
  const limit = 0xffffffff;
  const date = (46 << 9) | (1 << 5) | 1;
  function record(length, signature) {
    const bytes = new Uint8Array(length), view = new DataView(bytes.buffer);
    const u16 = (offset,n) => view.setUint16(offset,n,true);
    const u32 = (offset,n) => view.setUint32(offset,n,true);
    const u64 = (offset,n) => view.setBigUint64(offset,BigInt(n),true);
    u32(0,signature);
    return {bytes,u16,u32,u64};
  }
  function header(file,offset,crc,central) {
    const name = encoder.encode(file.name);
    const extra = central && offset>=limit ? 12 : 0;
    const start = central ? 46 : 30;
    const r = record(start+name.length+extra,central?0x02014b50:0x04034b50);
    const base = central ? 6 : 4;
    if(central) {
      r.u16(4,45);
      r.u32(42,extra?limit:offset);
      if(extra) {
        const end=start+name.length;
        r.u16(end,1); r.u16(end+2,8); r.u64(end+4,offset);
      }
    }
    r.u16(base,offset>=limit?45:20);
    r.u16(base+2,0x800);
    r.u16(base+8,date);
    r.u32(base+10,crc);
    r.u32(base+14,file.size); r.u32(base+18,file.size);
    r.u16(base+22,name.length); r.u16(base+24,extra);
    r.bytes.set(name,start);
    return r.bytes;
  }
  function footer(count,start,length) {
    const end=record(56,0x06064b50);
    end.u64(4,44); end.u16(12,45); end.u16(14,45);
    end.u64(24,count); end.u64(32,count); end.u64(40,length); end.u64(48,start);
    const loc=record(20,0x07064b50);
    loc.u64(8,start+length); loc.u32(16,1);
    const tail=record(22,0x06054b50);
    tail.u16(8,count); tail.u16(10,count);
    tail.u32(12,length); tail.u32(16,Math.min(start,limit));
    return [end.bytes,loc.bytes,tail.bytes];
  }
  async function receive(file,commit,signal,consume) {
    if(file.text!==undefined) return consume(encoder.encode(file.text));
    const url=file.url || 'https://raw.githubusercontent.com/SethmCoder/War-game/'+commit+'/'+file.name.split('/').map(encodeURIComponent).join('/');
    const request=new AbortController();
    const cancel=()=>request.abort();
    signal.addEventListener('abort',cancel);
    let timer;
    function watchdog(){clearTimeout(timer); timer=setTimeout(cancel,90000);}
    try {
      watchdog();
      const res=await fetch(url,{signal:request.signal,cache:'no-store',credentials:'omit',referrerPolicy:'no-referrer'});
      if(!res.ok)throw Error('HTTP '+res.status);
      const reader=res.body.getReader();
      for(;;) {
        watchdog();
        const {value,done}=await reader.read();
        if(done)break;
        await consume(value);
      }
    } finally {
      clearTimeout(timer);
      signal.removeEventListener('abort',cancel);
      cancel();
    }
  }
  async function build(pack,full,writer,signal,progress,retry) {
    const files=pack.entries.filter(f=>full || f.name.startsWith('BlackTide/'));
    const total=files.reduce((n,f)=>n+f.size,0);
    const directory=[];
    let position=0,complete=0;
    const crc=await hashwasm.createCRC32(), md5=await hashwasm.createMD5(), sha=await hashwasm.createSHA256();
    for(const file of files) {
      if(file.size>=limit || /(^\/|\\|(^|\/)\.\.(\/|$))/.test(file.name))throw Error('Invalid archive entry');
      const local=header(file,position,0,false);
      const digest=file.md5?md5:sha;
      let failures=0;
      for(;;) {
        signal.throwIfAborted();
        let size=0;
        crc.init(); digest.init();
        await writer.seek(position);
        await writer.write(local);
        try {
          await receive(file,file.commit||pack.commit,signal,async bytes=>{
            signal.throwIfAborted();
            size+=bytes.length;
            if(size>file.size)throw Error('Size mismatch');
            crc.update(bytes); digest.update(bytes);
            await writer.write(bytes);
            progress(complete+size,total,file.name);
          });
          if(size!==file.size || ((file.md5||file.sha) && digest.digest()!==(file.md5||file.sha)))
            throw Error('File verification failed');
          break;
        } catch(error) {
          signal.throwIfAborted();
          if(++failures>=3){await retry(file.name,error); failures=0;}
          else await new Promise(resolve=>setTimeout(resolve,failures*1200));
        }
      }
      const sum=parseInt(crc.digest(),16);
      await writer.seek(position);
      await writer.write(header(file,position,sum,false));
      directory.push(header(file,position,sum,true));
      position+=local.length+file.size;
      complete+=file.size;
    }
    await writer.seek(position);
    const length=directory.reduce((n,row)=>n+row.length,0);
    for(const bytes of [...directory,...footer(files.length,position,length)]) {
      signal.throwIfAborted();
      await writer.write(bytes);
    }
    await writer.truncate(position+length+98);
  }
  return {build,header,footer};
})();
