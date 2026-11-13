"""Rebuild the L_Fernwick diorama (plinth, streets, Meshy buildings/props). Editor must be open with L_Fernwick loaded.
Idempotent: everything it spawns is tagged DioramaGen and removed first. Run: python Tools/build_diorama.py"""
import sys, json, os
sys.path.insert(0, os.path.dirname(__file__))
import mcp
mcp.init()
SC = "editor_toolset.toolsets.scene.SceneTools"; AC = "editor_toolset.toolsets.actor.ActorTools"
PR = "editor_toolset.toolsets.primitive.PrimitiveTools"; OB = "editor_toolset.toolsets.object.ObjectTools"
L = "/Game/_Game/Maps/L_Fernwick.L_Fernwick:PersistentLevel."
MAT = "/Game/_Game/Core/Materials/"
MESH = "/Game/_Game/ThirdParty/Meshy/city_{0}/StaticMeshes/city_{0}.city_{0}"

def call(ts, tn, a):
    r = mcp.tool("call_tool", {"toolset_name": ts, "tool_name": tn, "arguments": a})
    t = r["content"][0]["text"]
    if r.get("isError") or t.startswith("Function"):
        print("ERR", tn, t[:200]); return None
    return json.loads(t).get("returnValue")

V = lambda x, y, z: {"x": x, "y": y, "z": z}
ref = lambda p: {"refPath": p}

def mat(comp, mi):
    call(OB, "set_properties", {"instance": comp, "values": json.dumps({"OverrideMaterials": [{"refPath": MAT + mi + "." + mi}]})})

def clean():
    for a in call(SC, "find_actors", {"name": "", "tag": "DioramaGen", "collision_channels": []}) or []:
        call(SC, "remove_from_scene", {"actor": a})

def actor(label, x=0, y=0, z=0):
    a = call(SC, "add_to_scene_from_class", {"actor_type": ref("/Script/Engine.Actor"), "name": label, "xform": {"location": V(x, y, z)}})
    call(AC, "add_tag", {"actor": a, "tag": "DioramaGen"}); call(AC, "set_label", {"actor": a, "label": label})
    return a

class Base:
    def __init__(self, label): self.a = actor(label); self.n = 0
    def box(self, dim, x, y, z, mi):
        self.n += 1
        c = call(PR, "add_cube", {"actor": self.a, "name": f"B{self.n:03d}", "dimensions": V(*dim), "local_transform": {"location": V(x, y, z)}})
        if c: mat(c, mi)

def mesh(kind, label, x, y, yaw, scale, zsink=0.0, heightfrac=0.5):
    # meshes are centred on origin, ~190 across: lift so the bottom sits on z=0 (heightfrac = half-height/190 of that mesh)
    a = call(SC, "add_to_scene_from_asset", {"asset_path": MESH.format(kind), "name": label,
             "xform": {"location": V(x, y, HALF[kind] * scale - zsink), "rotation": {"pitch": 0, "yaw": yaw, "roll": 0}, "scale": V(scale, scale, scale)}})
    call(AC, "add_tag", {"actor": a, "tag": "DioramaGen"})
    for tag in MOTION.get(kind, []):   # ULanAmbientMotion tags (ALanCityMood attaches the component at runtime)
        call(AC, "add_tag", {"actor": a, "tag": tag})
    return a

MOTION = {"tree_big": ["Sway"], "tree_small": ["Sway"], "van": ["Bob"]}

class _Half(dict):
    def __missing__(self, k):
        b = call("editor_toolset.toolsets.static_mesh.StaticMeshTools", "get_bounds", {"mesh": ref(MESH.format(k))})
        self[k] = -b["min"]["z"]; return self[k]
HALF = _Half()

