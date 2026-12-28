#!/usr/bin/env python3
"""Builds tools/balance/out/balance_dashboard.html from the game's data tables.

Reads data/global/excel/*.txt (read-only), embeds the numbers the dashboard needs as JSON into
template.html, and writes one self-contained HTML file. Nothing in data/ is modified.

Usage:  python -I tools/balance/build_dashboard.py [--excel DIR] [--out FILE]
"""
import csv, json, os, sys, re

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
EXCEL = os.path.join(ROOT, 'data', 'global', 'excel')
OUT = os.path.join(HERE, 'out', 'balance_dashboard.html')

args = sys.argv[1:]
while args:
    a = args.pop(0)
    if a == '--excel': EXCEL = args.pop(0)
    elif a == '--out': OUT = args.pop(0)


class Tbl:
    def __init__(self, name):
        with open(os.path.join(EXCEL, name), encoding='latin1', newline='') as f:
            rows = list(csv.reader(f, delimiter='\t'))
        self.head = rows[0]
        self.rows = [r for r in rows[1:] if r and r[0] != 'Expansion']
        self.ix = {}
        for i, h in enumerate(self.head):
            self.ix.setdefault(h, i)
            self.ix.setdefault(h.lower(), i)

    def get(self, row, col, default=''):
        i = self.ix.get(col, self.ix.get(col.lower()))
        if i is None or i >= len(row):
            return default
        return row[i]

    def num(self, row, col, default=0.0):
        v = self.get(row, col, '')
        try:
            return float(v)
        except ValueError:
            return default


def r1(x):
    return round(x, 2)


# ---- MonLvl.txt: the per-level multipliers (percent) for every monster stat -------------------
ml = Tbl('MonLvl.txt')
MONLVL_COLS = ['L-AC', 'L-AC(N)', 'L-AC(H)', 'L-TH', 'L-TH(N)', 'L-TH(H)', 'L-HP', 'L-HP(N)', 'L-HP(H)',
               'L-DM', 'L-DM(N)', 'L-DM(H)', 'L-XP', 'L-XP(N)', 'L-XP(H)']
monlvl = [[int(ml.num(r, c)) for c in MONLVL_COLS] for r in ml.rows]
MLX = {c: i for i, c in enumerate(MONLVL_COLS)}


# ---- MonStats.txt -------------------------------------------------------------------------------
ms = Tbl('MonStats.txt')
DIFF = ['', '(N)', '(H)']


def diffs(row, base):
    return [ms.num(row, base + d) for d in DIFF]


monsters = []
for row in ms.rows:
    mid = ms.get(row, 'Id')
    if not mid or ms.get(row, 'enabled') != '1':
        continue
    m = {
        'id': mid, 'code': ms.get(row, 'Code'),
        'boss': ms.get(row, 'boss') == '1',
        'noRatio': ms.get(row, 'noRatio') == '1',
        'inTown': ms.get(row, 'inTown') == '1',
        'lvl': [int(ms.num(row, 'Level' + d)) for d in DIFF],
        'hpMin': diffs(row, 'minHP'), 'hpMax': diffs(row, 'maxHP'),
        'ac': diffs(row, 'AC'), 'exp': diffs(row, 'Exp'),
        'th': diffs(row, 'A1TH'),
        'res': {'fire': diffs(row, 'ResFi'), 'cold': diffs(row, 'ResCo'), 'ltng': diffs(row, 'ResLi'), 'pois': diffs(row, 'ResPo'), 'mag': diffs(row, 'ResMa'), 'phys': diffs(row, 'ResDm')},
        'a1': [[ms.num(row, 'A1MinD' + d), ms.num(row, 'A1MaxD' + d)] for d in DIFF],
        'a2': [[ms.num(row, 'A2MinD' + d), ms.num(row, 'A2MaxD' + d)] for d in DIFF],
        's1': [[ms.num(row, 'S1MinD' + d), ms.num(row, 'S1MaxD' + d)] for d in DIFF],
        'tc': [ms.get(row, 'TreasureClass1' + d) for d in DIFF],
        'tcU': [ms.get(row, 'TreasureClass3' + d) for d in DIFF],
    }
    monsters.append(m)

# ---- Levels.txt ---------------------------------------------------------------------------------
lv = Tbl('Levels.txt')
areas = []
for row in lv.rows:
    name = lv.get(row, 'Name')
    if not name or name == 'Null':
        continue
    pool = [[], [], []]
    for i in range(1, 26):
        v = lv.get(row, 'mon%d' % i)
        if v: pool[0].append(v)
        v = lv.get(row, 'nmon%d' % i)
        if v: pool[1].append(v); pool[2].append(v)
    # Redivivus adds NocMon/DiuMon pools; keep them separate so the dashboard can show them.
    # Normal uses NocMon/DiuMon; Nightmare and Hell use nNocMon/nDiuMon (the engine's MONSTER_GetPhasePool).
    def _phase(prefix):
        return [lv.get(row, '%s%d' % (prefix, i)) for i in range(1, 9) if lv.get(row, '%s%d' % (prefix, i))]
    noc = [_phase('NocMon'), _phase('nNocMon'), _phase('nNocMon')]
    diu = [_phase('DiuMon'), _phase('nDiuMon'), _phase('nDiuMon')]
    lvls = [int(lv.num(row, 'MonLvl1Ex', -1)), int(lv.num(row, 'MonLvl2Ex', -1)), int(lv.num(row, 'MonLvl3Ex', -1))]
    if lvls[0] < 0 or not pool[0]:
        continue                                   # towns, transit levels, levels without monsters
    areas.append({
        'id': int(lv.num(row, 'Id')), 'name': name, 'act': int(lv.num(row, 'Act')) + 1,
        'lvl': lvls, 'pool': pool, 'noc': noc, 'diu': diu,
        'den': [lv.num(row, 'MonDen'), lv.num(row, 'MonDen(N)'), lv.num(row, 'MonDen(H)')],
    })

# ---- Bosses: where each one lives, found from the data alone -------------------------------------
# A boss or super unique has its own treasure class, but no table says which area it stands in. LvlPrest.txt names the preset
# map that holds it ("Act 1 - Andariel", "Act 1 - Crypt Countess X") together with the level id; a boss belongs to the area
# whose preset name holds every word of its name. Bosses whose maps carry no level id are matched on the area's own name.
import re as _re
def _words(s):
    return [w for w in _re.sub(r'[^a-z ]', ' ', s.lower()).split() if w not in ('the', 'of', 'to') and len(w) >= 4]
