"""Small gold lights weave in and out of a hive without a per-frame CPU update."""
from pathlib import Path
import runpy
import unreal as u
vow=runpy.run_path(str(Path(__file__).with_name('VowMaterial.py')))
lib,edit,prop=vow['lib'],vow['edit'],vow['prop']
root='/Game/Bellwater/Skep'
name='M_Goldwing'
if lib.does_asset_exist(root+'/'+name):
    mat=u.load_asset(root+'/'+name)
    edit.delete_all_material_expressions(mat)
else:
    mat=vow['tools'].create_asset(name,root,u.Material,u.MaterialFactoryNew())
edit.set_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
node,connect,output,add,multiply=(vow[key] for key in ('node','connect','output','add','multiply'))
node.__globals__['mat']=mat
clock=node('Time',-2100,0)
seed=node('PerInstanceRandom',-2100,260)
offset=None
for i,(rate,amplitude) in enumerate(((.42,(36,0,6)),(.57,(0,37,0)),(.84,(0,0,21)),(2.3,(2,1,3)))):
    y=440*i
    speed=add(node('Constant',-1880,y,r=rate),multiply(seed,node('Constant',-2110,y+390,r=.16),-1870,y+220),-1650,y)
    phase=add(multiply(speed,clock,-1380,y),seed,-1160,y+90)
    swing=node('Sine',-950,y)
    connect(phase,swing,'')
    delta=multiply(swing,node('Constant3Vector',-960,y+185,constant=u.LinearColor(*amplitude,1)),-740,y)
    offset=add(offset,delta,-550+i*95,y-150) if offset else delta
output(offset,prop.MP_WORLD_POSITION_OFFSET)
output(node('Constant3Vector',-445,-290,constant=u.LinearColor(6.4,2.55,.13,1)),prop.MP_EMISSIVE_COLOR)
assert lib.save_loaded_asset(mat,False)
u.log("Goldwing ready")
