"""A DCC (Diablo II animation) decoder for the art tools.

It follows the structure of the OpenDiablo2 Go decoder (github.com/OpenDiablo2/dcc: dcc.go,
direction.go, frame.go). That repository carries no licence file, so check its terms before
redistributing this file outside the project."""
import struct

CRAZY = [0, 1, 2, 4, 6, 8, 10, 12, 14, 16, 20, 24, 26, 28, 30, 32]
MASKBITS = [0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4]


class Bits:
    def __init__(self, data, pos=0):
        self.d = data
        self.p = pos  # bit position
        self.start = pos

    def copy(self):
        return Bits(self.d, self.p)

    def read(self, n):
        if n == 0:
            return 0
        bp = self.p
        i = bp >> 3
        w = int.from_bytes(self.d[i:i + 9], "little")
        self.p = bp + n
        return (w >> (bp & 7)) & ((1 << n) - 1)

    def sread(self, n):
        v = self.read(n)
        if n and v & (1 << (n - 1)):
            v -= 1 << n
        return v

    def used(self):
        return self.p - self.start


def tdiv(a, b):
    q = abs(a) // abs(b)
    return q if (a < 0) == (b < 0) else -q


class Frame:
    pass


class Direction:
    pass


def decode_direction(data, off, nframes):
    s = Bits(data, off * 8)
    d = Direction()
    s.read(32)
    flags = s.read(2)
    v0 = CRAZY[s.read(4)]
    wb = CRAZY[s.read(4)]
    hb = CRAZY[s.read(4)]
    xb = CRAZY[s.read(4)]
    yb = CRAZY[s.read(4)]
    ob = CRAZY[s.read(4)]
    cb = CRAZY[s.read(4)]
    frames = []
    minx = miny = 100000
    maxx = maxy = -100000
    for _ in range(nframes):
        f = Frame()
        s.read(v0)
        f.w = s.read(wb)
        f.h = s.read(hb)
        f.xo = s.sread(xb)
        f.yo = s.sread(yb)
        s.read(ob)
        s.read(cb)
        if s.read(1):
            raise ValueError("bottom up")
        f.minx = f.xo
        f.miny = f.yo - f.h + 1
        f.maxx = f.minx + f.w
        f.maxy = f.miny + f.h
        minx = min(minx, f.minx)
        miny = min(miny, f.miny)
        maxx = max(maxx, f.maxx)
        maxy = max(maxy, f.maxy)
        frames.append(f)
    if ob > 0:
        raise ValueError("optional bits")
    ecsz = pmsz = etsz = rpsz = 0
    if flags & 2:
        ecsz = s.read(20)
    pmsz = s.read(20)
    if flags & 1:
        etsz = s.read(20)
        rpsz = s.read(20)
    pal = []
    for i in range(256):
        if s.read(1):
            pal.append(i)
    pal += [0] * (256 - len(pal))
    ec = s.copy()
    pm = Bits(data, ec.p + ecsz)
    et = Bits(data, pm.p + pmsz)
    rp = Bits(data, et.p + etsz)
    pcd = Bits(data, rp.p + rpsz)
    for b in (ec, pm, et, rp, pcd):
        b.start = b.p
    bw = maxx - minx
    bh = maxy - miny
    dhc = 1 + (bw - 1) // 4
    dvc = 1 + (bh - 1) // 4
    # direction cells
    cw = [4] * dhc
    cw[-1] = bw - 4 * (dhc - 1) if dhc > 1 else bw
    ch = [4] * dvc
    ch[-1] = bh - 4 * (dvc - 1) if dvc > 1 else bh
    cells = []
    for y in range(dvc):
        for x in range(dhc):
            cells.append({"w": cw[x], "h": ch[y], "x": x * 4, "y": y * 4, "lw": -1, "lh": -1, "lx": 0, "ly": 0})
    # frame cells
    for f in frames:
        fw = 4 - ((f.minx - minx) % 4)
        fh = 4 - ((f.miny - miny) % 4)
        rw = f.w - fw - 1
        rh = f.h - fh - 1
        hc = 2 + tdiv(rw, 4)
        if rw % 4 == 0 if rw >= 0 else (-rw) % 4 == 0:
            hc -= 1
        vc = 2 + tdiv(rh, 4)
        if rh % 4 == 0 if rh >= 0 else (-rh) % 4 == 0:
            vc -= 1
        # a frame no wider (or taller) than its first cell is one cell; the Go decoder's formula
        # gives two for it, which overruns the direction's cell grid
        if hc <= 0 or f.w <= fw:
            hc = 1
        if vc <= 0 or f.h <= fh:
            vc = 1
        f.hc, f.vc = hc, vc
        ws = [f.w]
        if hc > 1:
            ws = [fw] + [4] * (hc - 2) + [f.w - fw - 4 * (hc - 2)]
        hs = [f.h]
        if vc > 1:
            hs = [fh] + [4] * (vc - 2) + [f.h - fh - 4 * (vc - 2)]
        f.cells = []
        py = f.miny - miny
        for cy in range(vc):
            px = f.minx - minx
            for cx in range(hc):
                f.cells.append({"x": px, "y": py, "w": ws[cx], "h": hs[cy]})
                px += ws[cx]
            py += hs[cy]
    # fill pixel buffer
    total = sum(f.hc * f.vc for f in frames)
    pbuf = []  # entries: [values, frame, cellindex]
    cellbuf = [None] * (dhc * dvc)
    pixelmask = 0
    for fi, f in enumerate(frames):
        ox = (f.minx - minx) // 4
        oy = (f.miny - miny) // 4
        for cy in range(f.vc):
            ccy = cy + oy
            for cx in range(f.hc):
                cc = ox + cx + ccy * dhc
                nxt = False
                if cellbuf[cc] is not None:
                    tmp = ec.read(1) if ecsz > 0 else 0
                    if tmp == 0:
                        pixelmask = pm.read(4)
                    else:
                        nxt = True
                else:
                    pixelmask = 0x0F
                if nxt:
                    continue
                stack = [0, 0, 0, 0]
                last = 0
                nbits = MASKBITS[pixelmask]
                enc = et.read(1) if (nbits and etsz > 0) else 0
                dec = 0
                for i in range(nbits):
                    if enc:
                        stack[i] = rp.read(8)
                    else:
                        stack[i] = last
                        disp = pcd.read(4)
                        stack[i] += disp
                        while disp == 15:
                            disp = pcd.read(4)
                            stack[i] += disp
                    if stack[i] == last:
                        stack[i] = 0
                        break
                    last = stack[i]
                    dec += 1
                old = cellbuf[cc]
                cur = dec - 1
                vals = [0, 0, 0, 0]
                for i in range(4):
                    if pixelmask & (1 << i):
                        if cur >= 0:
                            vals[i] = stack[cur]
                            cur -= 1
                        else:
                            vals[i] = 0
                    else:
                        vals[i] = old[0][i]
                ent = [vals, fi, cx + cy * f.hc]
                pbuf.append(ent)
                cellbuf[cc] = ent
    for e in pbuf:
        e[0] = [pal[v] for v in e[0]]
    # generate frames
    bufpix = bytearray(bw * bh)
    pbi = 0  # runs on across the frames: the pixel buffer holds the new cells of every frame in turn
    for fi, f in enumerate(frames):
        f.pix = bytearray(bw * bh)
        for ci, cell in enumerate(f.cells):
            bc = cells[(cell["x"] // 4) + (cell["y"] // 4) * dhc]
            pbe = pbuf[pbi] if pbi < len(pbuf) else None
            if pbe is None or pbe[1] != fi or pbe[2] != ci:
                if cell["w"] != bc["lw"] or cell["h"] != bc["lh"]:
                    for y in range(cell["h"]):
                        for x in range(cell["w"]):
                            bufpix[x + cell["x"] + (y + cell["y"]) * bw] = 0
                else:
                    for y in range(cell["h"]):
                        for x in range(cell["w"]):
                            bufpix[x + cell["x"] + (y + cell["y"]) * bw] = bufpix[x + bc["lx"] + (y + bc["ly"]) * bw]
                    for y in range(cell["h"]):
                        for x in range(cell["w"]):
                            f.pix[x + cell["x"] + (y + cell["y"]) * bw] = bufpix[x + cell["x"] + (y + cell["y"]) * bw]
            else:
                v = pbe[0]
                if v[0] == v[1]:
                    for y in range(cell["h"]):
                        for x in range(cell["w"]):
                            bufpix[x + cell["x"] + (y + cell["y"]) * bw] = v[0]
                else:
                    nb = 2 if v[1] != v[2] else 1
                    for y in range(cell["h"]):
                        for x in range(cell["w"]):
                            bufpix[x + cell["x"] + (y + cell["y"]) * bw] = v[pcd.read(nb)]
                for y in range(cell["h"]):
                    for x in range(cell["w"]):
                        f.pix[x + cell["x"] + (y + cell["y"]) * bw] = bufpix[x + cell["x"] + (y + cell["y"]) * bw]
                pbi += 1
            bc["lw"], bc["lh"], bc["lx"], bc["ly"] = cell["w"], cell["h"], cell["x"], cell["y"]
    d.minx, d.miny, d.w, d.h = minx, miny, bw, bh
    d.frames = frames
    return d


def decode_dcc(data, want_dirs=None):
    """Returns (directions, number of directions, frames per direction). Only the directions in
    want_dirs are decoded (all of them when it is None); the others are None in the list."""
    if data[0] != 0x74:
        raise ValueError("not a DCC file")
    ndirs = data[2]
    nframes = struct.unpack_from("<I", data, 3)[0]
    offs = [struct.unpack_from("<I", data, 15 + 4 * i)[0] for i in range(ndirs)]
    out = []
    for i, o in enumerate(offs):
        out.append(decode_direction(data, o, nframes) if want_dirs is None or i in want_dirs else None)
    return out, ndirs, nframes


def decode_dc6(data):
    """A DC6 file (the older animation format): returns the same (directions, ndirs, nframes) as
    decode_dcc, each direction with a box and frames whose pix is indexed in that box."""
    ndirs, nframes = struct.unpack_from("<II", data, 16)
    ptrs = struct.unpack_from("<%dI" % (ndirs * nframes), data, 24)
    raw = []
    for p in ptrs:
        flip, w, h, ox, oy, _unk, _next, length = struct.unpack_from("<iIIiiIII", data, p)
        pix = bytearray(w * h)
        x, y, i, end = 0, h - 1, p + 32, p + 32 + length
        while i < end and y >= 0:
            b = data[i]
            i += 1
            if b == 0x80:
                x, y = 0, y - 1
            elif b & 0x80:
                x += b & 0x7F
            else:
                for k in range(b):
                    if x < w:
                        pix[y * w + x] = data[i + k]
                    x += 1
                i += b
        raw.append((ox, oy - h + 1, w, h, pix))
    dirs = []
    for d in range(ndirs):
        fr = raw[d * nframes:(d + 1) * nframes]
        minx = min(f[0] for f in fr)
        miny = min(f[1] for f in fr)
        maxx = max(f[0] + f[2] for f in fr)
        maxy = max(f[1] + f[3] for f in fr)
        dr = Direction()
        dr.minx, dr.miny, dr.w, dr.h = minx, miny, maxx - minx, maxy - miny
        dr.frames = []
        for (fx, fy, fw, fh, pix) in fr:
            f = Frame()
            f.minx, f.miny, f.w, f.h = fx, fy, fw, fh
            f.maxx, f.maxy = fx + fw, fy + fh
            f.pix = bytearray(dr.w * dr.h)
            for yy in range(fh):
                dst = (fy - miny + yy) * dr.w + (fx - minx)
                f.pix[dst:dst + fw] = pix[yy * fw:(yy + 1) * fw]
            dr.frames.append(f)
        dirs.append(dr)
    return dirs, ndirs, nframes
