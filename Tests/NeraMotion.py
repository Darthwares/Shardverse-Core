"""Disposable UE editor test using the UE4 mannequin shipped with AnimToTexture."""
from pathlib import Path
import uuid
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
module = {"__name__": "motion_test"}
exec((project / "Tools/NeraMotion.py").read_text(), module)
target = u.load_asset("/AnimToTexture/Characters/Mannequin/Meshes/SKM_Mannequin")
assert target and target.get_editor_property("skeleton") != u.load_asset(module["root"]+"Meshes/SK_Mannequin")
folder = "/Game/BellwaterLocal/Review_" + uuid.uuid4().hex
assert "clavicle_l" in module["rig_mismatches"](target)
target = u.load_asset(module["root"]+"Meshes/SKM_Quinn_Simple")
assert not module["rig_mismatches"](target)
module["retarget"](target, folder)
lib = u.EditorAssetLibrary
assert lib.load_blueprint_class(folder+"/Nera_ABP_Unarmed")
for name in ("Strike1", "Strike2", "Nera_MM_Idle", "Nera_MM_Land", "Nera_MM_Fall_Loop"):
    clip = u.load_asset(folder + "/" + name)
    assert clip.get_editor_property("skeleton") == target.get_editor_property("skeleton")
    assert clip.get_play_length() > 0
try:
    module["retarget"](target, folder)
except RuntimeError as e:
    assert "Preserve" in str(e)
else:
    raise AssertionError("Overwrote existing assets")
u.log("Motion regression passed " + folder)
