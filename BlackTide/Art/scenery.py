"""Source and package gates for the development scenery library. No Unreal imports."""
from pathlib import Path
import hashlib
import json
import re

LIB='/Game/Expedition/Shared/Scenery/'
def require(ok,message):
    if not ok:
        raise ValueError(message)

def digest(path):
    h=hashlib.sha256()
    with path.open('rb') as stream:
        for chunk in iter(lambda:stream.read(1048576),b''):
            h.update(chunk)
    return h.hexdigest()

def resolution(surfaces):
    suffixes={Path(name).stem.rsplit('_',1)[1] for data in surfaces.values() for name in data['sha256']}
    require(suffixes=={'1k','2k'},'Mixed or unsupported texture resolution')
    return '_2k'

def catalogue(art):
    folder=art/'Scenery'
    models=json.loads((folder/'models.json').read_text())
    surfaces=json.loads((folder/'surfaces.json').read_text())
    for name in (*models,*surfaces):
        require(re.fullmatch('[a-z0-9_]+',name),name)
    return models,surfaces

def folder(key):
    return LIB+key+'/'

def check(art):
    models,surfaces=catalogue(art)
    seen=set()
    allowed=set()
    for key,data in models.items():
        rel='Scenery/SM_'+key+'.glb'
        require(digest(art/rel)==data['sha256'],'Changed scenery: '+key)
        seen.add(rel)
    suffix=resolution(surfaces)
    for key,src in surfaces.items():
        require(src['license']=='CC0 1.0' and src['source']=='https://polyhaven.com/a/'+key,key)
        allowed.add(LIB+'Materials/M_'+key)
        for channel in ('diff','nor_dx','rough','ao')+ (('metal',) if key+'_metal_1k.jpg' in src['sha256'] else ()):
            name=key+'_'+channel+(suffix if channel in ('diff','nor_dx') else '_1k')
            require(name+'.jpg' in src['sha256'],name)
            allowed.add(LIB+'Textures/'+name)
    # The editor writes one manifest after validating each new mesh and its dependency tree.
    for file in (art/'Scenery'/'Receipts').glob('*.json'):
        key=file.stem
        row=json.loads(file.read_text())
        require(key in models and row['source']==models[key]['sha256'],'Stale import: '+key)
        require(folder(key)+'SM_'+key in row['files'],'Missing mesh: '+key)
        for package,sha in row['files'].items():
            require(package.startswith(folder(key)) and '..' not in package,'Invalid dependency: '+package)
            path=art.parent/'Content'/(package[6:]+'.uasset')
            require(path.is_file() and digest(path)==sha,'Changed scenery package: '+package)
            allowed.add(package)
    return seen,allowed

def surface_rows(art):
    base=art/'Surfaces'
    rows={}
    for key,meta in catalogue(art)[1].items():
        for file,sha in meta['sha256'].items():
            source=base/key/file
            require(source.parent==base/key and digest(source)==sha,'Surface source changed: '+file)
            rows[source.stem]={'package':LIB+'Textures/'+source.stem,'source':str(source.resolve()),'sha256':sha}
    return rows
