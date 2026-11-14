"""Create /Game/_Game/Core/Materials/M_MeshyTex: base-colour texture (param Tex), rough, usable with instanced meshes.
Why: the Meshy imports use the engine M_GLTF parent, which has no 'used with instanced static meshes' usage flag, so
ALanCitySprawl's ISM buildings rendered with the default material (dark grey blobs, and unlit-looking in Shipping).
ALanCitySprawl makes a dynamic instance of this material per kind and sets Tex to /Game/_Game/ThirdParty/Meshy/city_<kind>/Textures/city_<kind>_texture_0.
Run with the editor open: python Tools/make_meshy_instanced_material.py"""
import sys, json
sys.path.insert(0, 'Tools')
import mcp
mcp.init()
M = "editor_toolset.toolsets.material.MaterialTools"; O = "editor_toolset.toolsets.object.ObjectTools"
def c(ts, tn, a):
    return mcp.tool("call_tool", {"toolset_name": ts, "tool_name": tn, "arguments": a})["content"][0]["text"]
print(c(M, "create_material", {"folder_path": "/Game/_Game/Core/Materials", "asset_name": "M_MeshyTex"})[:200])
m = {"refPath": "/Game/_Game/Core/Materials/M_MeshyTex.M_MeshyTex"}
def n(cls, props=None):
    e = json.loads(c(M, "add_expression", {"material_or_function": m, "expression_class": {"refPath": "/Script/Engine.MaterialExpression" + cls}, "x": -600, "y": 0}))["returnValue"]
    if props:
        ok = c(O, "set_properties", {"instance": e, "values": json.dumps(props)})
        if "true" not in ok: print("setprops fail", cls, props, ok[:150])
    return e
tex = n("TextureSampleParameter2D", {"ParameterName": "Tex"})
print(c(M, "connect_to_output", {"expression": tex, "output_name": "RGB", "material_property": "MP_BaseColor"}))
rough = n("Constant", {"R": 0.85})
print(c(M, "connect_to_output", {"expression": rough, "output_name": "", "material_property": "MP_Roughness"}))
print(c(O, "set_properties", {"instance": m, "values": json.dumps({"bUsedWithInstancedStaticMeshes": True})}))
print(c(M, "recompile", {"material_or_function": m}))
print(c("editor_toolset.toolsets.asset.AssetTools", "save_assets", {"asset_paths": ["/Game/_Game/Core/Materials/M_MeshyTex"]}))