lp = Tbl('LvlPrest.txt')
su = Tbl('SuperUniques.txt')
area_by_id = dict((a['id'], a) for a in areas)
mon_by_id = dict((m['id'], m) for m in monsters)
def _boss_areas(name):
    toks = _words(name)
    if not toks:
        return []
    ids = set()
    for r in lp.rows:
        lid = int(lp.num(r, 'LevelId'))
        w = set(_words(lp.get(r, 'Name')))
        if lid in area_by_id and all(t in w for t in toks):
            ids.add(lid)
    if not ids:
        for a in areas:
            if all(t in set(_words(a['name'])) for t in toks):
                ids.add(a['id'])
    return sorted(ids) if len(ids) <= 2 else []
# The map files give the exact answer: a DS1 lists the monster presets it places (MonPreset.txt), and a super unique or boss has a
# preset of its own. The level that uses the map comes from LvlPrest.txt (LevelId), from the maze levels (LvlMaze.txt presets) or
# from the outdoor fill (LvlOutdoorFill.txt). The map files come from the mod's own data first, then the game's MPQ archives
# (patch_d2, d2exp, d2data in the Diablo II folder, or D2_DIR); with no game folder the names above are all there is.
sys.path.insert(0, HERE)
import mpq, ds1

def _open_archives():
    d = os.environ.get('D2_DIR', 'C:/Program Files (x86)/Diablo II')
    out = []
    for n in ('patch_d2.mpq', 'd2exp.mpq', 'd2data.mpq'):
        try:
            out.append(mpq.Mpq(os.path.join(d, n)))
        except (IOError, OSError, ValueError):
            pass
    return out

ANIM_REC = {}
PLAYER_CODES = ['AM', 'SO', 'NE', 'PA', 'BA', 'DZ', 'AI']
def player_frames(cls, mode):
    # frames a player's animation takes at base speed (animdata.d2: frames per direction x 256 / speed): the one-handed-sword set, else bare hands
    for wc in ('1HS', 'HTH'):
        r = ANIM_REC.get(PLAYER_CODES[cls] + mode + wc)
        if r:
            return round(r[0] * 256.0 / r[1], 2) if isinstance(r, tuple) else round(r, 2)
    return 0

def _attack_times():
    # seconds one attack animation takes (animdata.d2: frames per direction x 256 / speed, at 25 frames a second), per monster: the first attack (A1) and the second (A2)
    import struct
    data = None
    for a in _open_archives():
        data = a.read('data\\global\\animdata.d2')
        if data:
            break
    if not data:
        return
    rec, off, RAW = {}, 0, {}
    try:
        for _ in range(256):
            c = struct.unpack_from('<I', data, off)[0]
            off += 4
            for _ in range(c):
                nm = data[off:off + 8].split(b'\0')[0].decode('latin-1').upper()
                fpd, sp = struct.unpack_from('<II', data, off + 8)
                rec[nm] = fpd * 256.0 / sp / 25.0 if sp else 0
                RAW[nm] = (fpd, sp)
                off += 160
    except struct.error:
        pass
    ANIM_REC.update(RAW)
    for m in monsters:
        c = (m.get('code') or '').upper()
        m['t'] = [round(rec.get(c + md + 'HTH', 0), 3) for md in ('A1', 'A2')]

_attack_times()

def _boss_levels():
    arch = _open_archives()
    if not arch:
        print('no Diablo II MPQ files found (set D2_DIR): bosses are placed by name only', file=sys.stderr)
        return {}
    pre = {}
    for r in Tbl('MonPreset.txt').rows:
        pre.setdefault(int(r[0]) - 1, []).append(r[1].lower())
    def read(rel):
        mod = os.path.join(EXCEL, '..', 'tiles', rel.replace('\\', '/'))
        if os.path.exists(mod):
            with open(mod, 'rb') as f:
                return f.read()
        for m in arch:
            d = m.read('data\\global\\tiles\\' + rel.replace('/', '\\'))
            if d is not None:
                return d
        return None
    names = {}
    places = {}
    for r in lp.rows:
        dn = int(lp.num(r, 'Def'))
        names[dn] = lp.get(r, 'Name')
        for i in range(1, 9):
            f = lp.get(r, 'File%d' % i)
            if not f or f == '0':
                continue
            d = read(f)
            if d is None:
                continue
            try:
                act, obs = ds1.objects(d)
            except Exception:
                continue
            for t, i2, x, y in obs:
                if t == 1 and act in pre and 0 <= i2 < len(pre[act]):
                    places.setdefault(dn, set()).add(pre[act][i2])
    levels = {}
    def use(dn, lvl):
        if dn >= 0 and lvl in area_by_id:
            levels.setdefault(dn, set()).add(lvl)
            nm = names.get(dn, '')
            if nm[-2:] in (' W', ' E', ' S', ' N'):                  # a room comes in four directions: the maze picks one
                for k, v in names.items():
                    if v[:-1] == nm[:-1] and v[-2:] in (' W', ' E', ' S', ' N'):
                        levels.setdefault(k, set()).add(lvl)
    for r in lp.rows:
        if int(lp.num(r, 'LevelId')) > 0:
            use(int(lp.num(r, 'Def')), int(lp.num(r, 'LevelId')))
    mz = Tbl('LvlMaze.txt')
    for r in mz.rows:
        for c in mz.head:
            if c.endswith('Preset') and mz.get(r, c) not in ('', '-1'):
                use(int(mz.num(r, c)), int(mz.num(r, 'Level')))
    of = Tbl('LvlOutdoorFill.txt')
    for r in of.rows:
        if int(of.num(r, 'Preset')) >= 0 and of.num(r, 'Chance') > 0:
            use(int(of.num(r, 'Preset')), int(of.num(r, 'Level')))
    res = {}
    for dn, pl in places.items():
        for place in pl:
            res.setdefault(place, set()).update(levels.get(dn, ()))
    return res

boss_levels = _boss_levels()
print('bosses found in map files: %d places' % sum(1 for v in boss_levels.values() if v), file=sys.stderr)

for a in areas:
    a['bosses'] = []
seen_b = set()
for row in ms.rows:                                         # the fixed bosses of MonStats.txt (Andariel, Duriel...)
    mid = ms.get(row, 'Id')
    if not mid or ms.get(row, 'enabled') != '1' or ms.get(row, 'boss') != '1':
        continue
    nm = ms.get(row, 'NameStr')
    for aid in sorted(boss_levels.get(mid.lower()) or boss_levels.get(nm.lower()) or _boss_areas(nm)):
        if (aid, nm) in seen_b:
            continue
        seen_b.add((aid, nm))
        area_by_id[aid]['bosses'].append({'name': nm, 'mon': mid, 'su': False, 'lvl': mon_by_id[mid]['lvl'], 'tc': [ms.get(row, 'TreasureClass1' + d) for d in DIFF]})
