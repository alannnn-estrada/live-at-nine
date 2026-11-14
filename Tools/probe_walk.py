"""Headless probe: print bounds, bone list and walk-anim length/root motion of an imported rigged Tripo walker.
  UnrealEditor-Cmd.exe <uproject> -ExecutePythonScript="Tools/probe_walk.py" -unattended -nullrhi -nosplash
Output appears as LogPython lines in Saved/Logs/LiveAtNine.log."""
import unreal

base = "/Game/_Game/ThirdParty/Tripo/rg_man_walk/SkeletalMeshes/"
mesh = unreal.load_asset(base + "rg_man_walk")
anim = unreal.load_asset(base + "rg_man_walk_Anim")
print("PROBE mesh", mesh, "anim", anim)
if mesh:
    b = mesh.get_bounds()
    print("PROBE bounds origin", b.origin, "extent", b.box_extent)
    print("PROBE materials", [m.material_slot_name for m in mesh.materials])
if anim:
    print("PROBE length", anim.get_play_length(), "rate", anim.get_editor_property("rate_scale"), "rootmotion", anim.get_editor_property("enable_root_motion"))
