import sys, os
import numpy as np
SP = os.path.dirname(os.path.abspath(__file__))
names = ["apartment", "office1", "office2", "hq", "warehouse", "shop", "cafe", "school", "house"]
G = 16
out = []
for n in names:
    V, F = [], []
    for l in open(SP + "/objs/city_%s.obj" % n):
        if l.startswith("v "):
            V.append([float(t) for t in l.split()[1:4]])
        elif l.startswith("f "):
            idx = [int(t.split("/")[0]) - 1 for t in l.split()[1:]]
            for i in range(1, len(idx) - 1):
                F.append([idx[0], idx[i], idx[i + 1]])
    V = np.array(V); F = np.array(F)
    # UE OBJ export: check which axis is up (the mesh is normalised to ~95 half extent)
    mn, mx = V.min(0), V.max(0)
    # sample points on triangles
    A, B, C = V[F[:, 0]], V[F[:, 1]], V[F[:, 2]]
    area = 0.5 * np.linalg.norm(np.cross(B - A, C - A), axis=1)
    pts = [V]
    rng = np.random.default_rng(1)
    for k in range(6):
        r1 = rng.random(len(F)); r2 = rng.random(len(F))
        s = np.sqrt(r1)
        pts.append(A * (1 - s)[:, None] + B * (s * (1 - r2))[:, None] + C * (s * r2)[:, None])
    P = np.vstack(pts)
    print(n, "min", mn.round(1), "max", mx.round(1), "pts", len(P))
    out.append((n, P, mn, mx))
np.save(SP + "/roof_dummy.npy", np.zeros(1))
import pickle
pickle.dump(out, open(SP + "/roof_pts.pkl", "wb"))
