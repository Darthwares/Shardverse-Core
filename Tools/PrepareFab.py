"""Run via Unreal's Python commandlet after installing the optional art packs.
Only update materials used with Bellwater's instanced scenery.
"""
import unreal as ue

assets = ue.EditorAssetLibrary
editing = ue.MaterialEditingLibrary
roots = ['/Game/Fab/Megascans', '/Game/StylizedProvencal', '/Game/StyleHex_Studio']
seen = set()
for root in roots:
    if not assets.does_directory_exist(root):
        continue
    for path in assets.list_assets(root, recursive=True, include_folder=False):
        if '/StaticMeshes/' not in path and not any(f'/SM_{part}' in path for part in (
            'Tree_Birch_1.', 'Tree_Broadleaf_1.', 'Fol_Plant_1.', 'Tree_Cypress.',
            'Barrel.', 'Jar_02.', 'Shrine.', 'House_Tower.', 'House_Barn.'
        )):
            continue
        mesh = ue.load_asset(path)
        if not isinstance(mesh, ue.StaticMesh):
            continue
        for slot in mesh.get_editor_property('static_materials'):
            mat = slot.material_interface
            while isinstance(mat, ue.MaterialInstance):
                mat = mat.get_editor_property('parent')
            if not mat or mat in seen or not mat.get_path_name().startswith(('/Game/Fab/', '/Game/StyleHex_Studio/', '/Game/StylizedProvencal/')):
                continue
            seen.add(mat)
            editing.set_material_usage(mat, ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
            if root == roots[0]:
                editing.set_material_usage(mat, ue.MaterialUsage.MATUSAGE_NANITE)
            assets.save_loaded_asset(mat, only_if_is_dirty=False)

# The sample's terrain virtual texture is empty in Bellwater. Derive a
# private material using the pack's own gradient, wind and alpha switches.
source = '/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Materials/Mat_Foliage/MI_Fol_Grass_Atlas'
target = '/Game/BellwaterLocal/Verge/MI_SaltGrass'
if assets.does_asset_exist(source) and not assets.does_asset_exist(target):
    parent = ue.load_asset(source)
    switches = {str(k) for k in editing.get_static_switch_parameter_names(parent)}
    settings = {'Use RVT as Base Color?': False, 'Use Global Settings?': False,
                'Use Top Color Gradient?': True, 'Use Blend Distance for Top Color?': False}
    if not settings.keys() <= switches:
        raise RuntimeError('Inspect changed grass switches ' + str(switches))
    local = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        'MI_SaltGrass', '/Game/BellwaterLocal/Verge', ue.MaterialInstanceConstant,
        ue.MaterialInstanceConstantFactoryNew())
    editing.set_material_instance_parent(local, parent)
    for key, value in settings.items():
        ue.log(f'Verge {key} {editing.get_material_instance_static_switch_parameter_value(parent,key)} -> {value}')
        editing.set_material_instance_static_switch_parameter_value(local, key, value)
    editing.update_material_instance(local)
    for key, value in settings.items():
        assert editing.get_material_instance_static_switch_parameter_value(local,key) == value
    assert assets.save_loaded_asset(local, False)
    ue.log('Private salt grass ready')
