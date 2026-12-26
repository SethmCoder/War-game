"""Shared campaign material sources and package names. No editor imports or network access."""
from pathlib import Path
import hashlib,json,re

LIB='/Game/Expedition/Sections/S01/Namarra/'
CHANNELS={'diff','nor_dx','rough','ao'}

def catalogue(root):
    art=root.parent/'NamarraArt'
    profile='8k' if (art/'8k').exists() else '2k'
    entries=json.loads((art/(profile+'.json')).read_text())
    if len(entries)!=118:raise ValueError('Incomplete Namarra surface inventory')
    for key,maps in entries.items():
        if not re.fullmatch('[a-z0-9_]+',key) or set(maps)!=CHANNELS:
            raise ValueError('Invalid surface '+key)
    return art,profile,entries

def packages(root):
    art,profile,entries=catalogue(root)
    refs=set()
    for key,maps in entries.items():
        refs.add(LIB+'M_'+key)
        refs.update(LIB+key+'_'+channel+'_'+profile for channel in maps)
    return refs

def sources(root):
    art,profile,entries=catalogue(root)
    ext='.png' if profile=='8k' else '.jpg'
    for key,maps in entries.items():
        for channel,meta in maps.items():
            name=f'{key}_{channel}_{profile}'
            path=art/profile/(name+ext)
            md5,sha=hashlib.md5(),hashlib.sha256()
            if path.stat().st_size!=meta['size']:raise ValueError('Wrong length '+str(path))
            with path.open('rb') as stream:
                for chunk in iter(lambda:stream.read(1048576),b''):
                    md5.update(chunk)
                    sha.update(chunk)
            if md5.hexdigest()!=meta['md5']:raise ValueError('Changed Namarra source '+str(path))
            yield name,dict(package=LIB+name,source=str(path.resolve()),sha256=sha.hexdigest())

def install(root,paths,rows,build,dependencies):
    art,profile,entries=catalogue(root)
    for name,record in sources(root):
        rows[name]=record
        paths[name]=record['package']
    for key in entries:
        material=LIB+'M_'+key
        paths['M_'+key]=material
        build(key,True,'_'+profile)
        expected={paths[key+'_'+channel+'_'+profile] for channel in CHANNELS}
        if not expected<=dependencies(material):
            raise ValueError('Incomplete Part 1 material '+key)
