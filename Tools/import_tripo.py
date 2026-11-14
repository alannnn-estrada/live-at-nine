"""Headless: import the Tripo GLBs in RawAssets/tripo/ to /Game/_Game/ThirdParty/Tripo/ (Interchange adds the <name>/ folder:
<name>/StaticMeshes/<name>, <name>/Textures, <name>/Materials), like the Meshy city kit.
Run with the editor CLOSED:
  UnrealEditor-Cmd.exe <uproject> -ExecutePythonScript="Tools/import_tripo.py" -unattended -nullrhi -nosplash
Skips models whose folder already exists (never overwrites)."""
import os
import unreal

root = unreal.SystemLibrary.get_project_directory()
src = os.path.join(root, "RawAssets", "tripo")
tasks = []
for fn in sorted(os.listdir(src)):
    if not fn.endswith(".glb"):
        continue
    name = fn[:-4]
    if unreal.EditorAssetLibrary.does_directory_exist(f"/Game/_Game/ThirdParty/Tripo/{name}"):
        print("SKIP", name)
        continue
    t = unreal.AssetImportTask()
    t.filename = os.path.join(src, fn)
    t.destination_path = "/Game/_Game/ThirdParty/Tripo"
    t.destination_name = name
    t.automated = True
    t.save = True
    t.replace_existing = False
    tasks.append(t)
if tasks:
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for t in tasks:
    print("IMPORTED", t.destination_name, list(t.imported_object_paths))