for row in su.rows:                                         # the super uniques (the Countess, Radament...)
    nm = su.get(row, 'Name'); cls = su.get(row, 'Class')
    if not nm or cls not in mon_by_id:
        continue
    for aid in sorted(boss_levels.get(su.get(row, 'Superunique').lower()) or boss_levels.get(nm.lower()) or _boss_areas(nm)):
        if (aid, nm) in seen_b:
            continue
        seen_b.add((aid, nm))
        area_by_id[aid]['bosses'].append({'name': nm, 'mon': cls, 'su': True, 'lvl': mon_by_id[cls]['lvl'], 'tc': [su.get(row, 'TC'), su.get(row, 'TC(N)'), su.get(row, 'TC(H)')]})

_placed = set(b['name'] for a in areas for b in a['bosses'])
_all = [ms.get(r, 'NameStr') for r in ms.rows if ms.get(r, 'Id') and ms.get(r, 'enabled') == '1' and ms.get(r, 'boss') == '1' and ms.get(r, 'TreasureClass1')] + [su.get(r, 'Name') for r in su.rows if su.get(r, 'Name')]
print('bosses with no area (placed by game code, not by data): ' + ', '.join(sorted(set(n for n in _all if n not in _placed))), file=sys.stderr)

# ---- TreasureClassEx.txt: expected number of drops per kill -------------------------------------
tcx = Tbl('TreasureClassEx.txt')
tcs = {}
for row in tcx.rows:
    name = tcx.get(row, 'Treasure Class')
    if not name:
        continue
    items = []
    for i in range(1, 11):
        it = tcx.get(row, 'Item%d' % i)
        if it:
            items.append((it, tcx.num(row, 'Prob%d' % i)))
    tcs[name] = {'picks': int(tcx.num(row, 'Picks', 1)), 'nodrop': tcx.num(row, 'NoDrop'), 'items': items,
                 'unique': tcx.num(row, 'Unique'), 'set': tcx.num(row, 'Set'), 'rare': tcx.num(row, 'Rare'),
                 'magic': tcx.num(row, 'Magic')}

CATS = [('rune', 'Runes'), ('gem', 'Gems'), ('jewel', 'Jewelry'), ('potion', 'Potions'), ('gold', 'Gold'),
        ('weap', 'Weapons'), ('armo', 'Armor'), ('misc', 'Misc')]
tc_cache = {}


def category(path):
    for n in reversed(path):
        low = n.lower()
        for key, label in CATS:
            if key in low:
                return label
    return 'Other'


def expand(name, path, depth=0):
    """Expected item drops of one roll of treasure class `name`: dict category -> expected count."""
    if depth > 12:
        return {}
    tc = tcs.get(name)
    path = path + [name]
    if tc is None:                                 # a base item code or an unknown name
        return {category(path): 1.0}
    key = (name, category(path))
    if depth == 0 and name in tc_cache:
        return tc_cache[name]
    total = sum(p for _, p in tc['items'])
    out = {}
    if total <= 0:
        return out
    picks = tc['picks']
    if picks < 0:                                  # fixed drop: each item drops |Prob| times
        for it, p in tc['items']:
            for k, v in expand(it, path, depth + 1).items():
                out[k] = out.get(k, 0) + v * p
        return out
    nd = tc['nodrop']
    dropchance = total / (total + nd) if nd > 0 else 1.0     # single player, no party adjustment
    for it, p in tc['items']:
        w = picks * dropchance * p / total
        for k, v in expand(it, path, depth + 1).items():
            out[k] = out.get(k, 0) + v * w
    if depth == 0:
        tc_cache[name] = out
    return out


def drops_for(tc_name):
    if not tc_name or tc_name not in tcs:
        return {}
    d = expand(tc_name, [])
    return {k: r1(v * 1000) / 1000.0 for k, v in d.items() if v > 0.0005}


used = set()
for m in monsters:
    for d in range(3):
        used.add(m['tc'][d])
for a in areas:
    for b in a['bosses']:
        for t in b['tc']:
            used.add(t)
tcdrops = {n: drops_for(n) for n in used if n}

# ---- Unique and set items -----------------------------------------------------------------------
ui = Tbl('UniqueItems.txt')
uniques = []
for row in ui.rows:
    if ui.get(row, 'enabled') != '1' or not ui.get(row, 'index'):
        continue
    uniques.append({'name': ui.get(row, 'index'), 'code': ui.get(row, 'code'), 'lvl': int(ui.num(row, 'lvl')),
                    'req': int(ui.num(row, 'lvl req')), 'rarity': int(ui.num(row, 'rarity', 1)),
                    'nprops': sum(1 for i in range(1, 13) if ui.get(row, 'prop%d' % i))})
si = Tbl('SetItems.txt')
sets = []
for row in si.rows:
    if not si.get(row, 'index'):
        continue
    sets.append({'name': si.get(row, 'index'), 'set': si.get(row, 'set'), 'code': si.get(row, 'item'),
                 'lvl': int(si.num(row, 'lvl')), 'req': int(si.num(row, 'lvl req')),
                 'rarity': int(si.num(row, 'rarity', 1)),
                 'nprops': sum(1 for i in range(1, 10) if si.get(row, 'prop%d' % i))})

# ---- Item bases: code -> level, quality permissions (for the quality odds) -----------------------
it = Tbl('ItemTypes.txt')
types = {}
for row in it.rows:
    code = it.get(row, 'Code')
    if code:
        types[code] = {'rare': it.get(row, 'Rare') == '1', 'magic': it.get(row, 'Magic') == '1',
                       'normal': it.get(row, 'Normal') == '1', 'cls': bool(it.get(row, 'Class')),
                       'eq': [it.get(row, 'Equiv1'), it.get(row, 'Equiv2')],
                       'auto': it.get(row, 'TreasureClass') == '1', 'rarity': max(1, int(it.num(row, 'Rarity', 1)))}
