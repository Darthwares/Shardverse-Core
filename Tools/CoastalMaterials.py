import unreal as u
e=u.MaterialEditingLibrary
def start(name):
    root='/Game/Bellwater/Surfaces'
    if u.EditorAssetLibrary.does_asset_exist(root+'/'+name):
        material=u.load_asset(root+'/'+name)
        e.delete_all_material_expressions(material)
        return material
    return u.AssetToolsHelpers.get_asset_tools().create_asset(name,root,u.Material,u.MaterialFactoryNew())
m=start('M_Inundation')
m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property('translucency_lighting_mode',u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
def node(kind,x,y,**kwargs):
    n=e.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
    for name,value in kwargs.items(): n.set_editor_property(name,value)
    return n
def wire(a,b,key):
    assert e.connect_material_expressions(a,'',b,key),key
def output(a,key):
    assert e.connect_material_property(a,'',getattr(u.MaterialProperty,'MP_'+key)),key
tex=u.load_asset('/Engine/Functions/Engine_MaterialFunctions02/ExampleContent/Textures/water_n')
assert tex
add=node('Add',-520,450)
for i,(tiling,speed) in enumerate([(18,.025),(32,-.015)]):
    y=200+350*i
    uv=node('TextureCoordinate',-1300,y,u_tiling=tiling,v_tiling=tiling*.763)
    pan=node('Panner',-1100,y,speed_x=speed,speed_y=.017)
    wire(uv,pan,'Coordinate')
    sample=node('TextureSample',-860,y,texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    wire(pan,sample,'UVs')
    wire(sample,add,['A','B'][i])
normal=node('Normalize',-280,450)
wire(add,normal,'')
output(normal,'NORMAL')
output(node('Constant3Vector',-420,-450,constant=u.LinearColor(.013,.113,.118,1)),'BASE_COLOR')
output(node('Constant',-320,-240,r=.16),'ROUGHNESS')
angle=node('Fresnel',-930,10)
tint=node('LinearInterpolate',-620,10,const_a=.43,const_b=.83)
wire(angle,tint,'Alpha')
depth=node('DepthFade',-350,10,fade_distance_default=48.)
wire(tint,depth,'Opacity')
output(depth,'OPACITY')
assert u.EditorAssetLibrary.save_loaded_asset(m,False)

m=start('M_Lantern')
e.set_material_usage(m,u.MaterialUsage.MATUSAGE_NANITE)
output(node('Constant3Vector',-380,-170,constant=u.LinearColor(.55,.26,.05,1)),'BASE_COLOR')
output(node('Constant3Vector',-380,80,constant=u.LinearColor(3.2,1.14,.23,1)),'EMISSIVE_COLOR')
e.set_material_usage(m,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
assert u.EditorAssetLibrary.save_loaded_asset(m,False)
