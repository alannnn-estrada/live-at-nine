"""Headless: allow M_MeshyTex (and its dynamic instances) on skeletal meshes, needed for the rigged Tripo walkers.
Without the usage flag a cooked build falls back to the default material.
  UnrealEditor-Cmd.exe <uproject> -ExecutePythonScript="Tools/set_skeletal_flag.py" -unattended -nullrhi -nosplash"""
import unreal

path = "/Game/_Game/Core/Materials/M_MeshyTex"
m = unreal.load_asset(path)
m.set_editor_property("used_with_skeletal_mesh", True)
unreal.MaterialEditingLibrary.recompile_material(m)
unreal.EditorAssetLibrary.save_asset(path)
print("SKELFLAG", m.get_editor_property("used_with_skeletal_mesh"))
