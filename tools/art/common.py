"""What the paint programs share: the original's pixels, the ramps, light, and PNGs.

A picture here is a list of rows of palette indexes. The light comes from the upper left.
"""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
sys.dont_write_bytecode = True
import orig                                                         # noqa: E402
from PIL import Image                                               # noqa: E402

CLEAR = 227


def bits(address, width_bytes, height):
    """The original's pixels, 1 where its bit is set."""
    m = orig.mem
    return [[m[address + y * width_bytes + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(width_bytes * 8)] for y in range(height)]


def ramp(*stops, n=8):
    """n colours of 3 bits each from dark to light, through the stops (r, g, b), 0 to 7."""
    out = []
    for i in range(n):
        t = i * (len(stops) - 1) / (n - 1)
        k = min(int(t), len(stops) - 2)
        f = t - k
        out.append(tuple(int(a + (b - a) * f + 0.5) for a, b in zip(stops[k], stops[k + 1])))
    return out


def rgb(c):
    """8 bits for each of the 3 of a Next colour."""
    return tuple(v * 255 // 7 for v in c)


def palette(entries):
    """A PNG palette from {index: (r, g, b)}. Index 227 is the transparent magenta."""
    p = [0] * 768
    for i, c in entries.items():
        assert i != CLEAR and not (c[0] == 7 and c[1] == 0 and c[2] >= 6), (i, c)
        p[3 * i:3 * i + 3] = rgb(c)
    p[3 * CLEAR:3 * CLEAR + 3] = (255, 0, 255)
    return p


def save(name, rows, pal):
    path = os.path.join(ROOT, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.new('P', (len(rows[0]), len(rows)))
    im.putpalette(pal)
    im.putdata([v for r in rows for v in r])
    im.save(path)


def neighbours(b, x, y):
    """Up, left, down, right. Beyond the edge it goes on as it is."""
    h, w = len(b), len(b[0])
    v = b[y][x]
    return (b[y - 1][x] if y else v, b[y][x - 1] if x else v,
            b[y + 1][x] if y < h - 1 else v, b[y][x + 1] if x < w - 1 else v)


def chequered(b, x, y):
    """The pixel is in an area of single pixels in turn, which stands for a half tone."""
    v, h, w = b[y][x], len(b), len(b[0])
    near = [b[y + dy][x + dx] for dx, dy in ((0, -1), (-1, 0), (0, 1), (1, 0)) if 0 <= x + dx < w and 0 <= y + dy < h]
    far = [b[y + dy][x + dx] for dx, dy in ((-1, -1), (1, -1), (-1, 1), (1, 1)) if 0 <= x + dx < w and 0 <= y + dy < h]
    return sum(n != v for n in near) >= len(near) - (len(near) > 3) and sum(f == v for f in far) >= len(far) - (len(far) > 2)


def lit(b, x, y, base=4):
    """The step of a ramp for a set pixel: light at upper left edges, dark at lower right ones."""
    up, left, down, right = neighbours(b, x, y)
    s = base
    if not up:
        s += 2
    elif not left:
        s += 1
    if not down:
        s -= 2
    elif not right:
        s -= 1
    return max(1, min(7, s))