bases = {}
weapons = []
kit = {'shields': [], 'boots': []}      # base damage of shields (Smite bashes with it) and boots (the kick of Dragon Talon): [required level, item level, min, max, strength bonus %, class-only, required strength]
for fname in ('Weapons.txt', 'Armor.txt', 'Misc.txt'):
    t = Tbl(fname)
    for row in t.rows:
        code = t.get(row, 'code')
        if not code:
            continue
        ty = t.get(row, 'type')
        ti = types.get(ty, {'rare': False, 'magic': False, 'normal': False, 'cls': False, 'rarity': 1})
        bases[code] = [int(t.num(row, 'level')), 1 if ti['rare'] else 0, 1 if ti['magic'] else 0,
                       1 if ti['normal'] else 0, 1 if ti['cls'] else 0, 1 if t.get(row, 'quest') not in ('', '0') else 0,
                       {'Weapons.txt': 0, 'Armor.txt': 1, 'Misc.txt': 2}[fname], t.num(row, 'rarity', 1), ty,
                       1 if t.get(row, 'spawnable') == '1' else 0, ti.get('rarity', 1),
                       t.num(row, 'reqstr'), t.num(row, 'reqdex'), t.num(row, 'StrBonus'), t.num(row, 'DexBonus')]     # [11..14]: strength and dexterity to wear it, and the damage % each point of strength and dexterity adds
        if fname == 'Armor.txt' and t.get(row, 'quest') in ('', '0') and t.get(row, 'spawnable') == '1' and (ty == 'boot' or 'shld' in (ty, ti.get('eq', ['', ''])[0], ti.get('eq', ['', ''])[1])):
            kit['boots' if ty == 'boot' else 'shields'].append([int(t.num(row, 'levelreq')), int(t.num(row, 'level')), t.num(row, 'mindam'), t.num(row, 'maxdam'), t.num(row, 'StrBonus'), 1 if ti['cls'] else 0, t.num(row, 'reqstr')])
        if fname == 'Weapons.txt' and t.get(row, 'quest') in ('', '0'):
            two = t.get(row, '2handed') == '1'
            lo, hi = (t.num(row, '2handmindam'), t.num(row, '2handmaxdam')) if two else (t.num(row, 'mindam'), t.num(row, 'maxdam'))
            weapons.append([int(t.num(row, 'level')), r1((lo + hi) / 2), 1 if two else 0])

# ---- Quality ratios (ItemRatio.txt, expansion rows) ---------------------------------------------
ir = Tbl('ItemRatio.txt')
ratio_rows = {}
for row in ir.rows:
    if ir.get(row, 'Version') != '1':
        continue
    key = ('u' if ir.get(row, 'Uber') == '1' else 'n') + ('c' if ir.get(row, 'Class Specific') == '1' else 'g')
    ratio_rows[key] = {c: ir.num(row, c) for c in ('Unique', 'UniqueDivisor', 'UniqueMin', 'Rare', 'RareDivisor', 'RareMin',
                                                   'Set', 'SetDivisor', 'SetMin', 'Magic', 'MagicDivisor', 'MagicMin',
                                                   'HiQuality', 'HiQualityDivisor', 'Normal', 'NormalDivisor')}

# ---- Treasure classes expanded to base items, with the quality modifiers on the way down --------
def terminals(name, mods, depth, out, w):
    """Adds the expected count of each base item (keyed by code and quality mods) of one roll of `name`."""
    if depth > 12 or w < 1e-7:
        return
    tc = tcs.get(name)
    mt = re.match(r'^([a-z]{3,4})(\d+)$', name)
    if tc is None and name.startswith('gld,'):
        name = 'gld'
    if tc is None and mt and types.get(mt.group(1), {}).get('auto') and int(mt.group(2)) % 3 == 0 and 3 <= int(mt.group(2)) <= 96:
        # TC_GenerateAutoItemTypeTreasureClasses: "<type><N>" holds the spawnable non-quest bases of that type with
        # item level in (N-3, N], each weighted by its item TYPE's rarity.
        pre = mt.group(1)
        top = int(mt.group(2))
        pool = [(c, b) for c, b in bases.items() if pre in ancestors(b[8]) and not b[5] and b[9] and top - 3 < b[0] <= top]
        tot = sum(b[10] for _, b in pool)
        for c, b in pool:
            key = (c, tuple(mods))
            out[key] = out.get(key, 0) + w * b[10] / tot
        return
    if tc is None:
        key = (name, tuple(mods))
        out[key] = out.get(key, 0) + w
        return
    m = list(mods)
    for i, k in enumerate(('magic', 'rare', 'set', 'unique')):
        if tc[k]:
            m[i] = int(tc[k])
    total = sum(p for _, p in tc['items'])
    if total <= 0:
        return
    picks = tc['picks']
    if picks < 0:
        for it_, p in tc['items']:
            terminals(it_, m, depth + 1, out, w * p)
        return
    nd = tc['nodrop']
    dropchance = total / (total + nd) if nd > 0 else 1.0
    for it_, p in tc['items']:
        terminals(it_, m, depth + 1, out, w * picks * dropchance * p / total)


_anc = {}


def ancestors(code):
    if code in _anc:
        return _anc[code]
    res = {code}
    _anc[code] = res
    for e in types.get(code, {}).get('eq', []):
        if e and e in types:
            res |= ancestors(e)
    return res


tcterm = {}
unresolved = {}
for n in used:
    if not n or n not in tcs:
        continue
    out = {}
    terminals(n, [0, 0, 0, 0], 0, out, 1.0)
    lst = []
    for (code, mods), w in out.items():
        if code not in bases:
            unresolved.setdefault(code, []).append(n)
            continue
        lst.append([code, round(w, 6), list(mods) if any(mods) else 0])
    tcterm[n] = lst
tclevel = {n: int(v.get('level', 0)) if isinstance(v, dict) else 0 for n, v in tcs.items()}
for row in tcx.rows:
    nm = tcx.get(row, 'Treasure Class')
    if nm:
        tclevel[nm] = int(tcx.num(row, 'level'))

# ---- Level graph -----------------------------------------------------------------------------------
levels = []
for row in lv.rows:
    name = lv.get(row, 'Name')
    if not name or name == 'Null':
        continue
    vis = []
    for i in range(8):
        v = lv.get(row, 'Vis%d' % i)
        if v not in ('', '-1', '0'):
            try:
                vis.append(int(v))
            except ValueError:
                pass
    lvl3 = []
    for k in ('MonLvl1Ex', 'MonLvl2Ex', 'MonLvl3Ex'):
        v = lv.get(row, k)
        lvl3.append(int(float(v)) if v not in ('',) else -1)
    levels.append({'id': int(lv.num(row, 'Id')), 'name': name, 'act': int(lv.num(row, 'Act')) + 1, 'vis': vis,
                   'lvl': lvl3, 'depend': int(lv.num(row, 'Depend', 0)),
                   'wp': 1 if lv.get(row, 'Waypoint') not in ('', '0', '255') else 0})

# ---- Character classes (for the derived player reference) ---------------------------------------
cs = Tbl('CharStats.txt')
chars = []
for row in cs.rows:
    if not cs.get(row, 'str'):
        continue
    chars.append({'name': cs.get(row, 'class'), 'str': cs.num(row, 'str'), 'dex': cs.num(row, 'dex'), 'vit': cs.num(row, 'vit'), 'hpadd': cs.num(row, 'hpadd'),
                  'lpl': cs.num(row, 'LifePerLevel'), 'lpv': cs.num(row, 'LifePerVitality'),
                  'spl': cs.num(row, 'StatPerLevel')})

