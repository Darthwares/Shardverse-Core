"""Build the rain material and install the rain response after a terrain rebake."""
import unreal as u
from pathlib import Path

root = '/Game/Bellwater/Surfaces/'
lib = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
prop = u.MaterialProperty

def node(kind, x, y, **options):
    result = edit.create_material_expression(mat, getattr(u,'MaterialExpression'+kind), x, y)
    for key,value in options.items():
        result.set_editor_property(key,value)
    return result

def connect(src,dst,pin):
    if not edit.connect_material_expressions(src,'',dst,pin):
        raise ValueError(f'Cannot connect {src} to {dst}.{pin}')

def output(src,key):
    if not edit.connect_material_property(src,'',key):
        raise ValueError(str(key))

def parameter(label,x,y):
    return node('ScalarParameter',x,y,parameter_name=label,default_value=0.)

def multiply(a,b,x,y):
    op=node('Multiply',x,y)
    connect(a,op,'A')
    connect(b,op,'B')
    return op

name='M_Squall'
if lib.does_asset_exist(root+name):
    mat=u.load_asset(root+name)
    edit.delete_all_material_expressions(mat)
else:
    mat=tools.create_asset(name,root[:-1],u.Material,u.MaterialFactoryNew())
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property('two_sided',True)
mat.set_editor_property('max_world_position_offset_displacement',2100.)
edit.set_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
# Wrap around a world-anchored cell. All four vertices share one phase,
# so crossing a boundary cannot stretch a streak across the screen.
def vector(x,y,z,row):
    return node('Constant3Vector',-2380,row,constant=u.LinearColor(x,y,z,1))
seed=multiply(node('PerInstanceRandom',-2390,-1330),vector(137.3,73.7,19.1,-1180),-2020,-1300)
speed=multiply(node('Time',-2390,-950),vector(288/2400,-144/2400,-1,-800),-2020,-920)
phase=node('Add',-1780,-1240)
connect(seed,phase,'A')
connect(speed,phase,'B')
local=node('Subtract',-1530,-1200)
connect(phase,local,'A')
connect(node('VectorParameter',-1830,-670,parameter_name='CellPhase',default_value=u.LinearColor(0,0,0,1)),local,'B')
cycle=node('Frac',-1300,-1150)
connect(local,cycle,'')
centre=node('Subtract',-1090,-1100,const_b=.5)
connect(cycle,centre,'A')
offset=multiply(centre,vector(2400,2400,1440,-1550),-870,-1000)
output(offset,prop.MP_WORLD_POSITION_OFFSET)
# Fade each axis before the wrap and soften intersections with opaque surfaces.
edge=node('Abs',-850,-720)
connect(centre,edge,'')
largest=node('Max',-610,-680)
def channel(key,y):
    mask=node('ComponentMask',-830,y,r=key=='r',g=key=='g',b=key=='b',a=False)
    connect(edge,mask,'')
    return mask
connect(channel('r',-500),largest,'A')
connect(channel('g',-380),largest,'B')
extent=node('Max',-400,-650)
connect(largest,extent,'A')
connect(channel('b',-260),extent,'B')
margin=node('Subtract',-200,-650,const_a=.5)
connect(extent,margin,'B')
ramp=node('Multiply',0,-650,const_b=12.)
connect(margin,ramp,'A')
weight=node('Saturate',220,-650)
connect(ramp,weight,'')
blend=node('VertexInterpolator',450,-650)
connect(weight,blend,'')
# The long axis of the plane follows the wind. Feather both axes.
uv=node('TextureCoordinate',-2350,-80)
centred=node('Subtract',-2130,-80,const_b=.5)
connect(uv,centred,'A')
radius=node('DotProduct',-1920,-80)
connect(centred,radius,'A')
connect(centred,radius,'B')
fall=node('Multiply',-1680,-80,const_b=4.)
connect(radius,fall,'A')
soft=node('OneMinus',-1440,-80)
connect(fall,soft,'')
profile=node('Saturate',-1240,-80)
connect(soft,profile,'')
near=node('Subtract',-1590,280,const_b=135.)
connect(node('PixelDepth',-1820,280),near,'A')
gain=node('Multiply',-1370,280,const_b=.004)
connect(near,gain,'A')
fade=node('Saturate',-1150,280)
connect(gain,fade,'')
alpha=multiply(profile,fade,-905,0)
strength=parameter('Downpour',-860,250)
opaque=node('DepthFade',-580,350,fade_distance_default=45.)
filtered=multiply(multiply(alpha,strength,-530,50),opaque,-230,50)
# Follow falling water backwards to the ferry rail. Only hide the rain
# beneath the boat, including the slight drift beyond its leeward side.
relative=node('Subtract',-320,900)
connect(node('WorldPosition',-900,700),relative,'A')
connect(node('VectorParameter',-900,1010,parameter_name='FerryRail',
             default_value=u.LinearColor(0,0,-100000,1)),relative,'B')
mask=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Source/Shardverse/FerryRain.inl'
cover=node('Custom',190,850,output_type=u.CustomMaterialOutputType.CMOT_FLOAT1,
           description='Last Ferry rain shadow',inputs=[],code="""
float2 AcrossAxis=float2(-Axis.y,Axis.x);
float Along=dot(Delta.xy,Axis.xy);
float Across=dot(Delta.xy,AcrossAxis);
float Height=Delta.z;
float DriftX=dot(float2(-.2,.1),Axis.xy);
float DriftY=dot(float2(-.2,.1),AcrossAxis);
"""+mask.read_text())
for pin,source in (('Delta',relative),('Axis',node('VectorParameter',-300,1200,
        parameter_name='FerryAxis',default_value=u.LinearColor(1,0,0,1)))):
    edit.add_custom_input(cover,pin)
    connect(source,cover,pin)
output(multiply(multiply(filtered,blend,690,50),cover,905,130),prop.MP_OPACITY)
output(node('Constant3Vector',-540,-215,constant=u.LinearColor(.86,1.12,1.42,1)),prop.MP_EMISSIVE_COLOR)
assert lib.save_loaded_asset(mat,False)
u.log('Squall material saved')

for surface in ('M_Reach','M_ReachEconomy','M_Lane'):
    mat=u.load_asset(root+surface)
    if 'RainWetness' in [str(n) for n in edit.get_scalar_parameter_names(mat)]:
        continue
    base=edit.get_material_property_input_node(mat,prop.MP_BASE_COLOR)
    dry=edit.get_material_property_input_node(mat,prop.MP_ROUGHNESS)
    if not base or not dry:
        raise RuntimeError('Missing source inputs for '+surface)
    wet=parameter('RainWetness',900,-830)
    factor=node('LinearInterpolate',1170,-770,const_a=1.,const_b=.56)
    connect(wet,factor,'Alpha')
    output(multiply(base,factor,1470,-515),prop.MP_BASE_COLOR)
    slick=node('LinearInterpolate',1510,-230,const_b=.33 if surface!='M_Lane' else .24)
    connect(dry,slick,'A')
    connect(wet,slick,'Alpha')
    output(slick,prop.MP_ROUGHNESS)
    assert lib.save_loaded_asset(mat,False)
    u.log('Wet response saved '+surface)
