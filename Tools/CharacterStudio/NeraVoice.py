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


def verify_rehearsal(sequence, wave, clip):
    audio = [s for t in sequence.find_tracks_by_type(u.MovieSceneAudioTrack)
             for s in t.get_sections()]
    poses = [s for b in sequence.get_bindings()
             for t in b.find_tracks_by_type(u.MovieSceneSkeletalAnimationTrack)
             for s in t.get_sections()]
    if len(audio) != 1 or audio[0].get_sound() != wave:
        raise RuntimeError('Dialogue binding missing or changed')
    if len(poses) != 1 or poses[0].params.animation != clip:
        raise RuntimeError('Face binding missing or changed')
    bindings = sequence.get_bindings()
    if len(bindings) != 1 or not isinstance(bindings[0].get_object_template(), u.SkeletalMeshActor):
        raise RuntimeError('Missing reference face actor template')
    tail = audio[0].get_end_frame() - poses[0].get_end_frame()
    if tail < 0 or tail > 2 or poses[0].get_completion_mode() != u.MovieSceneCompletionMode.KEEP_STATE:
        raise RuntimeError('Expected a held final pose for up to two frames')
    fps = sequence.get_display_rate()
    rate = fps.numerator / fps.denominator
    for section, length in ((audio[0], wave.get_editor_property('duration')),
                            (poses[0], clip.get_play_length())):
        if section.get_start_frame() != 0 or abs(section.get_end_frame() - length * rate) >= 1:
            raise RuntimeError('Incorrect dialogue timing')
    if sequence.get_playback_start() != 0 or sequence.get_playback_end() != audio[0].get_end_frame():
        raise RuntimeError('Review range must cover the dialogue')
    u.log(f'Nera timing verified: audio {audio[0].get_end_frame()}, face {poses[0].get_end_frame()} at {rate} fps')


def reference_face(source):
    # Component overrides are transient. Keep the graph on a private studio mesh.
    folder = '/Game/Performances/Nera/Rehearsals'
    path = folder + '/SK_ReferenceFace'
    graph = u.load_class(None, '/MetaHumanCharacter/Face/ABP_Face_PostProcess.ABP_Face_PostProcess_C')
    if not graph:
        raise RuntimeError('Missing Creator facial post-process graph')
    if u.EditorAssetLibrary.does_asset_exist(path):
        mesh = u.load_asset(path)
        if (not isinstance(mesh, u.SkeletalMesh)
                or mesh.get_editor_property('skeleton') != source.get_editor_property('skeleton')
                or mesh.get_editor_property('post_process_anim_blueprint') != graph):
            raise RuntimeError('Preserve and inspect the existing reference face')
        return mesh
    mesh = u.AssetToolsHelpers.get_asset_tools().duplicate_asset('SK_ReferenceFace', folder, source)
    if not mesh:
        raise RuntimeError('Cannot prepare the reference face')
    mesh.set_editor_property('post_process_anim_blueprint', graph)
    if not u.EditorAssetLibrary.save_loaded_asset(mesh, False):
        raise RuntimeError('Cannot save the reference face')
    return mesh


def rehearse(take, clip):
    """Reference timing only. A Creator archetype lacks Nera's final rig and materials."""
    import math
    if not u.Paths.get_project_file_path().endswith('/CharacterStudio.uproject'):
        raise RuntimeError('Use the private CharacterStudio project')
    folder = '/Game/Performances/Nera'
    if not isinstance(take, u.MetaHumanPerformance) or not take.get_path_name().startswith(folder + '/MH_'):
        raise ValueError('Select a Nera performance')
    wave = take.get_editor_property('audio')
    if not isinstance(wave, u.SoundWave) or take.get_name() != 'MH_' + wave.get_name():
        raise ValueError('Check the original dialogue recording')
    if not isinstance(clip, u.AnimSequence) or clip != u.load_asset(folder + '/Clips/Face_' + take.get_name()):
        raise ValueError('Select the matching exported facial clip')
    mesh = u.load_asset('/MetaHumanCharacter/Face/SKM_Face')
    if not mesh or mesh.get_editor_property('skeleton') != clip.get_editor_property('skeleton'):
        raise ValueError('Use an archetype clip for timing review')
    validate(take)
    inspect_clip(clip)
    duration = wave.get_editor_property('duration')
    if not duration > 0 or not clip.get_play_length() > 0 or abs(duration - clip.get_play_length()) > 2/30:
        raise ValueError('Use a full, untrimmed dialogue take')
    end = math.ceil(duration * 30)
    face_end = math.floor(clip.get_play_length() * 30 + 0.0001)
    if face_end < 1 or not 0 <= end - face_end <= 2:
        raise ValueError('Dialogue and clip boundaries do not match')
    name = 'RigReview_' + take.get_name()
    folder += '/Rehearsals'
    if u.EditorAssetLibrary.does_asset_exist(folder + '/' + name):
        raise RuntimeError('Preserve the existing rehearsal')
    sequence = u.AssetToolsHelpers.get_asset_tools().create_asset(
        name, folder, u.LevelSequence, u.LevelSequenceFactoryNew())
    sequence.set_display_rate(u.FrameRate(30, 1))
    sequence.set_playback_start(0)
    sequence.set_playback_end(end)
    audio = sequence.add_track(u.MovieSceneAudioTrack).add_section()
    audio.set_sound(wave)
    audio.set_range(0, end)
    # A raw mesh can produce a superficially valid director binding with no actor.
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    actor = actors.spawn_actor_from_object(reference_face(mesh), u.Vector(), transient=True)
    if not actor:
        raise RuntimeError('Cannot spawn the reference actor')
    try:
        face = sequence.add_spawnable_from_instance(actor)
    finally:
        actors.destroy_actor(actor)
    if not face.is_valid() or not isinstance(face.get_object_template(), u.SkeletalMeshActor):
        raise RuntimeError('Cannot bind the reference face in Sequencer')
    pose = face.add_track(u.MovieSceneSkeletalAnimationTrack).add_section()
    params = pose.params
    params.animation = clip
    pose.params = params
    pose.set_range(0, face_end)
    pose.set_completion_mode(u.MovieSceneCompletionMode.KEEP_STATE)
    verify_rehearsal(sequence, wave, clip)
    if not u.EditorAssetLibrary.save_loaded_asset(sequence, False):
        raise RuntimeError('Cannot save timing review')
    return sequence


