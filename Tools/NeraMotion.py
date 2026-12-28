"""Select the assembled Nera body mesh in Bellwater and run this in UE 5.9."""
import unreal as u

lib = u.EditorAssetLibrary
root = "/Game/Characters/Mannequins/"
destination = "/Game/BellwaterLocal/NeraMotion"


def rig_mismatches(body):
    # Read the reference hierarchy without committing any skeleton changes.
    def parents(mesh):
        reader = u.SkeletonModifier()
        if not reader.set_skeletal_mesh(mesh):
            raise RuntimeError("Cannot inspect skeleton " + mesh.get_path_name())
        bones = ["pelvis", "spine_01", "head"]
        for side in ("_l", "_r"):
            bones.extend(name + side for name in ("clavicle", "upperarm", "lowerarm", "hand",
                         "index_01", "middle_01", "ring_01", "pinky_01", "thumb_01", "thigh", "calf", "foot"))
        return {bone: str(reader.get_parent_name(bone)) for bone in bones}

    expected = parents(u.load_asset(root + "Meshes/SKM_Manny_Simple"))
    actual = parents(body)
    return [bone for bone in expected if expected[bone] != actual[bone] or actual[bone] == "None"]


def retarget(body, folder):
    if lib.does_directory_exist(folder):
        raise RuntimeError("Preserve the previous motion set before generating a new one")
    source = u.load_asset(root + "Meshes/SKM_Manny_Simple")
    paths = [root + "Anims/Unarmed/ABP_Unarmed"]
    for index in (1, 2):
        slash = f"/Game/BellwaterLocal/Combat/Slash{index}"
        paths.append(slash if lib.does_asset_exist(slash) else root + f"Anims/Unarmed/Attack/MM_Attack_0{index}")
    if not source or not all(lib.does_asset_exist(p) for p in paths):
        raise RuntimeError("Provision Bellwater template animations first")
    create = u.AssetToolsHelpers.get_asset_tools().create_asset
    rigs = [create(name, folder, u.IKRigDefinition, u.IKRigDefinitionFactory())
            for name in ("IK_Source", "IK_Target")]
    mapper = create("RTG_Nera", folder, u.IKRetargeter, u.IKRetargetFactory())
    batch = u.IKRetargetBatchOperation
    batch.auto_generate_retarget_assets(source, body, *rigs, mapper)
    inputs = u.IKRetargetBatchOperationInputs()
    inputs.source_mesh = source
    inputs.target_mesh = body
    inputs.ik_retarget_asset = mapper
    inputs.assets_to_retarget = [lib.find_asset_data(p) for p in paths]
    inputs.include_referenced_assets = True
    inputs.target_path = folder
    inputs.prefix = "Nera_"
    batch.run_batch_retarget(inputs)
    skeleton = body.get_editor_property("skeleton")
    for i, path in enumerate(paths):
        copy = folder + "/Nera_" + path.split("/")[-1]
        asset = u.load_asset(copy)
        if not asset or asset.get_editor_property("skeleton" if i else "target_skeleton") != skeleton:
            raise RuntimeError("Wrong or missing target " + copy)
        if i:
            u.AnimationLibrary.remove_all_animation_notify_tracks(asset)
            if not lib.rename_asset(copy, folder + f"/Strike{i}"):
                raise RuntimeError("Cannot name attack")
    if not lib.save_directory(folder, False, True):
        raise RuntimeError("Motion set did not save")
    u.log("Nera motion baked for " + body.get_path_name())


if __name__ == "__main__":
    selected = u.EditorUtilityLibrary.get_selected_assets()
    if len(selected) != 1 or not isinstance(selected[0], u.SkeletalMesh) or not selected[0].get_path_name().startswith("/Game/MetaHumans/Nera/"):
        raise RuntimeError("Select only Nera's assembled body Skeletal Mesh")
    mismatches = rig_mismatches(selected[0])
    if mismatches:
        raise RuntimeError("Adapt the template Control Rig before baking. Check " + ", ".join(mismatches))
    retarget(selected[0], destination)
