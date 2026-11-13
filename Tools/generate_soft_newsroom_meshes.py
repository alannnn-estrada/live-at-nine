from __future__ import annotations

import math
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1] / "SourceArt" / "SoftNewsroom"


class Obj:
    def __init__(self, name: str):
        self.name = name
        self.vertices: list[tuple[float, float, float]] = []
        self.faces: list[tuple[str, tuple[int, ...]]] = []

    def face(self, material: str, points: list[tuple[float, float, float]]) -> None:
        start = len(self.vertices) + 1
        self.vertices.extend(points)
        self.faces.append((material, tuple(range(start, start + len(points)))))

    def box(self, material: str, lo: tuple[float, float, float], hi: tuple[float, float, float]) -> None:
        x0, y0, z0 = lo
        x1, y1, z1 = hi
        p = [(x0,y0,z0),(x1,y0,z0),(x1,y1,z0),(x0,y1,z0),
             (x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)]
        for indices in [(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]:
            self.face(material, [p[i] for i in indices])

    def beveled_box(self, material: str, x: float, y: float, z0: float, z1: float, bevel: float) -> None:
        ring = [(-x + bevel, -y), (x - bevel, -y), (x, -y + bevel), (x, y - bevel),
                (x - bevel, y), (-x + bevel, y), (-x, y - bevel), (-x, -y + bevel)]
        low = [(px, py, z0) for px, py in ring]
        high = [(px, py, z1) for px, py in ring]
        self.face(material, list(reversed(low)))
        self.face(material, high)
        for i in range(8):
            j = (i + 1) % 8
            self.face(material, [low[i], low[j], high[j], high[i]])

    def cylinder_y(self, material: str, x: float, y: float, z: float, radius: float, width: float, segments: int = 16) -> None:
        y0, y1 = y - width / 2, y + width / 2
        ring0 = [(x + math.cos(i * 2 * math.pi / segments) * radius, y0,
                  z + math.sin(i * 2 * math.pi / segments) * radius) for i in range(segments)]
        ring1 = [(px, y1, pz) for px, _, pz in ring0]
        for i in range(segments):
            j = (i + 1) % segments
            self.face(material, [ring0[i], ring0[j], ring1[j], ring1[i]])
        self.face(material, list(reversed(ring0)))
        self.face(material, ring1)

    def ellipsoid(self, material: str, center: tuple[float, float, float], radii: tuple[float, float, float], segments: int = 10, rings: int = 6) -> None:
        cx, cy, cz = center
        rx, ry, rz = radii
        grid = []
        for lat in range(rings + 1):
            phi = -math.pi / 2 + math.pi * lat / rings
            row = []
            for lon in range(segments):
                theta = 2 * math.pi * lon / segments
                row.append((cx + rx * math.cos(phi) * math.cos(theta),
                            cy + ry * math.cos(phi) * math.sin(theta),
                            cz + rz * math.sin(phi)))
            grid.append(row)
        for lat in range(rings):
            for lon in range(segments):
                nxt = (lon + 1) % segments
                self.face(material, [grid[lat][lon], grid[lat][nxt], grid[lat + 1][nxt], grid[lat + 1][lon]])

    def leaf_ellipsoid(self, material: str, start: tuple[float, float, float], end: tuple[float, float, float], width: float, thickness: float) -> None:
        d = [end[i] - start[i] for i in range(3)]
        length = math.sqrt(sum(v * v for v in d))
        u = [v / length for v in d]
        helper = [0, 0, 1] if abs(u[2]) < .85 else [0, 1, 0]
        v = [helper[1] * u[2] - helper[2] * u[1], helper[2] * u[0] - helper[0] * u[2], helper[0] * u[1] - helper[1] * u[0]]
        vl = math.sqrt(sum(x * x for x in v))
        v = [x / vl for x in v]
        w = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
        center = [(start[i] + end[i]) / 2 for i in range(3)]
        rx, ry, rz = length * .62, width, thickness
        seg, ring_count = 8, 4
        grid = []
        for lat in range(ring_count + 1):
            phi = -math.pi / 2 + math.pi * lat / ring_count
            row = []
            for lon in range(seg):
                theta = 2 * math.pi * lon / seg
                a, b, c = rx * math.cos(phi) * math.cos(theta), ry * math.cos(phi) * math.sin(theta), rz * math.sin(phi)
                row.append(tuple(center[i] + u[i] * a + v[i] * b + w[i] * c for i in range(3)))
            grid.append(row)
        for lat in range(ring_count):
            for lon in range(seg):
                nxt = (lon + 1) % seg
                self.face(material, [grid[lat][lon], grid[lat][nxt], grid[lat + 1][nxt], grid[lat + 1][lon]])

    def leaf(self, base: tuple[float, float, float], tip: tuple[float, float, float], width: float, material: str) -> None:
        bx, by, bz = base
        tx, ty, tz = tip
        dx, dy = tx - bx, ty - by
        length = math.hypot(dx, dy) or 1
        px, py = -dy / length * width, dx / length * width
        mid = ((bx + tx) / 2, (by + ty) / 2, (bz + tz) / 2 + width * .22)
        left, right = (bx + px, by + py, bz), (bx - px, by - py, bz)
        self.face(material, [left, mid, tip])
        self.face(material, [mid, right, tip])
        self.face(material, [mid, left, right])

    def write(self, path: Path, materials: dict[str, tuple[float, float, float]]) -> None:
        path.parent.mkdir(parents=True, exist_ok=True)
        mtl_path = path.with_suffix(".mtl")
        with mtl_path.open("w", encoding="ascii", newline="\n") as f:
            for name, (r, g, b) in materials.items():
                f.write(f"newmtl {name}\nKa {r:.3f} {g:.3f} {b:.3f}\nKd {r:.3f} {g:.3f} {b:.3f}\nKs 0.12 0.12 0.12\nNs 24\n\n")
        with path.open("w", encoding="ascii", newline="\n") as f:
            f.write(f"mtllib {mtl_path.name}\no {self.name}\n")
            for x, y, z in self.vertices:
                f.write(f"v {x:.4f} {y:.4f} {z:.4f}\n")
            current = None
            for material, face in self.faces:
                if material != current:
                    f.write(f"usemtl {material}\n")
                    current = material
                f.write("f " + " ".join(map(str, face)) + "\n")


def car() -> None:
    m = Obj("SoftNewsroomCar")
    # Rounded, tapered shell with glazed panels separated from the painted body.
    m.beveled_box("body_coral", 92, 43, -24, 22, 12)
    m.beveled_box("roof_cream", 39, 34, 53, 62, 9)
    # Sloped front and rear windscreens, plus individual side panes.
    for side in (-1, 1):
        y = side * 34.4
        panes = [(-36, 27, 18, 52), (3, 27, 35, 52)]
        for x0, z0, x1, z1 in panes:
            points = [(x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1)]
            m.face("glass_teal", points)
            m.face("glass_teal", list(reversed(points)))
        for x in (-1, 1):
            m.box("trim_navy", (x - 1.2, y - 1.1, 26), (x + 1.2, y + 1.1, 52))
    front = [(28, -30, 28), (28, 30, 28), (17, 28, 52), (17, -28, 52)]
    rear = [(-39, -30, 28), (-39, 30, 28), (-51, 28, 52), (-51, -28, 52)]
    for pane in (front, rear):
        m.face("glass_teal", pane)
        m.face("glass_teal", list(reversed(pane)))
    # Door seams, handles, and mirrors are placed on both sides.
    for side in (-1, 1):
        y = side * 36
        m.box("trim_navy", (-46, y - 1.2, -7), (-45, y + 1.2, 22))
        m.box("handle_metal", (-24, y * 1.05, 6), (-12, y * 1.05 + side * 2, 9))
        m.box("mirror_coral", (30, side * 37, 25), (40, side * 49, 32))
    # Four rubber tires with visible cream hubs and metal centers.
    for x in (-57, 57):
        for side in (-1, 1):
            y = side * 43
            m.cylinder_y("rubber", x, y, -21, 22, 15)
            m.cylinder_y("hub_cream", x, y + side * 7, -21, 12, 2.5, 12)
            m.cylinder_y("hub_metal", x, y + side * 8.5, -21, 5, 1.8, 10)
            # Raised painted wheel arches make the fenders read as part of the car body.
            for step in range(13):
                a0 = math.pi * step / 13
                a1 = math.pi * (step + 1) / 13
                outer = 29
                p0 = (x + math.cos(a0) * outer, y + side * 1.3, -21 + math.sin(a0) * outer)
                p1 = (x + math.cos(a1) * outer, y + side * 1.3, -21 + math.sin(a1) * outer)
                p2 = (x + math.cos(a1) * 24, y + side * 1.3, -21 + math.sin(a1) * 24)
                p3 = (x + math.cos(a0) * 24, y + side * 1.3, -21 + math.sin(a0) * 24)
                m.face("body_coral", [p0, p1, p2, p3])
    # Front grille, warm headlights, and rear lamps sit proud of the body.
    m.box("trim_navy", (90, -20, -2), (94, 20, 10))
    m.box("light_warm", (88, -37, 8), (94, -24, 17))
    m.box("light_warm", (88, 24, 8), (94, 37, 17))
    m.box("body_cream", (88, -41, -15), (95, 41, -10))
    m.box("light_red", (-94, -37, 8), (-88, -25, 16))
    m.box("light_red", (-94, 25, 8), (-88, 37, 16))
    m.box("trim_metal", (-95, -40, -15), (-88, 40, -10))
    materials = {
        "body_coral": (.96, .28, .12), "body_cream": (.94, .79, .53),
        "roof_cream": (.97, .90, .72), "glass_teal": (.22, .67, .78),
        "trim_navy": (.08, .10, .23), "rubber": (.07, .08, .10),
        "hub_cream": (.91, .79, .56), "hub_metal": (.49, .62, .65),
        "handle_metal": (.40, .52, .58), "mirror_coral": (.90, .22, .10),
        "light_warm": (1.0, .82, .35), "light_red": (.76, .09, .12),
        "trim_metal": (.43, .52, .57),
    }
    m.write(ROOT / "SM_Exp_CityCar.obj", materials)


def tree() -> None:
    m = Obj("SoftNewsroomTreeCanopy")
    # Irregular leaf masses retain a soft silhouette while avoiding the single-sphere crown.
    for center, radii, material in [
        ((0, 0, 8), (38, 34, 34), "leaf_mid"),
        ((-30, -4, 20), (29, 26, 29), "leaf_dark"),
        ((28, 3, 25), (30, 25, 31), "leaf_mid"),
        ((-12, 24, 34), (28, 24, 27), "leaf_light"),
        ((15, -24, 38), (28, 22, 26), "leaf_mid"),
        ((0, 0, 52), (23, 20, 20), "leaf_light"),
    ]:
        m.ellipsoid(material, center, radii, 9, 6)
    # Rounded low-poly leaf clusters break the crown silhouette without sharp spikes.
    leaf_colors = ["leaf_light", "leaf_mid", "leaf_accent"]
    tips = [(-50,-12,26),(-43,30,40),(-32,-45,34),(-19,48,46),(0,-48,48),
            (30,43,49),(45,20,43),(51,-12,40),(38,-42,49),(7,50,55),
            (-47,4,51),(-35,-33,56),(36,7,59),(21,-18,62),(-10,24,63),
            (47,-28,55),(-44,40,57),(14,45,60),(-5,-43,58),(38,32,60)]
    for i, tip in enumerate(tips):
        base = (tip[0] * .62, tip[1] * .62, tip[2] - 12)
        m.leaf_ellipsoid(leaf_colors[i % len(leaf_colors)], base, tip, 8 if i % 3 else 10, 4.5)
    materials = {
        "leaf_dark": (.08, .27, .17), "leaf_mid": (.16, .46, .22),
        "leaf_light": (.39, .69, .25), "leaf_accent": (.82, .73, .28),
    }
    m.write(ROOT / "SM_Exp_TreeCanopy.obj", materials)


def tower_facade() -> None:
    m = Obj("SoftNewsroomTowerFacade")
    # Raised window frames, inset blue glass, projecting sills and corner trim.
    for x in (-30, 0, 30):
        for z in (-34, -17, 0, 17, 34):
            m.box("frame", (x - 10, -2, z - 7), (x + 10, 2, z + 7))
            m.box("glass", (x - 7, -3.5, z - 5), (x + 7, -2, z + 5))
            m.box("sill", (x - 11, -3.5, z - 9), (x + 11, -1.5, z - 7))
            m.box("glass", (x - 7, 2, z - 5), (x + 7, 3.5, z + 5))
    for x in (-47, 47):
        m.box("trim", (x - 2, -2, -49), (x + 2, 2, 49))
    m.box("trim", (-49, -3, 46), (49, 3, 50))
    m.write(ROOT / "SM_Exp_TowerFacade.obj", {
        "frame": (.89, .78, .57), "glass": (.27, .61, .72),
        "sill": (.49, .63, .64), "trim": (.94, .86, .68),
    })


def house_facade() -> None:
    m = Obj("SoftNewsroomHouseFacade")
    # A front door, two deep window frames, a ledge, and corner boards.
    m.box("door_frame", (-16, -3, -49), (16, 3, 15))
    m.box("door", (-12, -4.5, -47), (12, -3, 11))
    m.box("door_glass", (-7, -5, 0), (7, -4.5, 8))
    m.box("knob", (9, -6, -20), (12, -4, -16))
    for x in (-30, 30):
        m.box("window_frame", (x - 14, -3, 12), (x + 14, 3, 42))
        m.box("window_glass", (x - 10, -4.5, 16), (x + 10, -3, 38))
        m.box("window_mullion", (x - 1.5, -5.5, 14), (x + 1.5, -3, 40))
        m.box("window_mullion", (x - 12, -5.5, 26), (x + 12, -3, 29))
        m.box("window_glass", (x - 10, 3, 16), (x + 10, 4.5, 38))
    m.box("awning", (-48, -5, 43), (48, 5, 48))
    for x in (-47, 47):
        m.box("corner", (x - 2, -2, -49), (x + 2, 2, 49))
    m.write(ROOT / "SM_Exp_HouseFacade.obj", {
        "door_frame": (.88, .72, .48), "door": (.94, .35, .18),
        "door_glass": (.27, .61, .72), "knob": (.68, .63, .46),
        "window_frame": (.94, .84, .64), "window_glass": (.31, .68, .76),
        "window_mullion": (.89, .78, .57), "awning": (.93, .73, .35),
        "corner": (.94, .84, .64),
    })


if __name__ == "__main__":
    car()
    tree()
    tower_facade()
    house_facade()
    print(f"Generated source meshes in {ROOT}")
