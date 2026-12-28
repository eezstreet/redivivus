#!/usr/bin/env python3
"""unused_gifs.py: renders the unused monster art found in the data (modes with a COF that no monster
uses, tokens without a monstats row, component codes that no list selects) with mongif.py, one captioned
GIF per case, and writes an index.html next to them.

  python tools/d2art/unused_gifs.py            # everything into tools/d2art/out/unused
  python tools/d2art/unused_gifs.py zm gu      # only the cases of those tokens

A case whose COF exists but has no art for the chosen mode is listed as 'no art' in the index.
"""
import html
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "out", "unused")

# (file name, token, extra mongif arguments, note)
CASES = []


def case(token, args, note, name=None):
    tag = name or "%s_%s" % (token, "_".join(a.strip("-") for a in args if a))
    CASES.append((tag.replace("/", "-"), token, args, note))


# modes with a COF that no monster uses
for tok, mode in (("zm", "s2"), ("sr", "s1"), ("cm", "s1"), ("cw", "s1"), ("gm", "a2"), ("rg", "s1"),
                  ("x3", "gh"), ("dc", "a1"), ("ty", "a1"), ("ty", "wl")):
    case(tok, ["--mode", mode], "unused mode %s" % mode.upper(), "%s_mode_%s" % (tok, mode))
# the wolf's BL COF says 16 directions and 6 frames but its DCC has 8 and 8, so the DCC is drawn alone
case("wf", ["--dcc", "wftrlitblhth.dcc"], "unused mode BL; the COF (16 dirs, 6 frames) disagrees with the DCC (8 dirs, 8 frames), DCC drawn alone", "wf_mode_bl_dcc")
# tokens without a monstats row
for tok in "23 bu fg hy wo xz gb me qq r7 tw y0 2d 3d 4d".split():
    case(tok, ["--mode", "nu"], "token has no monstats row", "%s_nu" % tok)
# a token that has DCC files but no COF
case("sa", ["--dcc", "satrlitnubow.dcc"], "token has no COF; one bare DCC", "sa_dcc_nu")
# component codes that no list selects
for sh in ("msh", "tsh", "wsh"):
    case("fa", ["--sh", sh], "shield %s is in no list" % sh.upper(), "fa_nu_sh_%s" % sh)
case("rg", ["--hd", "med", "--tr", "med", "--lg", "med", "--add", "lg"], "head, torso and legs MED; no COF lists the legs layer, so it is added behind everything", "rg_head_torso_legs_med")
case("sk", ["--mode", "nu", "--class", "1hs", "--arms", "med", "--rh", "bsd"], "arms MED, right-hand BSD (weapon class 1hs)", "sk_arms_med_rh_bsd")
for arm in ("hvy", "med", "lit"):
    case("cr", ["--arms", arm, "--rh", "dtb", "--sh", "brv"], "arms %s, right-hand DTB, shield BRV" % arm.upper(), "cr_arms_%s_dtb_brv" % arm)
for mode in ("tn", "tw"):
    case("gu", ["--mode", mode], "unused guard mode %s" % mode.upper(), "gu_mode_%s" % mode)
case("iw", ["--hd", "med", "--tr", "med", "--rh", "wnd", "--sh", "kit"], "head MED, torso MED, right-hand WND, shield KIT", "iw_med_wnd_kit")
for arm in ("hvy", "med", "lit"):
    case("pw", ["--mode", "dt", "--arms", arm, "--s8", "bld"], "arms %s, S8 BLD (only exists in the death mode)" % arm.upper(), "pw_dt_arms_%s_s8_bld" % arm)
for arm in ("lit", "hvy", "med"):
    case("zm", ["--mode", "nu", "--arms", arm, "--s4", "hol"], "arms %s, S4 HOL" % arm.upper(), "zm_nu_arms_%s_s4_hol" % arm)
for arm in ("lit", "hvy", "med"):
    case("zm", ["--mode", "s1", "--arms", arm, "--s4", "hol"], "arms %s, S4 HOL (the S4 layer only exists in mode S1)" % arm.upper(), "zm_s1_arms_%s_s4_hol" % arm)
for arm in ("hev", "lit"):
    case("l3", ["--arms", arm], "arms %s" % arm.upper(), "l3_arms_%s" % arm)
for arm in ("lit", "med"):
    case("um", ["--arms", arm], "arms %s" % arm.upper(), "um_arms_%s" % arm)


def main():
    only = set(a.lower() for a in sys.argv[1:])
    os.makedirs(OUT, exist_ok=True)
    rows = []
    for name, token, args, note in CASES:
        if only and token not in only:
            continue
        gif = os.path.join(OUT, name + ".gif")
        cmd = [sys.executable, "-I", os.path.join(HERE, "mongif.py"), token, "--note", note] + args + ["-o", gif]
        r = subprocess.run(cmd, capture_output=True, text=True)
        msgs = [l for l in (r.stdout + r.stderr).splitlines() if l.startswith("warning") or "nothing to draw" in l or l.startswith("no ")]
        ok = r.returncode == 0 and os.path.exists(gif)
        if not ok and os.path.exists(gif):
            os.remove(gif)
        print("%-28s %s %s" % (name, "ok" if ok else "NO ART", " | ".join(msgs)))
        rows.append((name, token, note, ok, msgs))
    with open(os.path.join(OUT, "index.html"), "w", encoding="utf-8") as f:
        f.write("<!DOCTYPE html><meta charset=utf-8><title>Unused monster art</title>"
                "<style>body{background:#181614;color:#ddd;font:14px sans-serif}div{display:inline-block;vertical-align:top;margin:8px}"
                "img{display:block;image-rendering:pixelated}.no{color:#c66}</style><h1>Unused monster art</h1>")
        for name, token, note, ok, msgs in rows:
            f.write("<div>")
            if ok:
                f.write('<img src="%s.gif">' % name)
            else:
                f.write('<p class=no><b>%s</b>: %s<br>no art to draw%s</p>' % (token.upper(), html.escape(note), "<br>" + html.escape("; ".join(msgs)) if msgs else ""))
            f.write("</div>")
    print("%d rendered, %d without art -> %s" % (sum(1 for r in rows if r[3]), sum(1 for r in rows if not r[3]), os.path.join(OUT, "index.html")))


if __name__ == "__main__":
    main()
