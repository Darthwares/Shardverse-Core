"""Import the orchard hive and its woven atlas."""
import unreal as u
root='/Game/Bellwater/Skep'
for file in ('Skep.glb','T_Skep.png'):
    task=u.AssetImportTask()
    task.filename='/tmp/BellwaterSkep/'+file
    task.destination_path=root
    task.automated=task.replace_existing=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if not task.imported_object_paths:
        raise RuntimeError('Import failed for '+file)
lib=u.EditorAssetLibrary
mesh=u.load_asset(root+'/Skep/StaticMeshes/Skep')
texture=u.load_asset(root+'/T_Skep')
box=mesh.get_bounding_box()
size=box.max-box.min
u.log(f'Skep bounds {box.min} {box.max} triangles {mesh.get_num_triangles(0)}')
if abs(size.x-123)>4 or abs(size.z-262)>4:
    raise RuntimeError('Unexpected hive dimensions')
if not isinstance(texture,u.Texture2D):
    raise RuntimeError('Missing straw atlas')
path=root+'/M_Skep'
edit=u.MaterialEditingLibrary
if lib.does_asset_exist(path):
    mat=u.load_asset(path)
    edit.delete_all_material_expressions(mat)
else:
    mat=u.AssetToolsHelpers.get_asset_tools().create_asset('M_Skep',root,u.Material,u.MaterialFactoryNew())
mat.set_editor_property('two_sided',True)
sample=edit.create_material_expression(mat,u.MaterialExpressionTextureSample,-400,0)
sample.set_editor_property('texture',texture)
assert edit.connect_material_property(sample,'',u.MaterialProperty.MP_BASE_COLOR)
edit.set_material_usage(mat,u.MaterialUsage.MATUSAGE_NANITE)
edit.set_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
mesh.set_material(0,mat)
settings=mesh.get_editor_property('nanite_settings')
settings.enabled=True
mesh.set_editor_property('nanite_settings',settings)
for obj in (texture,mat,mesh):
    assert lib.save_loaded_asset(obj,False)
u.log("Skep ready")