for m in monsters:
    m['tcLvl'] = [tclevel.get(m['tc'][d], -1) if m['tc'][d] else -1 for d in range(3)]

# ---- Experience.txt: cumulative XP per class and the ExpRatio per level ----------------------------
ex = Tbl('Experience.txt')
xp_cum = [[] for _ in range(7)]
xp_ratio = []
xp_shift = 10
CLASSES = ['Amazon', 'Sorceress', 'Necromancer', 'Paladin', 'Barbarian', 'Druid', 'Assassin']
for row in ex.rows:
    lvl = ex.get(row, 'Level')
    if lvl == 'MaxLvl':
        xp_shift = int(ex.num(row, 'ExpRatio', 10))
        continue
    for i, c in enumerate(CLASSES):
        xp_cum[i].append(int(ex.num(row, c)))
    xp_ratio.append(int(ex.num(row, 'ExpRatio', 1024)))
experience = {'cum': xp_cum, 'ratio': xp_ratio, 'shift': xp_shift, 'classes': CLASSES}

# ---- Skills ------------------------------------------------------------------------------------------
sk = Tbl('Skills.txt')
mis = Tbl('Missiles.txt')
next_delay = dict((mis.get(r, 'Missile'), int(mis.num(r, 'NextDelay'))) for r in mis.rows if mis.get(r, 'NextHit') and mis.num(r, 'NextDelay') > 0)      # a monster a missile hit ignores missiles of the same kind for this many frames (MissilesMode.cpp Hits)
missile_conv = {}                    # missile -> [base %, % per level] of the weapon's physical damage that turns to the missile's element (pSrvDmgFunc 1)
for row in mis.rows:
    if mis.get(row, 'pSrvDmgFunc') == '1' and mis.get(row, 'DmgCalc1') == 'dl12':
        missile_conv[mis.get(row, 'Missile')] = [mis.num(row, 'dParam1'), mis.num(row, 'dParam2'), mis.get(row, 'EType')]
holy_only = set(mis.get(r, 'Missile') for r in mis.rows if mis.get(r, 'Holy') == '1')   # a missile that only hurts the undead (Holy Bolt)
pt_tbl = Tbl('PetType.txt')
pet_group = dict((pt_tbl.get(r, 'pet type'), pt_tbl.get(r, 'group')) for r in pt_tbl.rows)   # pets of one type share a slot; a group is one at a time

sd = Tbl('SkillDesc.txt')
desc_pos = {}
for row in sd.rows:
    k = sd.get(row, 'skilldesc')
    if k:
        desc_pos[k] = [int(sd.num(row, 'SkillPage')), int(sd.num(row, 'SkillRow')), int(sd.num(row, 'SkillColumn'))]
CLS = {'ama': 0, 'sor': 1, 'nec': 2, 'pal': 3, 'bar': 4, 'dru': 5, 'ass': 6}
def derive_hints(row, explicit):
    # what the base game's own columns already say; a ** column in Skills.txt still overrides
    d = {}
    if sk.get(row, 'finishing') == '1': d['finisher'] = '1'                        # Assassin finishing move
    if sk.get(row, 'progressive') == '1': d['chargeup'] = '1'                      # Assassin charge-up
    if sk.get(row, 'aurastate') == 'enchant': d['enchant'] = '1'                   # the damage comes from the buffed weapon
    if sk.get(row, 'srvdofunc') == '50': d['explode'] = '1'                        # Dragon Tail's fire explosion
    if sk.get(row, 'srvdofunc') == '55': d['corpse'] = '1'                         # Corpse Explosion: a share of the corpse's life
    elif sk.get(row, 'TargetCorpse') == '1': d['needcorpse'] = '1'                 # works only on a corpse (Poison Explosion)
    if sk.get(row, 'srvmissile') in holy_only: d['undead'] = '1'                   # Missiles.txt Holy = 1
    d.update(explicit)
    return d

skills = []
for row in sk.rows:
    cc = sk.get(row, 'charclass')
    if cc not in CLS or not sk.get(row, 'skill'):
        continue
    def arr(prefix, n=5):
        return [int(sk.num(row, '%s%d' % (prefix, i))) for i in range(1, n + 1)]
    def stats(prefix, calc, n):
        out = []
        for i in range(1, n + 1):
            st = sk.get(row, '%s%d' % (prefix, i))
            if st:
                out.append([st, sk.get(row, '%s%d' % (calc, i))])
        return out
    pos = desc_pos.get(sk.get(row, 'skilldesc'), [0, 0, 0])
    skills.append({
        'name': sk.get(row, 'skill'), 'id': int(sk.num(row, 'Id')), 'cls': CLS[cc],
        'reqlvl': int(sk.num(row, 'reqlevel', 1)), 'maxlvl': int(sk.num(row, 'maxlvl', 20)) or 20,
        'req': [sk.get(row, 'reqskill%d' % i) for i in (1, 2, 3) if sk.get(row, 'reqskill%d' % i)],
        'page': pos[0], 'row': pos[1], 'col': pos[2],
        'passive': sk.get(row, 'passive') == '1', 'anim': sk.get(row, 'anim'), 'range': sk.get(row, 'range'),
        'dofunc': sk.get(row, 'srvdofunc'), 'nextDelay': next_delay.get(sk.get(row, 'srvmissilea'), 0), 'missile': sk.get(row, 'srvmissile'), 'conv': missile_conv.get(sk.get(row, 'srvmissile')),
        'mana': [sk.num(row, 'mana'), sk.num(row, 'lvlmana'), sk.num(row, 'minmana'), int(sk.num(row, 'manashift', 8))],
        'shift': int(sk.num(row, 'HitShift', 8)), 'shiftRaw': int(sk.num(row, 'HitShift', 0)), 'src': (sk.num(row, 'SrcDam') or (128 if sk.get(row, 'srvdofunc') in ('50', '11', '14') else 0)),   # Dragon Tail leaves SrcDam blank and the engine then uses 128 (100% of the weapon)
        
        'dmg': {'min': sk.num(row, 'MinDam'), 'max': sk.num(row, 'MaxDam'), 'minLev': arr('MinLevDam'), 'maxLev': arr('MaxLevDam'),
                'sym': sk.get(row, 'DmgSymPerCalc'),
                'emin': sk.num(row, 'EMin'), 'emax': sk.num(row, 'EMax'), 'eminLev': arr('EMinLev'), 'emaxLev': arr('EMaxLev'),
                'etype': sk.get(row, 'EType'), 'esym': sk.get(row, 'EDmgSymPerCalc'),
                'elen': sk.num(row, 'ELen'), 'elenLev': [sk.num(row, 'ELevLen%d' % i) for i in (1, 2, 3)]},
        'calc': [sk.get(row, 'calc%d' % i) for i in range(1, 5)],
        'calcDesc': [sk.get(row, '*calc%d desc' % i) for i in range(1, 5)],
        'par': [sk.num(row, 'Param%d' % i) for i in range(1, 9)],
        'pstat': stats('passivestat', 'passivecalc', 5), 'astat': stats('aurastat', 'aurastatcalc', 6),
        'kick': sk.get(row, 'Kick') == '1',
        'animFr': player_frames(CLS[sk.get(row, 'charclass')], sk.get(row, 'anim')) if sk.get(row, 'charclass') in CLS and sk.get(row, 'anim') else 0,
        'delay': int(sk.num(row, 'delay')), 'isaura': 1 if sk.get(row, 'aura') == '1' else 0, 'itypes': [sk.get(row, 'itypea%d' % i) for i in (1, 2, 3) if sk.get(row, 'itypea%d' % i)], 'pit': sk.get(row, 'passiveitype'), 'itypesB': [sk.get(row, 'itypeb%d' % i) for i in (1, 2, 3) if sk.get(row, 'itypeb%d' % i)], 'state1': sk.get(row, 'State1'), 'uar': int(sk.num(row, 'UseAttackRate')), 'seqtrans': sk.get(row, 'seqtrans'), 'summon': sk.get(row, 'summon'), 'petmax': sk.get(row, 'petmax'), 'pettype': sk.get(row, 'pettype'), 'petgroup': pet_group.get(sk.get(row, 'pettype'), ''), 'tgtstate': sk.get(row, 'auratargetstate'), 'selfstate': sk.get(row, 'aurastate'), 'perdelay': sk.get(row, 'perdelay'), 'arange': sk.get(row, 'aurarangecalc'),
        # balance hints written in Skills.txt in columns whose header starts with two asterisks (the game ignores them)
        'hint': derive_hints(row, dict((h[2:].strip().lower(), row[i]) for i, h in enumerate(sk.head) if h.startswith('**') and i < len(row) and row[i] != '')),
    })

