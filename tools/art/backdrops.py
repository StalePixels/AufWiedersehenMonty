"""Draws what is behind the rooms, from nothing: 256 x 144 pixels each, dark and calm.

Writes data/back0.bin to back2.bin, one stream in 16K pieces: for each picture its rows as
runs, a length (0 for 256) and an index. The table of their places comes first, 2 bytes
each. src/view/room.c reads it.
"""
import math
import os
import random
import struct
import sys

from common import ROOT
from palette import NIGHT, DUSK, FIELD, EARTH, STONE, SNOW, SEA, LAMP, WORLD

W, H = 256, 144


def sky(ramp, first=0, last=7, down=H):
    return [[ramp + min(last, first + y * (last - first + 1) // down)] * W for y in range(H)]


def wave(x, seed, high):
    """A smooth line that meets itself at the sides."""
    r = random.Random(seed)
    v = 0
    for k, a in ((1, 0.5), (2, 0.3), (3, 0.25), (5, 0.12)):
        v += a * math.sin(2 * math.pi * k * x / W + r.random() * 6.28)
    return high * v


def hills(p, y0, high, seed, colour, edge=None):
    for x in range(W):
        top = int(y0 - wave(x, seed, high))
        for y in range(max(0, top), H):
            p[y][x] = edge if edge is not None and y < top + 2 else colour


def peaks(p, y0, seed, rock, snow, n=5, high=70):
    r = random.Random(seed)
    top = [H] * W
    for k in range(n):
        cx, h = (k + r.random() * 0.6) * W / n, high * (0.6 + 0.4 * r.random())
        slope = 0.9 + r.random() * 0.5
        for x in range(W):
            d = min(abs(x - cx), W - abs(x - cx))
            jag = (x * 7919 % 5) * 0.8
            y = int(y0 - h + d * slope + jag)
            top[x] = min(top[x], y)
        for y in range(H):
            for x in range(W):
                d = (x - cx + W / 2) % W - W / 2
                edge = y0 - h + abs(d) * slope + (x * 7919 % 5) * 0.8
                if y >= edge:
                    light = d < (y - (y0 - h)) * 0.12
                    cap = y < y0 - h + high * 0.32 + (x * 31 % 7)
                    p[y][x] = (snow + (4 if light else 2)) if cap else rock + (3 if light else 2)
    return top


def town(p, ground, seed, dark, light, low=20, high=70, lamps=True):
    r = random.Random(seed)
    x = 0
    while x < W:
        w = r.choice((16, 20, 24, 28))
        w = min(w, W - x)
        h = r.randrange(low, high)
        top = ground - h
        for y in range(top, H):
            for i in range(x, x + w):
                p[y][i] = dark + (1 if i < x + 2 or y < top + 2 else 0)
        if lamps:
            for y in range(top + 6, ground - 4, 9):
                for i in range(x + 4, x + w - 5, 7):
                    if r.random() < 0.34:
                        for j in range(3):
                            p[y + j][i] = p[y + j][i + 1] = light + r.randrange(2)
        x += w


def stars(p, seed, n=26, low=70):
    r = random.Random(seed)
    for _ in range(n):
        p[r.randrange(low)][r.randrange(W)] = STONE + 6


def disc(p, cx, cy, rad, colour, bite=None):
    for y in range(cy - rad, cy + rad + 1):
        for x in range(cx - rad, cx + rad + 1):
            if (x - cx) ** 2 + (y - cy) ** 2 <= rad * rad and not (bite and (x - cx - bite) ** 2 + (y - cy + 2) ** 2 <= rad * rad):
                p[y][x] = colour


def city():
    p = sky(NIGHT, 0, 6)
    stars(p, 1)
    disc(p, 206, 26, 10, SNOW + 6, bite=5)
    town(p, 130, 2, NIGHT + 2, NIGHT + 4, 40, 84, lamps=False)
    town(p, 140, 3, STONE + 1, LAMP, 20, 58)
    return p


def alps():
    p = sky(NIGHT, 1, 7)
    peaks(p, 130, 4, SEA + 1, SNOW + 1, n=5, high=92)
    hills(p, 128, 12, 5, FIELD + 2, FIELD + 3)
    return p


def coast():
    p = sky(DUSK, 0, 6, 96)
    disc(p, 180, 84, 13, LAMP + 5)
    for y in range(90, H):
        for x in range(W):
            p[y][x] = SEA + min(5, (y - 90) // 9)
    for y in range(92, H, 5):                   # the sun on the water
        w = 13 - (y - 90) // 6
        for x in range(180 - w, 180 + w):
            p[y][x] = LAMP + 2
    hills(p, 98, 16, 6, SEA + 0)
    for y in range(98, H):
        for x in range(W):
            if p[y][x] == SEA:
                p[y][x] = SEA + min(5, (y - 90) // 9)
    return p


def country():
    p = sky(NIGHT, 1, 7, 110)
    hills(p, 92, 18, 7, FIELD + 1, FIELD + 2)
    hills(p, 112, 14, 8, FIELD + 2, FIELD + 3)
    hills(p, 130, 9, 9, FIELD + 3, FIELD + 4)
    return p


def cave():
    p = [[EARTH + 1] * W for _ in range(H)]
    for x in range(W):
        top = int(34 + wave(x, 10, 20) + (x * 13 % 9))
        low = int(112 - wave(x, 11, 16) - (x * 17 % 7))
        for y in range(H):
            if y < top - 10 or y > low + 10:
                p[y][x] = EARTH + 3
            elif y < top or y > low:
                p[y][x] = EARTH + 2
    return p


def wood():
    p = sky(NIGHT, 0, 5)
    stars(p, 12, 18, 40)
    r = random.Random(13)
    for shade, n, w in ((FIELD + 1, 13, 5), (FIELD + 2, 8, 8)):
        for k in range(n):
            cx = int((k + r.random() * 0.7) * W / n)
            for y in range(H):
                for x in range(cx, cx + w):
                    p[y][x % W] = shade if x > cx + 1 else shade + 1
            for j in range(4):
                yy, rad = r.randrange(6, 44), r.randrange(12, 22)
                for y in range(max(0, yy - rad), yy + rad // 2):
                    for x in range(cx - rad, cx + rad):
                        if (x - cx) ** 2 + (y - yy) ** 2 * 2 < rad * rad:
                            p[y][x % W] = shade
    hills(p, 134, 6, 14, FIELD + 2, FIELD + 3)
    return p


def works():
    """A hall with girders and tall windows."""
    p = [[STONE + 2] * W for _ in range(H)]
    for y in range(H):
        for x in range(W):
            if x % 64 < 6:
                p[y][x] = STONE + (4 if x % 64 < 2 else 3)
            elif y < 8:
                p[y][x] = STONE + 3
            elif 18 <= x % 64 < 54 and 22 <= y < 104:
                pane = (x % 64 - 18) % 12 < 2 or (y - 22) % 20 < 2
                p[y][x] = STONE + 3 if pane else NIGHT + 1 + (y - 22) // 20
            elif y > 122:
                p[y][x] = STONE + (3 if y < 125 else 1)
    return p


def temple():
    p = sky(DUSK, 0, 7, 118)
    peaks(p, 128, 15, DUSK + 0, DUSK + 1, n=4, high=60)
    hills(p, 118, 10, 16, EARTH + 3, EARTH + 4)
    for cx in (52, 186):
        for x in range(cx - 28, cx + 29):
            for y in range(76, 112):
                d = (x - cx + 28) % 14
                if y < 82 or y > 107 or d < 5:
                    p[y][x] = STONE + (4 if d == 0 or y in (76, 108) else 3)
        for y in range(64, 76):
            for x in range(cx - (y - 62) * 2 - 2, cx + (y - 62) * 2 + 3):
                p[y][x] = STONE + 3
    hills(p, 116, 6, 17, EARTH + 2, EARTH + 3)
    return p


def flight():
    p = sky(NIGHT, 2, 7, 120)
    r = random.Random(18)
    for _ in range(9):
        cx, cy = r.randrange(W), r.randrange(12, 84)
        for k in range(4):
            x0, rad = cx + k * 9, r.randrange(6, 11)
            for y in range(cy - rad, cy + 3):
                for x in range(x0 - rad, x0 + rad):
                    if (x - x0) ** 2 + (y - cy) ** 2 < rad * rad:
                        p[y][x % W] = SNOW + (2 if y > cy - rad // 2 else 3)
    return p


ALL = [city, alps, coast, country, cave, wood, works, temple, flight]


def main():
    pack, table = b'', []
    for f in ALL:
        p = f()
        table.append(2 * len(ALL) + len(pack))
        for row in p:
            assert all(128 <= v < 192 for v in row)
            at = 0
            while at < W:
                n = 1
                while at + n < W and row[at + n] == row[at]:
                    n += 1
                pack += bytes((n & 255, row[at]))
                at += n
        print(f.__name__, len(pack) - (table[-1] - 2 * len(ALL)), 'bytes')
        if len(sys.argv) > 1:                   # a folder to look at them
            from PIL import Image
            from palette import WORLD_PAL
            im = Image.new('P', (W, H))
            im.putpalette(WORLD_PAL)
            im.putdata([v for r in p for v in r])
            im.save(os.path.join(sys.argv[1], 'back-%s.png' % f.__name__))
    data = b''.join(struct.pack('<H', t) for t in table) + pack
    assert len(data) <= 3 * 16384
    os.makedirs(os.path.join(ROOT, 'data'), exist_ok=True)
    for i in range(3):
        open(os.path.join(ROOT, 'data', 'back%d.bin' % i), 'wb').write(data[i * 16384:i * 16384 + 16384])
    print(len(data), 'bytes')


main()
