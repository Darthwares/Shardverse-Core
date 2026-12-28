"""Stage ShoreFish.mjs output in /tmp/BellwaterFish before running in UE."""
import unreal as u
root='/Game/Bellwater/Vows'
for file in ('ShoreFish.glb','T_FishLagoon.tga','T_FishCoral.tga'):
    task=u.AssetImportTask()
    task.filename='/tmp/BellwaterFish/'+file
    task.destination_path=root
    task.automated=task.replace_existing=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if not task.imported_object_paths:
        raise RuntimeError('Import failed for '+file)
    for path in task.imported_object_paths:
        obj=u.load_asset(path)
        if isinstance(obj,u.StaticMesh):
            b=obj.get_bounding_box()
            u.log(f'Fish mesh {path} {b.min} {b.max} {obj.get_num_triangles(0)}')
        assert u.EditorAssetLibrary.save_loaded_asset(obj,False)

mesh=u.load_asset(root+'/ShoreFish/StaticMeshes/ShoreFish')
if not isinstance(mesh,u.StaticMesh):
    raise RuntimeError('Missing fish mesh at its runtime path')
box=mesh.get_bounding_box()
size=box.max-box.min
if not 53<size.x<60 or not 39<size.y<49 or abs(size.z-167)>2 or abs(box.max.z)>.1:
    raise RuntimeError('Unexpected fish scale, orientation or top seam')
for name in ('T_FishCoral','T_FishLagoon'):
    if not isinstance(u.load_asset(root+'/'+name),u.Texture2D):
        raise RuntimeError('Missing fish texture '+name)

import runpy
from pathlib import Path
tool=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Tools'/'VowMaterial.py'
runpy.run_path(str(tool))['bake']('Fish',('Lagoon','Coral'))
