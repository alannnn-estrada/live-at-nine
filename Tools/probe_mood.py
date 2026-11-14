"""Headless probe: list ALanCityMood actors in the main map and their SignAnchors; list actors using the engine Cube mesh.
  UnrealEditor-Cmd.exe <uproject> -ExecutePythonScript="Tools/probe_mood.py" -unattended -nullrhi -nosplash"""
import unreal

for lvl in ("/Game/_Game/Maps/L_Fernwick",):
    if unreal.EditorAssetLibrary.does_asset_exist(lvl):
        print("PROBE load", lvl)
        unreal.EditorLevelLibrary.load_level(lvl)
        break
for a in unreal.EditorLevelLibrary.get_all_level_actors():
    n = a.get_name()
    cls = a.get_class().get_name()
    if "CityMood" in cls:
        try:
            print("PROBE mood", n, a.get_actor_location(), list(a.get_editor_property("sign_anchors")))
        except Exception as e:
            print("PROBE mood err", e)
    for c in a.get_components_by_class(unreal.StaticMeshComponent):
        m = c.static_mesh
        if m and m.get_name() == "Cube":
            print("PROBE cube", n, cls, a.get_actor_location(), c.get_world_scale())
