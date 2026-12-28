"""Writes map.json: every part of the tape, from what docs/map.md says and from the
original's own tables. Run it after a change here."""
import json
import os

import orig

m, w = orig.mem, lambda a: orig.mem[a] | orig.mem[a + 1] << 8
ITEMS = []


def add(name, kind, at, n, **more):
    """An item at an address of the running game. It can be in two parts of the tape."""
    pieces = []
    for k in range(n):
        o = orig.where(at + k)
        if pieces and sum(pieces[-1]) == o:
            pieces[-1][1] += 1
        else:
            pieces.append([o, 1])
    put(name, kind, pieces, address='0x%04X' % at, **more)


def put(name, kind, pieces, **more):
    ITEMS.append({'id': name, 'kind': kind, 'pieces': [{'file': 1, 'offset': o, 'length': n} for o, n in pieces], **more})


def text(a):
    n = 1
    while not m[a] & 0x80:
        a, n = a + 1, n + 1
    return n


# --- the tape ---
o = 0
for n in range(10):
    size = orig.data[o] | orig.data[o + 1] << 8
    put('tape/start%d' % n, 'frame', [[o, 3]])
    put('tape/end%d' % n, 'frame', [[o + 1 + size, 1]])
    if size == 19:
        put('tape/header%d' % n, 'header', [[o + 3, 17]])
    o += 2 + size
put('tape/extra', 'unused', [[17711, 2]], note='the last two bytes of a block, which the loader leaves')
put('loader/basic', 'basic', [[24, 543]])
put('loader/code', 'code', [[592, 727]], address='0x8000', used_by='the BASIC loader')
put('loading/screen', 'screen', [list(orig.SCREEN)], address='0x4000')

# --- 0x5B00 to 0xFFFF ---
add('system/paging', 'code', 0x5B00, 0x60, note='left from the 128K ROM, not used')
add('system/unused1', 'unused', 0x5B60, 0x4A0, note='the lists of cells are here when the game runs')
for n in range(256):
    add('cast/%02x' % n, 'bitmap', 0x6000 + 32 * n, 32, width_bytes=2, height=16, used_by='the drawing of things and items')
add('main/start', 'code', 0x8000, 5)
add('main/cells', 'bitmap', 0x8005, 0x3F8, width_bytes=1, height=127 * 8, used_by='pictures of cells 0 to 126. The game fills most of them')
add('main/flags', 'data', 0x83FD, 3, note='the choice of controls, a 128K machine, tune 0 goes on')
add('main/music', 'data', 0x8400, 1, note='1: a tune for each room')
add('main/noises', 'code', 0x8401, 0x5E)
add('title/variables1', 'data', 0x845F, 3)
add('title/code1', 'code', 0x8462, 0x134)
add('title/lines', 'data', 0x8596, 24, note='6 of 4 bytes: a text, a colour, the steps down')
add('title/code2', 'code', 0x85AE, 0x64)
add('title/variables2', 'data', 0x8612, 10)
for a in (0x861C, 0x862A, 0x8632, 0x863C, 0x8646, 0x8652):
    add('title/text_%04x' % a, 'text', a, text(a))
add('title/variables3', 'data', 0x8662, 3)
add('title/code3', 'code', 0x8665, 0x7F)
add('title/news', 'text0', 0x86E4, 0x87BB - 0x86E4)
add('main/print_tall', 'code', 0x87BB, 0xC1)
add('title/variables4', 'data', 0x887C, 2)
add('title/code4', 'code', 0x887E, 0x17)
for a in (0x8895, 0x889F):
    add('title/text_%04x' % a, 'text', a, text(a))
