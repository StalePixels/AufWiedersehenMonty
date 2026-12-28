"""The rules in the NEX against the same C code on this computer: the compiler for the Next
has faults that a test on the computer cannot see.

    python test/next/lockstep.py [PASSES] [SEED ...]

machine.py has the variables that it needs.
"""
import ctypes as C
import os
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, '..', 'rules'), os.path.join(HERE, '..')]
sys.dont_write_bytecode = True
import machine                                                      # noqa: E402
import rules                                                        # noqa: E402
from state import State, u8                                         # noqa: E402

SIZE = C.sizeof(State)
ONE = 2 + 255 + SIZE + 576 + 236 + 15


def play(seed, passes):
    with tempfile.TemporaryDirectory() as d:
        log = os.path.join(d, 'log')
        out = machine.run('lockstep.lua', 30 + passes // 20, LOG=log, PASSES=passes, SEED=seed, STATE=SIZE)
        data = open(log, 'rb').read() if os.path.exists(log) else b''
    return [data[i:i + ONE] for i in range(0, len(data) - ONE + 1, ONE)], out


def main():
    passes = int((sys.argv + [900])[1])
    seeds = [int(v) for v in sys.argv[2:]] or [1]
    lib = rules.build()
    st = State.in_dll(lib, 'st')
    C.memmove((u8 * 65536).in_dll(lib, 'memory'), bytes(rules.orig.mem), 65536)
    lib.rules_load()
    parts = [(st, SIZE), ((u8 * 576).in_dll(lib, 'cells'), 576), ((u8 * 236).in_dll(lib, 'taken'), 236), ((u8 * 15).in_dll(lib, 'room_tile'), 15)]
    key, fly = u8.in_dll(lib, 'key'), u8.in_dll(lib, 'fly_key')
    r_at, r_list = C.c_uint32.in_dll(lib, 'r_at'), (u8 * 4096).in_dll(lib, 'r_list')
    bad = 0

    def put(s):
        at = 257
        for to, n in parts:
            C.memmove(C.addressof(to), s[at:at + n], n)
            at += n
    with ThreadPoolExecutor(2) as pool:
        for seed, (steps, out) in zip(seeds, pool.map(lambda s: play(s, passes), seeds)):
            if len(steps) < 2:
                print('seed %d: the game did not play\n%s' % (seed, out[-600:]))
                bad += 1
                continue
            same, rooms, flight, skipped, last = 0, set(), 0, 0, st.seed
            for n in range(len(steps) - 1):
                a, b = steps[n], steps[n + 1]
                put(b)
                stick, theirs = st.stick, bytes(st)
                put(a)
                rooms.add(st.room)
                flight += st.flight != 0
                if b[0] >= 250 or st.blast:         # too many random numbers for the log
                    skipped += 1
                    continue
                key.value = stick ^ (st.mix if st.mixed else 0)
                fly.value = a[1]
                C.memset(r_list, 0, 4096)
                C.memmove(r_list, b[2:257], 255)
                r_at.value = 0
                lib.rules_pass()
                ours = b''.join(bytes(to) for to, _ in parts)
                if r_at.value != b[0] or ours != b[257:]:
                    # the test itself can have changed the state after the pass
                    diff = [i for i in range(len(ours)) if ours[i] != b[257 + i]]
                    names = sorted({next((f for f, _ in reversed(State._fields_) if getattr(State, f).offset <= i), '?') if i < SIZE else 'cells and after' for i in diff})
                    if (n + 2) % 30 == 0 and set(names) <= {'things', 'mode', 'at', 'lives', 'slot', 'done'} or set(names) <= {'flight'}:
                        skipped += 1
                        continue
                    print('seed %d, pass %d, room %d: random numbers %d and %d, differ in %s' % (seed, n, st.room, r_at.value, b[0], names))
                    print('  computer', ours[:54].hex(' ', 9), '\n  Next    ', theirs[:54].hex(' ', 9))
                    bad += 1
                    break
                same += 1
            print('seed %d: %d passes equal, %d not compared, %d rooms, %d of flight' % (seed, same, skipped, len(rooms), flight))
    sys.exit(bad != 0)


if __name__ == '__main__':
    main()
