import os, pickle
import numpy as np
SP = os.path.dirname(os.path.abspath(__file__))
data = pickle.load(open(SP + "/roof_pts.pkl", "rb"))
G = 14
lines = []
for n, P, mn, mx in data:
    X, Y, Z = P[:, 0], P[:, 2], P[:, 1]  # OBJ (x, y-up, z) -> UE local (x, y, z)
    x0, x1, y0, y1 = X.min(), X.max(), Y.min(), Y.max()
    cx = np.clip(((X - x0) / (x1 - x0) * G).astype(int), 0, G - 1)
    cy = np.clip(((Y - y0) / (y1 - y0) * G).astype(int), 0, G - 1)
    top = np.full((G, G), -1e9)
    cnt = np.zeros((G, G))
    np.maximum.at(top, (cx, cy), Z)
    np.add.at(cnt, (cx, cy), 1)
    ok = cnt > 20
    tops = top[ok]
    zmax = Z.max()
    # roof plateau = the top level that covers real area: drop the highest 6% of cells (spires, chimneys, antennas)
    order = np.sort(tops)[::-1]
    ref = order[max(1, int(len(order) * 0.06))]
    spots = []
    for i in range(G):
        for j in range(G):
            if not ok[i, j] or top[i, j] > ref + 3 or top[i, j] < ref - 22:
                continue
            nb = [top[a, b] for a in range(max(0, i - 1), min(G, i + 2)) for b in range(max(0, j - 1), min(G, j + 2)) if ok[a, b]]
            if max(nb) - min(nb) > 16 or len(nb) < 6:
                continue
            spots.append((max(nb) - min(nb), i, j))
    spots.sort()
    chosen = []
    for fl, i, j in spots:
        px = x0 + (i + 0.5) / G * (x1 - x0)
        py = y0 + (j + 0.5) / G * (y1 - y0)
        if all((px - c[0]) ** 2 + (py - c[1]) ** 2 > (0.30 * min(x1 - x0, y1 - y0)) ** 2 for c in chosen):
            chosen.append((px, py, float(top[i, j])))
        if len(chosen) >= 4:
            break
    print(n, "zmax", round(float(zmax), 1), "ref", round(float(ref), 1), "spots", [(round(a), round(b), round(c)) for a, b, c in chosen])
    lines.append((n, chosen))
with open(SP + "/roofspots.txt", "w") as f:
    for n, ch in lines:
        f.write('\t{ TEXT("city_%s"), { %s } },\n' % (n, ", ".join("FVector(%.1ff, %.1ff, %.1ff)" % c for c in ch)))