add('title/code5', 'code', 0x88A9, 0x16)
add('player/moves', 'code', 0x88BF, 0x2DC)
add('player/mode_table', 'pointers', 0x8B9B, 40, to='code')
add('player/modes', 'code', 0x8BC3, 0x42F)
add('player/variables1', 'data', 0x8FF2, 6)
add('player/spring_path', 'signed', 0x8FF8, 0x9023 - 0x8FF8, note='goes on in jump_path: 123 steps in all')
add('player/jump_path', 'signed', 0x9023, 0x50, note='the first 24 are the jump')
add('player/looks', 'code', 0x9073, 0x1A5)
add('player/variables2', 'data', 0x9218, 5)
add('player/jump_pictures', 'data', 0x921D, 24)
add('main/chance', 'code', 0x9235, 0x1D)
add('main/seed', 'data', 0x9252, 2)
add('player/looks2', 'code', 0x9254, 0x110)
add('player/drunk_pictures', 'data', 0x9364, 108)
add('player/looks3', 'code', 0x93D0, 12)
add('items/variables', 'data', 0x93DC, 17)
add('items/code1', 'code', 0x93ED, 0x148)
add('items/acts', 'pointers', 0x9535, 64, to='code')
add('items/code2', 'code', 0x9575, 0x1F7)
add('items/variables2', 'data', 0x976C, 16)
add('flight/ways', 'data', 0x977C, 80)
add('flight/code1', 'code', 0x97CC, 0x28F)
add('flight/variables', 'data', 0x9A5B, 6)
add('flight/path_table', 'pointers', 0x9A61, 8, to='flight/path')
for n in range(4):
    a = w(0x9A61 + 2 * n)
    end = a + 2
    while m[end]:
        end += 3
    add('flight/path%d' % n, 'path', a, end + 1 - a)
add('flight/planes', 'data', 0x9B3B, 4)
add('places/code', 'code', 0x9B3F, 0x64)
add('flight/code2', 'code', 0x9BA3, 0x65)
add('flight/hits', 'data', 0x9C08, 3)
add('items/places', 'data', 0x9C0B, 236 * 3, note='room, then bits 15 to 5 the cell and bits 4 to 0 the item')
add('items/colours', 'data', 0x9ECF, 128, note='4 attributes for each item')
add('main/loop', 'code', 0x9F4F, 0x190)
add('main/over', 'text', 0xA0DF, 9)
add('main/land', 'code', 0xA0E8, 0x7F)
add('main/draw', 'code', 0xA167, 0xE8)
add('main/variables1', 'data', 0xA24F, 2)
add('main/draw2', 'code', 0xA251, 0x114)
add('main/draw_mix', 'code', 0xA365, 0x57, note='two routines that shift a row, one for each half of a cell')
add('main/draw3', 'code', 0xA3BC, 0x72)
add('main/things', 'data', 0xA42E, 65, note='five things of 13 bytes')
add('flight/things', 'data', 0xA46F, 65)
add('things/touch', 'code', 0xA4B0, 0xFA)
add('things/variables1', 'data', 0xA5AA, 1)
add('room/moving', 'code', 0xA5AB, 0x8B)
add('room/code', 'code', 0xA636, 0x1EF)
add('room/tiles_now', 'data', 0xA825, 30)
add('room/map', 'data', 0xA843, 256, note='16 rooms in a row')
add('room/code2', 'code', 0xA943, 0xA7)
add('things/variables2', 'data', 0xA9EA, 4)
add('things/code1', 'code', 0xA9EE, 0x4C)
add('things/kinds', 'pointers', 0xAA3A, 34, to='code')
add('things/code2', 'code', 0xAA5C, 0x71)
add('things/hop_path', 'signed', 0xAACD, 16)
add('things/code3', 'code', 0xAADD, 0x10C)
add('things/leap_path', 'signed', 0xABE9, 16)
add('things/code4', 'code', 0xABF9, 0x65)
add('things/scripts', 'pointers', 0xAC5E, 32, to='things/script')
last = 0xACC1
rows = sorted({w(0xAC5E + 2 * i) for i in range(16)})
for a, b in zip(rows, rows[1:] + [last]):
    add('things/script_%04x' % a, 'data', a, b - a)
add('things/code5', 'code', 0xACC1, 0x15)
add('keys/variable', 'data', 0xACD6, 1)
add('keys/code', 'code', 0xACD7, 0xC3)
add('things/rows', 'data', 0xAD9A, 1280, note='16 bytes for each room: 4 things of 4 bytes')
add('panel/code', 'code', 0xB29A, 0x108)
add('panel/island_rows', 'data', 0xB3A2, 58)
add('panel/island_colours', 'data', 0xB3DC, 58)
add('panel/island', 'bitmap', 0xB416, 456, width_bytes=1, height=456)
add('panel/places', 'pointers', 0xB5DE, 320, to='panel/text')
for a in (0xB71E, 0xB724, 0xB72A):
    add('panel/text_%04x' % a, 'text', a, text(a))
names = sorted({w(0xB5DE + 2 * i) for i in range(160)} | {0xB72F})
a = 0xB72F
while a < 0xB940:
    n = text(a)
    add('panel/text_%04x' % a, 'text', a, n)
    a += n
