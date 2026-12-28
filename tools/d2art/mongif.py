#!/usr/bin/env python3
"""mongif.py: renders a monster (or any COF/DCC token) as an animated GIF, choosing the art for each
component yourself.

  python tools/d2art/mongif.py fa --rh swd --sh msh -o fallen_swd_msh.gif
  python tools/d2art/mongif.py fa --rh axe --mode wl --dir all --scale 2 -o fallen_walk.gif
  python tools/d2art/mongif.py fa --list                      # what art the token has

The game picks one code per component from the monstats2 lists (HDv ... S8v) when a monster spawns.
This tool ignores those lists: --hd --tr --lg --ra --la --rh --lh --sh --s1 ... --s8 take any code that
has DCC files, so art the lists never select (unused swords, shields) can be previewed. A component
without an option shows its 'lit' art when there is some; rh, lh and sh show nothing.

The files are copied out of the game archives by d2_mpq_extract (cmake --build build --target
d2_mpq_extract) into tools/d2art/out/cache. A different extracted tree can be given with --data.
Needs Pillow (pip install pillow).
"""
import argparse
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dcc import decode_dcc, decode_dc6  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
COMP = ["hd", "tr", "lg", "ra", "la", "rh", "lh", "sh", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8"]
NO_DEFAULT = ("rh", "lh", "sh")
PALETTES = {"act1": "act1", "act2": "act2", "act3": "act3", "act4": "act4", "act5": "act5"}


# The DCC files and the COF priority tables number the directions differently. Both are indexed
# from the game's 64-step direction (tables as in OpenDiablo2's dcc and cof packages), so a DCC
# direction maps to the COF direction that shares its 64-step directions.
DIR_DCC = {
    4: [0] * 8 + [1] * 16 + [2] * 16 + [3] * 16 + [0] * 8,
    8: [4] * 4 + [0] * 8 + [5] * 8 + [1] * 8 + [6] * 8 + [2] * 8 + [7] * 8 + [3] * 8 + [4] * 4,
    16: [4, 4, 8, 8, 8, 8, 0, 0, 0, 0, 9, 9, 9, 9, 5, 5, 5, 5, 10, 10, 10, 10, 1, 1, 1, 1, 11, 11, 11, 11, 6, 6,
         6, 6, 12, 12, 12, 12, 2, 2, 2, 2, 13, 13, 13, 13, 7, 7, 7, 7, 14, 14, 14, 14, 3, 3, 3, 3, 15, 15, 15, 15, 4, 4],
    32: [4, 16, 16, 8, 8, 17, 17, 0, 0, 18, 18, 9, 9, 19, 19, 5, 5, 20, 20, 10, 10, 21, 21, 1, 1, 22, 22, 11, 11, 23, 23, 6,
         6, 24, 24, 12, 12, 25, 25, 2, 2, 26, 26, 13, 13, 27, 27, 7, 7, 28, 28, 14, 14, 29, 29, 3, 3, 30, 30, 15, 15, 31, 31, 4],
    64: [4, 32, 16, 33, 8, 34, 17, 35, 0, 36, 18, 37, 9, 38, 19, 39, 5, 40, 20, 41, 10, 42, 21, 43, 1, 44, 22, 45, 11, 46, 23, 47,
         6, 48, 24, 49, 12, 50, 25, 51, 2, 52, 26, 53, 13, 54, 27, 55, 7, 56, 28, 57, 14, 58, 29, 59, 3, 60, 30, 61, 15, 62, 31, 63],
}
DIR_COF = {
    4: [0] * 8 + [1] * 16 + [2] * 16 + [3] * 16 + [0] * 8,
    8: [0] * 4 + [1] * 8 + [2] * 8 + [3] * 8 + [4] * 8 + [5] * 8 + [6] * 8 + [7] * 8 + [0] * 4,
    16: [0, 0] + [i for i in range(1, 16) for _ in range(4)] + [0, 0],
    32: [0] + [i for i in range(1, 32) for _ in range(2)][:62] + [0],
    64: list(range(64)),
}


def cof_direction(dcc_dir, ndirs):
    """The COF priority-table direction that goes with a DCC direction."""
    if ndirs not in DIR_DCC:
        return dcc_dir
    for d64 in range(64):
        if DIR_DCC[ndirs][d64] == dcc_dir:
            return DIR_COF[ndirs][d64]
    return dcc_dir


def find_extractor():
    for cfg in ("Debug", "Release", "RelWithDebInfo", "MinSizeRel"):
        p = os.path.join(ROOT, "build", cfg, "d2_mpq_extract.exe" if os.name == "nt" else "d2_mpq_extract")
        if os.path.exists(p):
            return p
    return None


KIND = "monsters"


def ensure_files(cache, token, palette, mpq_dir):
    marker = os.path.join(cache, "data", "global", KIND, token)
    pal = os.path.join(cache, "data", "global", "palette", palette, "pal.dat")
    if os.path.isdir(marker) and os.path.exists(pal):
        return
    exe = find_extractor()
    if not exe:
        sys.exit("d2_mpq_extract is not built: cmake --build build --target d2_mpq_extract")
    cmd = [exe, "--out", cache, "--data-dir", "none"]
    if mpq_dir:
        cmd += ["--mpq-dir", mpq_dir]
    cmd += ["data\\global\\%s\\%s\\" % (KIND, token), "=data\\global\\palette\\%s\\pal.dat" % palette]
    subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL)
    if not os.path.isdir(marker):
        sys.exit("no token '%s' in the archives" % token)


