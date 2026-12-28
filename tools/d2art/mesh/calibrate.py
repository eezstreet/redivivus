#!/usr/bin/env python3
"""calibrate.py: measures the camera of the 8 pre-rendered monster directions, then carves a visual hull.

  python tools/d2art/mesh/calibrate.py selftest            # checks the method on a synthetic shape
  python tools/d2art/mesh/calibrate.py fa --mode nu --var rh=axe --var sh=buc

Elevation. The eight directions are 45 degrees apart around the vertical axis. A fixed point of the
monster that is a distance r from that axis moves on screen along an ellipse as the directions
step: s*r wide and s*r*sin(E) tall, E being the camera elevation. So the screen centroid of a
component (the weapon, the shield, the head) across the 8 directions fits an ellipse whose
height/width ratio is sin(E). The fit is a 2x2 least squares per component; the ratio of its
singular values is sin(E). Components far from the axis (weapon, shield) give the best estimates.
(Scoring visual hulls against their own silhouettes was tried first: it barely changes with E.)

Origin. The mean screen x of the same centroids minus the sprite origin is the offset of the
rotation axis; it is applied to the hull.

Not measurable from the images: the scale (one sub-tile step moves a sprite 16 px across and 8 px
down, which gives 22.63 px per world unit, one unit being one sub-tile) and the mirror ambiguity.
Writes camera.json, hull.obj and hull_check.png next to the views. Needs numpy and Pillow.
"""
import argparse
import json
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from d2views import load_pose, RING8, OUT  # noqa: E402
from PIL import Image  # noqa: E402

SCALE = 16.0 / math.cos(math.radians(45))  # px per world unit, from the 2:1 tile grid
N = 64
RX, RZ = 1.8, 3.6  # grid half-width in X and Y, grid height in Z (world units)


def make_grid(n=N):
    xs = np.linspace(-RX, RX, n)
    zs = np.linspace(-0.2, RZ, int(n * (RZ + 0.2) / (2 * RX)))
    X, Y, Z = np.meshgrid(xs, xs, zs, indexing="ij")
    return np.stack([X, Y, Z], -1).reshape(-1, 3), (len(xs), len(xs), len(zs))


def project(P, az, el, scale, ox, oy):
    """Orthographic camera at azimuth az and elevation el (radians). Returns pixel columns and rows."""
    f = np.array([math.cos(az), math.sin(az), 0.0])
    right = np.array([-math.sin(az), math.cos(az), 0.0])
    up = np.array([-f[0] * math.sin(el), -f[1] * math.sin(el), math.cos(el)])
    u = ox + scale * (P @ right)
    v = oy - scale * (P @ up)
    return np.rint(u).astype(int), np.rint(v).astype(int)


def carve(P, masks, el, ox, oy, scale=SCALE, sense=1):
    keep = np.ones(len(P), bool)
    H, W = masks[0].shape
    for k, m in enumerate(masks):
        u, v = project(P, sense * k * math.pi / 4, el, scale, ox, oy)
        ok = (u >= 0) & (u < W) & (v >= 0) & (v < H)
        hit = np.zeros(len(P), bool)
        hit[ok] = m[v[ok], u[ok]]
        keep &= hit
    return keep


def dilate(m):
    o = m.copy()
    o[1:] |= m[:-1]; o[:-1] |= m[1:]; o[:, 1:] |= m[:, :-1]; o[:, :-1] |= m[:, 1:]
    return o


def ellipse_fit(cents):
    """cents: 8 (x, y) screen centroids, one per direction in facing order. Returns (sin E, x0, y0)."""
    X = np.array(cents, float).T  # 2 x 8
    c = X.mean(1, keepdims=True)
    th = np.arange(8) * math.pi / 4
    B = np.stack([np.cos(th), np.sin(th)])  # 2 x 8
    M = (X - c) @ B.T / 4.0
    sv = np.linalg.svd(M, compute_uv=False)
    return (sv[1] / sv[0] if sv[0] > 1e-9 else float("nan")), sv, float(c[0, 0]), float(c[1, 0])


def centroid(mask):
    ys, xs = np.nonzero(mask)
    return (xs.mean(), ys.mean()) if len(xs) else None