def scene_settings(take):
    settings = u.MetaHumanPerformanceExportLevelSequenceSettings()
    settings.show_export_dialog = False
    settings.package_path = '/Game/Performances/Nera/Scenes'
    settings.asset_name = 'Nera_' + take.get_name()
    settings.export_range = u.PerformanceExportRange.WHOLE_SEQUENCE
    settings.export_audio_track = True
    settings.export_control_rig_track = True
    settings.export_transform_track = False
    settings.enable_meta_human_head_movement = False
    settings.export_video_track = False
    settings.export_depth_track = False
    settings.export_image_plane = False
    settings.export_depth_mesh = False
    settings.export_identity = False
    settings.export_camera = False
    settings.apply_lens_distortion = False
    settings.keep_frame_range = True
    return settings


def direct(take, actor):
    """Create an editable facial Control Rig take on the private assembled actor."""
    if not u.Paths.get_project_file_path().endswith('/CharacterStudio.uproject'):
        raise RuntimeError('Use the private CharacterStudio project')
    if not isinstance(actor, u.Blueprint) or actor.get_path_name() != '/Game/MetaHumans/Nera/BP_Nera.BP_Nera':
        raise ValueError('Select the reviewed BP_Nera assembly')
    if not isinstance(take, u.MetaHumanPerformance) or not take.get_path_name().startswith('/Game/Performances/Nera/MH_'):
        raise ValueError('Select a Nera dialogue performance')
    validate(take)
    wave = take.get_editor_property('audio')
    if not isinstance(wave, u.SoundWave):
        raise ValueError('No original audio')
    settings = scene_settings(take)
    if u.EditorAssetLibrary.does_asset_exist(settings.package_path + '/' + settings.asset_name):
        raise RuntimeError('Preserve the existing directed scene')
    settings.target_meta_human_class = actor
    scene = u.MetaHumanPerformanceExportUtils.export_level_sequence(performance=take, export_settings=settings)
    if not scene or scene.get_playback_end() <= scene.get_playback_start():
        raise RuntimeError('Missing exported scene')
    if not any(s.get_sound() == wave for track in scene.find_tracks_by_type(u.MovieSceneAudioTrack)
               for s in track.get_sections()):
        raise RuntimeError('Missing original dialogue')
    if not any(t.get_sections() for b in scene.get_bindings()
               for t in b.find_tracks_by_type(u.MovieSceneControlRigParameterTrack)):
        raise RuntimeError('Missing Control Rig animation')
    if not u.EditorAssetLibrary.save_loaded_asset(scene, False):
        raise RuntimeError('Cannot save the directed scene')
    return scene


if __name__ == '__main__':
    selected = u.EditorUtilityLibrary.get_selected_assets()
    if len(selected) == 1 and isinstance(selected[0], u.AnimSequence):
        inspect_clip(selected[0])
    elif len(selected) == 1:
        solve(selected[0])
    elif len(selected) == 2:
        take = next((a for a in selected if isinstance(a, u.MetaHumanPerformance)), None)
        face = next((a for a in selected if a.get_name() == 'Face_Archetype_Skeleton'), None)
        clip = next((a for a in selected if isinstance(a, u.AnimSequence)), None)
        actor = next((a for a in selected if isinstance(a, u.Blueprint)), None)
        if actor:
            direct(take, actor)
        elif clip:
            rehearse(take, clip)
        else:
            export_face(take, face)
    else:
        raise RuntimeError('Select dialogue, a facial clip, or a performance with its skeleton, clip or BP_Nera')
