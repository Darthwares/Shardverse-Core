"""Build the offshore relief and an opaque sea with wind-driven water normals."""
import unreal as u
root='/Game/Bellwater/Sound'
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
for file in ('Skerries.glb','T_Strata.png','T_Swell.png'):
    task=u.AssetImportTask()
    task.filename='/tmp/BellwaterSound/'+file
    task.destination_path=root
    task.automated=task.replace_existing=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if not task.imported_object_paths:
        raise RuntimeError('Import failed for '+file)
mesh=u.load_asset(root+'/Skerries/StaticMeshes/Skerries')
strata=u.load_asset(root+'/T_Strata')
assert mesh and strata
u.log(f'Outer sound bounds {mesh.get_bounding_box()} triangles {mesh.get_num_triangles(0)}')
editor=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
build=editor.get_lod_build_settings(mesh,0)
build.set_editor_property('distance_field_resolution_scale',0.)
build.set_editor_property('recompute_normals',False)
editor.set_lod_build_settings(mesh,0,build)
settings=mesh.get_editor_property('nanite_settings')
settings.enabled=True
mesh.set_editor_property('nanite_settings',settings)
def material(name):
    if lib.does_asset_exist(root+'/'+name):
        mat=u.load_asset(root+'/'+name)
        edit.delete_all_material_expressions(mat)
    else:
        mat=u.AssetToolsHelpers.get_asset_tools().create_asset(name,root,u.Material,u.MaterialFactoryNew())
    edit.set_material_usage(mat,u.MaterialUsage.MATUSAGE_NANITE)
    return mat

def node(kind,x,y,**kwargs):
    n=edit.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
    for name,value in kwargs.items(): n.set_editor_property(name,value)
    return n

def wire(src,dst,key):
    assert edit.connect_material_expressions(src,'',dst,key),key

def output(src,key):
    assert edit.connect_material_property(src,'',getattr(u.MaterialProperty,'MP_'+key)),key

mat=material('M_Skerries')
mat.set_editor_property('two_sided',True)
output(node('TextureSample',-400,-200,texture=strata),'BASE_COLOR')
output(node('Constant',-300,140,r=.83),'ROUGHNESS')
mesh.set_material(0,mat)
for asset in (strata,mat,mesh):
    assert lib.save_loaded_asset(asset,False)

mat=material('M_Sound')
water=u.load_asset('/Engine/Functions/Engine_MaterialFunctions02/ExampleContent/Textures/water_n')
assert water
waves=node('Add',-580,460)
for i,(size,speed) in enumerate(((830.,.011),(12900.,-.061))):
    y=400*i+350
    uv=node('TextureCoordinate',-1430,y,u_tiling=size,v_tiling=size*1.7)
    motion=node('Panner',-1180,y,speed_x=speed,speed_y=.008)
    wire(uv,motion,'Coordinate')
    sample=node('TextureSample',-940,y,texture=water,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    wire(motion,sample,'UVs')
    wire(sample,waves,'B' if i else 'A')
normal=node('Normalize',-355,460)
wire(waves,normal,'')
output(normal,'NORMAL')
angle=node('Fresnel',-950,-170,exponent=3.)
blend=node('LinearInterpolate',-425,-350)
wire(node('Constant3Vector',-830,-600,constant=u.LinearColor(.009,.075,.096,1)),blend,'A')
wire(node('Constant3Vector',-830,-410,constant=u.LinearColor(.112,.244,.295,1)),blend,'B')
wire(angle,blend,'Alpha')
foam=u.load_asset(root+'/T_Swell')
texcoord=node('TextureCoordinate',-1770,-1030,u_tiling=84.,v_tiling=111.)
drift=node('Panner',-1470,-1030,speed_x=.0008,speed_y=.00064)
wire(texcoord,drift,'Coordinate')
whitecaps=node('TextureSample',-1170,-1030,texture=foam)
wire(drift,whitecaps,'UVs')
weight=node('Multiply',-885,-1030,const_b=2.15)
wire(whitecaps,weight,'A')
gain=node('Add',-625,-1030,const_b=.66)
wire(weight,gain,'A')
paint=node('Multiply',-180,-445)
wire(gain,paint,'A')
wire(blend,paint,'B')
output(paint,'BASE_COLOR')
assert lib.save_loaded_asset(foam,False)
output(node('Constant',-320,30,r=.3),'ROUGHNESS')
assert lib.save_loaded_asset(mat,False)
u.log('Outer sound ready')
