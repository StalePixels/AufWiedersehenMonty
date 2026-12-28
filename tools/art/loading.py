"""Paints the loading screen: the original's shapes, with light along its black lines."""
from common import chequered, orig, palette, save
from palette import SPECTRUM

o, n = orig.SCREEN
data = orig.data[o:o + n]
W, H = 256, 192
ink = [[data[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] >> (7 - (x & 7)) & 1 for x in range(W)] for y in range(H)]
colour = []
for y in range(H):
    row = []
    for x in range(W):
        a = data[6144 + (y >> 3) * 32 + (x >> 3)]
        c = a & 7 if ink[y][x] else a >> 3 & 7
        row.append(c | (a >> 3 & 8 if c else 0))
    colour.append(row)

ENTRIES = {c * 8 + s: v for c, r in enumerate(SPECTRUM) for s, v in enumerate(r)}
ENTRIES[128] = (0, 0, 0)


def shade(x, y):
    c = colour[y][x]
    if not c:
        return 128
    at = lambda i, j: colour[y + j][x + i] if 0 <= x + i < W and 0 <= y + j < H else c
    if chequered([[int(at(i, j) == c) for i in (-1, 0, 1)] for j in (-1, 0, 1)], 1, 1):
        return c * 8 + 3
    s = 5
    if at(0, -1) != c:
        s += 2
    elif at(-1, 0) != c:
        s += 1
    elif at(0, -2) != c:
        s += 1
    if at(0, 1) != c:
        s -= 2
    elif at(1, 0) != c:
        s -= 1
    elif at(0, 2) != c:
        s -= 1
    return c * 8 + max(1, min(7, s))


save('loading/screen', [[shade(x, y) for x in range(W)] for y in range(H)], palette(ENTRIES))
