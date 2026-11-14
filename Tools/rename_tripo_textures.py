"""Headless: give every imported Tripo model a predictable colour-texture name so C++ can skin instanced meshes.
After import_tripo.py, rename /Game/_Game/ThirdParty/Tripo/<n>/Textures/<anything> to T_<n> (first Texture2D only).
Run with the editor CLOSED:
  UnrealEditor-Cmd.exe <uproject> -ExecutePythonScript="Tools/rename_tripo_textures.py" -unattended -nullrhi -nosplash
Idempotent: skips models that already have T_<n>."""
import unreal

base = "/Game/_Game/ThirdParty/Tripo"
lib = unreal.EditorAssetLibrary
for model in lib.list_assets(base, recursive=False, include_folder=True):
    folder = model.rstrip("/")
    name = folder.split("/")[-1]
    tex_dir = f"{folder}/Textures"
    if not lib.does_directory_exist(tex_dir):
        continue
    if lib.does_asset_exist(f"{tex_dir}/T_{name}"):
        print("OK", name)
        continue
    for path in lib.list_assets(tex_dir, recursive=False, include_folder=False):
        asset = lib.load_asset(path)
        if isinstance(asset, unreal.Texture2D):
            lib.rename_asset(path, f"{tex_dir}/T_{name}")
            lib.save_asset(f"{tex_dir}/T_{name}")
            print("RENAMED", name)
            break