class Cof:
    def __init__(self, path):
        d = open(path, "rb").read()
        self.nlayers, self.nframes, self.ndirs = d[0], d[1], d[2]
        off = 28
        self.layers = []  # (component, shadow, selectable, transparent, effect, class)
        for _ in range(self.nlayers):
            self.layers.append((d[off], d[off + 1], d[off + 2], d[off + 3], d[off + 4], d[off + 5:off + 9].split(b"\0")[0].decode("ascii")))
            off += 9
        off += self.nframes  # one frame flag byte per frame
        n = self.ndirs * self.nframes * self.nlayers
        self.prio = d[off:off + n]

    def order(self, dr, fr):
        o = (dr * self.nframes + fr) * self.nlayers
        return list(self.prio[o:o + self.nlayers])


class BareCof:
    """Stands in for a COF when one DCC file is rendered on its own."""

    def __init__(self, path):
        self.path = path
        self.layers = [(0, 0, 0, 0, 0, "")]
        self.nlayers = 1
        self.ndirs = 1
        self.nframes = 1

    def order(self, dr, fr):
        return [0]


def bare_dcc_cof(base, name, token):
    path = name if os.path.exists(name) else None
    if not path:
        for comp in COMP:
            cand = os.path.join(base, comp, name)
            if os.path.exists(cand):
                path = cand
                break
    if not path:
        sys.exit("DCC file '%s' not found under %s" % (name, base))
    return BareCof(path), os.path.basename(path)


