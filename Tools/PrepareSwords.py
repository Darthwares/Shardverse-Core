import unreal as u
s=u.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin')
a=u.EditorAssetLibrary
for i in (1,2):
    src=f'/Game/SwordAndShield_AnimSample_Free/Animations/InPlace/Combat/AS_SWS_Combo_0{i}'
    dst=f'/Game/BellwaterLocal/Combat/Slash{i}'
    anim=u.load_asset(dst) if a.does_asset_exist(dst) else a.duplicate_asset(src,dst)
    u.AnimationLibrary.remove_all_animation_notify_tracks(anim)
    source=anim.get_editor_property('skeleton')
    compatible=list(source.get_editor_property("compatible_skeletons"))
    if s not in compatible: source.set_editor_property("compatible_skeletons",compatible+[s])
    a.save_loaded_asset(source,False)
    a.save_loaded_asset(anim,False)
