"""Headless: import RawAssets/fal_audio/*.wav -> /Game/_Game/Audio/Sfx and RawAssets/fal_audio/music/*.wav -> /Game/_Game/Audio/Music
as SoundWave (SW_<file>); *_loop and music beds are flagged looping.
Run with the editor CLOSED: UnrealEditor-Cmd.exe <uproject> -ExecutePythonScript="Tools/import_audio.py" -unattended -nullrhi -nosplash"""
import glob, os
import unreal

root = unreal.SystemLibrary.get_project_directory()
tasks = []
for sub, dest in (("", "/Game/_Game/Audio/Sfx"), ("voice", "/Game/_Game/Audio/Voice"), ("music", "/Game/_Game/Audio/Music")):
    for f in sorted(glob.glob(os.path.join(root, "RawAssets", "fal_audio", sub, "*.wav"))):
        t = unreal.AssetImportTask()
        t.filename = f
        t.destination_path = dest
        t.destination_name = "SW_" + os.path.splitext(os.path.basename(f))[0]
        t.automated = True; t.save = True; t.replace_existing = True
        tasks.append((t, sub == "music" or f.endswith("_loop.wav") or f.endswith("crowd_murmur.wav") or f.endswith("ufo_hum.wav")))
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t for t, _ in tasks])
for t, loop in tasks:
    for p in t.imported_object_paths:
        a = unreal.load_asset(p)
        if a and loop:
            a.set_editor_property("looping", True)
            unreal.EditorAssetLibrary.save_loaded_asset(a)
    print("IMPORTED", t.destination_name, loop)
