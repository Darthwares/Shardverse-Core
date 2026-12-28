"""Prepare the shared scanned rock for solid ridge placements in Unreal Editor."""
import unreal as u
editor = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
mesh = u.load_asset('/Game/Bellwater/rock_07/rock_07/StaticMeshes/rock_07')
if not mesh or not editor:
    raise RuntimeError("Open the project in Unreal Editor first")
if not editor.get_convex_collision_count(mesh):
    editor.remove_collisions(mesh)
    editor.add_simple_collisions(mesh, u.ScriptingCollisionShapeType.NDOP26)
if editor.get_convex_collision_count(mesh)<1:
    raise RuntimeError('No ridge collision hull')
assert u.EditorAssetLibrary.save_loaded_asset(mesh, False)
u.log('Outcrop hull count '+str(editor.get_convex_collision_count(mesh)))
