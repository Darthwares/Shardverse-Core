"""Run in UE after RoadMask.cpp and GroundCover.cpp. See docs/art-library.md."""
import unreal as u

root = '/Game/Bellwater/Surfaces'
lib = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
edit = u.MaterialEditingLibrary
task = u.AssetImportTask()
task.filename = '/tmp/T_LanternRoad.tga'
task.destination_path = root
task.automated = task.replace_existing = True
tools.import_asset_tasks([task])
mask = u.load_asset(root+'/T_LanternRoad')
if not mask or not task.imported_object_paths:
    raise RuntimeError('Missing road mask')
mask.set_editor_property('srgb',False)
mask.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_GRAYSCALE)
for axis in ('address_x','address_y'):
    mask.set_editor_property(axis,u.TextureAddress.TA_CLAMP)
assert lib.save_loaded_asset(mask,False)

# Keep the two scans and packed biome field available on a clean checkout.
for file,kind in (("T_Watershed.tga","MASKS"),
                  ("rock_face_03_Diffuse.jpg","DEFAULT"),("rock_face_03_nor_dx.jpg","NORMALMAP"),
                  ("forest_ground_04_Diffuse.jpg","DEFAULT"),("forest_ground_04_nor_dx.jpg","NORMALMAP")):
    task=u.AssetImportTask()
    task.filename='/tmp/BellwaterGround/'+file
    task.destination_path=root
    task.automated=task.replace_existing=True
    tools.import_asset_tasks([task])
    tex=u.load_asset(root+'/'+file.split('.')[0])
    if not tex or not task.imported_object_paths:
        raise RuntimeError('Missing terrain source '+file)
    tex.set_editor_property('compression_settings',getattr(u.TextureCompressionSettings,'TC_'+kind))
    tex.set_editor_property('srgb',kind=='DEFAULT')
    if kind=='MASKS':
        for axis in ('address_x','address_y'):
            tex.set_editor_property(axis,u.TextureAddress.TA_CLAMP)
    assert lib.save_loaded_asset(tex,False)

