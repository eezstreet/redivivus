# Reads the object list of a Diablo II DS1 map: just enough to find which monster presets (super uniques, bosses) a map places.
import struct

def objects(data):
    """Returns (act, [(type, id, x, y), ...]) of one DS1 file."""
    p = 0
    def i32():
        nonlocal p
        v = struct.unpack_from('<i', data, p)[0]
        p += 4
        return v
    ver = i32()
    w = h = 0
    act = 0
    tag = 0
    if ver >= 4:
        w = i32() + 1
        h = i32() + 1
    if ver >= 8:
        act = i32()
    if ver >= 10:
        tag = i32()
    if ver >= 3:
        for _ in range(i32()):
            while data[p] != 0:
                p += 1
            p += 1
    if 9 <= ver <= 13:
        p += 8
    walls, floors = 1, 1
    if ver >= 4:
        walls = i32()
        floors = i32() if ver >= 16 else 1
    layers = 2 * walls + floors + 1 + (1 if tag in (1, 2) else 0)
    p += layers * w * h * 4
    out = []
    if ver >= 2:
        for _ in range(i32()):
            t, i, x, y = struct.unpack_from('<iiii', data, p)
            p += 16
            if ver >= 5:
                p += 4
            out.append((t, i, x, y))
    return act, out
