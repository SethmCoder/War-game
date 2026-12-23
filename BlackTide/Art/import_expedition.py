"""Unreal 5.5 editor import. Preserve existing packages and verify the resulting library."""
import json
import os
from pathlib import Path
import runpy
import unreal as ue

root = Path(__file__).resolve().parent
pipeline=runpy.run_path(str(root/'scenery.py'))
pipeline['check'](root)
require=pipeline['require']
rows={}
for key,sha in json.loads((root/'audio.json').read_text()).items():
    source=root/(key+'.wav')
    require(pipeline['digest'](source)==sha,key)
    rows[key]={'package':'/Game/Expedition/Shared/Audio/'+key,'sha256':sha,'source':source.name}
tools = ue.AssetToolsHelpers.get_asset_tools()
assets = ue.EditorAssetLibrary
graph = ue.MaterialEditingLibrary
paths = {key:r['package'] for key,r in rows.items()}
def folder_for(path):
    folder = path.rsplit('/',1)[0]
    if not assets.does_directory_exist(folder):
        require(assets.make_directory(folder),folder)
    return folder


def checked(path,kind):
    obj = assets.load_asset(path)
    require(isinstance(obj,kind),'Wrong or missing asset type: '+path)
    return obj


def ingest(key, kind, properties):
    path = paths[key]
    fresh = not assets.does_asset_exist(path)
    if fresh:
        task = ue.AssetImportTask()
        task.set_editor_property('filename',str(root/rows[key]['source']))
        task.set_editor_property('destination_path',folder_for(path))
        task.set_editor_property('automated',True)
        task.set_editor_property('replace_existing',False)
        task.set_editor_property('save',False)
        tools.import_asset_tasks([task])
    obj = checked(path,kind)
    if not fresh:
        # Refuse same-name unrelated imports. Do not mutate existing packages.
        data=obj.get_editor_property('asset_import_data')
        require(data is not None,'No import provenance: '+path)
        original=Path(data.get_first_filename())
        require(original.is_file() and pipeline['digest'](original)==rows[key]['sha256'],
                'Review or relink original source: '+path)
    if fresh:
        for prop,value in properties.items():
            obj.set_editor_property(prop,value)
        require(assets.save_loaded_asset(obj,False),'Save failed: '+path)
    for prop,value in properties.items():
        require(obj.get_editor_property(prop)==value,'Review '+path+' property '+prop)
    return obj


def channel_suffix(channel):
    return suffix if suffix=='_8k' or channel in ('diff','nor_dx') else '_1k'

def build_surface(key):
    name = 'M_'+key
    path = paths[name]
    maps = {}
    for channel in ('diff','rough','nor_dx','ao')+(('metal',) if key+'_metal'+channel_suffix('metal') in rows else ()):
        settings = {'srgb': channel=='diff'}
        if suffix=='_8k':
            settings['max_texture_size']=4096 if channel in ('diff','nor_dx') else 2048
        if channel in ('nor_gl','nor_dx'):
            settings.update(compression_settings=ue.TextureCompressionSettings.TC_NORMALMAP,flip_green_channel=channel=='nor_gl')
        if channel in ('rough','ao','metal'):
            settings['compression_settings']=ue.TextureCompressionSettings.TC_MASKS
        maps[channel]=ingest(key+'_'+channel+channel_suffix(channel),ue.Texture2D,settings)
    if assets.does_asset_exist(path):
        return checked(path,ue.Material)
    mat = tools.create_asset(name,folder_for(path),ue.Material,ue.MaterialFactoryNew())
    require(mat is not None,'Material creation failed: '+path)
    def node(kind,x,y):
        return graph.create_material_expression(mat,kind,x,y)
    def link(a,b,pin):
        if not graph.connect_material_expressions(a,'',b,pin):
            raise RuntimeError(pin)
    uv = node(ue.MaterialExpressionTextureCoordinate,-1050,0)
    scale = node(ue.MaterialExpressionAppendVector,-800,300)
    for i, axis in enumerate(('TileU','TileV')):
        param = node(ue.MaterialExpressionScalarParameter,-1050,240+i*160)
        param.set_editor_property('parameter_name', axis)
        param.set_editor_property('default_value', 1.0)
        link(param,scale,'AB'[i])
    coords = node(ue.MaterialExpressionMultiply,-580,0)
    link(uv,coords,'A')
    link(scale,coords,'B')
    props = ue.MaterialProperty
    types = ue.MaterialSamplerType
    hookups=[
        ('diff',types.SAMPLERTYPE_COLOR,props.MP_BASE_COLOR),
        ('rough',types.SAMPLERTYPE_MASKS,props.MP_ROUGHNESS),
        ('nor_dx',types.SAMPLERTYPE_NORMAL,props.MP_NORMAL)]
    if 'metal' in maps:
        hookups.append(('metal',types.SAMPLERTYPE_MASKS,props.MP_METALLIC))
    hookups.append(('ao',types.SAMPLERTYPE_MASKS,props.MP_AMBIENT_OCCLUSION))
    # Use the continuous moisture field from the terrain mesh for all four PBR inputs.
    moisture=node(ue.MaterialExpressionVertexColor,-240,-400) if key=='forest_floor' else None
    for i,(channel,sampler,pin) in enumerate(hookups):
        sample = node(ue.MaterialExpressionTextureSample,-320,i*290)
        sample.set_editor_property('texture', maps[channel])
        sample.set_editor_property('sampler_type', sampler)
        link(coords,sample,'UVs')
        output='R' if channel in ('rough','ao','metal') else 'RGB'
        if moisture is not None:
            wet=node(ue.MaterialExpressionTextureSample,-320,i*440+200)
            wet.set_editor_property('texture',checked(paths['brown_mud_leaves_01_'+channel+channel_suffix(channel)],ue.Texture2D))
            wet.set_editor_property('sampler_type',sampler)
            link(coords,wet,'UVs')
            blend=node(ue.MaterialExpressionLinearInterpolate,90,i*340)
            for src,out,dest in ((sample,output,'A'),(wet,output,'B'),(moisture,'R','Alpha')):
                require(graph.connect_material_expressions(src,out,blend,dest),'Forest blend '+channel)
            sample,output=blend,''
            if channel=='nor_dx':
                normal=node(ue.MaterialExpressionNormalize,340,i*340)
                link(blend,normal,'')
                sample=normal
        if not graph.connect_material_property(sample,output,pin):
            raise RuntimeError(channel)
    graph.recompile_material(mat)
    require(assets.save_loaded_asset(mat,False),'Material save failed: '+path)
    return mat


