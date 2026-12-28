"""Reload the private BellWatch fixture in a new CharacterStudio editor process."""
from pathlib import Path
import runpy

import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
tools = runpy.run_path(str(root / 'NeraVoice.py'))
take = u.load_asset('/Game/Performances/Nera/MH_BellWatch')
clip = u.load_asset('/Game/Performances/Nera/Clips/Face_MH_BellWatch')
wave = take.get_editor_property('audio')
sequence = u.load_asset('/Game/Performances/Nera/Rehearsals/RigReview_MH_BellWatch')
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


def sample_speech(scene):
    """Isolated editor process only. Rebind each pose without a realtime viewport."""
    editor = u.LevelSequenceEditorBlueprintLibrary
    binding, = scene.get_bindings()
    spawn, = binding.find_tracks_by_type(u.MovieSceneSpawnTrack)
    section, = spawn.get_sections()
    # Limit the spawn window in memory. Seeking outside releases the actor.
    # Never save this diagnostic change to the artist's sequence.
    section.set_range(0, scene.get_playback_end())
    assert editor.open_level_sequence(scene)
    identifier = scene.get_binding_id(binding)
    assert editor.get_current_level_sequence() == scene
    positions = []
    errors = []
    times, keys = u.AnimationLibrary.get_float_keys(clip, 'CTRL_expressions_jawOpen')
    names = ['FACIAL_C_Jaw', 'FACIAL_C_LipUpper', 'FACIAL_C_LipLower',
             'FACIAL_L_EyelidUpperB2', 'FACIAL_L_EyelidLowerB2',
             'FACIAL_R_EyelidUpperB2', 'FACIAL_R_EyelidLowerB2']

    def seek(frame):
        params = u.MovieSceneSequencePlaybackParams()
        params.position_type = u.MovieScenePositionType.FRAME
        params.frame = u.FrameTime(u.FrameNumber(frame))
        editor.set_global_position(params)

    try:
        for frame in range(116):
            seek(-2)
            assert not editor.get_bound_objects(identifier)
            seek(frame)
            actor, = editor.get_bound_objects(identifier)
            face = actor.get_component_by_class(u.SkeletalMeshComponent)
            assert face.get_post_process_instance()
            assert all(face.get_bone_index(name) >= 0 for name in names)
            value = face.get_anim_instance().get_curve_value('CTRL_expressions_jawOpen')
            index = min(range(len(times)), key=lambda i: abs(times[i] - frame / 30))
            if abs(times[index] - frame / 30) < .0001:
                errors.append(abs(value - keys[index]))
            jaw, top, bottom, left, left_low, right, right_low = [
                face.get_socket_location(name) for name in names]
            positions.append(((jaw - top).length(), (top - bottom).length(),
                              (left - left_low).length(), (right - right_low).length()))
    finally:
        editor.close_level_sequence()
    spans = [round(10 * (max(series) - min(series)), 3) for series in zip(*positions)]
    u.log(f'Nera evaluated {len(positions)} poses. Jaw, lips and lid spans in mm {spans}')
    u.log(f'Nera jaw check {len(errors)} matched keys, max delta {max(errors)}')
    assert min(spans[:2]) > 1, spans
    assert len(errors) >= 110 and max(errors) < .01
    return positions


base = sample_speech(sequence)
folder = '/Game/Performances/Nera/Rehearsals/'
directed = u.load_asset(folder + 'BellWatch_Directed')
expression = u.load_asset(folder + 'BellWatch_Expression')
tools['verify_rehearsal'](directed, wave, expression)
acted = sample_speech(directed)
for i in (2, 3):
    assert base[85][i] - acted[85][i] > .8
    assert min(range(116), key=lambda frame: acted[frame][i]) == 85
    assert abs(acted[93][i] - base[93][i]) < .01
assert max(abs(a[1] - b[1]) for a, b in zip(base, acted)) < .01

try:
    runpy.run_path(str(root / 'BellWatch.py'), run_name='__main__')
except RuntimeError as error:
    assert 'Preserve' in str(error)
else:
    raise AssertionError('Existing direction overwritten')
u.log('Nera speech and blink regression passed')
