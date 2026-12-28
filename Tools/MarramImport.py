"""Build the public wind-driven grass from /tmp/BellwaterMarram/Marram.glb."""
import unreal as u
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
root='/Game/Bellwater/Bank'
task=u.AssetImportTask()
task.filename='/tmp/BellwaterMarram/Marram.glb'
task.destination_path=root
task.automated=task.replace_existing=True
tools.import_asset_tasks([task])
assert task.imported_object_paths
mesh=u.load_asset(root+'/Marram/StaticMeshes/Marram')
assert mesh and mesh.get_num_triangles(0)==120
settings=mesh.get_editor_property('nanite_settings')
settings.enabled=False
mesh.set_editor_property('nanite_settings',settings)
if lib.does_asset_exist(root+'/M_Marram'):
    mat=u.load_asset(root+'/M_Marram')
    edit.delete_all_material_expressions(mat)
else:
    mat=tools.create_asset('M_Marram',root,u.Material,u.MaterialFactoryNew())
mat.set_editor_property('two_sided',True)
mat.set_editor_property('tangent_space_normal',False)
edit.set_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)

def node(kind,x,y,**props):
    n=edit.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
    for k,v in props.items():
        n.set_editor_property(k,v)
    return n

def link(src,dest,pin=''):
    assert edit.connect_material_expressions(src,'',dest,pin),pin

def op(kind,x,y,a,b):
    n=node(kind,x,y)
    link(a,n,'A')
    link(b,n,'B')
    return n

def tint(x,y,r,g,b):
    return node('Constant3Vector',x,y,constant=u.LinearColor(r,g,b,1))

def out(src,key):
    assert edit.connect_material_property(src,'',getattr(u.MaterialProperty,'MP_'+key)),key

uv=node('TextureCoordinate',-1980,0)
shade=node('ComponentMask',-1740,-360,r=True,g=False)
height=node('ComponentMask',-1740,-130,r=False,g=True)
link(uv,shade)
link(uv,height)
patch=node('PerInstanceRandom',-1750,150)
hue=op('Multiply',-1450,-300,patch,shade)
tip=op('LinearInterpolate',-1070,-560,tint(-1360,-730,.165,.244,.054),tint(-1360,-535,.52,.384,.095))
link(hue,tip,'Alpha')
grass=op('LinearInterpolate',-680,-390,tint(-990,-330,.07,.092,.024),tip)
link(height,grass,'Alpha')
out(grass,'BASE_COLOR')
out(node('Constant',-400,-680,r=.86),'ROUGHNESS')
# UE uses world-space normals as supplied on both sides of an opaque leaf.
out(tint(-400,-150,0,0,1),'NORMAL')
# Independent phase per tuft with stationary roots. Sink the whole tuft
# through the terrain over its final metres without an opacity mask.
time=op('Multiply',-1420,405,node('Time',-1700,330),node('Constant',-1690,530,r=.46))
wave=node('Sine',-960,340)
link(op('Add',-1170,310,time,patch),wave)
motion=op('Multiply',-750,315,wave,op('Multiply',-1200,52,height,height))
wind=op('Multiply',-530,290,motion,tint(-788,520,4.8,2.5,0))
visibility=node('PerInstanceFadeAmount',-1600,800)
fade=node('OneMinus',-1330,800)
link(visibility,fade)
# Ease into the drop and suppress movement as blades recede. One metre
# of vertical motion is unnecessary even for the tallest tuft in the pool.
drop=op('Multiply',-1080,840,fade,fade)
sink=op('Multiply',-570,785,drop,tint(-832,1000,0,0,-61))
out(op('Add',-205,480,op('Multiply',-351,254,wind,visibility),sink),'WORLD_POSITION_OFFSET')
mesh.set_material(0,mat)
for asset in (mat,mesh):
    assert lib.save_loaded_asset(asset,False)
u.log('Marram ready')
