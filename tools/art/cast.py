"""Paints everybody and every item: 256 pictures of 16 x 16.

LOOKS has a row for the pictures from `first` to `last`: the material of the whole, the
material of the dark parts inside, and boxes with other materials. A box is
(x0, y0, x1, y1, material), with the ends in it. A later box is over an earlier one.
"""
from common import CLEAR, bits, chequered, lit, save
from palette import AT, CAST_PAL

ALL = (0, 0, 15, 15)

# Monty: snout and face, goggles, a shirt in front and a jacket behind, boots.
def monty(flip=0, y=0, left=1):
    face, shirt, coat, boot = 'fur', 'white', 'purple', 'brown'
    a = [(0, 0 + y, 15, 5 + y, face), (0, 6 + y, 15, 12 + y, coat), (0, 13 + y, 15, 15, boot)]
    front = (0, 6 + y, 6, 12 + y, shirt) if left else (9, 6 + y, 15, 12 + y, shirt)
    nose = (0, 3 + y, 2, 5 + y, 'pink') if left else (13, 3 + y, 15, 5 + y, 'pink')
    a += [front, nose]
    if flip:
        a = [(x0, 15 - y1, x1, 15 - y0, m) for x0, y0, x1, y1, m in a]
    return a


BACK = [(0, 0, 15, 3, 'fur'), (0, 4, 15, 12, 'purple'), (0, 13, 15, 15, 'brown')]
FACE = [(0, 0, 15, 5, 'fur'), (0, 6, 15, 12, 'purple'), (5, 7, 10, 12, 'white'), (0, 13, 15, 15, 'brown')]