def estimate(comp_masks, origin):
    """comp_masks: {name: [8 masks]}. Returns (elevation deg, x offset px, per-component table)."""
    rows, wsum, esum, xsum = [], 0.0, 0.0, 0.0
    for name, ms in comp_masks.items():
        cs = [centroid(m) for m in ms]
        if any(c is None for c in cs):
            continue
        sinE, sv, x0, y0 = ellipse_fit(cs)
        if not (0 < sinE < 1):
            continue
        rows.append((name, sv[0], math.degrees(math.asin(sinE)), x0 - origin[0]))
        w = sv[0]  # a component far from the axis has a big ellipse: trust it more
        wsum += w; esum += w * math.degrees(math.asin(sinE)); xsum += w * (x0 - origin[0])
    return esum / wsum, xsum / wsum, rows


def write_obj(path, keep, shape, P):
    occ = keep.reshape(shape)
    nx, ny, nz = shape
    X = P[:, 0].reshape(shape); Y = P[:, 1].reshape(shape); Z = P[:, 2].reshape(shape)
    hx = (X[1, 0, 0] - X[0, 0, 0]) / 2; hy = (Y[0, 1, 0] - Y[0, 0, 0]) / 2; hz = (Z[0, 0, 1] - Z[0, 0, 0]) / 2
    pad = np.pad(occ, 1)
    verts, faces = [], []
    cache = {}
    def vid(p):
        if p not in cache:
            cache[p] = len(verts) + 1; verts.append(p)
        return cache[p]
    dirs = [((1, 0, 0), [(1, -1, -1), (1, 1, -1), (1, 1, 1), (1, -1, 1)]), ((-1, 0, 0), [(-1, -1, -1), (-1, -1, 1), (-1, 1, 1), (-1, 1, -1)]),
            ((0, 1, 0), [(-1, 1, -1), (-1, 1, 1), (1, 1, 1), (1, 1, -1)]), ((0, -1, 0), [(-1, -1, -1), (1, -1, -1), (1, -1, 1), (-1, -1, 1)]),
            ((0, 0, 1), [(-1, -1, 1), (1, -1, 1), (1, 1, 1), (-1, 1, 1)]), ((0, 0, -1), [(-1, -1, -1), (-1, 1, -1), (1, 1, -1), (1, -1, -1)])]
    for i, j, k in zip(*np.nonzero(occ)):
        for (dx, dy, dz), cs in dirs:
            if not pad[i + 1 + dx, j + 1 + dy, k + 1 + dz]:
                faces.append([vid((round(X[i, j, k] + sx * hx, 4), round(Y[i, j, k] + sy * hy, 4), round(Z[i, j, k] + sz * hz, 4))) for sx, sy, sz in cs])
    with open(path, "w") as f:
        f.write("# visual hull, units = sub-tiles, Z up, voxel surface\n")
        for v in verts: f.write("v %g %g %g\n" % v)
        for q in faces: f.write("f %d %d %d %d\n" % tuple(q))
    return len(verts), len(faces)


def synthetic_parts(p):
    x, y, z = p[:, 0], p[:, 1], p[:, 2]
    return {"body": (np.abs(x) < 0.4) & (np.abs(y) < 0.3) & (z > 0) & (z < 1.8),
            "head": ((x ** 2 + y ** 2 + (z - 2.1) ** 2) < 0.3 ** 2),
            "arm": (np.abs(x - 0.7) < 0.15) & (np.abs(y + 0.1) < 0.12) & (z > 0.9) & (z < 1.6),
            "axe": (np.abs(x + 0.3) < 0.5) & (np.abs(y - 0.55) < 0.05) & (z > 1.3) & (z < 1.5)}


def selftest():
    Pf, _ = make_grid(150)
    parts = synthetic_parts(Pf)
    ok = True
    for el_true in (20, 30, 40):
        W, H, ox, oy = 90, 100, 45, 80
        comp = {}
        for name, ins in parts.items():
            ms = []
            for k in range(8):
                u, v = project(Pf[ins], k * math.pi / 4, math.radians(el_true), SCALE, ox - 2, oy)
                m = np.zeros((H, W), bool); m[v, u] = True
                ms.append(dilate(m))
            comp[name] = ms
        el, xoff, rows = estimate(comp, (ox, oy))
        print("selftest: true elevation %d, origin x offset -2 -> estimated elevation %.1f, x offset %.1f" % (el_true, el, xoff))
        ok = ok and abs(el - el_true) < 1.5 and abs(xoff + 2) < 0.6
    return ok


