"""Exercise the real import plan with temporary files. No editor API simulation."""
import json
from pathlib import Path
import runpy
from tempfile import TemporaryDirectory
from shutil import copytree

art = Path(__file__).resolve().parents[1]/'Art'
api = runpy.run_path(str(art/'asset_pipeline.py'))
rows, header = api['check']()
assert header==api['HEADER'].read_text()
assert len(rows)==17 and rows["Propeller"]["section"]=="S04" and not any(k in header for k in api['HELD'])
assert all((art.parent/'Content'/Path(r['package'][6:]).parent).is_dir() for r in rows.values())
assert all((art.parent/'Content/Expedition/Sections'/f'S{i:02d}').is_dir() for i in range(1,6))
assert all(api['material'](k) in header for k in api['SURFACES'])


def rejected(fn, message):
    try:
        fn()
    except ValueError as exc:
        assert message in str(exc),exc
    else:
        raise AssertionError('Should have rejected '+message)


for row in rows.values():
    key=row['package']
    old=api['legacy'](key)
    assert api['resolve'](key,set().__contains__)==key
    assert api['resolve'](key,{old}.__contains__)==old
    assert api['resolve'](key,{key}.__contains__)==key
    rejected(lambda: api['resolve'](key,{key,old}.__contains__), 'Duplicate')

with TemporaryDirectory() as tmp:
    root=copytree(art,Path(tmp)/'Art')
    run=lambda: api['check'](root)
    for path,reason in [('Step.wav','Changed source'),('forest_floor/LICENSE.md','license')]:
        item=root/path
        before=item.read_bytes()
        item.write_bytes(before+b'!')
        rejected(run,reason)
        item.write_bytes(before)
    extra=root/'unknown.fbx'
    extra.touch()
    rejected(run,'Unreviewed')
    extra.unlink()
    cot=api['COT']
    prop=Path(tmp)/'Content'/(cot[6:]+'.uasset')
    prop.parent.mkdir(parents=True)
    prop.write_bytes(b'test package only')
    rejected(run,'Unreviewed cook input')
    record={'engine':'5.5','approved':True,'packages':{cot:api['digest'](prop)}}
    review=root/'ReviewedProps.json'
    review.write_text(json.dumps({cot:record}))
    rejected(run,'Review missing')
    for field in 'reviewer license dependencies materials textures collision lods nanite performance scale'.split():
        record[field]='test only'
    review.write_text(json.dumps({cot:record}))
    assert cot in run()[1]
    prop.write_bytes(b'changed package')
    rejected(run,'Re-review')
print('Asset inventory, paths, review gates and change detection passed')

# Read the actual exported geometry independently of its authoring script.
from collections import Counter
from csv import DictReader
from hashlib import sha256
props=art/'Props'
with (props/'Models.csv').open() as catalog:
    models=list(DictReader(catalog))
assert len(models)==len(list(props.glob('*.obj')))==54
cpp='\n'.join(path.read_text() for path in (art.parent/'Source/LostExpedition').glob('*.cpp'))
for row in models:
    model=row['model']
    obj=props/(model+'.obj')
    assert sha256(obj.read_bytes()).hexdigest()==row['sha256']
    assert '"'+model+'"' in cpp,model
    edges=Counter()
    points=[]
    volume=0
    def cross(a,b):
        return [a[i-2]*b[i-1]-a[i-1]*b[i-2] for i in range(3)]
    for line in obj.read_text().splitlines():
        if line.startswith('v '):
            points.append([round(float(x)*100) for x in line.split()[1:]])
        elif line.startswith('f '):
            i,j,k=[int(x)-1 for x in line.split()[1:]]
            assert min(i,j,k)>=0
            a,b,c=points[i],points[j],points[k]
            assert any(cross([v-u for u,v in zip(a,b)],[v-u for u,v in zip(a,c)])),model
            volume+=sum(x*y for x,y in zip(a,cross(b,c)))
            edges.update([(i,j),(j,k),(k,i)])
    assert volume>0 and all(n==1 and edges[b,a]==1 for (a,b),n in edges.items()),model
    assert len(points)==int(row['vertices']) and len(edges)==3*int(row['triangles'])
with TemporaryDirectory() as tmp:
    copy=copytree(art,Path(tmp)/'Art')
    kit=copy/'Props/Receiver.obj'
    kit.write_text('unreviewed geometry')
    rejected(lambda: api['check'](copy),'Unreviewed field kit')
print('Field kit geometry, references and change detection passed')
