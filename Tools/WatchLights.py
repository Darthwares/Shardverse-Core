"""Import the High Watch lanterns after SkepImport.py."""
import unreal as u
root='/Game/Bellwater/Watch'
task=u.AssetImportTask()
task.filename='/tmp/BellwaterLights/NameRail.glb'
task.destination_path=root
task.automated=task.replace_existing=True
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
assert task.imported_object_paths
mesh=u.load_asset(root+'/NameRail/StaticMeshes/NameRail')
material=u.load_asset('/Game/Bellwater/Skep/M_Skep')
assert mesh and material
box=mesh.get_bounding_box()
size=box.max-box.min
u.log(f'Watch bounds {box.min} {box.max} triangles {mesh.get_num_triangles(0)}')
assert 380<size.y<410 and 220<size.z<245
mesh.set_material(0,material)
settings=mesh.get_editor_property('nanite_settings')
settings.enabled=True
mesh.set_editor_property('nanite_settings',settings)
assert u.EditorAssetLibrary.save_loaded_asset(mesh,False)
u.log('NameRail ready')
