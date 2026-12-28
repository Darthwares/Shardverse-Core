"""Open an existing private character or create the initial editable source."""
import unreal

if not unreal.MetaHumanGeneratorSubsystemWrapper.is_optional_content_installed():
    raise RuntimeError("MetaHuman Creator Core Data is missing or incomplete")

folder = "/Game/CharacterSources"
name = "Nera"
path = folder + "/" + name
if unreal.EditorAssetLibrary.does_asset_exist(path):
    character = unreal.load_asset(path)
else:
    character = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, folder, unreal.MetaHumanCharacter, unreal.new_object(type=unreal.MetaHumanCharacterFactoryNew)
    )
    if not character or not unreal.EditorAssetLibrary.save_loaded_asset(character, False):
        raise RuntimeError("Could not create the MetaHuman character source")
if not isinstance(character, unreal.MetaHumanCharacter):
    raise RuntimeError("A different asset occupies the character path")
unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).open_editor_for_assets([character])