LOOKS = [
    (0x00, 0x02, 'fur', 'ink', monty()),
    (0x03, 0x05, 'purple', 'ink', BACK),
    (0x06, 0x09, 'fur', 'ink', monty()),
    (0x0A, 0x0A, 'fur', 'ink', FACE),
    (0x0B, 0x0B, 'purple', 'ink', [(0, 4, 15, 7, 'fur'), (0, 13, 15, 15, 'brown')]),
    (0x0C, 0x0C, 'purple', 'ink', [(5, 9, 10, 12, 'fur')]),
    (0x0D, 0x0D, 'fur', 'ink', monty()),
    (0x0E, 0x0F, 'fur', 'ink', FACE),
    (0x10, 0x10, 'fur', 'ink', monty(left=0)),
    (0x11, 0x12, 'purple', 'ink', [(0, 0, 15, 5, 'fur'), (0, 13, 15, 15, 'brown')]),
    (0x13, 0x15, 'fur', 'ink', monty(flip=1)),
    (0x16, 0x18, 'purple', 'red', [(0, 0, 15, 3, 'gold'), (0, 9, 15, 15, 'pink')]),
    (0x19, 0x1B, 'tan', 'ink', [(0, 0, 15, 8, 'brown'), (0, 9, 15, 15, 'tan'), (3, 10, 8, 12, 'skin')]),
    (0x1C, 0x1C, 'white', 'red', [(0, 0, 1, 15, 'red'), (7, 0, 8, 15, 'gold'), (14, 0, 15, 15, 'red')]),
    (0x1D, 0x1D, 'yellow', 'gold', [(0, 11, 15, 15, 'grey')]),
    (0x1E, 0x1E, 'cyan', 'navy', [(0, 11, 15, 15, 'grey')]),
    (0x1F, 0x20, 'red', 'ink', [(0, 0, 15, 3, 'gold'), (0, 7, 15, 9, 'orange'), (4, 10, 11, 15, 'white')]),
    (0x21, 0x23, 'green', 'ink', [(0, 4, 5, 11, 'orange'), (0, 12, 15, 15, 'teal'), (5, 2, 11, 5, 'white')]),
    (0x24, 0x25, 'cyan', 'red', [(5, 5, 10, 9, 'pink'), (0, 10, 15, 15, 'skin')]),
    (0x26, 0x27, 'tan', 'ink', [(0, 0, 15, 3, 'brown'), (0, 9, 15, 15, 'orange')]),
    (0x28, 0x2A, 'cyan', 'ink', [(5, 4, 10, 8, 'yellow'), (0, 10, 15, 15, 'orange')]),
    (0x2B, 0x2D, 'blue', 'red', [(0, 5, 7, 12, 'yellow'), (6, 2, 11, 5, 'white')]),
    (0x2E, 0x2E, 'gold', 'white', [(0, 7, 15, 9, 'brown'), (0, 9, 15, 13, 'tan')]),
    (0x2F, 0x2F, 'gold', 'white', [(0, 5, 15, 9, 'brown'), (0, 10, 15, 13, 'tan')]),
    (0x30, 0x30, 'gold', 'white', [(0, 5, 15, 7, 'green'), (0, 8, 15, 10, 'brown'), (0, 11, 15, 15, 'tan')]),
    (0x31, 0x33, 'red', 'ink', [(0, 0, 15, 6, 'yellow')]),
    (0x34, 0x36, 'white', 'ink', [(0, 0, 9, 4, 'brown'), (9, 0, 15, 5, 'blue'), (0, 13, 15, 15, 'brown')]),
    (0x37, 0x39, 'grey', 'ink', [(0, 0, 15, 2, 'pink')]),
    (0x3A, 0x3C, 'orange', 'ink', [(8, 5, 12, 10, 'white'), (0, 12, 15, 15, 'brown')]),
    (0x3D, 0x3F, 'white', 'ink', [(0, 0, 15, 5, 'red'), (0, 7, 15, 10, 'skin'), (0, 11, 15, 15, 'brown')]),
    (0x40, 0x42, 'navy', 'ink', [(0, 0, 15, 2, 'blue'), (0, 3, 15, 6, 'skin'), (4, 7, 10, 10, 'blue'), (0, 14, 15, 15, 'brown')]),
    (0x43, 0x46, 'grey', 'ink', [(0, 1, 5, 8, 'cyan'), (0, 11, 15, 15, 'red')]),
    (0x47, 0x47, 'cyan', 'navy', [(0, 11, 15, 15, 'red')]),
    (0x48, 0x4A, 'skin', 'blue', [(2, 2, 13, 8, 'white'), (0, 12, 15, 15, 'red')]),
    (0x4B, 0x4B, 'skin', 'ink', [(0, 12, 15, 15, 'red')]),
    (0x4C, 0x4E, 'purple', 'ink', [(0, 0, 6, 6, 'fur')]),
    (0x4F, 0x51, 'fur', 'ink', [(6, 6, 15, 15, 'purple')]),
    (0x52, 0x54, 'orange', 'ink', [(0, 9, 15, 15, 'gold'), (3, 4, 7, 7, 'white')]),
    (0x55, 0x57, 'white', 'ink', [(0, 0, 15, 1, 'brown'), (0, 2, 15, 5, 'skin'), (0, 9, 15, 11, 'navy'), (0, 12, 15, 14, 'skin'), (0, 15, 15, 15, 'ink')]),
    (0x58, 0x59, 'cyan', 'ink', [(0, 0, 15, 1, 'brown'), (4, 2, 11, 5, 'skin'), (0, 3, 3, 6, 'skin'), (0, 10, 15, 13, 'white'), (0, 14, 15, 15, 'ink')]),
    (0x5A, 0x5B, 'white', 'ink', [(0, 9, 15, 15, 'tan')]),
    (0x5C, 0x5E, 'white', 'ink', [(0, 6, 8, 12, 'orange'), (0, 12, 15, 15, 'orange')]),
    (0x5F, 0x67, 'red', 'ink', [(0, 0, 15, 4, 'gold'), (0, 5, 15, 6, 'skin'), (0, 11, 15, 15, 'brown')]),
    (0x68, 0x69, 'yellow', 'ink', []),
    (0x6A, 0x6A, 'red', 'ink', [(0, 0, 15, 11, 'yellow')]),
    (0x6B, 0x6C, 'orange', 'ink', [(0, 9, 15, 15, 'white'), (6, 11, 9, 15, 'red')]),
    (0x6D, 0x6E, 'pink', 'ink', [(6, 6, 9, 11, 'red')]),
    (0x6F, 0x76, 'lime', 'white', []),
    (0x77, 0x79, 'brown', 'ink', [(5, 5, 10, 15, 'tan')]),
    (0x7A, 0x7C, 'red', 'ink', [(0, 0, 3, 3, 'orange'), (12, 0, 15, 3, 'orange'), (6, 6, 9, 10, 'white')]),
    (0x7D, 0x7F, 'white', 'ink', [(8, 5, 15, 7, 'orange'), (0, 8, 15, 12, 'blue'), (0, 13, 15, 15, 'orange')]),
    (0x80, 0x87, 'red', 'navy', [(5, 5, 10, 10, 'fur'), (0, 0, 15, 3, 'grey')]),
    (0x88, 0x8A, 'green', 'ink', [(0, 0, 4, 4, 'white'), (11, 0, 15, 4, 'white'), (0, 10, 15, 12, 'lime')]),
    (0x8B, 0x8D, 'gold', 'red', []),
    (0x8E, 0x90, 'navy', 'ink', [(0, 0, 15, 5, 'grey'), (0, 6, 15, 9, 'skin'), (0, 14, 15, 15, 'brown')]),
    (0x91, 0x93, 'skin', 'ink', [(0, 0, 15, 4, 'white'), (0, 13, 15, 15, 'red')]),
    (0x94, 0x96, 'orange', 'ink', [(0, 0, 15, 2, 'gold'), (0, 10, 15, 15, 'white')]),
    (0x97, 0x99, 'green', 'ink', [(8, 1, 13, 5, 'white'), (0, 7, 8, 12, 'lime')]),
    (0x9A, 0x9C, 'brown', 'ink', [(5, 7, 10, 13, 'tan')]),
    (0x9D, 0x9F, 'red', 'ink', [(0, 0, 15, 4, 'white'), (9, 11, 15, 15, 'grey')]),
    (0xA0, 0xA2, 'red', 'ink', [(7, 0, 15, 4, 'fur'), (0, 0, 2, 15, 'grey'), (0, 11, 15, 15, 'grey')]),
    (0xA3, 0xA3, 'brown', 'ink', [(0, 0, 15, 2, 'white'), (0, 9, 15, 15, 'pink')]),
    (0xA4, 0xA6, 'green', 'ink', [(5, 0, 10, 3, 'yellow'), (0, 4, 15, 8, 'pink')]),
    (0xA7, 0xA7, 'red', 'ink', [(3, 1, 12, 5, 'cyan'), (0, 9, 15, 11, 'white'), (0, 12, 15, 13, 'grey'), (0, 14, 15, 15, 'ink')]),
    (0xA8, 0xAA, 'teal', 'ink', [(9, 1, 15, 6, 'grey')]),
    (0xAB, 0xAD, 'teal', 'ink', [(6, 0, 15, 3, 'navy'), (6, 4, 15, 6, 'skin'), (0, 2, 4, 15, 'grey')]),
    (0xAE, 0xAE, 'grey', 'ink', []),
    (0xAF, 0xAF, 'fur', 'ink', monty()),
    (0xB0, 0xB0, 'orange', 'ink', []),
    (0xB1, 0xB2, 'yellow', 'ink', []),
    (0xB3, 0xB3, 'fur', 'ink', monty()),
    (0xB4, 0xB4, 'cyan', 'ink', []),
    (0xB5, 0xB7, 'white', 'ink', [(0, 0, 4, 6, 'orange'), (0, 12, 15, 15, 'grey')]),
    (0xB8, 0xB9, 'pink', 'ink', [(4, 3, 11, 9, 'skin'), (0, 12, 15, 15, 'white')]),
    (0xBA, 0xBC, 'blue', 'ink', [(0, 0, 15, 3, 'white'), (5, 6, 11, 14, 'cyan')]),
    (0xBD, 0xBF, 'orange', 'brown', [(0, 0, 4, 15, 'lime'), (0, 12, 15, 15, 'lime')]),
    (0xC0, 0xC2, 'yellow', 'ink', [(8, 0, 15, 15, 'blue'), (4, 2, 7, 5, 'white')]),
    (0xC3, 0xC5, 'orange', 'ink', [(9, 0, 15, 15, 'red'), (0, 8, 6, 12, 'white')]),
    (0xC6, 0xC9, 'purple', 'ink', [(0, 0, 6, 6, 'fur'), (8, 12, 15, 15, 'brown')]),
    (0xC8, 0xC8, 'purple', 'ink', [(6, 0, 15, 4, 'fur')]),
    (0xCA, 0xCF, 'purple', 'ink', [(0, 4, 15, 8, 'fur')]),
    (0xD0, 0xD1, 'cyan', 'ink', [(0, 0, 15, 4, 'white'), (0, 9, 15, 15, 'navy'), (0, 10, 15, 10, 'grey')]),
    (0xD2, 0xD4, 'fur', 'ink', monty()),
    (0xD5, 0xD5, 'brown', 'ink', [(4, 5, 11, 15, 'gold')]),
    (0xD6, 0xD6, 'pink', 'ink', [(0, 0, 15, 5, 'fur')]),
    (0xD7, 0xD9, 'cyan', 'ink', []),
    (0xDA, 0xDA, 'yellow', 'ink', []),
    (0xDB, 0xDE, 'orange', 'red', [(5, 5, 10, 10, 'yellow')]),
    (0xE0, 0xE0, 'white', 'blue', [(0, 0, 15, 3, 'cyan')]),
    (0xE1, 0xE1, 'grey', 'ink', [(0, 7, 6, 15, 'brown')]),
    (0xE2, 0xE2, 'cyan', 'navy', [(0, 0, 15, 4, 'grey')]),
    (0xE3, 0xE3, 'gold', 'navy', [(4, 3, 11, 13, 'skin')]),
    (0xE4, 0xE4, 'green', 'ink', [(6, 9, 11, 13, 'white'), (0, 0, 15, 2, 'gold')]),
    (0xE5, 0xE5, 'orange', 'ink', [(0, 0, 15, 5, 'green')]),
    (0xE6, 0xE6, 'gold', 'ink', [(4, 5, 11, 11, 'white')]),
    (0xE7, 0xE7, 'white', 'ink', []),
    (0xE8, 0xE8, 'navy', 'ink', [(5, 5, 10, 10, 'red')]),
    (0xE9, 0xE9, 'gold', 'orange', [(4, 0, 15, 3, 'white')]),
    (0xEA, 0xEA, 'red', 'white', [(0, 0, 15, 5, 'yellow')]),
    (0xEB, 0xEB, 'cyan', 'navy', []),
    (0xEC, 0xEC, 'grey', 'ink', [(6, 6, 9, 9, 'red')]),
    (0xED, 0xED, 'red', 'ink', [(0, 0, 6, 5, 'pink'), (0, 0, 15, 1, 'white')]),
    (0xEE, 0xEE, 'gold', 'red', []),
    (0xEF, 0xEF, 'white', 'ink', [(4, 2, 11, 15, 'red')]),
    (0xF0, 0xF0, 'red', 'ink', [(5, 9, 10, 13, 'white'), (0, 0, 15, 3, 'gold')]),
    (0xF1, 0xF1, 'red', 'ink', [(0, 0, 15, 5, 'green')]),
    (0xF2, 0xF2, 'grey', 'ink', [(2, 3, 13, 7, 'cyan'), (0, 11, 15, 15, 'blue')]),
    (0xF3, 0xF3, 'green', 'ink', [(0, 0, 15, 6, 'red')]),
    (0xF4, 0xF4, 'gold', 'brown', [(3, 2, 8, 12, 'skin'), (10, 2, 13, 12, 'cyan')]),
    (0xF5, 0xF5, 'white', 'green', [(0, 10, 15, 15, 'brown')]),
    (0xF6, 0xF6, 'tan', 'ink', []),
    (0xF7, 0xF7, 'lime', 'white', []),
    (0xF8, 0xF8, 'white', 'ink', []),
    (0xF9, 0xF9, 'blue', 'ink', [(1, 6, 9, 15, 'gold')]),
    (0xFA, 0xFA, 'pink', 'ink', [(6, 6, 9, 11, 'red')]),
    (0xFB, 0xFB, 'orange', 'ink', [(0, 9, 15, 15, 'white')]),
    (0xFC, 0xFC, 'white', 'purple', [(0, 0, 15, 3, 'green')]),
    (0xFD, 0xFD, 'cyan', 'red', [(0, 0, 15, 3, 'skin')]),
    (0xFE, 0xFE, 'yellow', 'orange', []),
    (0xFF, 0xFF, 'tan', 'brown', []),
]


