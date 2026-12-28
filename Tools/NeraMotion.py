"""Select the assembled Nera body mesh in Bellwater and run this in UE 5.9."""
import math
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


def validate_motion(body, folder):
    """Measure the baked motion against this body before migration."""
    skeleton = body.get_editor_property("skeleton")
    graph = u.load_asset(folder + "/Nera_ABP_Unarmed")
    if not graph or graph.get_editor_property("target_skeleton") != skeleton:
        raise RuntimeError("Locomotion graph has the wrong skeleton")
    if not lib.load_blueprint_class(folder + "/Nera_ABP_Unarmed"):
        raise RuntimeError("Cannot load the locomotion graph")

    directions = ("Fwd", "Fwd_Left", "Fwd_Right", "Left", "Right", "Bwd", "Bwd_Left", "Bwd_Right")
    clips = [f"Nera_MF_Unarmed_{pace}_{direction}" for pace in ("Walk", "Jog") for direction in directions]
    clips += ["Nera_MM_" + state for state in ("Idle", "Jump", "Fall_Loop", "Land")]
    clips += ["Strike1", "Strike2"]
    options = u.AnimPoseEvaluationOptions()
    options.set_editor_property("optional_skeletal_mesh", body)
    for name in clips:
        sequence = u.load_asset(folder + "/" + name)
        if not sequence or sequence.get_editor_property("skeleton") != skeleton:
            raise RuntimeError("Wrong or missing motion: " + name)
        duration = sequence.get_play_length()
        if not math.isfinite(duration) or duration <= 0:
            raise RuntimeError("Empty clip: " + name)
        points = {bone: [] for bone in ("hand_r", "hand_l", "foot_l", "foot_r", "head")}
        for index in range(13):
            pose = u.AnimPoseExtensions.get_anim_pose_at_time(sequence, duration * index / 12, options)
            # Measure articulation relative to the pelvis. Root travel alone can carry a rigid pose.
            pelvis = u.AnimPoseExtensions.get_bone_pose(pose, "pelvis", u.AnimPoseSpaces.WORLD).translation
            for bone, track in points.items():
                p = u.AnimPoseExtensions.get_bone_pose(pose, bone, u.AnimPoseSpaces.WORLD).translation
                if not all(math.isfinite(v) for v in (p.x, p.y, p.z)):
                    raise RuntimeError("Invalid pose: " + name)
                track.append((p.x - pelvis.x, p.y - pelvis.y, p.z - pelvis.z))
        travel = {bone: max(math.dist(a, b) for a in track for b in track) for bone, track in points.items()}
        u.log("Nera pose " + name + " " + str({k: round(v, 1) for k, v in travel.items()}))
        if min(p[2] for p in points["head"]) <= 20:
            raise RuntimeError("Collapsed head pose: " + name)
        if name.startswith("Strike"):
            if max(travel["hand_r"], travel["hand_l"]) <= 25:
                raise RuntimeError("Insufficient strike movement: " + name)
        elif "_Unarmed_" in name:
            if min(travel["foot_l"], travel["foot_r"]) <= 10:
                raise RuntimeError("Insufficient foot movement: " + name)
    return len(clips)


if __name__ == "__main__":
    selected = u.EditorUtilityLibrary.get_selected_assets()
    if len(selected) != 1 or not isinstance(selected[0], u.SkeletalMesh) or not selected[0].get_path_name().startswith("/Game/MetaHumans/Nera/"):
        raise RuntimeError("Select only Nera's assembled body Skeletal Mesh")
    mismatches = rig_mismatches(selected[0])
    if mismatches:
        raise RuntimeError("Adapt the template Control Rig before baking. Check " + ", ".join(mismatches))
    retarget(selected[0], destination)
    count = validate_motion(selected[0], destination)
    u.log(f"Nera motion validated {count} clips. Inspect contact and clothing in game.")
