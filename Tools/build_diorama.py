"""Rebuild the L_Fernwick board (deck, streets, Meshy buildings/props). Editor must be open with L_Fernwick loaded.
Idempotent: everything it spawns is tagged DioramaGen and removed first. Run: python Tools/build_diorama.py

THE STREET GRID (shared with the generated city, see World/LanCitySprawl.h - keep the numbers in sync):
  avenue (E-W) at y = 0, width 300; side streets (E-W) at y = +-1500, width 300;
  cross streets (N-S) at x = +-1500 (and every 3000 further out), width 340.
  A block is the rectangle between four streets: 2660 wide, 1200 deep, three lots of ~887 side by side.
  The board is the three central blocks (x -4330..4330) of the two block rows next to the avenue (y -1650..1650);
  ALanCitySprawl generates the rest on the same lines, so every street runs on into the sprawl.
"""
import sys, json, os
sys.path.insert(0, os.path.dirname(__file__))
import mcp
mcp.init()
SC = "editor_toolset.toolsets.scene.SceneTools"; AC = "editor_toolset.toolsets.actor.ActorTools"
PR = "editor_toolset.toolsets.primitive.PrimitiveTools"; OB = "editor_toolset.toolsets.object.ObjectTools"
MAT = "/Game/_Game/Core/Materials/"
MESH = "/Game/_Game/ThirdParty/Meshy/city_{0}/StaticMeshes/city_{0}.city_{0}"

CELL_X, CELL_Y = 3000.0, 1500.0
SW_NS, SW_EW = 340.0, 300.0
BLOCK_HALF_X, BLOCK_HALF_Y = (CELL_X - SW_NS) / 2, (CELL_Y - SW_EW) / 2     # 1330, 600
LOT_W = BLOCK_HALF_X * 2 / 3                                                  # 886.7
BOARD_X, BOARD_Y = 4330.0, 1650.0
NS_STREETS = (-1500.0, 1500.0)      # cross streets inside the board
EW_STREETS = (-1500.0, 0.0, 1500.0)   # side streets + the avenue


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
    # old hand-placed decoration toys sat on what is now the E-W side street
    for a in call(SC, "find_actors", {"name": "Deco_", "tag": "", "collision_channels": []}) or []:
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

# ULanAmbientMotion tags (ALanCityMood attaches the component at runtime)
MOTION = {"tree_big": ["Sway"], "tree_small": ["Sway"], "van": ["Bob"]}
# kinds the tornado may pick up (ALanEventPlayer, tag "Liftable"); the tall landmarks stay put
LIFTABLE = {"bench", "busstop", "van", "lamp", "tree_big", "tree_small", "cafe", "shop", "house", "apartment", "warehouse", "containers"}

class _Half(dict):
    def __missing__(self, k):
        b = call("editor_toolset.toolsets.static_mesh.StaticMeshTools", "get_bounds", {"mesh": ref(MESH.format(k))})
        self[k] = -b["min"]["z"]; return self[k]
HALF = _Half()

def mesh(kind, label, x, y, yaw, scale, zsink=0.0):
    # meshes are centred on origin, ~190 across: lift so the bottom sits on z=0 (the deck top is z=12)
    a = call(SC, "add_to_scene_from_asset", {"asset_path": MESH.format(kind), "name": label,
             "xform": {"location": V(x, y, HALF[kind] * scale - zsink), "rotation": {"pitch": 0, "yaw": yaw, "roll": 0}, "scale": V(scale, scale, scale)}})
    call(AC, "add_tag", {"actor": a, "tag": "DioramaGen"})
    for tag in MOTION.get(kind, []):
        call(AC, "add_tag", {"actor": a, "tag": tag})
    if kind in LIFTABLE:
        call(AC, "add_tag", {"actor": a, "tag": "Liftable"})
    return a


def lot(bx, by, l):
    """Centre of lot l (0..2, west to east) of the block (bx = -1/0/1 columns, by = +1 north / -1 south of the avenue)."""
    return bx * CELL_X + (l - 1) * LOT_W, by * (CELL_Y / 2)


def build_base():
    b = Base("Diorama_Base")
    W, D = BOARD_X * 2, BOARD_Y * 2
    b.box((W, D, 12), 0, 0, 6, "MI_Sand")                        # sidewalk deck, top z = 12 (= the sprawl ground)
    # roads, top z = 18 (= the sprawl roads)
    b.box((W, SW_EW, 6), 0, 0, 15, "MI_Ink")                     # avenue
    for y in (-1500.0, 1500.0):
        b.box((W, SW_EW, 6), 0, y, 15, "MI_Ink")                 # E-W side streets (the deck ends on their outer edge)
    for cx in NS_STREETS:
        b.box((SW_NS, D, 6), cx, 0, 15, "MI_Ink")                # cross streets
    # curbs along the avenue
    for sy in (-165, 165):
        b.box((W, 24, 10), 0, sy, 17, "MI_Cream")
    near_ns = lambda x: any(abs(x - cx) < 250 for cx in NS_STREETS)
    near_ew = lambda y: any(abs(y - cy) < 250 for cy in EW_STREETS)
    # dashed centre lines: avenue, side streets (E-W), cross streets (N-S); gaps at every intersection
    for i in range(-20, 21):
        x = i * 210
        if not near_ns(x):
            b.box((110, 16, 2), x, 0, 19, "MI_Cream")
            for y in (-1500.0, 1500.0):
                b.box((110, 16, 2), x, y, 19, "MI_Cream")
    for cx in NS_STREETS:
        for j in range(-7, 8):
            y = j * 210
            if not near_ew(y):
                b.box((16, 110, 2), cx, y, 20, "MI_Cream")
        # crosswalk over the avenue next to each cross street
        for k in range(-3, 4):
            b.box((180, 36, 2), cx + 300, k * 70, 21, "MI_Cream")
    print("base boxes", b.n)
    return b