# A spirit (Heart of Wolverine, Oak Sage, Spirit of Barbs) gives its bonus through a classless aura skill named in sumskill1.
# The aura's parameters match the spirit's own, so its stats are copied onto the spirit and the page treats it as a buff.
aura_rows = {}
for row in sk.rows:
    if sk.get(row, 'skill') and sk.get(row, 'charclass') not in CLS and sk.get(row, 'aurastat1'):
        aura_rows[sk.get(row, 'skill')] = row
for entry in skills:
    row = next((r for r in sk.rows if sk.get(r, 'skill') == entry['name']), None)
    ar = aura_rows.get(sk.get(row, 'sumskill1')) if row else None
    if ar is not None and entry['summon'] and not entry['astat']:
        entry['astat'] = [[sk.get(ar, 'aurastat%d' % i), sk.get(ar, 'aurastatcalc%d' % i)] for i in range(1, 7) if sk.get(ar, 'aurastat%d' % i)]

for c in chars:
    pass
cs2 = Tbl('CharStats.txt')
ci = 0
for row in cs2.rows:
    if not cs2.get(row, 'str'):
        continue
    chars[ci].update({'int': cs2.num(row, 'int'), 'mpl': cs2.num(row, 'ManaPerLevel'), 'mpm': cs2.num(row, 'ManaPerMagic'),
                      'regen': cs2.num(row, 'ManaRegen', 120), 'fSpell': cs2.num(row, '#spell'), 'fSwing': cs2.num(row, '#swing'),
                      'fBow': cs2.num(row, '#bow'), 'fHit': player_frames(ci, 'GH')})
    ci += 1

# ---- item power data: every property list, with a slot group for the base type ----------------------------------
ity = Tbl('ItemTypes.txt')
par_of = {}
for row in ity.rows:
    c = ity.get(row, 'Code')
    if c:
        par_of[c] = [ity.get(row, 'Equiv1'), ity.get(row, 'Equiv2')]
SLOTS = ['weap', 'helm', 'tors', 'shld', 'glov', 'boot', 'belt', 'ring', 'amul', 'jewl', 'char']
def anc(t, seen=None):
    seen = seen or set()
    if not t or t in seen:
        return seen
    seen.add(t)
    for q in par_of.get(t, []):
        anc(q, seen)
    return seen
def slot_of(t):
    a = anc(t)
    for sl in SLOTS:
        if sl in a:
            return sl
    if 'armo' in a:
        return 'tors'
    return ''
def slot_of_base(code):
    b = bases.get(code)
    return slot_of(b[8]) if b else ''
def plist(tb, row, pre, par, mn, mx, n):
    out = []
    for i in range(1, n + 1):
        c = tb.get(row, '%s%d' % (pre, i))
        if c:
            out.append([c, tb.get(row, '%s%d' % (par, i)), tb.num(row, '%s%d' % (mn, i)), tb.num(row, '%s%d' % (mx, i))])
    return out
CLASS_CODES = ['ama', 'sor', 'nec', 'pal', 'bar', 'dru', 'ass']
staff_of = {}
for row in ity.rows:
    c = ity.get(row, 'Code')
    if c:
        staff_of[c] = ity.get(row, 'StaffMods')
def staff_cls(t):
    seen, todo = set(), [t]
    while todo:                      # nearest ancestor first
        x = todo.pop(0)
        if not x or x in seen:
            continue
        seen.add(x)
        if staff_of.get(x) in CLASS_CODES:
            return CLASS_CODES.index(staff_of[x])
        todo.extend(par_of.get(x, []))
    return -1
type_class = {}
for row in ity.rows:
    c = ity.get(row, 'Code')
    if c:
        type_class[c] = ity.get(row, 'Class')
def class_of(t):
    seen, todo = set(), [t]
    while todo:
        x = todo.pop(0)
        if not x or x in seen:
            continue
        seen.add(x)
        if type_class.get(x) in CLASS_CODES:
            return CLASS_CODES.index(type_class[x])
        todo.extend(par_of.get(x, []))
    return -1
base_2h = {}
wt = Tbl('Weapons.txt')
for row in wt.rows:
    c = wt.get(row, 'code')
    if c:
        base_2h[c] = wt.get(row, '2handed') == '1'
base_auto = {}
for fn in ('Weapons.txt', 'Armor.txt', 'Misc.txt'):
    bt = Tbl(fn)
    for row in bt.rows:
        c = bt.get(row, 'code')
        if c and bt.get(row, 'auto prefix') not in ('', '0'):
            base_auto[c] = bt.get(row, 'auto prefix')
