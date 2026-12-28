"""Open an existing private character or create the initial editable source."""
import unreal

if not unreal.MetaHumanGeneratorSubsystemWrapper.is_optional_content_installed():
    raise RuntimeError("MetaHuman Creator Core Data is missing or incomplete")

def design_nera(hero):
    """First creation only. Use the installed Creator wardrobe and editable materials."""
    collection = hero.internal_collection
    instance = collection.default_instance
    items = {}
    for slot, asset in (
        ("Outfits", "Clothing/WI_DefaultGarment"),
        ("Hair", "Grooms/Bindings/Hair/WI_Hair_L_StraightBangs"),
    ):
        garment = unreal.load_asset("/MetaHumanCharacter/Optional/" + asset)
        if not garment:
            raise RuntimeError("Missing Creator wardrobe item " + asset)
        key = collection.try_add_item_from_wardrobe_item(slot, garment)
        selection = unreal.MetaHumanPipelineSlotSelection(slot_name=slot, selected_item=key)
        if not instance.try_add_slot_selection(selection):
            raise RuntimeError("Cannot fit Nera's " + slot)
        items[slot] = unreal.MetaHumanPaletteItemPath(item_key=key)

    studio = unreal.get_editor_subsystem(unreal.MetaHumanCharacterEditorSubsystem)
    if not studio.try_add_object_to_edit(hero):
        raise RuntimeError("Cannot begin character edit")
    try:
        body = studio.get_body_constraints(hero)
        height = next(c for c in body if str(c.name).lower() == "height")
        height.is_active = True
        height.target_measurement = 172.0
        studio.set_body_constraints(hero, body)
        studio.commit_body_state(hero)

        skin = unreal.MetaHumanCharacterSkinSettings()
        skin.skin.u, skin.skin.v = 0.43, 0.58
        skin.skin.roughness = 0.63
        skin.skin.show_top_underwear = True
        skin.freckles.mask = unreal.MetaHumanCharacterFrecklesMask.TYPE2
        skin.freckles.density, skin.freckles.strength = 0.29, 0.37
        for region in (skin.accents.cheeks, skin.accents.nose):
            region.redness = 0.14
        hero.preview_material_type = unreal.MetaHumanCharacterSkinPreviewMaterial.EDITABLE
        studio.commit_skin_settings(hero, skin)

        eyes = hero.eyes_settings
        for eye in (eyes.eye_left, eyes.eye_right):
            iris = eye.iris
            iris.pattern = unreal.MetaHumanCharacterEyesIrisPattern.IRIS002
            iris.primary_color_u, iris.primary_color_v = 0.32, 0.48
            iris.secondary_color_u, iris.secondary_color_v = 0.61, 0.36
            iris.color_blend = 0.27
            iris.blend_method = unreal.MetaHumanCharacterEyesBlendMethod.RADIAL
        studio.commit_eyes_settings(hero, eyes)
        studio.assemble_for_preview(character=hero)
        def parameter(slot, name):
            params = instance.get_instance_parameters(item_path=items[slot])
            return next(p for p in params if str(p.name) == name)
        parameter("Outfits", "PrimaryColorShirt").set_color(value=unreal.LinearColor(0.023, 0.139, 0.144, 1))
        parameter("Hair", "Melanin").set_float(value=0.77)
    finally:
        studio.remove_object_to_edit(hero)


folder = "/Game/CharacterSources"
name = "Nera"
path = folder + "/" + name
if unreal.EditorAssetLibrary.does_asset_exist(path):
    character = unreal.load_asset(path)
else:
    character = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, folder, unreal.MetaHumanCharacter, unreal.new_object(type=unreal.MetaHumanCharacterFactoryNew)
    )
    if not character:
        raise RuntimeError("Cannot create Nera")
    design_nera(character)
    if not unreal.EditorAssetLibrary.save_loaded_asset(character, False):
        raise RuntimeError("Could not create the MetaHuman character source")
if not isinstance(character, unreal.MetaHumanCharacter):
    raise RuntimeError("A different asset occupies the character path")
unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).open_editor_for_assets([character])
