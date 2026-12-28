"""Import the signal tower and centred sail wheel after SkepImport.py."""
import unreal as u

for name in ('SignalHouse', 'SignalSails'):
    task = u.AssetImportTask()
    task.filename = '/tmp/BellwaterMill/' + name + '.glb'
    task.destination_path = '/Game/Bellwater/Watch'
    task.automated = task.replace_existing = True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if not task.imported_object_paths:
        raise RuntimeError('Failed import ' + name)
    mesh = u.load_asset(f'/Game/Bellwater/Watch/{name}/StaticMeshes/{name}')
    material = u.load_asset('/Game/Bellwater/Skep/M_Skep')
    box = mesh.get_bounding_box()
    size = box.max - box.min
    u.log(f'{name} bounds {box.min} {box.max} triangles {mesh.get_num_triangles(0)}')
    wheel = name == 'SignalSails'
    if not material or not (1170 < size.z < 1250 if wheel else 1650 < size.z < 1750):
        raise RuntimeError('Check scale and material for ' + name)
    if wheel and (abs(box.max.y + box.min.y) > 1 or abs(box.max.z + box.min.z) > 1):
        raise RuntimeError('Off-centre sails')
    mesh.set_material(0, material)
    settings = mesh.get_editor_property('nanite_settings')
    settings.enabled = not wheel
    mesh.set_editor_property('nanite_settings', settings)
    if not u.EditorAssetLibrary.save_loaded_asset(mesh, False):
        raise RuntimeError('Could not save ' + name)
    u.log(name + ' ready')