automagic = {}
am = Tbl('AutoMagic.txt')
for row in am.rows:
    if not am.get(row, 'Name') or am.get(row, 'spawnable') == '0':
        continue
    automagic.setdefault(am.get(row, 'group'), []).append({
        'name': am.get(row, 'Name'), 'lvl': am.num(row, 'level'), 'req': am.num(row, 'levelreq'), 'freq': am.num(row, 'frequency'),
        'props': [[am.get(row, 'mod%dcode' % i), am.get(row, 'mod%dparam' % i), am.num(row, 'mod%dmin' % i), am.num(row, 'mod%dmax' % i)]
                  for i in (1, 2, 3) if am.get(row, 'mod%dcode' % i)]})
wbases = {}
for row in wt.rows:
    c = wt.get(row, 'code')
    if not c:
        continue
    tp = wt.get(row, 'type')
    two = wt.get(row, '2handed') == '1'
    if two and wt.get(row, '2handmaxdam'):
        avg = (wt.num(row, '2handmindam') + wt.num(row, '2handmaxdam')) / 2
    elif 'jave' in anc(tp) and wt.get(row, 'maxmisdam'):
        avg = (wt.num(row, 'minmisdam') + wt.num(row, 'maxmisdam')) / 2          # javelins are thrown: missile damage
    else:
        avg = (wt.num(row, 'mindam') + wt.num(row, 'maxdam')) / 2
    wbases[c] = [tp, avg, wt.num(row, 'speed'), int(wt.num(row, 'gemsockets')), wt.get(row, 'ultracode') or c, two, int(wt.num(row, 'levelreq')), int(wt.num(row, 'nodurability')), wt.get(row, 'name'), staff_cls(tp), wt.get(row, 'auto prefix'),
                   1 if two and wt.get(row, '1or2handed') == '1' else 0, (wt.num(row, 'mindam') + wt.num(row, 'maxdam')) / 2, (wt.num(row, 'mindam') + wt.num(row, 'maxdam')) / 2, int(wt.num(row, 'level')), class_of(tp)]      # [14] item level of the base: it drops; [15] class that alone can use it (ItemTypes Class), -1 for any where monsters are about that level. [13] melee damage (a javelin jabbed, not thrown); [11] a Barbarian holds it in one hand (one-hand damage [12])
tclass = dict((t, class_of(t)) for t in set(v[0] for v in wbases.values()))
power = {'magic': [], 'unique': [], 'set': [], 'runeword': [], 'setbonus': {}, 'setbonusT': {}, 'automagic': automagic, 'parents': par_of, 'wbases': wbases, 'tclass': tclass}
for fn, kind in (('MagicPrefix.txt', 'prefix'), ('MagicSuffix.txt', 'suffix')):
    t = Tbl(fn)
    for row in t.rows:
        if not t.get(row, 'Name') or t.get(row, 'spawnable') == '0':
            continue
        slots = sorted(set(slot_of(t.get(row, 'itype%d' % i)) for i in range(1, 8) if t.get(row, 'itype%d' % i)) - {''})
        power['magic'].append({'name': t.get(row, 'Name'), 'kind': kind, 'rare': t.get(row, 'rare') != '0', 'lvl': t.num(row, 'level'),
                               'req': t.num(row, 'levelreq'), 'group': t.get(row, 'group'), 'freq': t.num(row, 'frequency'), 'cls': t.get(row, 'classspecific'),
                               'itypes': [t.get(row, 'itype%d' % i) for i in range(1, 8) if t.get(row, 'itype%d' % i)],
                               'etypes': [t.get(row, 'etype%d' % i) for i in range(1, 6) if t.get(row, 'etype%d' % i)],
                               'slots': slots, 'props': plist(t, row, 'mod', 'mod', 'mod', 'mod', 0) or
                               [[t.get(row, 'mod%dcode' % i), t.get(row, 'mod%dparam' % i), t.num(row, 'mod%dmin' % i), t.num(row, 'mod%dmax' % i)]
                                for i in (1, 2, 3) if t.get(row, 'mod%dcode' % i)]})
t = Tbl('UniqueItems.txt')
for row in t.rows:
    if t.get(row, 'enabled') == '0' or not t.get(row, 'index') or not t.get(row, 'code'):
        continue
    code = t.get(row, 'code')
    power['unique'].append({'name': t.get(row, 'index'), 'lvl': t.num(row, 'lvl'), 'req': t.num(row, 'lvl req'), 'slot': slot_of_base(code),
                            'base': code, 'staff': staff_cls(bases[code][8]) if code in bases else -1, 'cls': class_of(bases[code][8]) if code in bases else -1, 'twoH': base_2h.get(code, False), 'tp': bases[code][8] if code in bases else '', 'missile': ('miss' in anc(bases[code][8])) if code in bases else False, 'props': plist(t, row, 'prop', 'par', 'min', 'max', 12)})
t = Tbl('SetItems.txt')
for row in t.rows:
    code = t.get(row, 'item')
    if not t.get(row, 'index') or not code:
        continue
    pr = plist(t, row, 'prop', 'par', 'min', 'max', 9)
    apr = []
    for i in range(1, 6):          # the extra bonuses that only count with the right number of set pieces: pair i needs i+1 pieces worn (ItemMods.cpp, ITEMMOD_ApplyProperties case 4)
        for ab in 'ab':
            c = t.get(row, 'aprop%d%s' % (i, ab))
            if c:
                e = [c, t.get(row, 'apar%d%s' % (i, ab)), t.num(row, 'amin%d%s' % (i, ab)), t.num(row, 'amax%d%s' % (i, ab)), 1]
                pr.append(e)
                apr.append([i + 1] + e[:4])
    power['set'].append({'name': t.get(row, 'index'), 'set': t.get(row, 'set'), 'lvl': t.num(row, 'lvl'), 'req': t.num(row, 'lvl req'),
                         'slot': slot_of_base(code), 'base': code, 'staff': staff_cls(bases[code][8]) if code in bases else -1, 'cls': class_of(bases[code][8]) if code in bases else -1, 'twoH': base_2h.get(code, False), 'tp': bases[code][8] if code in bases else '', 'missile': ('miss' in anc(bases[code][8])) if code in bases else False, 'props': pr, 'apr': apr})
t = Tbl('Sets.txt')
for row in t.rows:
    if not t.get(row, 'index'):
        continue
    pr = []
    part, full = [], []
    for i in range(2, 6):
        for ab in 'ab':
            c = t.get(row, 'PCode%d%s' % (i, ab))
            if c:
                e = [c, t.get(row, 'PParam%d%s' % (i, ab)), t.num(row, 'PMin%d%s' % (i, ab)), t.num(row, 'PMax%d%s' % (i, ab))]
                pr.append(e)
                part.append([i] + e)             # worn with i or more pieces of the set
    for i in range(1, 9):
        c = t.get(row, 'FCode%d' % i)
        if c:
            e = [c, t.get(row, 'FParam%d' % i), t.num(row, 'FMin%d' % i), t.num(row, 'FMax%d' % i)]
            pr.append(e)
            full.append(e)                       # the whole set
    power['setbonus'][t.get(row, 'index')] = pr
    power['setbonusT'][t.get(row, 'index')] = {'p': part, 'f': full}
