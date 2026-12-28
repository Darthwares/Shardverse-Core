"""Import the folio from /tmp/BellwaterRegister and bind the painted pages."""
import unreal as u
root='/Game/Bellwater/Register'
for file in ('Folio.glb','T_Register.png','T_Ink.png'):
    task=u.AssetImportTask()
    task.filename='/tmp/BellwaterRegister/'+file
    task.destination_path=root
    task.automated=task.replace_existing=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if not task.imported_object_paths:
        raise RuntimeError('Import failed for '+file)
lib=u.EditorAssetLibrary
mesh=u.load_asset(root+'/Folio/StaticMeshes/Folio')
texture=u.load_asset(root+'/T_Ink')
box=mesh.get_bounding_box()
size=box.max-box.min
u.log(f'Folio bounds {box.min} {box.max} triangles {mesh.get_num_triangles(0)}')
if not isinstance(texture,u.Texture2D):
    raise RuntimeError('Missing page texture')
path=root+'/M_Folio'
edit=u.MaterialEditingLibrary
if lib.does_asset_exist(path):
    mat=u.load_asset(path)
    edit.delete_all_material_expressions(mat)
else:
    mat=u.AssetToolsHelpers.get_asset_tools().create_asset('M_Folio',root,u.Material,u.MaterialFactoryNew())
mat.set_editor_property('two_sided',True)
sample=edit.create_material_expression(mat,u.MaterialExpressionTextureSample,-400,0)
sample.set_editor_property('texture',texture)
assert edit.connect_material_property(sample,'',u.MaterialProperty.MP_BASE_COLOR)
edit.set_material_usage(mat,u.MaterialUsage.MATUSAGE_NANITE)
mesh.set_material(0,mat)
for obj in (u.load_asset(root+'/T_Register'),texture,mat,mesh):
    assert lib.save_loaded_asset(obj,False)
