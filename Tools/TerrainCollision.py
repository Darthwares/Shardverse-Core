"""Run inside a full Unreal Editor after a terrain reimport."""
import unreal as ue

editor = ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
if not editor:
    raise RuntimeError("Start the full Unreal Editor with -ExecutePythonScript")
for name in ("Reach", "Headland"):
    mesh = ue.load_asset(f"/Game/Bellwater/{name}/StaticMeshes/{name}")
    body = mesh.get_editor_property("body_setup")
    body.set_editor_property("collision_trace_flag", ue.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    settings = mesh.get_editor_property("nanite_settings")
    settings.set_editor_property("fallback_relative_error", 0)
    settings.set_editor_property("fallback_target", ue.NaniteFallbackTarget.PERCENT_TRIANGLES)
    settings.set_editor_property("fallback_percent_triangles", 1.0)
    mesh.set_editor_property("nanite_settings", settings)
    for section in range(mesh.get_num_sections(0)):
        ue.log(f"Terrain section {name} before {editor.is_section_collision_enabled(mesh, 0, section)}")
        editor.enable_section_collision(mesh, True, 0, section)
        if not editor.is_section_collision_enabled(mesh, 0, section):
            raise RuntimeError(f"Collision disabled on {name}")
    if not ue.EditorAssetLibrary.save_loaded_asset(mesh, False):
        raise RuntimeError(f"Cannot save {name}")
    ue.log(f"Terrain collision ready {name}")
