"""Direct one blink in the private BellWatch rehearsal. Run after NeraVoice."""
from pathlib import Path
import runpy
import unreal as u


def direct_bell_watch():
    if not u.Paths.get_project_file_path().endswith('/CharacterStudio.uproject'):
        raise RuntimeError('Use the private CharacterStudio project')
    root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
    verify = runpy.run_path(str(root / 'NeraVoice.py'))['verify_rehearsal']
    folder = '/Game/Performances/Nera/Rehearsals'
    source = u.load_asset('/Game/Performances/Nera/Clips/Face_MH_BellWatch')
    sequence = u.load_asset(folder + '/RigReview_MH_BellWatch')
    take = u.load_asset('/Game/Performances/Nera/MH_BellWatch')
    wave = take.get_editor_property('audio')
    verify(sequence, wave, source)
    if sequence.get_playback_end() != 118 or sequence.get_display_rate().numerator != 30:
        raise RuntimeError('This direction is specific to the 118-frame BellWatch take')
    names = ['BellWatch_Expression', 'BellWatch_Directed']
    if any(u.EditorAssetLibrary.does_asset_exist(folder + '/' + n) for n in names):
        raise RuntimeError('Preserve the existing BellWatch direction')

    # Close quickly on the quiet jaw beat, ease out across the next syllable.
    blink = [0., .24, .79, 1., .92, .62, .32, .13, .04, 0.]
    times = [i / 30 for i in range(82, 82 + len(blink))]
    library = u.AnimationLibrary
    curves = ['CTRL_expressions_eyeBlink' + side for side in 'LR']
    for curve in curves:
        _, values = library.get_float_keys(source, curve)
        if not values or max(values) > .1:
            raise RuntimeError('Recheck existing blinks before directing this take')
    duplicate = u.AssetToolsHelpers.get_asset_tools().duplicate_asset
    clip = duplicate(names[0], folder, source)
    for curve in curves:
        old_times, values = library.get_float_keys(source, curve)
        retained = [(t, v) for t, v in zip(old_times, values)
                    if t < times[0] - .001 or t > times[-1] + .001]
        keys = sorted(retained + list(zip(times, blink)))
        library.remove_curve(clip, curve, False)
        library.add_curve(clip, curve, u.RawCurveTrackTypes.RCT_FLOAT, False)
        library.add_float_curve_keys(clip, curve, [t for t, _ in keys], [v for _, v in keys])
        if max(library.get_float_keys(clip, curve)[1]) < .99:
            raise RuntimeError('Blink keys missing')
    if not u.EditorAssetLibrary.save_loaded_asset(clip, False):
        raise RuntimeError('Cannot save facial clip')
    scene = duplicate(names[1], folder, sequence)
    track, = scene.get_bindings()[0].find_tracks_by_type(u.MovieSceneSkeletalAnimationTrack)
    pose, = track.get_sections()
    params = pose.params
    params.animation = clip
    pose.params = params
    verify(scene, wave, clip)
    if not u.EditorAssetLibrary.save_loaded_asset(scene, False):
        raise RuntimeError('Cannot save directed scene')
    u.log('BellWatch direction saved')


if __name__ == '__main__':
    direct_bell_watch()
