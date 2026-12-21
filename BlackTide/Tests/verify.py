"""Run offline from the standalone project. Unreal runtime tests are separate."""
import hashlib,json,re,runpy,struct,subprocess,tempfile,wave,shutil
from pathlib import Path
base=Path(__file__).resolve().parents[1]
art=base/'Art'
src=base/'Source/LostExpedition'
api=runpy.run_path(str(art/'scenery.py'))
api['check'](art)
surfaces=api['surface_rows'](art)
for f in art.glob('*.py'):compile(f.read_text(),str(f),'exec')
models=json.loads((art/'Scenery/models.json').read_text())
code='\n'.join(f.read_text() for f in src.glob('*') if f.suffix in {'.h','.cpp'})
for key in ('SeaRoute::','Kestrel::','Aegis::','WhiteRain','DryLake::','Narrows::','Underworks::','CityCommand','BuildIsland('):
 assert key not in code,key
for key,data in models.items():
 assert key in code or key.startswith('island_tree_0'),key
 blob=(art/'Scenery'/('SM_'+key+'.glb')).read_bytes()
 assert struct.unpack_from('<4sII',blob)==(b'glTF',2,len(blob))
 size,kind=struct.unpack_from('<I4s',blob,12)
 assert kind==b'JSON'
 g=json.loads(blob[20:20+size])
 assert len(g['meshes'])==1 and len(g['materials'])==data['materials'],key
 assert all('bufferView' in image for image in g['images']) and g['images'],key
 assert sum(g['accessors'][p['indices']]['count'] for p in g['meshes'][0]['primitives'])==data['triangles']*3
 for prim in g['meshes'][0]['primitives']:
  assert {'POSITION','NORMAL','TEXCOORD_0'}<=prim['attributes'].keys(),key
 for view in g['bufferViews']:
  assert view.get('byteOffset',0)+view['byteLength']<=g['buffers'][0]['byteLength']
for name,h in json.loads((art/'audio.json').read_text()).items():
 wav=art/(name+'.wav')
 assert hashlib.sha256(wav.read_bytes()).hexdigest()==h
 with wave.open(str(wav)) as f:assert f.getnframes()>0
inputs=(base/'Config/DefaultInput.ini').read_text()
for kind in ['Axis','Action']:
 assert set(re.findall(kind+'Name="([^"]+)"',inputs))==set(re.findall('Bind'+kind+r'\("([^"]+)"',code)),kind
print('Source checks passed.',len(models),'GLBs,',len(surfaces),'maps and six audio sources.')
with tempfile.TemporaryDirectory() as temp:
 for f in sorted((base/'Tests').glob('*.cpp')):
  exe=Path(temp)/f.stem
  subprocess.run(['clang++','-Wall','-Wextra','-Werror','-std=c++17','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(f),'-o',str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
  print(f.stem,'passed')

masters=runpy.run_path(str(art/'masters.py'))
items=list(masters['files']())
assert {p.stem for p,_ in items}=={name[:-3]+'_8k' for name in surfaces}
assert len(set(row['url'] for _,row in items))==len(items)==115
assert sum(row['size'] for _,row in items)==23357482298
raid=(src/'BlackTide.cpp').read_text()
for key in api['catalogue'](art)[1]:
    assert 'TEXT("'+key+'")' in raid,key
with tempfile.TemporaryDirectory() as tmp:
    sample=Path(tmp)/'sample'
    sample.write_bytes(b'original')
    row={'size':8,'md5':hashlib.md5(b'original').hexdigest()}
    assert masters['valid'](sample,row)
    sample.write_bytes(b'modified')
    assert not masters['valid'](sample,row)
print('Master variants, transfer sizes, material references and corruption detection passed.')

# Validate actual JPEG dimensions without depending on an image library.
def dimensions(path):
    with path.open('rb') as f:
        assert f.read(2)==b'\xff\xd8'
        while True:
            prefix,marker,size=struct.unpack('>BBH',f.read(4))
            assert prefix==255 and size>=2
            if marker in (192,193,194):
                return struct.unpack('>HH',f.read(5)[1:])
            f.seek(size-2,1)
resolution=api['resolution'](api['catalogue'](art)[1])
assert resolution=='_2k'
for meta in surfaces.values():
    pixels=2048 if meta['source'].endswith('_2k.jpg') else 1024
    dims=dimensions(Path(meta['source']))
    assert max(dims)==pixels,(meta['source'],dims)
print('Verified 2K color and normal maps with 1K masks')