def yard(b, cx, cy, w=None, d=None):
    b.box(((w or LOT_W) - 70, (d or BLOCK_HALF_Y * 2) - 90, 4), cx, cy, 15, "MI_GroundDark")


def build_city(b):
    # ---- downtown block (x centre 0)
    mesh("apartment", "AptD", *lot(0, 1, 0), 90, 4.0, 20)
    mesh("tower", "Tower", *lot(0, 1, 1), 90, 4.2, 30)
    mesh("office2", "Office2", *lot(0, 1, 2), 90, 5.4, 20)
    px, py = lot(0, -1, 0)                                        # plaza lot: fountain, trees, bench
    yard(b, px, py)
    mesh("fountain", "Fountain", px, py, 0, 2.4)
    mesh("tree_big", "TreeA", px - 130, py + 220, 0, 3.0)
    mesh("tree_big", "TreeB", px + 270, py - 220, 40, 3.0)
    mesh("bench", "BenchA", px + 250, py + 150, 0, 2.0)
    mesh("hq", "HQ", *lot(0, -1, 1), 90, 4.2, 30)
    mesh("office1", "Office1", *lot(0, -1, 2), 100, 4.6, 20)
    # ---- harbor block (x centre -3000)
    mesh("warehouse", "Warehouse", *lot(-1, 1, 0), 90, 4.2, 10)
    mesh("shop", "ShopH", *lot(-1, 1, 1), 90, 4.2, 10)
    mesh("lighthouse", "Lighthouse", *lot(-1, 1, 2), 90, 3.6, 20)
    mesh("containers", "Containers", *lot(-1, -1, 0), 80, 4.2, 10)
    mesh("cafe", "CafeH", *lot(-1, -1, 1), 90, 4.2, 20)
    px, py = lot(-1, -1, 2)
    yard(b, px, py)
    mesh("tree_small", "TreeH1", px - 200, py + 200, 0, 2.6)
    mesh("tree_big", "TreeH2", px + 90, py - 150, 0, 3.0)
    mesh("bench", "BenchH", px + 20, py + 260, 0, 2.0)
    # ---- suburb block (x centre 3000): green yards
    for l in range(3):
        for by in (1, -1):
            yard(b, *lot(1, by, l))
    mesh("shop", "ShopS", *lot(1, 1, 0), 90, 4.0, 10)             # the cat sits on this roof (ALanEventPlayer::CatRoofXY)
    mesh("school", "School", *lot(1, 1, 1), 90, 4.4, 20)
    mesh("apartment", "AptS", *lot(1, 1, 2), 90, 4.0, 20)
    mesh("house", "HouseS1", *lot(1, -1, 0), 90, 3.6, 10)
    mesh("house", "HouseS2", *lot(1, -1, 1), 100, 3.6, 10)
    mesh("cafe", "CafeS", *lot(1, -1, 2), 90, 4.0, 20)
    mesh("tree_big", "TreeS", 3000 + LOT_W / 2, 330, 0, 1.9)      # small street trees on the sidewalk
    # ---- street trees on the avenue sidewalks, on the lot boundaries (never in front of a hotspot)
    n = 0
    for bx in (-1, 0, 1):
        for sy in (-1, 1):
            for off in (-LOT_W / 2, LOT_W / 2):
                n += 1
                mesh("tree_small", f"StreetTree{n}", bx * CELL_X + off, sy * 300, n * 47 % 360, 1.5)
    # ---- parked news van + bus stops on the avenue
    mesh("van", "NewsVan", -650, -60, 0, 2.6)
    mesh("busstop", "BusStopD", -250, 262, 90, 1.9)
    mesh("busstop", "BusStopS", 1800, -262, 90, 1.9)
    # ---- street lamps along the avenue, alternating sides
    for i, x in enumerate(range(-4200, 4201, 600)):
        if abs(abs(x) - 1500) < 330: continue
        mesh("lamp", f"Lamp{i}", x, -250 if i % 2 == 0 else 250, 90 if i % 2 == 0 else -90, 1.9)


HOTSPOTS = {  # moved onto the avenue sidewalks, in front of lot centres (trees sit on lot boundaries, lamps between)
    "Hotspot_Rain": (0, 0),
    "Hotspot_Traffic": (-LOT_W, 265),
    "Hotspot_Crowd": (LOT_W, -265),
    "Hotspot_Blackout": (0, -265),
    "Hotspot_Flood": (-CELL_X, 265),
    "Hotspot_Cat": (CELL_X, 265),
}

def move_hotspots():
    for label, (x, y) in HOTSPOTS.items():
        for a in call(SC, "find_actors", {"name": label, "tag": "", "collision_channels": []}) or []:
            t = call(AC, "get_actor_transform", {"actor": a})
            t["location"]["x"] = x; t["location"]["y"] = y
            call(AC, "set_actor_transform", {"actor": a, "xform": t})
            print("hotspot", label, x, y)


if __name__ == "__main__":
    clean()
    base = build_base()
    build_city(base)
    move_hotspots()
    print("done")
