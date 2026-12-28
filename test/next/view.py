"""What the machine shows in every room, against the pictures in art/ and data/: each pixel of
Layer 2 that does not move, and each sprite with its place, its mirror and its pattern.

    python test/next/view.py

`tools/masks.py png` makes art/ from the masks. machine.py has the variables that it needs.
"""
import ctypes as C
import os
import struct
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, '..')]
sys.dont_write_bytecode = True
import machine                                                      # noqa: E402
from PIL import Image                                               # noqa: E402
from state import State                                             # noqa: E402

TOP, SIZE, CLEAR = machine.TOP, C.sizeof(State), 227


def art(name):
    return Image.open(os.path.join(TOP, 'art', name + '.png')).tobytes()


def backdrops():
    data = b''.join(open(os.path.join(TOP, 'data', 'back%d.bin' % i), 'rb').read() for i in range(3))
    out = []
    for n in range(9):
        at, p = struct.unpack_from('<H', data, 2 * n)[0], bytearray()
        while len(p) < 256 * 144:
            p += bytes([data[at + 1]]) * (data[at] or 256)
            at += 2
        out.append(bytes(p))
    return out


def tile(pixels, colour, clouds):
    ink, paper = (colour & 7 | colour >> 3 & 8) * 8, (colour >> 3 & 7 | colour >> 3 & 8) * 8
    out = []
    for s in pixels:
        if s < 8:
            out.append(ink + s)
        elif clouds:
            out.append(CLEAR)
        elif s == 15:
            out.append(paper + 4 if paper & 0x38 else CLEAR)
        else:
            out.append(paper + s - 8 if paper & 0x38 else ink + (s >= 12))
    return out


def check(data, scenes, tiles, cast):
    st = State.from_buffer_copy(data)
    at = SIZE
    cells, tile_no, colours = data[at:at + 576], data[at + 576:at + 591], data[at + 591:at + 606]
    at += 606
    layer, attr, patterns = data[at:at + 49152], data[at + 49152:at + 50176], data[at + 50176:at + 66560]
    text = open(os.path.join(TOP, 'src', 'view', 'tables.c')).read()
    scene = [int(v) for v in text[text.index('scene_of'):].split('{')[1].split('}')[0].replace('\n', ' ').split(',')][st.room]
    bad = []
    crusher = set()
    if st.crush_on:
        crusher = {st.crush_at + 32 * r + c for r in range(st.crush_max // 2) for c in range(3)}
    for i, c in enumerate(cells):
        if i in crusher or 0x6D <= c <= 0x77:
            continue
        x, y = i % 32 * 8, i // 32 * 8
        t = tile(tiles[tile_no[c - 1] * 64:][:64], colours[c - 1], False) if 0 < c < 16 else [CLEAR] * 64
        for p in range(64):
            o = (y + p // 8) * 256 + x + p % 8
            if layer[o] != (t[p] if t[p] != CLEAR else scenes[scene][o]):
                bad.append('Layer 2 in cell %d,%d' % (i % 32, i // 32))
                break
    want = []
    for n in range(4, -1, -1):
        t = st.things[n]
        want.append(None if t.picture == 0xDF or not t.colour else (t.x, t.y, not t.step & 0x80, t.picture))
    want += [None if st.item[n] == 255 else (st.item_col[n] * 8, st.item_row[n] * 8, False, 0xE0 + st.item[n]) for n in range(4)]
    want += [None if st.slot[n] == 255 else ((0, 24, 216, 240)[n], 160, False, 0xE0 + st.slot[n]) for n in range(4)]
    want += [((8, 24, 40, 200, 216, 232)[n], 176, False, 0x10 if n < 3 else 0) for n in range(6)]
    for n, w in enumerate(want):
        a = attr[n * 5:n * 5 + 5] if STRIDE == 5 else attr[n * STRIDE:n * STRIDE + 5]
        shown = bool(a[3] & 0x80)
        if shown != (w is not None):
            bad.append('sprite %d %s' % (n, 'shows' if shown else 'does not show'))
        elif w:
            x, y, mirror, picture = w
            pattern = patterns[(a[3] & 63) * 256:][:256]
            if (a[0] | (a[2] & 1) << 8, a[1]) != (x + 32, y + 32) or bool(a[2] & 8) != mirror:
                bad.append('sprite %d is at %d,%d, not %d,%d' % (n, (a[0] | (a[2] & 1) << 8) - 32, a[1] - 32, x, y))
            if pattern != cast[picture * 256:][:256]:
                bad.append('sprite %d has not picture %02x' % (n, picture))
    return st.room, bad, sum(w is not None for w in want)


STRIDE = 8


def main():
    scenes, tiles = backdrops(), art('tiles/t0') + art('tiles/t1')
    cast = b''.join(art('cast/p%d' % i) for i in range(8))
    rooms, wrong, sprites = set(), 0, 0
    with tempfile.TemporaryDirectory() as d:
        def run(a):
            return machine.run('view.lua', 45, ROOMS='%d %d' % (a, min(a + 19, 78)), OUT=d, STATE=SIZE)
        with ThreadPoolExecutor(2) as pool:
            said = list(pool.map(run, (0, 20, 40, 60)))
        for f in sorted(os.listdir(d)):
            room, bad, n = check(open(os.path.join(d, f), 'rb').read(), scenes, tiles, cast)
            rooms.add(room)
            sprites += n
            if bad:
                wrong += 1
                print('room %d: %d wrong: %s' % (room, len(bad), ', '.join(bad[:6])))
    if len(rooms) < 79:
        print('only %d rooms: %s' % (len(rooms), said[0][-300:]))
    print('%d rooms, %d with something wrong, %d sprites' % (len(rooms), wrong, sprites))
    sys.exit(bool(wrong) or len(rooms) < 79)


main()
