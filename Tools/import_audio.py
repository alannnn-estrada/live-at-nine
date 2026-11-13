"""Headless: import RawAssets/fal_audio/*.wav into /Game/_Game/Audio/Sfx as SoundWave (names SW_<file>).
Run with the editor CLOSED: UnrealEditor-Cmd.exe <uproject> -ExecutePythonScript="Tools/import_audio.py" -unattended -nullrhi -nosplash"""
import glob, os
import unreal

root = unreal.SystemLibrary.get_project_directory()
tasks = []
for f in sorted(glob.glob(os.path.join(root, "RawAssets", "fal_audio", "*.wav"))):
    t = unreal.AssetImportTask()
    t.filename = f
    t.destination_path = "/Game/_Game/Audio/Sfx"
    t.destination_name = "SW_" + os.path.splitext(os.path.basename(f))[0]
    t.automated = True; t.save = True; t.replace_existing = True
    tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for t in tasks:
    print("IMPORTED", t.destination_name, [str(o) for o in t.imported_object_paths])