def dependencies(package):
    registry=ue.AssetRegistryHelpers.get_asset_registry()
    opts=ue.AssetRegistryDependencyOptions()
    opts.set_editor_property('include_hard_package_references',True)
    opts.set_editor_property('include_soft_package_references',True)
    return {str(p) for p in registry.get_dependencies(package,opts) or []}


for key in rows:
    ingest(key,ue.SoundWave,{'looping':key in ('Canopy','Breakers')})

# Each GLB is self-contained and has exactly one mesh. Never merge imports into an existing folder.
scenery=runpy.run_path(str(root/'scenery.py'))
models,surfaces=scenery['catalogue'](root)
suffix=scenery['resolution'](surfaces)
if (root/'Masters/READY').is_file():
    suffix='_8k'
    masters=runpy.run_path(str(root/'masters.py'))
    for file,meta in masters['files']():
        require(masters['valid'](file,meta),'Invalid master: '+file.name)
        rows[file.stem]={'package':scenery['LIB']+'Textures/'+file.stem,
                         'source':str(file),'sha256':pipeline['digest'](file)}
else:
    rows.update(scenery['surface_rows'](root))
paths.update({key:r['package'] for key,r in rows.items() if key not in paths})
# Import the leaf litter before building the forest material that samples it.
for key in sorted(surfaces,key=lambda k:k=='forest_floor'):
    path=scenery['LIB']+'Materials/M_'+key
    paths['M_'+key]=path
    build_surface(key)
    expected={paths[key+'_'+c+channel_suffix(c)] for c in ('diff','rough','nor_dx','ao')}
    if key+'_metal'+channel_suffix('metal') in paths:expected.add(paths[key+'_metal'+channel_suffix('metal')])
    if key=='forest_floor':
        expected.update(paths['brown_mud_leaves_01_'+c+channel_suffix(c)] for c in ('diff','rough','nor_dx','ao'))
    require(expected<=dependencies(path),'Incomplete surface: '+key)

def import_model(key,info):
    folder=scenery['folder'](key).rstrip('/')
    package=folder+'/SM_'+key
    record=root/'Scenery'/'Receipts'/(key+'.json')
    if record.exists():
        checked(package,ue.StaticMesh)
        return
    require(not assets.does_directory_exist(folder) or not assets.list_assets(folder),
            'Inspect partial import before retry: '+folder)
    task=ue.AssetImportTask()
    for field,value in dict(filename=str(root/'Scenery'/('SM_'+key+'.glb')),
                            destination_path=folder_for(package),automated=True,
                            replace_existing=False,save=True).items():
        task.set_editor_property(field,value)
    tools.import_asset_tasks([task])
    loaded=[assets.load_asset(p) for p in assets.list_assets(folder)]
    meshes=[o for o in loaded if isinstance(o,ue.StaticMesh)]
    require(len(meshes)==1,'Expected one static mesh: '+folder)
    mesh=meshes[0]
    if not assets.does_asset_exist(package):
        require(assets.rename_loaded_asset(mesh,package),'Cannot normalize mesh path: '+key)
    require(checked(package,ue.StaticMesh)==mesh,key)
    slots=mesh.get_editor_property('static_materials')
    require(len(slots)>=info['materials'] and all(s.get_editor_property('material_interface') for s in slots),
            'Review missing material slots: '+key)
    require(any(isinstance(o,ue.Texture2D) for o in loaded),'Missing imported textures: '+key)
    require(assets.save_directory(folder,only_if_is_dirty=True,recursive=True),'Save failed: '+key)
    content=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir()))
    files={}
    for p in (content/folder[6:]).rglob('*.uasset'):
        ref='/Game/'+p.relative_to(content).with_suffix('').as_posix()
        obj=assets.load_asset(ref)
        require(isinstance(obj,(ue.StaticMesh,ue.MaterialInterface,ue.Texture2D)),'Unexpected asset: '+ref)
        files[ref]=pipeline['digest'](p)
    require(package in files,key)
    for ref in files:
        for dep in dependencies(ref):
            require(not dep.startswith('/Game/') or dep in files,'External game dependency: '+dep)
    record.parent.mkdir(exist_ok=True)
    record.write_text(json.dumps({'source':info['sha256'],'files':files},sort_keys=True,indent=2))

for key,info in models.items():
    import_model(key,info)
pipeline['check'](root)
receipt=os.environ.get('EXPEDITION_IMPORT_RECEIPT')
if receipt:
    Path(receipt).write_text('verified')
ue.log('Expedition import checks passed. Review compiled materials and meshes in the editor.')
