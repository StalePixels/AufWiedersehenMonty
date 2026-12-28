"""The tune of the title: what goes to the AY of the Next in each tick, against
src/sound/tune.c on this computer. test/sound/tunes.py compares that with the original.

    python test/next/sound.py [TICKS]
"""
import ctypes as C
import os
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, '..', 'sound')]
sys.dont_write_bytecode = True
import machine                                                      # noqa: E402
import tunes                                                        # noqa: E402

ticks = int((sys.argv + [400])[1])
lib = tunes.build()
data = C.create_string_buffer(bytes(tunes.orig.bank6))
C.c_void_p.in_dll(lib, 'tune_data').value = C.addressof(data)
log, n = (C.c_uint8 * 4096).in_dll(lib, 'log_'), C.c_int.in_dll(lib, 'log_n')
lib.tune_start(0)
with tempfile.TemporaryDirectory() as d:
    said = machine.run('sound.lua', 20 + ticks // 20, LOG=os.path.join(d, 'log'), TICKS=ticks)
    lines = open(os.path.join(d, 'log')).read().splitlines()
for i, line in enumerate(lines):
    n.value = 0
    lib.tune_tick()
    ours = ' '.join('%d=%d' % (log[k], log[k + 1]) for k in range(0, n.value, 2))
    if ours != line:
        sys.exit('tick %d: computer %s\n  Next %s' % (i, ours, line))
print('%d ticks equal' % len(lines))
sys.exit(len(lines) < ticks)
