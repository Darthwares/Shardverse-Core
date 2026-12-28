"""Solve a selected private dialogue recording with UE's MetaHuman Animator."""
import unreal as u
from process_audio_performance import create_performance_asset

def validate(take):
    frames = take.get_number_of_processed_frames()
    data = take.get_animation_data()
    # UE may reserve an empty endpoint outside the solved range.
    active = [i for i, frame in enumerate(data) if len(frame.animation_data)]
    if frames < 2 or len(active) != frames or active[-1] - active[0] + 1 != frames:
        raise RuntimeError('Missing facial frames. Check the MetaHuman Animator log.')
    bounds = {}
    for frame in data:
        for key, value in frame.animation_data.items():
            low, high = bounds.get(key, (value, value))
            bounds[key] = min(low, value), max(high, value)
    moving = [key for key, (low, high) in bounds.items() if high - low > .001]
    if not any('jaw' in key.lower() or 'mouth' in key.lower() for key in moving):
        raise RuntimeError('No changing speech controls in the dialogue take')
    u.log(f'Nera voice check: {frames} frames, {len(moving)} moving facial controls')
    return frames

def solve(wave):
    if not u.Paths.get_project_file_path().endswith('/CharacterStudio.uproject'):
        raise RuntimeError('Use the private CharacterStudio project')
    if not isinstance(wave, u.SoundWave) or not wave.get_path_name().startswith('/Game/'):
        raise ValueError('Select one imported dialogue SoundWave')
    folder = '/Game/Performances/Nera'
    name = 'MH_' + wave.get_name()
    if u.EditorAssetLibrary.does_asset_exist(folder + '/' + name):
        raise RuntimeError('Keep the existing performance. Give the new take a unique name.')
    # Preserve the head pose from locomotion and combat.
    take = create_performance_asset(wave.get_path_name(), folder, asset_name=name,
                                    process_mask='FullFace', head_movement_mode='Disabled')
    take.set_blocking_processing(True)
    status = take.start_pipeline()
    if status != u.StartPipelineErrorType.NONE:
        raise RuntimeError('Cannot start MetaHuman Animator: ' + str(status))
    frames = validate(take)
    if not u.EditorAssetLibrary.save_loaded_asset(take, False):
        raise RuntimeError('Could not save the performance')
    u.log(f'Nera performance {take.get_path_name()} solved {frames} frames')
    return take

def inspect_clip(clip):
    curves = u.AnimationLibrary.get_animation_curve_names(clip, u.RawCurveTrackTypes.RCT_FLOAT)
    moving = 0
    for curve in curves:
        if not any(key in str(curve).lower() for key in ('jaw', 'mouth')):
            continue
        _, values = u.AnimationLibrary.get_float_keys(clip, curve)
        if values and max(values) - min(values) > .001:
            moving += 1
    if not moving:
        raise RuntimeError('The exported animation has no moving speech curves')
    u.log(f'Nera clip check: {moving} changing speech curves among {len(curves)} total curves')

def export_face(take, skeleton):
    if not u.Paths.get_project_file_path().endswith('/CharacterStudio.uproject'):
        raise RuntimeError('Use the private CharacterStudio project')
    if not isinstance(take, u.MetaHumanPerformance) or not isinstance(skeleton, u.Skeleton):
        raise ValueError('Select a performance and a face skeleton')
    validate(take)
    settings = u.MetaHumanPerformanceExportAnimationSettings()
    settings.show_export_dialog = False
    settings.package_path = '/Game/Performances/Nera/Clips'
    settings.asset_name = 'Face_' + take.get_name()
    if u.EditorAssetLibrary.does_asset_exist(settings.package_path + '/' + settings.asset_name):
        raise RuntimeError('A clip already exists for this performance')
    settings.enable_head_movement = False
    settings.export_range = u.PerformanceExportRange.PROCESSING_RANGE
    settings.target_skeleton_or_skeletal_mesh = skeleton
    clip = u.MetaHumanPerformanceExportUtils.export_animation_sequence(take, settings)
    if not isinstance(clip, u.AnimSequence) or clip.get_play_length() <= 0:
        raise RuntimeError('No facial clip exported')
    if clip.get_editor_property('skeleton') != skeleton:
        raise RuntimeError('Unexpected face skeleton')
    inspect_clip(clip)
    if not u.EditorAssetLibrary.save_loaded_asset(clip, False):
        raise RuntimeError('Cannot save face animation')
    u.log(f'Nera face clip {clip.get_path_name()} length {clip.get_play_length():.3f}s')
    return clip

if __name__ == '__main__':
    selected = u.EditorUtilityLibrary.get_selected_assets()
    if len(selected) == 1 and isinstance(selected[0], u.AnimSequence):
        inspect_clip(selected[0])
    elif len(selected) == 1:
        solve(selected[0])
    elif len(selected) == 2:
        take = next((a for a in selected if isinstance(a, u.MetaHumanPerformance)), None)
        face = next((a for a in selected if a.get_name() == 'Face_Archetype_Skeleton'), None)
        export_face(take, face)
    else:
        raise RuntimeError('Select one dialogue SoundWave or a performance and face skeleton')