def add_caption(im, lines, bg):
    from PIL import Image, ImageDraw, ImageFont
    font = None
    for f in ("C:/Windows/Fonts/consola.ttf", "C:/Windows/Fonts/arial.ttf", "DejaVuSansMono.ttf"):
        try:
            font = ImageFont.truetype(f, 13)
            break
        except OSError:
            pass
    if font is None:
        font = ImageFont.load_default()
    probe = ImageDraw.Draw(Image.new("RGB", (4, 4)))
    maxw = max(im.width, 360) - 12
    wrapped = []
    for line in lines:
        cur = ""
        for word in line.split(" "):
            t = (cur + " " + word).strip() if word else cur + " "
            if probe.textlength(t, font=font) > maxw and cur:
                wrapped.append(cur)
                cur = word
            else:
                cur = t
        wrapped.append(cur)
    lh = 17
    out = Image.new("RGB", (max(im.width, 360), im.height + lh * len(wrapped) + 8), bg)
    d = ImageDraw.Draw(out)
    for i, t in enumerate(wrapped):
        d.text((6, 4 + i * lh), t, fill=(235, 205, 140) if i == 0 else (200, 200, 200), font=font)
    out.paste(im, ((out.width - im.width) // 2, lh * len(wrapped) + 8))
    return out


def list_token(root, token):
    base = os.path.join(root, "data", "global", KIND, token)
    cofs = sorted(f[:-4] for f in os.listdir(os.path.join(base, "cof")) if f.endswith(".cof"))
    print("COFs:", " ".join(cofs))
    have = {}
    for comp in COMP:
        d = os.path.join(base, comp)
        if not os.path.isdir(d):
            continue
        for f in os.listdir(d):
            m = re.match(r"%s%s(...)(..)(...)\.dcc$" % (token, comp), f)
            if m:
                have.setdefault(comp, set()).add(m.group(1))
    for comp in COMP:
        if comp in have:
            print("  %s: %s" % (comp, " ".join(sorted(have[comp]))))


def main():
    ap = argparse.ArgumentParser(description="Render a monster token as a GIF with chosen component art.")
    ap.add_argument("token", help="two-character monster token, e.g. fa")
    for c in COMP:
        ap.add_argument("--" + c, help="art code for the %s component" % c.upper())
    ap.add_argument("--arms", help="art code for both arms (ra and la)")
    ap.add_argument("--add", action="append", default=[], help="draw a component the COF does not list (behind everything else); repeatable")
    ap.add_argument("--dcc", help="render one bare DCC file (a path, or a file name under the token's folders) instead of a COF")
    ap.add_argument("--kind", default="monsters", choices=["monsters", "objects"], help="token folder under data/global (default monsters)")
    ap.add_argument("--note", help="extra text for the caption")
    ap.add_argument("--no-caption", action="store_true", help="leave the caption off")
    ap.add_argument("--mode", default="nu", help="animation mode (nu wl a1 a2 sc s1 ... dt dd gh bl rn), default nu")
    ap.add_argument("--class", dest="wclass", help="weapon class of the COF (hth 1hs bow ...); default: the only one, else hth")
    ap.add_argument("--dir", default="all", help="direction number, or 'all' for every direction in one grid (default all)")
    ap.add_argument("--scale", type=int, default=2)
    ap.add_argument("--ms", type=int, default=80, help="milliseconds per frame")
    ap.add_argument("--bg", default="24,22,20", help="background colour r,g,b")
    ap.add_argument("--palette", default="act1", choices=sorted(PALETTES), help="act palette (default act1)")
    ap.add_argument("--data", help="folder of an extracted tree (with data/global/monsters/...) instead of the cache")
    ap.add_argument("--mpq-dir", help="folder with d2data.mpq (default: next to d2_mpq_extract.exe)")
    ap.add_argument("--list", action="store_true", help="list the COFs and art codes of the token and exit")
    ap.add_argument("--sheet", help="also write every frame as one contact-sheet PNG (for checking the animation)")
    ap.add_argument("-o", "--out", help="output .gif")
    a = ap.parse_args()
    global KIND
    KIND = a.kind
    token = a.token.lower()
    root = a.data or os.path.join(HERE, "out", "cache")
    if not a.data:
        ensure_files(root, token, a.palette, a.mpq_dir)
    if a.list:
        list_token(root, token)
        return
    if not a.out:
        sys.exit("give -o <file.gif>")
    from PIL import Image, ImageDraw

    base = os.path.join(root, "data", "global", KIND, token)
    mode = a.mode.lower()
    if a.arms:
        a.ra = a.la = a.arms
    if a.dcc:
        cof, pick = bare_dcc_cof(base, a.dcc, token)
        mode = pick[0].upper() if False else mode
    else:
        cofs = [f for f in os.listdir(os.path.join(base, "cof")) if re.match(r"%s%s...\.cof$" % (token, mode), f)]
        if not cofs:
            sys.exit("no %s COF for mode '%s' (try --list)" % (token, mode))
        if a.wclass:
            pick = "%s%s%s.cof" % (token, mode, a.wclass.lower())
        elif len(cofs) == 1:
            pick = cofs[0]
        elif "%s%shth.cof" % (token, mode) in cofs:
            pick = "%s%shth.cof" % (token, mode)
        else:
            pick = sorted(cofs)[0]
        if pick not in cofs:
            sys.exit("COF %s not found (have: %s)" % (pick, " ".join(cofs)))
        cof = Cof(os.path.join(base, "cof", pick))

    pal = open(os.path.join(root, "data", "global", "palette", a.palette, "pal.dat"), "rb").read()
    PAL = [(pal[i * 3 + 2], pal[i * 3 + 1], pal[i * 3]) for i in range(256)]

    codes = {}
    for c in COMP:
        v = getattr(a, c)
        if v:
            codes[c] = v.lower()
        elif c not in NO_DEFAULT:
            codes[c] = "lit"
    if a.dir == "all":
        dirs = list(range(cof.ndirs))
    else:
        dirs = [int(a.dir)]
        if dirs[0] >= cof.ndirs:
            sys.exit("direction %d out of range (0..%d)" % (dirs[0], cof.ndirs - 1))

    in_cof = set(l[0] for l in cof.layers)
    for c in ([] if a.dcc else COMP):
        if getattr(a, c) and COMP.index(c) not in in_cof:
            print("warning: %s has no %s layer in %s, so --%s is ignored" % (token, c.upper(), pick, c))

    # decode the layers that have art
    sprites = {}  # component -> (decoded directions, class)
    shown = []
    layers = list(cof.layers)
    extra = []
    if not a.dcc:
        for c in a.add:
            if COMP.index(c) not in in_cof:
                layers.append((COMP.index(c), 0, 0, 0, 0, cof.layers[0][5]))
                extra.append(COMP.index(c))
    for comp, shadow, sel, trans, eff, cls in layers:
        name = COMP[comp] if not a.dcc else "dcc"
        code = codes.get(name) if not a.dcc else "file"
        if not code:
            continue
        fn = os.path.join(base, name, "%s%s%s%s%s.dcc" % (token, name, code, mode, cls)) if not a.dcc else cof.path
        if not a.dcc and not os.path.exists(fn):
            # some tokens keep a component's files in another component's folder (rg: legs in tr/)
            for fold in COMP:
                alt = os.path.join(base, fold, os.path.basename(fn))
                if os.path.exists(alt):
                    fn = alt
                    break
        if not os.path.exists(fn) and os.path.exists(fn[:-4] + ".dc6"):
            fn = fn[:-4] + ".dc6"
        if not os.path.exists(fn):
            if name in [x for x in codes if getattr(a, x)]:
                print("warning: %s %s '%s' has no art for mode %s (%s)" % (token, name.upper(), code, mode.upper(), os.path.basename(fn)))
            continue
        try:
            if fn.endswith(".dc6"):
                dd, nd, nf = decode_dc6(open(fn, "rb").read())
            else:
                dd, nd, nf = decode_dcc(open(fn, "rb").read(), None if a.dcc else set(dirs))
        except (IndexError, ValueError) as e:
            print("warning: %s could not be decoded (%s); skipped" % (os.path.basename(fn), e))
            continue
        sprites[comp] = (dd, trans)
        shown.append("%s=%s" % (name, code) if not a.dcc else os.path.basename(fn))
        if a.dcc:
            cof.ndirs, cof.nframes = nd, nf
    if not sprites:
        sys.exit("nothing to draw")
    print("layers:", " ".join(shown))
    if a.dcc:
        dirs = list(range(cof.ndirs)) if a.dir == "all" else dirs

    # canvas: union of every frame box of the drawn directions, origin shared
    box = [10 ** 9, 10 ** 9, -10 ** 9, -10 ** 9]
    for comp, (dd, trans) in sprites.items():
        for di in dirs:
            if di >= len(dd) or dd[di] is None:
                continue
            for f in dd[di].frames:
                box = [min(box[0], f.minx), min(box[1], f.miny), max(box[2], f.maxx), max(box[3], f.maxy)]
    cw, ch = box[2] - box[0], box[3] - box[1]
    bg = tuple(int(x) for x in a.bg.split(","))
    raw = []
    for fr in range(cof.nframes):
        tiles = []
        for di in dirs:
            img = Image.new("RGBA", (cw, ch), bg + (255,))
            px = img.load()
            for comp in extra + cof.order(cof_direction(di, cof.ndirs), fr):
                if comp not in sprites:
                    continue
                dd, trans = sprites[comp]
                if di >= len(dd) or dd[di] is None or fr >= len(dd[di].frames):
                    continue
                d = dd[di]
                f = d.frames[fr]
                for y in range(f.h):
                    row = (f.miny - d.miny + y) * d.w + (f.minx - d.minx)
                    for x in range(f.w):
                        v = f.pix[row + x]
                        if v:
                            r, g, b = PAL[v]
                            X, Y = f.minx - box[0] + x, f.miny - box[1] + y
                            if trans:
                                o = px[X, Y]
                                r, g, b = (r + o[0]) // 2, (g + o[1]) // 2, (b + o[2]) // 2
                            px[X, Y] = (r, g, b, 255)
            if len(dirs) > 1:
                ImageDraw.Draw(img).text((2, 1), str(di), fill=(150, 150, 150, 255))
            tiles.append(img)
        if len(tiles) == 1:
            sheet = tiles[0]
        else:
            cols = 4 if len(tiles) > 4 else len(tiles)
            rows = (len(tiles) + cols - 1) // cols
            sheet = Image.new("RGBA", (cols * cw, rows * ch), bg + (255,))
            for i, t in enumerate(tiles):
                sheet.paste(t, ((i % cols) * cw, (i // cols) * ch))
        if a.scale != 1:
            sheet = sheet.resize((sheet.width * a.scale, sheet.height * a.scale), Image.NEAREST)
        raw.append(sheet.convert("RGB"))
    if not a.no_caption:
        lines = ["%s  mode %s  %s" % (token.upper(), mode.upper(), pick)]
        lines.append("components: " + " ".join(shown))
        if a.note:
            lines.append(a.note)
        raw = [add_caption(im, lines, bg) for im in raw]
    if a.sheet:
        cols = 10
        rows = (len(raw) + cols - 1) // cols
        cs = Image.new("RGB", (cols * raw[0].width, rows * raw[0].height), bg)
        for i, im in enumerate(raw):
            cs.paste(im, ((i % cols) * im.width, (i // cols) * im.height))
        cs.save(a.sheet)
    frames = [im.convert("P", palette=Image.ADAPTIVE, colors=256) for im in raw]
    frames[0].save(a.out, save_all=True, append_images=frames[1:], duration=a.ms, loop=0, disposal=1)
    print("%s: %d frames, %dx%d, mode %s, COF %s -> %s" % (token, len(frames), frames[0].width, frames[0].height, mode.upper(), pick, a.out))


if __name__ == "__main__":
    main()
