"""Import the mono bronze strike and seamless stereo shoreline in the UE editor."""
import unreal as u

for name,repeat in [('SW_Shingle',True),('SW_QuayBell',False)]:
    task=u.AssetImportTask()
    task.filename='/tmp/BellwaterFoley/'+name+'.wav'
    task.destination_path='/Game/Bellwater/Sounds'
    task.automated=task.replace_existing=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    clip=u.load_asset(task.destination_path+'/'+name)
    if not task.imported_object_paths or not isinstance(clip,u.SoundWave):
        raise RuntimeError('Import failed '+name)
    clip.set_editor_property('looping',repeat)
    assert u.EditorAssetLibrary.save_loaded_asset(clip,False)
    u.log('Shore clip '+name+' loop '+str(clip.get_editor_property('looping')))
