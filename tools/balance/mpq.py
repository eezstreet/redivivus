# Minimal reader for the Diablo II MPQ archives (format version 0): just enough to pull map files (DS1) out of the game's data.
import struct, zlib

_CT = []
def _crypt_table():
    if _CT:
        return _CT
    seed = 0x00100001
    t = [0] * 1280
    for i in range(256):
        idx = i
        for _ in range(5):
            seed = (seed * 125 + 3) % 0x2AAAAB
            t1 = (seed & 0xFFFF) << 16
            seed = (seed * 125 + 3) % 0x2AAAAB
            t2 = seed & 0xFFFF
            t[idx] = t1 | t2
            idx += 256
    _CT.extend(t)
    return _CT

def _hash(name, kind):
    t = _crypt_table()
    s1, s2 = 0x7FED7FED, 0xEEEEEEEE
    for ch in name.upper().encode('latin-1'):
        s1 = t[kind * 256 + ch] ^ ((s1 + s2) & 0xFFFFFFFF)
        s2 = (ch + s1 + s2 + (s2 << 5) + 3) & 0xFFFFFFFF
    return s1

def _decrypt(data, key):
    t = _crypt_table()
    s2 = 0xEEEEEEEE
    out = []
    for (d,) in struct.iter_unpack('<I', data[:len(data) // 4 * 4]):
        s2 = (s2 + t[0x400 + (key & 0xFF)]) & 0xFFFFFFFF
        ch = d ^ ((key + s2) & 0xFFFFFFFF)
        key = ((((~key) << 0x15) + 0x11111111) | (key >> 0x0B)) & 0xFFFFFFFF
        s2 = (ch + s2 + (s2 << 5) + 3) & 0xFFFFFFFF
        out.append(ch)
    return struct.pack('<%dI' % len(out), *out)

# ---- PKWARE implode ("blast") ---------------------------------------------------------------------------------------
_LITLEN = [11, 124, 8, 7, 28, 7, 188, 13, 76, 4, 10, 8, 12, 10, 12, 10, 8, 23, 8, 9, 7, 6, 7, 8, 7, 6, 55, 8, 23, 24, 12, 11, 7, 9, 11, 12, 6, 7, 22, 5, 7, 24, 6, 11, 9, 6, 7, 22, 7, 11, 38, 7, 9, 8, 25, 11, 8, 11, 9, 12, 8, 12, 5, 38, 5, 38, 5, 11, 7, 5, 6, 21, 6, 10, 53, 8, 7, 24, 10, 27, 44, 253, 253, 253, 252, 252, 252, 13, 12, 45, 12, 45, 12, 61, 12, 45, 44, 173]
_LENLEN = [2, 35, 36, 53, 38, 23]
_DISTLEN = [2, 20, 53, 230, 247, 151, 248]
_BASE = [3, 2, 4, 5, 6, 7, 8, 9, 10, 12, 16, 24, 40, 72, 136, 264]
_EXTRA = [0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8]

def _huff(rep):
    lengths = []
    for b in rep:
        lengths.extend([b & 15] * ((b >> 4) + 1))
    count = [0] * 16
    for l in lengths:
        count[l] += 1
    symbol = [0] * len(lengths)
    offs = [0] * 16
    for i in range(1, 15):
        offs[i + 1] = offs[i] + count[i]
    for s, l in enumerate(lengths):
        if l:
            symbol[offs[l]] = s
            offs[l] += 1
    return count, symbol

_LIT, _LEN, _DIST = _huff(_LITLEN), _huff(_LENLEN), _huff(_DISTLEN)

def explode(src, outsize):
    pos = 0
    bitbuf = 0
    bitcnt = 0
    lit, dictbits = src[0], src[1]
    if lit > 1 or dictbits < 4 or dictbits > 6:
        raise ValueError('not imploded data')
    pos = 2
    def bits(n):
        nonlocal bitbuf, bitcnt, pos
        val = bitbuf
        while bitcnt < n:
            val |= src[pos] << bitcnt
            pos += 1
            bitcnt += 8
        bitbuf = val >> n
        bitcnt -= n
        return val & ((1 << n) - 1)
    def decode(h):
        nonlocal bitbuf, bitcnt, pos
        count, symbol = h
        code = first = index = 0
        bb, bc = bitbuf, bitcnt
        left = bc
        for ln in range(1, 16):
            if left == 0:
                bb = src[pos]; pos += 1; bc = 8; left = 8
            code |= (bb & 1) ^ 1                    # the codes are stored inverted
            bb >>= 1; left -= 1
            c = count[ln]
            if code - c < first:
                bitbuf, bitcnt = bb, left
                return symbol[index + (code - first)]
            index += c; first += c; first <<= 1; code <<= 1
        raise ValueError('bad code')
    out = bytearray()
    while True:
        if bits(1):
            sym = decode(_LEN)
            ln = _BASE[sym] + bits(_EXTRA[sym])
            if ln == 519:
                break
            sh = 2 if ln == 2 else dictbits
            dist = decode(_DIST) << sh
            dist += bits(sh)
            dist += 1
            for _ in range(ln):
                out.append(out[-dist])
        else:
            out.append(decode(_LIT) if lit else bits(8))
        if len(out) >= outsize:
            break
    return bytes(out[:outsize])

def _multi(data, outsize):
    mask = data[0]
    data = data[1:]
    if mask & 0x02: data = zlib.decompress(data)
    elif mask & 0x08: data = explode(data, outsize)
    elif mask & 0x10: import bz2; data = bz2.decompress(data)
    if mask & ~0x1A:
        raise ValueError('compression %02x not supported' % mask)
    return data

class Mpq(object):
    def __init__(self, path):
        self.f = open(path, 'rb')
        h = self.f.read(32)
        if h[:4] != b'MPQ\x1a':
            raise ValueError('not an MPQ: ' + path)
        (_, _, self.shift, hpos, bpos, hn, bn) = struct.unpack('<IHHIIII', h[8:32]) if False else (None, *struct.unpack('<HHIIII', h[12:32]))
        self.f.seek(hpos)
        ht = _decrypt(self.f.read(hn * 16), _hash('(hash table)', 3))
        self.hash = list(struct.iter_unpack('<IIHHI', ht))
        self.f.seek(bpos)
        bt = _decrypt(self.f.read(bn * 16), _hash('(block table)', 3))
        self.block = list(struct.iter_unpack('<IIII', bt))
        self.mask = hn - 1
    def find(self, name):
        a, b = _hash(name, 1), _hash(name, 2)
        i = _hash(name, 0) & self.mask
        for _ in range(len(self.hash)):
            e = self.hash[i]
            if e[4] == 0xFFFFFFFF:
                return None
            if e[0] == a and e[1] == b and e[4] != 0xFFFFFFFE:
                return e[4]
            i = (i + 1) & self.mask
        return None
    def read(self, name):
        bi = self.find(name)
        if bi is None:
            return None
        pos, csize, fsize, flags = self.block[bi]
        self.f.seek(pos)
        raw = self.f.read(csize)
        key = 0
        if flags & 0x10000:
            key = _hash(name.replace('/', '\\').split('\\')[-1], 3)
            if flags & 0x20000:
                key = ((key + pos) ^ fsize) & 0xFFFFFFFF
        comp = (flags & 0x200) or (flags & 0x100)
        def unpack(chunk, size, k):
            if flags & 0x10000:
                chunk = _decrypt(chunk, k)
            if comp and len(chunk) < size:
                chunk = _multi(chunk, size) if flags & 0x200 else explode(chunk, size)
            return chunk
        if flags & 0x1000000:
            return unpack(raw, fsize, key)
        ss = 512 << self.shift
        n = (fsize + ss - 1) // ss
        offs = list(struct.unpack('<%dI' % (n + 1), raw[:(n + 1) * 4])) if not flags & 0x10000 else list(struct.unpack('<%dI' % (n + 1), _decrypt(raw[:(n + 1) * 4], key - 1)))
        out = []
        for i in range(n):
            size = min(ss, fsize - i * ss)
            out.append(unpack(raw[offs[i]:offs[i + 1]], size, key + i))
        return b''.join(out)