def main():
    if len(sys.argv) > 1 and sys.argv[1] == "selftest":
        sys.exit(0 if selftest() else 1)
    ap = argparse.ArgumentParser()
    ap.add_argument("token")
    ap.add_argument("--mode", default="nu")
    ap.add_argument("--frame", type=int, default=0)
    ap.add_argument("--var", action="append", default=[])
    a = ap.parse_args()
    variants = dict(v.split("=") for v in a.var)
    cw, ch, origin, out, layers = load_pose(a.token, a.mode, a.frame, variants)
    comp_masks = {n: [np.array(out[d][n].split()[3]) > 0 for d in RING8] for n in layers if n in out[RING8[0]]}
    el, xoff, rows = estimate(comp_masks, origin)
    print("component   ellipse width px  elevation deg   axis x offset px")
    for name, w, e, x in rows:
        print("  %-8s  %8.2f          %6.1f          %6.2f" % (name, w, e, x))
    print("weighted estimate: elevation %.1f deg (2:1 tile projection predicts 30.0), axis offset %.2f px" % (el, xoff))
    masks = [np.array(out[d]["all"].split()[3]) > 0 for d in RING8]
    P, shape = make_grid()
    ox, oy = origin[0] + xoff, origin[1]
    keep = carve(P, masks, math.radians(el), ox, oy)
    keep30 = carve(P, masks, math.radians(30.0), origin[0], oy)
    d = os.path.join(OUT, "%s_%s" % (a.token, a.mode))
    nv, nf = write_obj(os.path.join(d, "hull.obj"), keep, shape, P)
    zs = P[keep][:, 2]
    cam = {"projection": "orthographic", "elevation_deg": el, "scale_px_per_unit": SCALE, "unit": "sub-tile",
           "origin_px": [ox, oy], "axis_offset_px": xoff, "per_component": [{"comp": n, "ellipse_width_px": w, "elevation_deg": e} for n, w, e, x in rows],
           "azimuth_step_deg": 45, "dcc_directions_in_facing_order": RING8,
           "directions_azimuth_deg": {str(dd): k * 45 for k, dd in enumerate(RING8)},
           "mirror_ambiguity": "silhouettes cannot tell left from right: if the shield ends up on the wrong side, flip X",
           "hull_voxels": int(keep.sum()), "hull_voxels_at_30deg": int(keep30.sum()),
           "hull_z_min": float(zs.min()) if keep.any() else 0, "hull_z_max": float(zs.max()) if keep.any() else 0}
    json.dump(cam, open(os.path.join(d, "camera.json"), "w"), indent=1)
    Q = P[keep]
    S = 4
    sheet = Image.new("RGB", (8 * cw * S, ch * S), (20, 20, 20))
    for k, dd in enumerate(RING8):
        u, v = project(Q, k * math.pi / 4, math.radians(el), SCALE, ox, oy)
        okk = (u >= 0) & (u < cw) & (v >= 0) & (v < ch)
        r = np.zeros((ch, cw), bool); r[v[okk], u[okk]] = True; r = dilate(r)
        rgb = np.zeros((ch, cw, 3), np.uint8)
        rgb[masks[k]] = (120, 120, 120)
        rgb[r & ~masks[k]] = (255, 0, 0)
        rgb[r & masks[k]] = (200, 200, 90)
        sheet.paste(Image.fromarray(rgb).resize((cw * S, ch * S), Image.NEAREST), (k * cw * S, 0))
    sheet.save(os.path.join(d, "hull_check.png"))
    print("hull: %d voxels (z %.2f..%.2f units, %d voxels if 30 deg is forced); wrote camera.json, hull.obj (%d quads), hull_check.png in %s"
          % (keep.sum(), cam["hull_z_min"], cam["hull_z_max"], keep30.sum(), nf, d))


if __name__ == "__main__":
    main()
