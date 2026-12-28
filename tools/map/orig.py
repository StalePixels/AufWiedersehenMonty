"""The memory of the original as the running game has it, from the tape file.

mem      64K, with the parts of the tape at their addresses
where(a) the offset in the file of the byte at address a, or None
bank4, bank6  the two blocks that only a 128K machine loads, at 0xC000
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
NAME = 'AUFMONTY.TAP'
data = open(os.path.join(ROOT, 'original', NAME), 'rb').read()

# address, offset in the file, length
PARTS = [
    (0x5B00, 8239, 9472),
    (0x8000, 49465, 1024),
    (0x8400, 17717, 31744),
]
SCREEN = (1323, 6912)
BANK4 = (50493, 8000)
BANK6 = (58497, 12000)

mem = bytearray(65536)
_place = [None] * 65536
for _a, _o, _n in PARTS:
    mem[_a:_a + _n] = data[_o:_o + _n]
    for _i in range(_n):
        _place[_a + _i] = _o + _i
bank4 = data[BANK4[0]:BANK4[0] + BANK4[1]]
bank6 = data[BANK6[0]:BANK6[0] + BANK6[1]]


def where(a):
    return _place[a]
