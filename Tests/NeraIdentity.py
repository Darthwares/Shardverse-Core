"""Headless motion check against the MetaHuman plugin's reference body, in a disposable project."""
from pathlib import Path
import math
import uuid
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
module = {"__name__": "identity_test"}
exec((project / "Tools/NeraMotion.py").read_text(), module)
body = u.load_asset("/MetaHumanCharacter/Body/IdentityTemplate/SKM_Body")
assert body and not module["rig_mismatches"](body)
folder = "/Game/BellwaterLocal/Review_" + uuid.uuid4().hex
module["retarget"](body, folder)
skeleton = body.get_editor_property("skeleton")
graph = u.load_asset(folder + "/Nera_ABP_Unarmed")
assert graph.get_editor_property("target_skeleton") == skeleton
assert u.EditorAssetLibrary.load_blueprint_class(folder + "/Nera_ABP_Unarmed")

directions = ("Fwd", "Fwd_Left", "Fwd_Right", "Left", "Right", "Bwd", "Bwd_Left", "Bwd_Right")
clips = [f"Nera_MF_Unarmed_{pace}_{direction}" for pace in ("Walk", "Jog") for direction in directions]
clips += ["Nera_MM_" + state for state in ("Idle", "Jump", "Fall_Loop", "Land")]
clips += ["Strike1", "Strike2"]
options = u.AnimPoseEvaluationOptions()
options.set_editor_property("optional_skeletal_mesh", body)
for name in clips:
    sequence = u.load_asset(folder + "/" + name)
    assert sequence and sequence.get_editor_property("skeleton") == skeleton, name
    duration = sequence.get_play_length()
    assert duration > 0, name
    points = {bone: [] for bone in ("hand_r", "hand_l", "foot_l", "foot_r", "head")}
    for index in range(13):
        pose = u.AnimPoseExtensions.get_anim_pose_at_time(sequence, duration * index / 12, options)
        # Measure articulation relative to the pelvis. Root travel alone can carry a rigid pose.
        pelvis = u.AnimPoseExtensions.get_bone_pose(pose, "pelvis", u.AnimPoseSpaces.WORLD).translation
        for bone, track in points.items():
            p = u.AnimPoseExtensions.get_bone_pose(pose, bone, u.AnimPoseSpaces.WORLD).translation
            assert all(math.isfinite(v) for v in (p.x, p.y, p.z)), (name, bone)
            track.append((p.x - pelvis.x, p.y - pelvis.y, p.z - pelvis.z))
    travel = {bone: max(math.dist(a, b) for a in track for b in track) for bone, track in points.items()}
    u.log("Nera pose " + name + " " + str({k: round(v, 1) for k, v in travel.items()}))
    assert min(p[2] for p in points["head"]) > 20, name
    if name.startswith("Strike"):
        assert max(travel["hand_r"], travel["hand_l"]) > 25, name
    elif "_Unarmed_" in name:
        assert min(travel["foot_l"], travel["foot_r"]) > 10, name
u.log(f"MetaHuman identity test passed {len(clips)} clips in {folder}")
