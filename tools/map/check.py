"""Decodes every item of map.json and writes what it holds to build/map/items/.

It stops at an item outside the tape, two items with the same byte, a pointer to nothing, or
a stream that does not end with its item. Then it lists the bytes that are in no item.
"""
import json
import os
import re
import sys
import wave

sys.dont_write_bytecode = True
import orig                                                         # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(orig.ROOT, 'build', 'map', 'items')
items = json.load(open(os.path.join(HERE, 'map.json')))
at_address = {}
owner = [None] * len(orig.data)
texts = []


def fail(i, why):
    sys.exit('%s: %s' % (i['id'], why))


def picture(i, d):
    from PIL import Image
    if i['kind'] == 'screen':
        rows = [d[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2:][:32] for y in range(192)]
        im = Image.frombytes('1', (256, 192), b''.join(rows))
    else:
        if len(d) != i['width_bytes'] * i['height']:
            fail(i, 'has another size than its picture')
        im = Image.frombytes('1', (8 * i['width_bytes'], i['height']), bytes(d))
    im.save(os.path.join(OUT, i['id'].replace('/', '-') + '.png'))


def room(i, d):
    n, p = 0, 30
    while n < 576:
        if not d[p] & 15:
            fail(i, 'has a run of no cells')
        n += d[p] & 15
        p += 1
    if n != 576 or p + (i.get('end') != 'none') != len(d):
        fail(i, 'does not end with its last cell')


def tune(i, d):
    """Three rows of events of 2 bytes, one after the other."""
    two, three = d[0] | d[1] << 8, d[2] | d[3] << 8
    if not 0 < two < three < len(d) or two & 1 or (three - two) & 1:
        fail(i, 'has rows in the wrong places')


for i in items:
    d = b''
    for p in i['pieces']:
        o, n = p['offset'], p['length']
        if o < 0 or n < 1 or o + n > len(orig.data):
            fail(i, 'is outside the tape')
        for k in range(o, o + n):
            if owner[k]:
                fail(i, 'has a byte of ' + owner[k])
            owner[k] = i['id']
        d += orig.data[o:o + n]
    i['bytes'] = d
    if 'address' in i and i['id'].split('/')[0] not in ('voices', 'tunes', 'loader', 'loading'):
        at_address[int(i['address'], 16)] = i

os.makedirs(OUT, exist_ok=True)
for i in items:
    d, k = i['bytes'], i['kind']
    if k in ('bitmap', 'screen'):
        picture(i, d)
    elif k == 'text':
        if not d[-1] & 0x80 or any(c & 0x80 for c in d[:-1]):
            fail(i, 'is not one text')
        texts.append('%s %s' % (i['id'], bytes(c & 0x7F for c in d).decode('latin-1')))
    elif k == 'text0':
        if d[-1] or 0 in d[:-1]:
            fail(i, 'is not one text')
        texts.append('%s %s' % (i['id'], d[:-1].decode('latin-1')))
    elif k == 'room':
        room(i, d)
    elif k == 'tune':
        tune(i, d)
    elif k == 'path':
        if (len(d) - 3) % 3 or d[-1]:
            fail(i, 'is not a path')
    elif k == 'samples':
        with wave.open(os.path.join(OUT, i['id'].replace('/', '-') + '.wav'), 'wb') as w:
            w.setparams((1, 1, 3500000 // (189 + 14 * i['wait']), 0, 'NONE', ''))
            w.writeframes(bytes(v * 17 for c in d for v in (c >> 4, c & 15)))
    elif k == 'pointers':
        code = [(a, a + len(j['bytes'])) for a, j in at_address.items() if j['kind'] == 'code']
        for n in range(0, len(d), 2):
            a = d[n] | d[n + 1] << 8
            if i['to'] == 'code':
                good = any(lo <= a < hi for lo, hi in code)
            elif i['to'] == 'panel/text':           # one name is the end of another
                good = any(lo <= a < lo + len(j['bytes']) for lo, j in at_address.items() if re.match(i['to'], j['id']))
            else:
                good = a in at_address and re.match(i['to'], at_address[a]['id'])
            if not good:
                fail(i, 'points to %04x, which is no %s' % (a, i['to']))
open(os.path.join(OUT, 'texts.txt'), 'w').write('\n'.join(texts) + '\n')

free = [n for n, who in enumerate(owner) if not who]
ranges = []
for n in free:
    if ranges and ranges[-1][1] == n:
        ranges[-1][1] += 1
    else:
        ranges.append([n, n + 1])
print('%d items, %d bytes of the tape in no item' % (len(items), len(free)))
for a, b in ranges:
    print('  %d to %d' % (a, b - 1))
