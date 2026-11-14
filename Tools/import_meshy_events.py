"""Headless: import the event Meshy GLBs (pigeon, fish) to /Game/_Game/ThirdParty/Meshy/ (Interchange adds the city_<name>/ folder) like the city kit.
Run with the editor CLOSED: UnrealEditor-Cmd.exe <uproject> -ExecutePythonScript="Tools/import_meshy_events.py" -unattended -nullrhi -nosplash"""
import os
import unreal

root = unreal.SystemLibrary.get_project_directory()
tasks = []
for name in ("pigeon", "fish"):
    t = unreal.AssetImportTask()
    t.filename = os.path.join(root, "RawAssets", "meshy", f"city_{name}.glb")
    t.destination_path = "/Game/_Game/ThirdParty/Meshy"
    t.destination_name = f"city_{name}"
    t.automated = True; t.save = True; t.replace_existing = False
    tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for t in tasks:
    print("IMPORTED", t.destination_name, list(t.imported_object_paths))
