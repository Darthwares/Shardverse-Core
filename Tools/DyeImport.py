"""Stage DyeLinen.mjs output in /tmp/BellwaterLinen before running in UE."""
import unreal as u
root='/Game/Bellwater/Vows'
for file in ('DyeLinen.glb','T_LinenBlue.tga','T_LinenRed.tga'):
    task=u.AssetImportTask()
    task.filename='/tmp/BellwaterLinen/'+file
    task.destination_path=root
    task.automated=task.replace_existing=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if not task.imported_object_paths:
        raise RuntimeError('Import failed for '+file)
    for path in task.imported_object_paths:
        obj=u.load_asset(path)
        if isinstance(obj,u.StaticMesh):
            b=obj.get_bounding_box()
            u.log(f'Linen mesh {path} {b.min} {b.max} {obj.get_num_triangles(0)}')
        assert u.EditorAssetLibrary.save_loaded_asset(obj,False)

mesh=u.load_asset(root+'/DyeLinen/StaticMeshes/DyeLinen')
if not isinstance(mesh,u.StaticMesh):
    raise RuntimeError('Missing cloth mesh at its runtime path')
box=mesh.get_bounding_box()
size=box.max-box.min
if abs(size.x-81)>1 or not 14<size.y<37 or abs(size.z-165)>3 or abs(box.max.z)>.1:
    raise RuntimeError('Unexpected cloth scale, orientation or top seam')
for name in ('T_LinenRed','T_LinenBlue'):
    if not isinstance(u.load_asset(root+'/'+name),u.Texture2D):
        raise RuntimeError('Missing cloth texture '+name)

import runpy
from pathlib import Path
tool=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Tools'/'VowMaterial.py'
runpy.run_path(str(tool))['bake']('Linen',('Blue','Red'))
