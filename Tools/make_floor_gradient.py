"""Create /Game/_Game/Core/Materials/M_FloorGradient: periwinkle -> pink fade along world +X (far side of the Recon view)."""
import sys, json
sys.path.insert(0, 'Tools')
import mcp
mcp.init()
M = "editor_toolset.toolsets.material.MaterialTools"; O = "editor_toolset.toolsets.object.ObjectTools"
def c(ts, tn, a):
    return mcp.tool("call_tool", {"toolset_name": ts, "tool_name": tn, "arguments": a})["content"][0]["text"]
print(c(M, "create_material", {"folder_path": "/Game/_Game/Core/Materials", "asset_name": "M_FloorGradient"})[:200])
m = {"refPath": "/Game/_Game/Core/Materials/M_FloorGradient.M_FloorGradient"}
def n(cls, props=None, col=0, row=0):
    e = json.loads(c(M, "add_expression", {"material_or_function": m, "expression_class": {"refPath": "/Script/Engine.MaterialExpression" + cls}, "x": -1200 + col * 220, "y": row * 160}))["returnValue"]
    if props:
        ok = c(O, "set_properties", {"instance": e, "values": json.dumps(props)})
        if "true" not in ok: print("setprops fail", cls, props, ok[:100])
    return e
def link(a, b, inp, out=""):
    r = c(M, "connect_expressions", {"from_expression": a, "from_output_name": out, "to_expression": b, "to_input_name": inp})
    if r.strip() != '{"returnValue":null}': print("link?", inp, r[:200])
wp = n("WorldPosition", None, 0, 0)
mk = n("ComponentMask", {"R": True, "G": False, "B": False, "A": False}, 1, 0); link(wp, mk, "None", "XYZ")
off = n("Constant", {"R": 1200.0}, 1, 1); sb = n("Subtract", None, 2, 0); link(mk, sb, "A"); link(off, sb, "B")
rng = n("Constant", {"R": 7000.0}, 2, 1); dv = n("Divide", None, 3, 0); link(sb, dv, "A"); link(rng, dv, "B")
sat = n("Saturate", None, 4, 0); link(dv, sat, "None")
amt = n("Constant", {"R": 0.8}, 4, 1); ml = n("Multiply", None, 5, 0); link(sat, ml, "A"); link(amt, ml, "B")
ca = n("Constant3Vector", {"Constant": {"r": 0.201, "g": 0.262, "b": 1.0, "a": 1}}, 5, 1)   # #7C8CFF
cb = n("Constant3Vector", {"Constant": {"r": 1.0, "g": 0.275, "b": 0.474, "a": 1}}, 5, 2)   # #FF8FB7
lr = n("LinearInterpolate", None, 6, 0); link(ca, lr, "A"); link(cb, lr, "B"); link(ml, lr, "Alpha")
print(c(M, "connect_to_output", {"expression": lr, "output_name": "", "material_property": "MP_BaseColor"}))
rough = n("Constant", {"R": 1.0}, 6, 1)
print(c(M, "connect_to_output", {"expression": rough, "output_name": "", "material_property": "MP_Roughness"}))
print(c(M, "recompile", {"material_or_function": m}))
print(c("editor_toolset.toolsets.asset.AssetTools", "save_assets", {"asset_paths": ["/Game/_Game/Core/Materials/M_FloorGradient"]}))