def build_base():
    b = Base("Diorama_Base")
    X, Y = 7400, 3900
    b.box((X, Y, 500), 0, 0, -250, "MI_GroundDark")          # stone wall
    b.box((X + 100, Y + 100, 40), 0, 0, -20, "MI_Cream")     # cap lip
    b.box((X - 100, Y - 100, 12), 0, 0, 6, "MI_Sand")        # sidewalk deck
    # roads
    b.box((X - 100, 300, 6), 0, 0, 15, "MI_Ink")             # spine along X
    for cx in (-1500, 1500):
        b.box((340, Y - 100, 6), cx, 0, 16, "MI_Ink")        # cross streets along Y
    # curbs along spine
    for sy in (-165, 165):
        b.box((X - 100, 24, 10), 0, sy, 17, "MI_Cream")
    # dashed centre lines
    for i in range(-17, 18):
        b.box((110, 16, 2), i * 210, 0, 19, "MI_Cream")
    for cx in (-1500, 1500):
        for j in range(-8, 9):
            if abs(j * 210) > 200: b.box((16, 110, 2), cx, j * 210, 20, "MI_Cream")
        # crosswalks over the spine at each cross street
        for k in range(-3, 4):
            b.box((180, 36, 2), cx + 300, k * 70, 21, "MI_Cream")
    # lawns (palette green) under the residential/park areas
    for (lx, ly, w, d) in [(2500, -1100, 1500, 1500), (-800, -700, 700, 800), (-800, 650, 700, 800), (-2000, 450, 800, 800), (2300, 1000, 1300, 1400)]:
        b.box((w, d, 4), lx, ly, 15, "MI_GroundDark")
    print("base boxes", b.n)

def build_city():
    # ---- downtown (x about 0)
    mesh("hq", "HQ", 450, -820, 90, 5.2, 30)
    mesh("tower", "Tower", 450, 860, 90, 5.4, 30)
    mesh("office2", "Office2", 1050, 1400, 90, 5.8, 20)
    mesh("office1", "Office1", 1050, -1400, 100, 4.6, 20)
    mesh("apartment", "AptD", -350, 1000, 80, 4.2, 20)
    mesh("tree_big", "TreeA", -750, 450, 0, 3.0)
    mesh("tree_small", "TreeB", -800, -450, 40, 2.6)
    mesh("van", "NewsVan", -650, -60, 0, 2.6)
    mesh("bench", "BenchA", -120, -330, 90, 2.0)
    # ---- harbor (x about -2400)
    mesh("cafe", "CafeH", -2450, -850, 90, 4.2, 20)
    mesh("shop", "ShopH", -2500, 720, 90, 4.4, 10)
    mesh("warehouse", "Warehouse", -3050, 1000, 100, 4.6, 10)
    mesh("tree_small", "TreeH", -2000, 400, 0, 2.6)
    mesh("bench", "BenchH", -2000, -330, 90, 2.0)
    # ---- suburb (x about 2400)
    mesh("house", "HouseS1", 1950, -950, 90, 3.4, 10)
    mesh("house", "HouseS2", 2500, -950, 100, 3.4, 10)
    mesh("cafe", "CafeS", 3050, -900, 90, 4.0, 20)
    mesh("shop", "ShopS", 2300, 450, 70, 4.2, 10)
    mesh("apartment", "AptS", 3050, 700, 90, 4.0, 20)
    mesh("tree_big", "TreeS", 2000, 0, 0, 3.0)
    mesh("tree_small", "TreeS2", 2800, 330, 0, 2.6)
    # ---- landmarks (replace the old flat-colour landmark actors, removed once by hand)
    mesh("school", "School", 2300, 1450, 90, 5.0, 20)
    mesh("lighthouse", "Lighthouse", -2400, 1450, 90, 5.6, 20)
    # ---- extra kit: harbor containers, downtown fountain, bus stops
    mesh("containers", "Containers", -3000, -600, 80, 4.6, 10)
    mesh("fountain", "Fountain", -1050, 750, 0, 2.4)
    mesh("busstop", "BusStopD", -250, 330, 90, 2.6)
    mesh("busstop", "BusStopS", 1800, -330, 90, 2.6)
    # ---- street lamps along the spine
    for i, x in enumerate(range(-3000, 3001, 600)):
        if abs(abs(x) - 1500) < 300: continue
        mesh("lamp", f"Lamp{i}", x, -250 if i % 2 == 0 else 250, 90 if i % 2 == 0 else -90, 1.9)

if __name__ == "__main__":
    clean()
    build_base()
    build_city()
    print("done")
