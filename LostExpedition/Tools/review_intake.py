"""Run from the project root. Static checks only, never import or approve files."""
import csv, json, hashlib, zipfile, struct
from collections import Counter
from pathlib import Path
from urllib.parse import unquote

root = Path('AssetIntake')
def check(ok, name):
    if not ok:
        raise ValueError(str(name))

lines = (root/'SHA256SUMS').read_text().splitlines()
for line in lines:
    digest, name = line.split(None, 1)
    check(hashlib.sha256((root/name).read_bytes()).hexdigest()==digest, name)
packs = {}
for p in (root/'SourcePacks').glob('*.zip'):
    with zipfile.ZipFile(p) as z:
        check(z.testzip() is None, p)
        packs[p.stem] = set(z.namelist())
    info = p.with_suffix('.txt').read_text()
    check('CC0' in info or 'publicdomain/zero' in info, p)
sources = {p.parent.name:p for p in root.rglob('source.json')}
out = []
with (root/'FullInventory.csv').open() as f:
    for a,b,url,rights,files,skins,clips in list(csv.reader(f))[1:]:
        state = 'Test in UE'
        if a in packs:
            check(b in packs[a], (a,b))
            note = 'Blockout only. Check scale and collision'
            if any(x in a for x in ['blaster','retro','prototype','dungeon']):
                state,note = 'Exclude','Style outside realistic brief'
            elif 'characters' in a:
                state,note = 'Rework','Motion reference only. Retarget to cast'
            elif 'interface' in a:
                note = 'Audition menu cue. Check loudness'
        elif b=='GLB':
            data=(root/'Originals'/(a+'.glb')).read_bytes()
            check(struct.unpack('<4sII',data[:12])==(b'glTF',2,len(data)), a)
            state,note='Rework','Temporary mesh. Needs final art and collision'
        else:
            p=sources[a]
            meta=json.loads(p.read_text())
            check('CC0' in meta['license'] and meta['source']==url,p)
            note='Surface. Check normal orientation and roughness'
            if b=='glTF':
                g=json.loads(next(p.parent.glob('*.gltf')).read_text())
                for ref in g['buffers']+g['images']:
                    dep=p.parent/unquote(ref['uri'])
                    check(dep.is_file() and dep.stat().st_size>=ref.get('byteLength',1),dep)
                n=sum(g['accessors'][pr['indices'] if 'indices' in pr else pr['attributes']['POSITION']]['count']//3 for m in g['meshes'] for pr in m['primitives'] if pr.get('mode',4)==4)
                note=f'{n:,} source triangles. Check collision'
                if n>60000:
                    state,note='Rework',f'{n:,} source triangles. Prepare LODs'
        out.append([a,b,rights,state,note,url])
with open('Docs/AssetReview.csv','w',newline='') as f:
    w=csv.writer(f)
    w.writerow(['Asset','File','Rights','Review','Issue','Source'])
    w.writerows(out)
print(len(lines),len(packs),len(sources),len(out),Counter(r[3] for r in out))
