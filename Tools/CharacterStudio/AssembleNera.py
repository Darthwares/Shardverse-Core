"""Run in CharacterStudio after reviewing, rigging, saving and closing Nera."""
import unreal


def build_settings():
    settings = unreal.MetaHumanCharacterEditorBuildParameters()
    settings.pipeline_type = unreal.MetaHumanDefaultPipelineType.OPTIMIZED
    settings.pipeline_quality = unreal.MetaHumanQualityLevel.MEDIUM
    settings.absolute_build_path = "/Game/MetaHumans"
    settings.common_folder_path = "/Game/MetaHumans/Common"
    settings.enable_wardrobe_item_validation = True
    return settings


def assemble():
    if unreal.Paths.get_project_file_path().split("/")[-1].split(".")[0] != "CharacterStudio":
        raise RuntimeError("Use the private CharacterStudio project")
    library = unreal.EditorAssetLibrary
    output = "/Game/MetaHumans/Nera"
    if library.does_directory_exist(output) or library.does_directory_exist("/Game/MetaHumans/Common"):
        raise RuntimeError("Existing assembly found. Preserve it before creating a new one.")
    hero = unreal.load_asset("/Game/CharacterSources/Nera")
    if not isinstance(hero, unreal.MetaHumanCharacter):
        raise RuntimeError("Create Nera first")
    studio = unreal.get_editor_subsystem(unreal.MetaHumanCharacterEditorSubsystem)
    if not studio.try_add_object_to_edit(hero):
        raise RuntimeError("Save and close Nera in Creator first")
    try:
        if not studio.can_build_meta_human(hero, True):
            raise RuntimeError("Complete the rig and texture prerequisites in Creator")
        studio.build_meta_human(character=hero, params=build_settings())
        if not library.does_asset_exist(output + "/BP_Nera"):
            raise RuntimeError("Assembly did not produce BP_Nera. See the Creator log.")
        unreal.log("Review BP_Nera with face animation and card hair before migration.")
    finally:
        studio.remove_object_to_edit(hero)


if __name__ == "__main__":
    assemble()
