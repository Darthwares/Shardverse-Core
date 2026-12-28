"""Reload the private BellWatch fixture in a new CharacterStudio editor process."""
from pathlib import Path
import runpy

import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
tools = runpy.run_path(str(root / 'NeraVoice.py'))
take = u.load_asset('/Game/Performances/Nera/MH_BellWatch')
clip = u.load_asset('/Game/Performances/Nera/Clips/Face_MH_BellWatch')
wave = take.get_editor_property('audio')
sequence = u.load_asset('/Game/Performances/Nera/Rehearsals/Review_MH_BellWatch')
tools['verify_rehearsal'](sequence, wave, clip)
assert sequence.get_playback_end() == 118
assert tools['scene_settings'](take).export_control_rig_track
assert hasattr(u, 'MovieSceneControlRigParameterTrack')
try:
    tools['rehearse'](take, clip)
except RuntimeError as error:
    assert 'Preserve' in str(error)
else:
    raise AssertionError('Existing sequence overwritten')
try:
    tools['direct'](take, None)
except ValueError as error:
    assert 'BP_Nera' in str(error)
else:
    raise AssertionError('Accepted missing assembly')
u.log('Nera rehearsal reloaded. Duplicate and missing assembly refused.')
