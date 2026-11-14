"""Create /Game/_Game/Core/Materials/M_Beam: additive, unlit-looking warm glow for the UFO beam rings (overlapping rings add up
into a soft, brighter core). Usable with instanced meshes. Run with the editor open: python Tools/make_beam_material.py"""
import sys, json
sys.path.insert(0, 'Tools')
import mcp
mcp.init()
M = "editor_toolset.toolsets.material.MaterialTools"; O = "editor_toolset.toolsets.object.ObjectTools"
def c(ts, tn, a):
    return mcp.tool("call_tool", {"toolset_name": ts, "tool_name": tn, "arguments": a})["content"][0]["text"]
print(c(M, "create_material", {"folder_path": "/Game/_Game/Core/Materials", "asset_name": "M_Beam"})[:200])
m = {"refPath": "/Game/_Game/Core/Materials/M_Beam.M_Beam"}
print(c(O, "set_properties", {"instance": m, "values": json.dumps({"BlendMode": "BLEND_Additive", "bUsedWithInstancedStaticMeshes": True, "TwoSided": True})}))
def n(cls, props=None):
    e = json.loads(c(M, "add_expression", {"material_or_function": m, "expression_class": {"refPath": "/Script/Engine.MaterialExpression" + cls}, "x": -600, "y": 0}))["returnValue"]
    if props:
        ok = c(O, "set_properties", {"instance": e, "values": json.dumps(props)})
        if "true" not in ok: print("setprops fail", cls, props, ok[:150])
    return e
glow = n("Constant3Vector", {"Constant": {"r": 1.0, "g": 0.86, "b": 0.38, "a": 1.0}})
print(c(M, "connect_to_output", {"expression": glow, "output_name": "", "material_property": "MP_EmissiveColor"}))
op = n("Constant", {"R": 0.30})
print(c(M, "connect_to_output", {"expression": op, "output_name": "", "material_property": "MP_Opacity"}))
print(c(M, "recompile", {"material_or_function": m}))
print(c("editor_toolset.toolsets.asset.AssetTools", "save_assets", {"asset_paths": ["/Game/_Game/Core/Materials/M_Beam"]}))
