"""Optional Black Tide texture masters. Run before importing a fresh project."""
from pathlib import Path
import argparse, hashlib, json, shutil, time, urllib.request
from urllib.error import URLError

ART=Path(__file__).resolve().parent
DEST=ART/'Masters'
INDEX=ART/'Scenery/masters.json'

def files():
    for key,maps in json.loads(INDEX.read_text()).items():
        for channel,row in maps.items():
            if not row['url'].startswith('https://dl.polyhaven.org/file/ph-assets/Textures/png/8k/'):
                raise ValueError(row['url'])
            yield DEST/(key+'_'+channel+'_8k.png'),row

def valid(path,row):
    if not path.is_file() or path.stat().st_size!=row['size']:
        return False
    h=hashlib.md5()
    with path.open('rb') as f:
        for chunk in iter(lambda:f.read(1048576),b''):
            h.update(chunk)
    return h.hexdigest()==row['md5']

def fetch(path,row):
    partial=path.with_suffix('.part')
    for attempt in range(4):
        try:
            with urllib.request.urlopen(row['url'],timeout=90) as response,partial.open('wb') as f:
                shutil.copyfileobj(response,f,1048576)
            if not valid(partial,row):
                raise OSError('Checksum mismatch '+path.name)
            partial.replace(path)
            return
        except (URLError,OSError) as error:
            if attempt==3:
                raise
            print(error,flush=True)
            time.sleep(2**attempt)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--download',action='store_true')
    args=parser.parse_args()
    items=list(files())
    todo=[(p,r) for p,r in items if not valid(p,r)]
    need=sum(r['size'] for _,r in todo)
    print(len(items),'maps,',need,'bytes remaining')
    if not args.download:
        return
    if (ART.parent/'Content/Expedition/Shared/Scenery/Materials').exists() and not (DEST/'READY').exists():
        raise SystemExit('Extract a fresh copy before changing texture profiles.')
    if shutil.disk_usage(ART).free<need+5*1024**3:
        raise SystemExit('Insufficient storage. Leave 5 GiB free plus extra space for Unreal import.')
    DEST.mkdir(exist_ok=True)
    for i,(path,row) in enumerate(todo,1):
        print(i,'/',len(todo),path.name,flush=True)
        fetch(path,row)
    (DEST/'READY').write_text('8k')
    print('Masters verified. Run BuildWindows.ps1 -Stage Import.')

if __name__=='__main__':
    main()
