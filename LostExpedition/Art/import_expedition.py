"""Unreal 5.5 editor import. Preserve existing packages and verify the resulting library."""
import json
import os
from pathlib import Path
import runpy
import unreal as ue

root = Path(__file__).resolve().parent
pipeline = runpy.run_path(str(root/'asset_pipeline.py'))
rows, header = pipeline['check']()
require = pipeline['require']
require(pipeline['HEADER'].read_text()==header, 'Runtime paths need regeneration')
tools = ue.AssetToolsHelpers.get_asset_tools()
assets = ue.EditorAssetLibrary
graph = ue.MaterialEditingLibrary
paths = {key:r['package'] for key,r in rows.items()}
paths.update({'M_'+s:pipeline['material'](s) for s in pipeline['SURFACES']})
paths = {key:pipeline['resolve'](value,assets.does_asset_exist) for key,value in paths.items()}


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


def build_surface(key,extra=False,suffix='_1k'):
    name = 'M_'+key
    path = paths[name]
    maps = {}
    for channel in (('diff','rough','nor_dx','ao') if extra else pipeline['CHANNELS']):
        settings = {'srgb': channel=='diff'}
        if channel in ('nor_gl','nor_dx'):
            settings.update(compression_settings=ue.TextureCompressionSettings.TC_NORMALMAP,flip_green_channel=channel=='nor_gl')
        if channel in ('rough','ao'):
            settings['compression_settings']=ue.TextureCompressionSettings.TC_MASKS
        if suffix=='_8k':
            settings['max_texture_size']=4096 if channel in ('diff','nor_dx') else 2048
        maps[channel]=ingest(key+'_'+channel+suffix,ue.Texture2D,settings)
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
        ('nor_dx' if extra else 'nor_gl',types.SAMPLERTYPE_NORMAL,props.MP_NORMAL)]
    if extra:
        hookups.append(('ao',types.SAMPLERTYPE_MASKS,props.MP_AMBIENT_OCCLUSION))
    for i,(channel,sampler,pin) in enumerate(hookups):
        sample = node(ue.MaterialExpressionTextureSample,-320,i*290)
        sample.set_editor_property('texture', maps[channel])
        sample.set_editor_property('sampler_type', sampler)
        link(coords,sample,'UVs')
        if not graph.connect_material_property(sample,'R' if channel in ('rough','ao') else 'RGB',pin):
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


for name,row in rows.items():
    if row['source'].endswith('.wav'):
        ingest(name,ue.SoundWave,{'looping':name in pipeline['LOOPS']})
for surface in pipeline['SURFACES']:
    mat=build_surface(surface)
    names={str(n) for n in graph.get_scalar_parameter_names(mat)}
    require({'TileU','TileV'}<=names,'Missing tiling parameters: '+surface)
    expected={paths[surface+'_'+c+'_1k'] for c in pipeline['CHANNELS']}
    require(expected<=dependencies(paths['M_'+surface]),'Check texture references: '+surface)

for package,review in json.loads((root/'ReviewedProps.json').read_text()).items():
    mesh=checked(package,ue.StaticMesh)
    require(all(m.get_editor_property('material_interface') for m in mesh.get_editor_property('static_materials'))
            and len(mesh.get_editor_property('static_materials'))>0,'Unassigned materials: '+package)
    for dependency in review['packages']:
        require(assets.does_asset_exist(dependency),dependency)
        for ref in dependencies(dependency):
            if not ref.startswith(('/Engine/','/Script/')):
                require(ref in review['packages'],'Undeclared dependency: '+ref)

scenery=runpy.run_path(str(root/'scenery.py'))
models,_=scenery['catalogue'](root)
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
pipeline['check']()
runpy.run_path(str(root/'namarra.py'))['install'](root,paths,rows,build_surface,dependencies)
receipt=os.environ.get('EXPEDITION_IMPORT_RECEIPT')
if receipt:
    Path(receipt).write_text('verified')
ue.log('Expedition import checks passed. Review compiled materials and meshes in the editor.')
