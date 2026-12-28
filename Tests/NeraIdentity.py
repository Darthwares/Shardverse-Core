"""Headless motion check against the MetaHuman plugin's reference body, in a disposable project."""
from pathlib import Path
import uuid
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
module = {"__name__": "identity_test"}
exec((project / "Tools/NeraMotion.py").read_text(), module)
body = u.load_asset("/MetaHumanCharacter/Body/IdentityTemplate/SKM_Body")
assert body and not module["rig_mismatches"](body)
folder = "/Game/BellwaterLocal/Review_" + uuid.uuid4().hex
module["retarget"](body, folder)
count = module["validate_motion"](body, folder)
assert count == 22
u.log(f"MetaHuman identity test passed {count} clips in {folder}")