# gems and runes: socket bonuses for weapon / helm+armor / shield
gm = Tbl('Gems.txt')
rune_mods = {}
for row in gm.rows:
    c = gm.get(row, 'code')
    if c:
        rune_mods[c] = {k: [[gm.get(row, '%sMod%dCode' % (k, i)), gm.get(row, '%sMod%dParam' % (k, i)), gm.num(row, '%sMod%dMin' % (k, i)),
                             gm.num(row, '%sMod%dMax' % (k, i))] for i in (1, 2, 3) if gm.get(row, '%sMod%dCode' % (k, i))]
                        for k in ('weapon', 'helm', 'shield')}
misc = Tbl('Misc.txt')
rune_req = {}
for row in misc.rows:
    c = misc.get(row, 'code')
    if c in rune_mods:
        rune_req[c] = misc.num(row, 'levelreq')
rw = Tbl('Runes.txt')
for row in rw.rows:
    if not rw.get(row, 'Rune Name') or rw.get(row, '*runes') == '' and not rw.get(row, 'Rune1'):
        continue
    runes = [rw.get(row, 'Rune%d' % i) for i in range(1, 7) if rw.get(row, 'Rune%d' % i)]
    its = [rw.get(row, 'itype%d' % i) for i in range(1, 7) if rw.get(row, 'itype%d' % i)]
    sl = sorted(set(slot_of(i) for i in its) - {''})
    kind = 'weapon' if 'weap' in sl else ('shield' if 'shld' in sl else 'helm')
    scl = set(staff_cls(i) for i in its)
    cand = [c for c, b in bases.items() if any(i in anc(b[8]) for i in its)]
    autos = set(base_auto.get(c, '') for c in cand)
    ccl = set(class_of(i) for i in its)
    wb = [c for c in cand if c in base_2h]
    power['runeword'].append({'missile': bool(its) and all('miss' in anc(i) for i in its), 'cls': ccl.pop() if len(ccl) == 1 else -1, 'twoH': bool(wb) and all(base_2h[c] for c in wb), 'staff': scl.pop() if len(scl) == 1 else -1, 'auto': autos.pop() if len(autos) == 1 else '', 'name': rw.get(row, 'Rune Name'), 'complete': rw.get(row, 'complete') == '1', 'itypes': its, 'slots': sl, 'sockets': len(runes),
                              'req': max([rune_req.get(r, 0) for r in runes] + [0]), 'props': plist(rw, row, 'T1Code', 'T1Param', 'T1Min', 'T1Max', 7)
                              if False else [[rw.get(row, 'T1Code%d' % i), rw.get(row, 'T1Param%d' % i), rw.num(row, 'T1Min%d' % i), rw.num(row, 'T1Max%d' % i)]
                                             for i in range(1, 8) if rw.get(row, 'T1Code%d' % i)],
                              'rune': [m for r in runes for m in rune_mods.get(r, {}).get(kind, [])], 'runes': runes})

# ---- Outdoor links -------------------------------------------------------------------------------
# Outdoor areas are not linked through Levels.txt Vis (those hold caves and dungeon exits). The engine places them from the
# chains in OutPlace.cpp: an entry's Prev index is the entry it touches. Read those chains, add the joins from outdoor_links.txt.
def _level_ids():
    ids = {}
    src = open(os.path.join(ROOT, 'Source', 'D2Headers', 'd2_enums.h'), encoding='utf-8', errors='replace').read()
    m = _re.search(r'enum class eD2LevelId[^{]*\{(.*?)\};', src, _re.S)
    n = -1
    for name, val in _re.findall(r'(LEVEL_\w+)\s*(?:=\s*(0x[0-9a-fA-F]+|\d+))?\s*,', m.group(1)):
        n = int(val, 0) if val else n + 1
        ids[name] = n
    return ids
outdoor = []
try:
    _ids = _level_ids()
    _src = open(os.path.join(ROOT, 'Source', 'D2Common', 'Drlg', 'OutPlace.cpp'), encoding='utf-8', errors='replace').read()
    for _m in _re.finditer(r'D2DrlgLevelDataList (\w+) = \{(.*?)\n\};', _src, _re.S):
        _e = _re.findall(r'neD2LevelId = \*/ eD2LevelId::(\w+),\s*/\* \.nNodeLevelEntryIdPrev = \*/ (-?(?:0x[0-9a-fA-F]+|\d+))', _m.group(2))
        for _i, (_nm, _pv) in enumerate(_e):
            _pv = int(_pv, 0)
            if _nm != 'LEVEL_None' and 0 <= _pv < len(_e) and _e[_pv][0] != 'LEVEL_None' and _nm in _ids and _e[_pv][0] in _ids:
                outdoor.append([_ids[_e[_pv][0]], _ids[_nm]])
except (IOError, OSError, AttributeError) as _ex:
    print('outdoor chains not read: %s' % _ex)
try:
    for _ln in open(os.path.join(HERE, 'outdoor_links.txt'), encoding='utf-8'):
        _p = _ln.split('#')[0].split()
        if len(_p) == 2:
            outdoor.append([int(_p[0]), int(_p[1])])
except (IOError, OSError):
    pass
print('outdoor links: %d' % len(outdoor))

data = {'monlvlCols': MONLVL_COLS, 'monlvl': monlvl, 'monsters': monsters, 'areas': areas,
        'tcdrops': tcdrops, 'uniques': uniques, 'sets': sets,
        'bases': bases, 'ratios': ratio_rows, 'tcterm': tcterm, 'tclevel': {n: tclevel[n] for n in tcterm},
        'levels': levels, 'outdoor': outdoor, 'chars': chars, 'weapons': weapons, 'kit': kit, 'experience': experience, 'skills': skills, 'power': power,
        'unresolved': {k: sorted(set(v))[:6] for k, v in unresolved.items()}}

with open(os.path.join(HERE, 'template.html'), encoding='utf-8') as f:
    html = f.read()
os.makedirs(os.path.dirname(OUT), exist_ok=True)
blob = json.dumps(data, separators=(',', ':')).replace('</', '<\\/')
with open(OUT, 'w', encoding='utf-8', newline='\n') as f:
    f.write(html.replace('/*__DATA__*/null', blob))
print('monsters %d, areas %d, treasure classes used %d, uniques %d, sets %d -> %s (%d KB)' % (
    len(monsters), len(areas), len(tcdrops), len(uniques), len(sets), OUT, os.path.getsize(OUT) // 1024))
