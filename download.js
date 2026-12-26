(() => {
  const buttons=document.querySelectorAll('[data-pack]');
  const box=document.querySelector('#transfer'), status=box.querySelector('output');
  const bar=box.querySelector('progress'), stop=box.querySelector('#cancel'), retry=box.querySelector('#retry');
  const warn=e=>{e.preventDefault();e.returnValue=true;};
  const gb=n=>(n/1e9).toFixed(2)+' GB';
  for(const button of buttons)button.onclick=async()=>{
    const full=button.dataset.pack==='full';
    const aegis=button.dataset.pack==='aegis';
    const complex=button.dataset.pack==='complex';
    const desert=button.dataset.pack==='desert';
    const joint=button.dataset.pack==='joint';
    const island=joint||desert||complex||aegis||button.dataset.pack==='namarra';
    const pack=island||full?window.campaignPacks[button.dataset.pack]:window.expeditionPack;
    const label=joint?'The Joint Operation':desert?'Desert Base':complex?'The Hidden Complex':aegis?'Aegis':island?'Namarra':full?'The Lost Expedition':'Black Tide';
    const control=new AbortController();
    box.hidden=false;
    bar.hidden=stop.hidden=retry.hidden=true;
    if(!window.showSaveFilePicker){
      status.textContent='For a High ZIP, open this page in desktop Chrome or Edge over HTTPS. Low ZIPs work directly.';
      box.scrollIntoView({block:'nearest'});
      return;
    }
    let writer;
    try {
      buttons.forEach(b=>b.disabled=true);
      status.textContent='Choose where to save the complete ZIP.';
      const handle=await window.showSaveFilePicker({
        suggestedName:joint?'Joint-Operation-Part-5-High.zip':desert?'Desert-Base-Part-4-High.zip':complex?'Hidden-Complex-Part-3-High.zip':aegis?'Aegis-Part-2-High.zip':island?'Namarra-Part-1-High.zip':full?'Lost-Expedition-High.zip':'Black-Tide-High.zip',
        types:[{description:'ZIP archive',accept:{'application/zip':['.zip']}}]
      });
      window.addEventListener('beforeunload',warn);
      writer=await handle.createWritable();
      stop.onclick=()=>control.abort();
      bar.value=0;
      bar.hidden=stop.hidden=false;
      box.scrollIntoView({block:'nearest'});
      status.textContent='Preparing '+label+'…';
      let last=0;
      await expeditionZip.build(pack,full||island,writer,control.signal,(done,total,path)=>{
        if(performance.now()-last<200 && done<total)return;
        last=performance.now();
        bar.value=done/total;
        status.textContent=label+'   /   '+gb(done)+' of '+gb(total)+'   /   '+path.split('/').pop();
      },(path,error)=>new Promise(resolve=>{
        retry.hidden=false;
        status.textContent='Paused at '+path+' ('+error.message+'). Check your connection and free space.';
        const resume=()=>{
          control.signal.removeEventListener('abort',resume);
          retry.hidden=true;
          resolve();
        };
        retry.onclick=resume;
        control.signal.addEventListener('abort',resume,{once:true});
      }));
      control.signal.throwIfAborted();
      stop.hidden=true;
      status.textContent='Finishing your ZIP…';
      await writer.close();
      status.textContent=label+' saved. Extract the ZIP and follow '+(island?'LostExpedition/START-HERE.txt':full?'START-HERE.txt':'BlackTide/START-HERE.txt')+'. All '+pack.entries.filter(f=>f.md5).length+' texture maps are included.';
    }catch(error){
      if(writer)await writer.abort().catch(()=>{});
      bar.hidden=true;
      status.textContent=control.signal.aborted||error.name==='AbortError'?'Download canceled.':'Could not save the ZIP. '+error.message;
      box.scrollIntoView({block:'nearest'});
    }finally{
      window.removeEventListener('beforeunload',warn);
      buttons.forEach(b=>b.disabled=false);
      stop.hidden=retry.hidden=true;
    }
  };
})();
