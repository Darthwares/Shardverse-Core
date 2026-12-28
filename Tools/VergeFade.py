"""Copy our public foliage graphs for tile-specific culling, leaving gardens intact."""
import unreal as u
lib = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
prop = u.MaterialProperty
for source, name in (
    ('/Game/Bellwater/Bank/grass_medium_01/grass_medium_01/Materials/M_grass_medium_01','M_Rush'),
    ('/Game/Bellwater/Market/Finishes/M_Leaves','M_Frond'),
):
    path = '/Game/Bellwater/Surfaces/' + name
    if lib.does_asset_exist(path):
        raise RuntimeError('Inspect existing material before regenerating ' + path)
    graph = lib.duplicate_asset(source, path)
    mask = edit.get_material_property_input_node(graph, prop.MP_OPACITY_MASK)
    output = edit.get_material_property_input_node_output_name(graph, prop.MP_OPACITY_MASK)
    if not mask:
        raise RuntimeError('Missing alpha mask for ' + source)
    fade = edit.create_material_expression(graph, u.MaterialExpressionPerInstanceFadeAmount, -700, 670)
    mix = edit.create_material_expression(graph, u.MaterialExpressionMultiply, -390, 600)
    assert edit.connect_material_expressions(mask, output, mix, 'A')
    assert edit.connect_material_expressions(fade, '', mix, 'B')
    assert edit.connect_material_property(mix, '', prop.MP_OPACITY_MASK)
    edit.set_material_usage(graph, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    assert lib.save_loaded_asset(graph, False)
    u.log('Foliage fade saved ' + path)
