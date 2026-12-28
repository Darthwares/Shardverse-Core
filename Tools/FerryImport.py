"""Import the ferry from /tmp/BellwaterFerry and bind the painted hull."""
import unreal as u
root='/Game/Bellwater/Ferry'
for file in ('Keel.glb','T_Keel.tga'):
    task=u.AssetImportTask()
    task.filename='/tmp/BellwaterFerry/'+file
    task.destination_path=root
    task.automated=task.replace_existing=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if not task.imported_object_paths:
        raise RuntimeError('Import failed for '+file)
lib=u.EditorAssetLibrary
mesh=u.load_asset(root+'/Keel/StaticMeshes/Keel')
texture=u.load_asset(root+'/T_Keel')
box=mesh.get_bounding_box()
size=box.max-box.min
u.log(f'Keel bounds {box.min} {box.max} triangles {mesh.get_num_triangles(0)}')
if abs(size.x-1100)>1 or abs(size.y-377)>2 or abs(size.z-276)>2:
    raise RuntimeError('Unexpected hull dimensions')
if not isinstance(texture,u.Texture2D):
    raise RuntimeError('Missing eye paint')
path=root+'/M_Keel'
edit=u.MaterialEditingLibrary
if lib.does_asset_exist(path):
    mat=u.load_asset(path)
    edit.delete_all_material_expressions(mat)
else:
    mat=u.AssetToolsHelpers.get_asset_tools().create_asset('M_Keel',root,u.Material,u.MaterialFactoryNew())
mat.set_editor_property('two_sided',True)
sample=edit.create_material_expression(mat,u.MaterialExpressionTextureSample,-400,0)
sample.set_editor_property('texture',texture)
wood=edit.create_material_expression(mat,u.MaterialExpressionTextureSample,-400,-270)
wood.set_editor_property('texture',u.load_asset('/Game/Bellwater/Surfaces/wood_table_001_Diffuse'))
grain=edit.create_material_expression(mat,u.MaterialExpressionTextureCoordinate,-740,-270)
grain.set_editor_property('u_tiling',4.)
assert edit.connect_material_expressions(grain,'',wood,'UVs')
face=edit.create_material_expression(mat,u.MaterialExpressionTwoSidedSign,-660,310)
front=edit.create_material_expression(mat,u.MaterialExpressionSaturate,-390,310)
assert edit.connect_material_expressions(face,'',front,'')
colour=edit.create_material_expression(mat,u.MaterialExpressionLinearInterpolate,-145,-110)
for src,pin in ((wood,'A'),(sample,'B'),(front,'Alpha')):
    assert edit.connect_material_expressions(src,'',colour,pin)
assert edit.connect_material_property(colour,'',u.MaterialProperty.MP_BASE_COLOR)
edit.set_material_usage(mat,u.MaterialUsage.MATUSAGE_NANITE)
mesh.set_material(0,mat)
# Preserve the hollow interior for the spring arm and visibility traces.
body=mesh.get_editor_property("body_setup")
body.set_editor_property("collision_trace_flag",u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
body.set_editor_property("double_sided_geometry",True)
editor=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
for section in range(mesh.get_num_sections(0)):
    editor.enable_section_collision(mesh,True,0,section)
    assert editor.is_section_collision_enabled(mesh,0,section)
for obj in (texture,mat,mesh):
    assert lib.save_loaded_asset(obj,False)
