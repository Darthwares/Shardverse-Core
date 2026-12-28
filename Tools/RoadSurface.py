"""Run in UE after baking /tmp/T_LanternRoad.tga with RoadMask.cpp."""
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

name='M_Reach'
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
output(mix(field,stone,weight,-115,-205),'BASE_COLOR')
normal=mix(sample('leafy_grass_nor_dx',grass_uv,520,'NORMAL'),
           sample('mossy_cobblestone_nor_dx',stone_uv,815,'NORMAL'),weight,-720,540)
unit=node('Normalize',-360,540)
wire(normal,unit)
output(unit,'NORMAL')
output(node('Constant',-260,130,r=.85),'ROUGHNESS')
edit.set_material_usage(mat,u.MaterialUsage.MATUSAGE_NANITE)
assert lib.save_loaded_asset(mat,False)
u.log('Reach material built')
