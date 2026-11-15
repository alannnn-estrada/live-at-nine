"""Create /Game/_Game/Core/Materials/M_SkyGradient: flat two-sided emissive dome, warm cream at the horizon to soft blue overhead.
ALanReconPawn spawns the dome on phones only: without SkyAtmosphere the sky light has nothing to capture and every shadow is pitch black.
Run with the editor open: python Tools/make_sky_material.py"""
import sys, json
sys.path.insert(0, 'Tools')
import mcp
mcp.init()
M = "editor_toolset.toolsets.material.MaterialTools"; O = "editor_toolset.toolsets.object.ObjectTools"
def c(ts, tn, a):
    return mcp.tool("call_tool", {"toolset_name": ts, "tool_name": tn, "arguments": a})["content"][0]["text"]
print(c(M, "create_material", {"folder_path": "/Game/_Game/Core/Materials", "asset_name": "M_SkyGradient"})[:200])
m = {"refPath": "/Game/_Game/Core/Materials/M_SkyGradient.M_SkyGradient"}
print(c(O, "set_properties", {"instance": m, "values": json.dumps({"TwoSided": True})}))
def n(cls, props=None, col=0, row=0):
    e = json.loads(c(M, "add_expression", {"material_or_function": m, "expression_class": {"refPath": "/Script/Engine.MaterialExpression" + cls}, "x": -1000 + col * 220, "y": row * 160}))["returnValue"]
    if props:
        ok = c(O, "set_properties", {"instance": e, "values": json.dumps(props)})
        if "true" not in ok: print("setprops fail", cls, props, ok[:100])
    return e
def link(a, b, inp, out=""):
    r = c(M, "connect_expressions", {"from_expression": a, "from_output_name": out, "to_expression": b, "to_input_name": inp})
    if r.strip() != '{"returnValue":null}': print("link?", inp, r[:200])
wp = n("WorldPosition", None, 0, 0)
mk = n("ComponentMask", {"R": False, "G": False, "B": True, "A": False}, 1, 0); link(wp, mk, "None", "XYZ")
rng = n("Constant", {"R": 9000.0}, 1, 1); dv = n("Divide", None, 2, 0); link(mk, dv, "A"); link(rng, dv, "B")
sat = n("Saturate", None, 3, 0); link(dv, sat, "None")
low = n("Constant3Vector", {"Constant": {"r": 1.0, "g": 0.80, "b": 0.58, "a": 1}}, 3, 1)    # warm cream horizon
high = n("Constant3Vector", {"Constant": {"r": 0.45, "g": 0.55, "b": 1.0, "a": 1}}, 3, 2)  # periwinkle overhead (#7C8CFF family)
lr = n("LinearInterpolate", None, 4, 0); link(low, lr, "A"); link(high, lr, "B"); link(sat, lr, "Alpha")
print(c(M, "connect_to_output", {"expression": lr, "output_name": "", "material_property": "MP_EmissiveColor"}))
black = n("Constant3Vector", {"Constant": {"r": 0.0, "g": 0.0, "b": 0.0, "a": 1}}, 4, 1)
print(c(M, "connect_to_output", {"expression": black, "output_name": "", "material_property": "MP_BaseColor"}))
print(c(M, "recompile", {"material_or_function": m}))
print(c("editor_toolset.toolsets.asset.AssetTools", "save_assets", {"asset_paths": ["/Game/_Game/Core/Materials/M_SkyGradient"]}))
