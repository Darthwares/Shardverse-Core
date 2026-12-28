"""Stage VowCloth.mjs output in /tmp/BellwaterVows before running in UE."""
import unreal as u
root='/Game/Bellwater/Vows'
for file in ('VowCloth.glb','T_VowIndigo.tga','T_VowMadder.tga'):
    task=u.AssetImportTask()
    task.filename='/tmp/BellwaterVows/'+file
    task.destination_path=root
    task.automated=task.replace_existing=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if not task.imported_object_paths:
        raise RuntimeError('Import failed for '+file)
    for path in task.imported_object_paths:
        obj=u.load_asset(path)
        if isinstance(obj,u.StaticMesh):
            b=obj.get_bounding_box()
            u.log(f'Veil mesh {path} {b.min} {b.max} {obj.get_num_triangles(0)}')
        assert u.EditorAssetLibrary.save_loaded_asset(obj,False)

mesh=u.load_asset(root+'/VowCloth/StaticMeshes/VowCloth')
if not isinstance(mesh,u.StaticMesh):
    raise RuntimeError('Missing cloth mesh at its runtime path')
box=mesh.get_bounding_box()
size=box.max-box.min
if abs(size.x-82)>1 or abs(size.y-16)>2 or abs(size.z-158)>1 or abs(box.max.z)>.1:
    raise RuntimeError('Unexpected cloth scale, orientation or top seam')
for name in ('T_VowMadder','T_VowIndigo'):
    if not isinstance(u.load_asset(root+'/'+name),u.Texture2D):
        raise RuntimeError('Missing cloth texture '+name)
