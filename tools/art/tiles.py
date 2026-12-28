"""Paints the tiles of the rooms, the crusher and the island.

A tile has no colours of its own: the room gives it an ink and a paper. So its picture has
shades. 0 to 7 is a step of the ink's ramp and 8 to 14 one of the paper's. 15 is air: the
paper where it has a colour, and the backdrop where it is black. src/view/ does this.
"""
from common import bits, chequered, lit, neighbours, save
from palette import SHADES, WORLD_PAL

AIR = 15
SOLID = range(0x64, 0xB4)


def air(b, tile):
    """The unset pixels that are no part of the thing."""
    out = [[0] * 8 for _ in range(8)]
    if tile in SOLID:
        # where 3 x 3 pixels are empty, and what touches that
        for y in range(6):
            for x in range(6):
                if not any(b[y + j][x + i] for j in range(3) for i in range(3)):
                    for j in range(3):
                        for i in range(3):
                            out[y + j][x + i] = 1
        for y in range(8):
            for x in range(8):
                if not b[y][x] and not out[y][x] and sum(
                        0 <= x + i < 8 and 0 <= y + j < 8 and out[y + j][x + i] == 1 for i, j in ((0, 1), (0, -1), (1, 0), (-1, 0))) >= 1:
                    out[y][x] = 2
        return out
    for y in range(8):
        for x in range(8):
            if b[y][x]:
                continue
            # a gap of one or two pixels between two parts is a dark line of the thing
            row, col = b[y], [b[k][x] for k in range(8)]
            narrow = 0
            for line, at in ((row, x), (col, y)):
                lo = hi = at
                while lo >= 0 and not line[lo]:
                    lo -= 1
                while hi < 8 and not line[hi]:
                    hi += 1
                narrow |= lo >= 0 and hi < 8 and hi - lo <= 3
            out[y][x] = 0 if narrow else 1
    return out


def tile(b, n):
    a = air(b, n)
    out = []
    for y in range(8):
        row = []
        for x in range(8):
            if a[y][x]:
                row.append(AIR)
            elif chequered(b, x, y):
                row.append(4 if b[y][x] else 3)
            elif b[y][x]:
                row.append(lit(b, x, y))
            else:
                up, left, _, _ = neighbours(b, x, y)
                row.append(8 + (1 if up or left else 4))
        out.append(row)
    return out


def tiles():
    for part in range(2):
        rows = []
        for i in range(128):
            n = part * 128 + i
            b = bits(0xF400 + 8 * n, 1, 8)
            rows += tile(b, n)
        save('tiles/t%d' % part, rows, SHADES)


def steel(x, wide):
    """A round thing of steel, `wide` pixels, from the grey ramps of the world."""
    t = x / wide
    s = 7 - abs(int((t - 0.3) * 9))
    return 120 + max(1, min(7, s))


def crusher():
    rows = []
    for i in range(3):
        for y in range(8):
            rows.append([(steel(i * 8 + x - 4, 16) if 4 <= i * 8 + x < 20 else 227) for x in range(8)])
    save('parts/rod', rows, WORLD_PAL)
    rows = []
    for half in range(2):
        for i in range(3):
            whole = [bits(0x83CD + 8 * (half * 3 + k), 1, 8) for k in range(3)]
            for y in range(8):
                row = []
                full = any(whole[k][y][x] for k in range(3) for x in range(8))
                last = max(r for r in range(8) if any(whole[k][r][x] for k in range(3) for x in range(8)))
                for x in range(8):
                    px = i * 8 + x
                    if full:
                        s = 7 - abs(int((px / 24 - 0.25) * 8))
                        s = max(1, min(7, s - (3 if y == last else 0)))
                        row.append((48 if (px + y) // 3 % 2 and y >= last - 2 else 120) + s)
                    elif y < last and 4 <= px < 20:
                        row.append(steel(px - 4, 16))
                    else:
                        row.append(227)
                rows.append(row)
    save('parts/head', rows, WORLD_PAL)


def island():
    """20 and 20 and 18 cells of the panel, from 57 characters: sea, beach, hills, palms."""
    from common import orig
    m = orig.mem
    cells, pic = {}, [[0] * 160 for _ in range(24)]
    rowsets = [(0xB3A2, 20, 0), (0xB3B6, 20, 0), (0xB3CA, 18, 8)]
    for r, (at, n, dx) in enumerate(rowsets):
        for i in range(n):
            c = m[at + i]
            cells.setdefault(c, (r, i * 8 + dx))
            for y, line in enumerate(bits(0xB416 + 8 * c, 1, 8)):
                pic[r * 8 + y][dx + i * 8:dx + i * 8 + 8] = line
    out = []
    for c in range(57):
        r, x0 = cells[c]
        for y in range(8):
            row = []
            for x in range(x0, x0 + 8):
                yy = r * 8 + y
                b = pic[yy][x]
                half = chequered(pic, x, yy)
                sky = yy < 6 or (yy < 9 and (x < 16 or x > 134))
                hills = not sky and yy < 14
                if half:
                    v = 96 + 4 if hills else 8 * 13 + (4 if b else 3)
                elif b:
                    if hills and 14 < x < 134:
                        v = 96 + lit(pic, x, yy, 5)         # green land
                    elif yy >= 14 and 14 < x < 140 and yy < 17:
                        v = 112 + 6                         # sand
                    elif sky:
                        v = 96 + lit(pic, x, yy, 5) if 24 < x < 134 else 112 + 5
                    else:
                        v = 104 + 5                         # sea
                else:
                    v = 240 if sky or yy > 19 and (x < 24 or x > 136) else (12 * 8 + 1 if hills else 9 * 8 + 3)
                row.append(v)
            out.append(row)
    save('parts/island', out, WORLD_PAL)


tiles()
crusher()
island()