for name in ('M_Reach','M_ReachEconomy'):
    if lib.does_asset_exist(root+'/'+name):
        mat=u.load_asset(root+'/'+name)
        edit.delete_all_material_expressions(mat)
    else:
        mat=tools.create_asset(name,root,u.Material,u.MaterialFactoryNew())

    def node(kind,x,y,**settings):
        n=edit.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
        for key,value in settings.items():
            n.set_editor_property(key,value)
        return n

    def wire(src,dst,pin='',channel=''):
        if not edit.connect_material_expressions(src,channel,dst,pin):
            raise RuntimeError(f'Cannot wire {src} to {dst} {pin}')

    def output(src,key):
        assert edit.connect_material_property(src,'',getattr(u.MaterialProperty,'MP_'+key))

    def sample(asset,uv,y,sampler='COLOR'):
        s=node('TextureSample',-1300,y,texture=u.load_asset(root+'/'+asset),
               sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+sampler))
        wire(uv,s,'UVs')
        return s

    def mix(a,b,t,x,y):
        n=node('LinearInterpolate',x,y)
        wire(a,n,'A')
        wire(b,n,'B')
        wire(t,n,'Alpha')
        return n

    world=node('WorldPosition',-2600,0)
    xy=node('ComponentMask',-2320,0,r=True,g=True,b=False,a=False)
    wire(world,xy)

    def scale(k,y):
        uv=node('Multiply',-2070,y,const_b=k)
        wire(xy,uv,'A')
        return uv

    offset=node('Constant2Vector',-2080,-550,r=1664/2048,g=448/2048)
    address=node('Add',-1770,-380)
    wire(scale(1/204800,-360),address,'A')
    wire(offset,address,'B')
    road=sample('T_LanternRoad',address,-440,'LINEAR_GRAYSCALE')
    weight=node('ComponentMask',-975,-370,r=True,g=False,b=False,a=False)
    wire(road,weight)
    grass_uv=scale(1/290,20)
    stone_uv=scale(1/240,330)
    grass=sample('leafy_grass_Diffuse',grass_uv,-110)
    stone=sample('mossy_cobblestone_Diffuse',stone_uv,180)
    # Broad, irregular patches of cold green break up repeating meadow tiles.
    patch=sample('leafy_grass_Diffuse',scale(1/8000,-850),-850)
    green=node('ComponentMask',-990,-810,r=False,g=True,b=False,a=False)
    wire(patch,green)
    gain=node('Multiply',-820,-810,const_b=4.)
    wire(green,gain,'A')
    limit=node('Saturate',-680,-810)
    wire(gain,limit)
    tint=mix(node('Constant3Vector',-900,-630,constant=u.LinearColor(.39,.60,.55,1)),
             node('Constant3Vector',-900,-450,constant=u.LinearColor(1.02,1.12,.74,1)),limit,-450,-640)
    field=node('Multiply',-325,-235)
    wire(grass,field,'A')
    wire(tint,field,'B')
    # Pack geology, tree cover and broad lighting variation into a single lookup.
    origin=node('Constant2Vector',-2080,-1280,r=.5,g=.5)
    coords=node('Add',-1770,-1300)
    wire(scale(1/409600,-1420),coords,'A')
    wire(origin,coords,'B')
    cover=sample('T_Watershed',coords,-1420,'MASKS')
    def channel(key,y):
        pick=node('ComponentMask',-990,y,r=key=='r',g=key=='g',b=key=='b',a=False)
        wire(cover,pick)
        return pick
    rock=channel('r',-1500)
    wood=channel('g',-1380)
    light=channel('b',-1260)
    soil_uv=scale(1/320,1250)
    # Offset the scan along the large watershed features to break straight rows.
    drift=node('Multiply',-2050,2020)
    wire(node('Constant2Vector',-2370,2020,r=2.7,g=-1.64),drift,'A')
    wire(light,drift,'B')
    crag_uv=node('Add',-1650,1680)
    wire(scale(1/870,1780),crag_uv,'A')
    wire(drift,crag_uv,'B')
    soil=sample('forest_ground_04_Diffuse',soil_uv,1230)
    crag=sample('rock_face_03_Diffuse',crag_uv,1770)
    base=grass if name=='M_ReachEconomy' else field
    ground=mix(mix(base,soil,wood,20,-470),crag,rock,270,-530)
    shade=mix(node('Constant3Vector',-410,-1190,constant=u.LinearColor(.55,.68,.76,1)),
              node('Constant3Vector',-410,-1010,constant=u.LinearColor(1.22,1.09,.8,1)),light,-80,-1190)
    graded=node('Multiply',520,-600)
    wire(ground,graded,'A')
    wire(shade,graded,'B')
    output(mix(graded,stone,weight,780,-350),'BASE_COLOR')
    meadow=mix(sample('leafy_grass_nor_dx',grass_uv,520,'NORMAL'),
               sample('forest_ground_04_nor_dx',soil_uv,1480,'NORMAL'),wood,-760,690)
    face=mix(meadow,sample('rock_face_03_nor_dx',crag_uv,2030,'NORMAL'),rock,-480,820)
    normal=mix(face,sample('mossy_cobblestone_nor_dx',stone_uv,815,'NORMAL'),weight,-160,840)
    unit=node('Normalize',140,840)
    wire(normal,unit)
    if name=='M_Reach':
        output(unit,'NORMAL')
    output(node('Constant',-260,130,r=.85),'ROUGHNESS')
    edit.set_material_usage(mat,u.MaterialUsage.MATUSAGE_NANITE)
    assert lib.save_loaded_asset(mat,False)
    u.log('Reach material built '+name)

# Regenerating the surface graphs also removes their dynamic weather inputs.
from pathlib import Path
weather = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / 'Tools' / 'Squall.py'
exec(compile(weather.read_text(), str(weather), 'exec'), {'__name__': '__main__'})
