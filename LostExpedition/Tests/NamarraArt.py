from pathlib import Path
import json,runpy
root=Path(__file__).resolve().parents[1]
api=runpy.run_path(str(root/'Art/namarra.py'))
art,profile,entries=api['catalogue'](root/'Art')
code=''.join((root/'Source/LostExpedition'/f).read_text() for f in ['IslandEnvironment.cpp','Kestrel.cpp','SeaEnvironment.cpp','ComplexFacility.cpp','DesertStation.cpp','JointOperation.cpp'])
assert set(entries)==set(json.loads((art/'8k.json').read_text()))==set(json.loads((art/'2k.json').read_text()))
for key in entries:
    assert 'TEXT("'+key+'")' in code,key
    for row in entries[key].values():
        assert row['url'].startswith('https://dl.polyhaven.org/') and row['size']>0
refs=api['packages'](root/'Art')
assert len(refs)==1135
sources=dict(api['sources'](root/'Art'))
assert len(sources)==908 and all(row['package'] in refs for row in sources.values())
print('Campaign verified',profile,len(entries),'materials and',len(sources),'sources')