add('panel/dot', 'bitmap', 0xB940, 8, width_bytes=1, height=8)
add('crusher/code', 'code', 0xB948, 0xEF)
add('crusher/places', 'data', 0xBA37, 44)
add('crusher/code2', 'code', 0xBA63, 0x41)
add('crusher/variables', 'data', 0xBAA4, 7)
add('panel/scores', 'code', 0xBAAB, 0xCD)
add('panel/high', 'data', 0xBB78, 10)
add('panel/lives', 'code', 0xBB82, 0x77)
add('system/unused2', 'unused', 0xBBF9, 7)
a = 0xBC00
for n in range(80):
    end = a
    while m[end]:
        end += 1
    add('rooms/%02d' % n, 'room', a, end + 1 - a)
    a = end + 1
add('system/unused3', 'unused', a, 0xF366 - a, note='variables of the game from 0xF22D to 0xF27B')
cells, a = 0, 0xF366 + 30
while cells < 576:
    cells += m[a] & 15
    a += 1
add('rooms/title', 'room', 0xF366, a - 0xF366, end='none')
add('system/unused4', 'unused', a, 0xF400 - a)
for n in range(0xE6):
    add('tiles/%02x' % n, 'bitmap', 0xF400 + 8 * n, 8, width_bytes=1, height=8, used_by='the 15 tiles of a room')
add('system/unused5', 'unused', 0xF400 + 8 * 0xE6, 0xFC00 - 0xF400 - 8 * 0xE6)
add('things/colours', 'data', 0xFC00, 320, note='4 attributes for each room')
add('beeper/code', 'code', 0xFD40, 0x5E, note='the tune of a 48K machine, through the ROM')
add('beeper/tune', 'data', 0xFD9E, 9 + 3 * 28 + 1, note='length, then the pitch')
add('system/unused6', 'unused', 0xFDFC, 0x10000 - 0xFDFC, note='two tables of the drawing are made here')

# --- the blocks that only a 128K machine loads, at 0xC000 ---


def bank(name, kind, start, at, n, **more):
    put(name, kind, [[start + at - 0xC000, n]], address='0x%04X' % at, **more)


A, B = orig.BANK4[0], orig.BANK6[0]
bank('voices/code1', 'code', A, 0xC000, 0xBB)
bank('voices/v0', 'samples', A, 0xC0BB, 0xE00, wait=6)
bank('voices/v1', 'samples', A, 0xCEBB, 0xCE8, wait=13)
bank('voices/unused', 'unused', A, 0xDBA3, 0xC000 + 8000 - 0xDBA3)
bank('voices/code2', 'code', B, 0xC000, 0xCE)
bank('voices/v2', 'samples', B, 0xC0CE, 0x800, wait=6)
bank('voices/v3', 'samples', B, 0xC8CE, 0x7C0, wait=6)
bank('tunes/code1', 'code', B, 0xD08E, 0x1F)
bank('tunes/table', 'data', B, 0xD0AD, 26, note='addresses of 13 tunes')
bank('tunes/code2', 'code', B, 0xD0C7, 0x614)
bank('tunes/variables', 'data', B, 0xD6DB, 4)
bank('tunes/notes', 'data', B, 0xD6DF, 24, note='12 periods')
bank('tunes/commands', 'data', B, 0xD6F7, 56, note='addresses of routines')
bank('tunes/speeds', 'data', B, 0xD72F, 32)
bank('tunes/voices', 'data', B, 0xD74F, 126)
bank('tunes/code3', 'code', B, 0xD7CD, 32)
bank('tunes/rooms', 'data', B, 0xD7ED, 80, note='the tune of each room, 0 for none')
b = orig.bank6
starts = sorted(b[0xD0AD - 0xC000 + 2 * i] | b[0xD0AE - 0xC000 + 2 * i] << 8 for i in range(13))
for a, end in zip(starts, starts[1:] + [0xEBCD]):
    n = [b[0xD0AD - 0xC000 + 2 * i] | b[0xD0AE - 0xC000 + 2 * i] << 8 for i in range(13)].index(a)
    bank('tunes/t%02d' % n, 'tune', B, a, end - a)
bank('tunes/last', 'data', B, 0xEBCD, 1)
bank('tunes/code4', 'code', B, 0xEBCE, 5)
bank('tunes/unused', 'unused', B, 0xEBD3, 0xC000 + 12000 - 0xEBD3)

if __name__ == '__main__':
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'map.json')
    with open(path, 'w') as f:
        f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in ITEMS) + '\n]\n')
    print(len(ITEMS), 'items')
