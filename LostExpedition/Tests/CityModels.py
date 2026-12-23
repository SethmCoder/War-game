"""Check the actual Aegis GLBs before the editor sees them."""
from pathlib import Path
import hashlib,json,re,struct,io
from PIL import Image
project=Path(__file__).resolve().parents[1]
src=project/'Source/LostExpedition'
art=project/'Art/Scenery'
models=json.loads((art/'models.json').read_text())
names=set(re.findall('"([a-z0-9_]+)"',(src/'CityFittings.h').read_text()))
names.add('medical_box')
assert 'TEXT("medical_box")' in (src/'CityPopulation.cpp').read_text()
if (art/'AEGIS.md').exists(): assert set(models)==names
for key in names:
    info=models[key]
    raw=(art/('SM_'+key+'.glb')).read_bytes()
    assert hashlib.sha256(raw).hexdigest()==info['sha256']
    magic,version,total,n,kind=struct.unpack_from('<4sIII4s',raw)
    assert (magic,version,total,kind)==(b'glTF',2,len(raw),b'JSON')
    doc=json.loads(raw[20:20+n])
    assert len(doc['meshes'])==len(doc['nodes'])==1 and not doc.get('skins')
    assert len(doc['materials'])>=info['materials'] and doc['images']
    assert len(doc['buffers'])==1 and 'uri' not in doc['buffers'][0]
    binary=raw[28+n:]
    assert sum(doc['accessors'][p['indices']]['count'] for p in doc['meshes'][0]['primitives'])==3*info['triangles']
    for img in doc['images']:
        view=doc['bufferViews'][img['bufferView']]
        start=view.get('byteOffset',0)
        with Image.open(io.BytesIO(binary[start:start+view['byteLength']])) as texture:
            texture.load()
            assert max(texture.size)<=4096
print(len(names),'Aegis models, embedded textures and triangle counts verified')
