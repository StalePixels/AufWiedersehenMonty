"""Plays each tune to its end with the original's player and with src/sound/tune.c, and
compares what the two write to the AY in every tick.

    python test/sound/tunes.py [TICKS]
"""
import ctypes as C
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
sys.dont_write_bytecode = True
import orig                                                         # noqa: E402

HOST = b'''#include <stdint.h>
const uint8_t *tune_data; uint8_t log_[4096]; int log_n;
void ay(uint8_t r, uint8_t v) { log_[log_n++] = r; log_[log_n++] = v; }
'''


def build():
    out = os.path.join(TOP, 'build', 'test', 'tunes-%d.dylib' % os.getpid())
    os.makedirs(os.path.dirname(out), exist_ok=True)
    subprocess.run([os.environ.get('CC', 'clang'), '-DHOST', '-Wall', '-Wextra', '-Werror', '-O1', '-shared', '-fPIC', '-I' + os.path.join(TOP, 'src'),
                    '-o', out, os.path.join(TOP, 'src/sound/tune.c'), '-x', 'c', '-'], input=HOST, check=True)
    lib = C.CDLL(out)
    os.remove(out)
    return lib


def main():
    import z80
    ticks, bad = int((sys.argv + [6000])[1]), 0
    lib = build()
    data = C.create_string_buffer(bytes(orig.bank6))
    C.c_void_p.in_dll(lib, 'tune_data').value = C.addressof(data)
    log, n = (C.c_uint8 * 4096).in_dll(lib, 'log_'), C.c_int.in_dll(lib, 'log_n')
    on = C.c_uint8.in_dll(lib, 'tune_on')
    z = z80.Z80Machine()
    m = memoryview(z.memory)
    m[0xC000:0xC000 + len(orig.bank6)] = bytes(orig.bank6)
    wrote, reg = [], [0]

    def out(a, v):
        if a == 0xFFFD:
            reg[0] = v
        elif a == 0xBFFD:
            wrote.append((reg[0], v))
    z.set_output_callback(out)
    z.set_breakpoint(0x10)

    def call(a, v=0):
        z.sp, z.pc, z.a = 0x7FFE, a, v
        m[0x7FFE], m[0x7FFF] = 0x10, 0
        while z.pc != 0x10:
            z.ticks_to_stop = 1000000
            z.run()
    for t in range(13):
        call(0xC003, t)
        lib.tune_start(t)
        seen = []
        for i in range(ticks):
            wrote.clear()
            n.value = 0
            call(0xC006)
            lib.tune_tick()
            ours = [(log[k], log[k + 1]) for k in range(0, n.value, 2)]
            theirs = [(r, v & 0x7F if r == 7 else v) for r, v in wrote]
            if not on.value:
                # At the end the original means to write 0 to three volumes, and
                # writes 0xFD to two of them. The AY's envelope is not in use then.
                shaped = any(r == 13 for r, v in seen)
                theirs = [(r, 0 if v == 0xFD and not shaped else v) for r, v in theirs]
            seen += theirs
            if ours != theirs:
                print('tune %d differs at tick %d\n  original %s\n  ours     %s' % (t, i, wrote, ours))
                bad += 1
                break
            if m[0xC009] != on.value:
                print('tune %d: ends differ at tick %d' % (t, i))
                bad += 1
                break
            if not on.value:
                break
        print('tune %d: %d ticks, %s' % (t, i + 1, 'ends' if not on.value else 'goes on'))
    sys.exit(bad != 0)


if __name__ == '__main__':
    main()
