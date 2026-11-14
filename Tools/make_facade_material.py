"""Create /Game/_Game/Core/Materials/M_Facade: procedural window grid for the sprawl skyline boxes (param Tint = wall colour).
World-space cells (no UVs), so it works on any scaled/instanced cube: windows every 150 uu in Z and 130 uu along the wall,
no windows on roofs or the ground floor, ~22% of the windows lit (palette glow). Run with the editor open: python Tools/make_facade_material.py"""
import sys, json
sys.path.insert(0, 'Tools')
import mcp
mcp.init()
M = "editor_toolset.toolsets.material.MaterialTools"; O = "editor_toolset.toolsets.object.ObjectTools"
def c(ts, tn, a):
    return mcp.tool("call_tool", {"toolset_name": ts, "tool_name": tn, "arguments": a})["content"][0]["text"]
print(c(M, "create_material", {"folder_path": "/Game/_Game/Core/Materials", "asset_name": "M_Facade"})[:200])
m = {"refPath": "/Game/_Game/Core/Materials/M_Facade.M_Facade"}
col = [0]
def n(cls, props=None, x=0, y=0):
    e = json.loads(c(M, "add_expression", {"material_or_function": m, "expression_class": {"refPath": "/Script/Engine.MaterialExpression" + cls}, "x": -2400 + x * 220, "y": y * 150}))["returnValue"]
    if props:
        ok = c(O, "set_properties", {"instance": e, "values": json.dumps(props)})
        if "true" not in ok: print("setprops fail", cls, props, ok[:100])
    return e
def link(a, b, inp, out=""):
    r = c(M, "connect_expressions", {"from_expression": a, "from_output_name": out, "to_expression": b, "to_input_name": inp})
    if r.strip() != '{"returnValue":null}': print("link?", inp, r[:200])
def k(v, x, y): return n("Constant", {"R": v}, x, y)
def op(cls, a, b, x, y):
    e = n(cls, None, x, y); link(a, e, "A"); link(b, e, "B"); return e
def un(cls, a, x, y, props=None):
    e = n(cls, props, x, y); link(a, e, "None"); return e
def mask(src, ch, x, y, out=""):
    e = n("ComponentMask", {"R": ch == 0, "G": ch == 1, "B": ch == 2, "A": False}, x, y); link(src, e, "None", out); return e

wp = n("WorldPosition", None, 0, 0)
px = mask(wp, 0, 1, 0, "XYZ"); py = mask(wp, 1, 1, 1, "XYZ"); pz = mask(wp, 2, 1, 2, "XYZ")
# floor cells (Z) and wall cells (X+Y: changes along either wall direction)
fz = op("Divide", pz, k(150.0, 2, 3), 2, 2)
fi = un("Floor", fz, 3, 2); frz = un("Frac", fz, 3, 3)
sd = op("Add", px, py, 2, 0)
fd = op("Divide", sd, k(130.0, 2, 1), 3, 0)
ci = un("Floor", fd, 4, 0); frd = un("Frac", fd, 4, 1)
def band(fr, lo, hi, x, y):
    a = un("Saturate", op("Multiply", op("Subtract", fr, k(lo, x, y), x, y), k(100.0, x, y + 1), x + 1, y), x + 2, y)
    b = un("Saturate", op("Multiply", op("Subtract", k(hi, x, y + 2), fr, x, y + 2), k(100.0, x, y + 3), x + 1, y + 2), x + 2, y + 2)
    return op("Multiply", a, b, x + 3, y)
wz = band(frz, 0.2, 0.75, 5, 4)
wd = band(frd, 0.18, 0.78, 5, 9)
win = op("Multiply", wz, wd, 9, 6)
# no windows on roofs (normal.z) and on the ground floor (z < 120)
nrm = n("VertexNormalWS", None, 0, 6); nz = mask(nrm, 2, 1, 6)
side = un("OneMinus", un("Saturate", op("Multiply", un("Abs", nz, 2, 6), k(3.0, 2, 7), 3, 6), 4, 6), 5, 6)
gz = un("Saturate", op("Multiply", op("Subtract", pz, k(120.0, 2, 8), 3, 8), k(0.05, 3, 9), 4, 8), 5, 8)
winf = op("Multiply", op("Multiply", win, side, 10, 6), gz, 11, 6)
# lit windows: hash of the (floor, wall cell) pair
hsh = op("Add", op("Multiply", fi, k(12.9898, 5, 14), 6, 14), op("Multiply", ci, k(78.233, 5, 15), 6, 15), 7, 14)
sn = un("Sine", hsh, 8, 14, {"Period": 6.2831853})
fh = un("Frac", op("Multiply", sn, k(43758.5453, 8, 15), 9, 14), 10, 14)
lit = un("Saturate", op("Multiply", op("Subtract", fh, k(0.78, 10, 15), 11, 14), k(50.0, 11, 15), 12, 14), 13, 14)
ink = n("Constant3Vector", {"Constant": {"r": 0.03, "g": 0.035, "b": 0.12, "a": 1}}, 12, 0)   # window glass: ink navy
glow = n("Constant3Vector", {"Constant": {"r": 1.0, "g": 0.89, "b": 0.19, "a": 1}}, 12, 1)    # palette glow #FFF27A
glass = n("LinearInterpolate", None, 14, 0); link(ink, glass, "A"); link(glow, glass, "B"); link(lit, glass, "Alpha")
tint = n("VectorParameter", {"ParameterName": "Tint", "DefaultValue": {"r": 0.201, "g": 0.262, "b": 1.0, "a": 1}}, 12, 3)
amt = op("Multiply", winf, k(0.92, 13, 6), 14, 6)
fin = n("LinearInterpolate", None, 15, 2); link(tint, fin, "A"); link(glass, fin, "B"); link(amt, fin, "Alpha")
print(c(M, "connect_to_output", {"expression": fin, "output_name": "", "material_property": "MP_BaseColor"}))
print(c(M, "connect_to_output", {"expression": k(1.0, 15, 6), "output_name": "", "material_property": "MP_Roughness"}))
# lit windows also glow a little
em = op("Multiply", glow, op("Multiply", lit, winf, 14, 8), 16, 8)
print(c(M, "connect_to_output", {"expression": em, "output_name": "", "material_property": "MP_EmissiveColor"}))
print(c(O, "set_properties", {"instance": m, "values": json.dumps({"bUsedWithInstancedStaticMeshes": True})}))  # sprawl boxes are instanced
print(c(M, "recompile", {"material_or_function": m}))
print(c("editor_toolset.toolsets.asset.AssetTools", "save_assets", {"asset_paths": ["/Game/_Game/Core/Materials/M_Facade"]}))