def outside(b):
    """The unset pixels that touch the edge of the picture, by a way through others."""
    out = [[0] * 16 for _ in range(16)]
    todo = [(x, y) for x in range(16) for y in range(16) if (x in (0, 15) or y in (0, 15)) and not b[y][x]]
    while todo:
        x, y = todo.pop()
        if out[y][x] or b[y][x]:
            continue
        out[y][x] = 1
        for i, j in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= i < 16 and 0 <= j < 16:
                todo.append((i, j))
    return out


def picture(n):
    b = bits(0x6000 + 32 * n, 2, 16)
    look = [k for k in LOOKS if k[0] <= n <= k[1]]
    if not look:
        assert not any(map(any, b)), hex(n)
        return [[CLEAR] * 16 for _ in range(16)]
    _, _, whole, inside, boxes = look[-1]
    out = outside(b)
    rows = []
    for y in range(16):
        row = []
        for x in range(16):
            m = whole
            for x0, y0, x1, y1, k in boxes:
                if x0 <= x <= x1 and y0 <= y <= y1:
                    m = k
            if b[y][x]:
                v = AT[m] + (4 if chequered(b, x, y) else lit(b, x, y, 5))
            elif out[y][x]:
                # the original keeps a pixel to the left and right of the thing black
                near = x and b[y][x - 1] or x < 15 and b[y][x + 1]
                v = 0 if near else CLEAR
            elif inside == 'ink':
                v = 1
            else:
                v = AT[inside] + (3 if inside != 'white' else 5)
            row.append(v)
        rows.append(row)
    return rows


for part in range(8):
    save('cast/p%d' % part, [r for i in range(32) for r in picture(part * 32 + i)], CAST_PAL)
