"""Bake both two-sided wedding cloth materials after VowImport."""
import unreal as u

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

def multiply(a,b,x,y):
    op=node('Multiply',x,y)
    connect(a,op,'A')
    connect(b,op,'B')
    return op

def add(a,b,x,y):
    op=node('Add',x,y)
    connect(a,op,'A')
    connect(b,op,'B')
    return op

def bake(prefix, colours):
    global mat
    dyes={name:u.load_asset('/Game/Bellwater/Vows/T_'+prefix+name) for name in colours}
    if not all(isinstance(texture,u.Texture2D) for texture in dyes.values()):
        raise RuntimeError('Import both cloth textures first')
    for dye,texture in dyes.items():
        name='M_'+prefix+dye
        if lib.does_asset_exist(root+name):
            mat=u.load_asset(root+name)
            edit.delete_all_material_expressions(mat)
        else:
            mat=tools.create_asset(name,root[:-1],u.Material,u.MaterialFactoryNew())
        mat.set_editor_property('two_sided',True)
        mat.set_editor_property('max_world_position_offset_displacement',30.)
        edit.set_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
        edit.set_material_usage(mat,u.MaterialUsage.MATUSAGE_NANITE)
        cloth=node('TextureSample',-850,-700,texture=texture)
        output(cloth,prop.MP_BASE_COLOR)
        output(multiply(cloth,node('Constant',-750,-390,r=.07),-440,-480),prop.MP_EMISSIVE_COLOR)
        output(node('Constant',-370,-260,r=.78),prop.MP_ROUGHNESS)
        # Top seam stays pinned. Phase delay sends each wave down the pleats.
        v=node('ComponentMask',-1840,430,r=False,g=True,b=False,a=False)
        connect(node('TextureCoordinate',-2090,430),v,'')
        clock=multiply(node('Time',-2120,-120),node('Constant',-2110,20,r=.47),-1850,-100)
        phase=add(clock,node('PerInstanceRandom',-1870,170),-1550,-90)
        lag=multiply(v,node('Constant',-1840,610,r=-.69),-1530,400)
        sine=node('Sine',-1050,70)
        connect(add(phase,lag,-1270,40),sine,'')
        wind=multiply(sine,node('Constant3Vector',-1070,260,constant=u.LinearColor(-12,15,2,1)),-795,110)
        output(multiply(wind,multiply(v,v,-868,570),-450,210),prop.MP_WORLD_POSITION_OFFSET)
        assert lib.save_loaded_asset(mat,False)


if __name__ == '__main__':
    bake('Vow',('Indigo','Madder'))
