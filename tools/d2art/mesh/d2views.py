#!/usr/bin/env python3
"""d2views.py: dumps one monster pose as transparent PNGs, one per direction and component, on a
common canvas, plus a views.json that says where the sprite origin is on that canvas.

  python tools/d2art/mesh/d2views.py fa --mode nu --frame 0 --var rh=axe --var sh=buc
  -> tools/d2art/out/mesh/fa_nu/dir0_all.png ... dir7_all.png, dir0_tr.png ..., views.json

Art is the lit variant of each component, or the variant given with --var. The palette shift is
not applied (pass --shift N for a TransLvl-style table from the token's own palshift.dat; N is the
table index, so TransLvl + 2). The sprite origin (0,0 in DCC frame coordinates) is where the unit
stands on the ground; views.json stores it in canvas pixels as origin_px.
Needs Pillow.
"""
import argparse
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, ".."))
from dcc import decode_dcc  # noqa: E402
from mongif import Cof, COMP, cof_direction  # noqa: E402
from PIL import Image  # noqa: E402

CACHE = os.path.join(HERE, "..", "out", "cache")
OUT = os.path.join(HERE, "..", "out", "mesh")
# DCC direction numbers in order of the game's 64-step facing, so neighbours differ by 45 degrees.
RING8 = [4, 0, 5, 1, 6, 2, 7, 3]


def load_palette(act="act1"):
    pal = open(os.path.join(CACHE, "data", "global", "palette", act, "pal.dat"), "rb").read()
    return [(pal[i * 3 + 2], pal[i * 3 + 1], pal[i * 3]) for i in range(256)]


def find_dcc(base, comp, tok, var, mode, cls):
    name = "%s%s%s%s%s.dcc" % (tok, comp, var, mode, cls)
    path = os.path.join(base, comp, name)
    if os.path.exists(path):
        return path
    for fold in COMP:
        alt = os.path.join(base, fold, name)
        if os.path.exists(alt):
            return alt
    return None


def load_pose(tok, mode, frame, variants, shift=None, act="act1"):
    """Returns (cw, ch, origin, {dcc_dir: {comp: RGBA Image, 'all': RGBA Image}}, cof layer names)."""
    base = os.path.join(CACHE, "data", "global", "monsters", tok)
    cof_files = [f for f in os.listdir(os.path.join(base, "cof")) if f.startswith(tok + mode) and f.endswith(".cof")]
    if not cof_files:
        sys.exit("no cof for %s %s" % (tok, mode))
    cof = Cof(os.path.join(base, "cof", cof_files[0]))
    pal = load_palette(act)
    table = None
    if shift is not None:
        own = open(os.path.join(base, "cof", "palshift.dat"), "rb").read()
        table = own[shift * 256:(shift + 1) * 256]
    sprites = {}
    for comp, shadow, sel, trans, eff, cls in cof.layers:
        name = COMP[comp]
        var = variants.get(name, "lit")
        fn = find_dcc(base, name, tok, var, mode, cls)
        if not fn:
            print("missing art for %s (variant %s)" % (name, var))
            continue
        dd, nd, nf = decode_dcc(open(fn, "rb").read(), None)
        sprites[comp] = (dd, trans, shadow)
    box = [10 ** 9, 10 ** 9, -10 ** 9, -10 ** 9]
    for comp, (dd, t, sh) in sprites.items():
        for d in dd:
            f = d.frames[frame]
            box = [min(box[0], f.minx), min(box[1], f.miny), max(box[2], f.maxx), max(box[3], f.maxy)]
    cw, ch = box[2] - box[0], box[3] - box[1]
    out = {}
    for dr in range(cof.ndirs):
        per = {}
        for comp, (dd, trans, shadow) in sprites.items():
            d = dd[dr]
            f = d.frames[frame]
            im = Image.new("RGBA", (cw, ch), (0, 0, 0, 0))
            px = im.load()
            for y in range(f.h):
                row = (f.miny - d.miny + y) * d.w + (f.minx - d.minx)
                for x in range(f.w):
                    v = f.pix[row + x]
                    if v:
                        if table:
                            v = table[v]
                        r, g, b = pal[v]
                        px[f.minx - box[0] + x, f.miny - box[1] + y] = (r, g, b, 128 if trans else 255)
            per[COMP[comp]] = (im, shadow)
        allim = Image.new("RGBA", (cw, ch), (0, 0, 0, 0))
        for comp in cof.order(cof_direction(dr, cof.ndirs), frame):
            if COMP[comp] in per:
                allim.alpha_composite(per[COMP[comp]][0])
        out[dr] = {k: v[0] for k, v in per.items()}
        out[dr]["all"] = allim
    return cw, ch, (-box[0], -box[1]), out, [COMP[l[0]] for l in cof.layers]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("token")
    ap.add_argument("--mode", default="nu")
    ap.add_argument("--frame", type=int, default=0)
    ap.add_argument("--var", action="append", default=[], help="comp=code, e.g. rh=axe")
    ap.add_argument("--shift", type=int, default=None)
    ap.add_argument("--act", default="act1")
    a = ap.parse_args()
    variants = dict(v.split("=") for v in a.var)
    cw, ch, origin, out, layers = load_pose(a.token, a.mode, a.frame, variants, a.shift, a.act)
    d = os.path.join(OUT, "%s_%s" % (a.token, a.mode))
    os.makedirs(d, exist_ok=True)
    for dr, ims in out.items():
        for k, im in ims.items():
            im.save(os.path.join(d, "dir%d_%s.png" % (dr, k)))
    meta = {"token": a.token, "mode": a.mode, "frame": a.frame, "variants": variants, "canvas": [cw, ch],
            "origin_px": list(origin), "layers": layers, "dcc_directions_in_facing_order": RING8,
            "note": "origin_px is the unit's ground position. Camera values come from calibrate.py."}
    json.dump(meta, open(os.path.join(d, "views.json"), "w"), indent=1)
    print("wrote %d directions x %d images to %s, canvas %dx%d, origin %s" % (len(out), len(layers) + 1, d, cw, ch, origin))


if __name__ == "__main__":
    main()
