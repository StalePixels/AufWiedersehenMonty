"""Plays the original's own code and src/rules/ side by side, with the same keys and the
same random numbers, and compares the whole state after each pass.

    python test/rules/rules.py [GAMES] [PASSES] [FIRST SEED]

Each game goes to a new room at random times, with random items. Needs the Python package
z80, clang or CC, and the original in original/.
"""
import ctypes as C
import os
import random
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(TOP, 'test'))
import orig                                                         # noqa: E402
from state import State                                             # noqa: E402

u8 = C.c_uint8


def build():
    out = os.path.join(TOP, 'build', 'test', 'rules-%d.dylib' % os.getpid())
    os.makedirs(os.path.dirname(out), exist_ok=True)
    src = [os.path.join(TOP, 'src', 'rules', f) for f in ('state.c', 'pass.c', 'player.c', 'room.c', 'things.c')]
    subprocess.check_call([os.environ.get('CC', 'clang'), '-DHOST', '-Wall', '-Wextra', '-Werror', '-O1', '-shared', '-fPIC', '-fpack-struct',
                           '-I' + os.path.join(TOP, 'src'), '-o', out, os.path.join(HERE, 'host.c')] + src)
    lib = C.CDLL(out)
    os.remove(out)
    assert lib.state_size() == C.sizeof(State), (lib.state_size(), C.sizeof(State))
    return lib


R_READS = (0x924B, 0xABAA, 0xAC15)


class Theirs:
    """The original from the start of a game, with no hardware. frame() runs to the next picture."""

    def __init__(self, r_list):
        import z80
        self.z = z = z80.Z80Machine()
        self.m = m = memoryview(z.memory)
        m[:] = bytes(orig.mem)
        self.r, self.r_at, self.key, self.fly, self.voice = r_list, 0, 0, 0, 0
        m[0x83FE] = 1
        m[0x5DBC] = m[0x5FFD] = 0xFF
        for a in range(0xA42E, 0xA46F):
            m[a] = 0
        m[0x8FF4] = m[0x8FF5] = 0
        m[0x836D:0x83BD] = m[0xFA90:0xFAE0]
        for a in R_READS + (0xACEC, 0xA1BF, 0x8862, 0xA018, 0xA687, 0xA0B7, 0x8FF1, 0xB2BA, 0xB29A, 0xB347):
            z.set_breakpoint(a)
        z.set_input_callback(lambda a: 0xFF & ~(2 if self.fly and a >> 8 == 0x7F else 0))
        z.sp, z.pc = 0x5B7C, 0x9F92
        self.over = False
        self.frame()

    def ret(self):
        z, m = self.z, self.m
        z.pc = m[z.sp] | m[z.sp + 1] << 8
        z.sp += 2

    def frame(self):
        z, m = self.z, self.m
        while True:
            z.ticks_to_stop = 40000000
            z.run()
            a = z.pc
            if a in R_READS:
                z.a = self.r[self.r_at & 4095]
                self.r_at += 1
                z.pc = a + 2
            elif a == 0xACEC:
                z.a = z.e = self.key
                self.ret()
            elif a == 0xA1BF:
                m[0x5DBD:0x5FFD] = bytes(576)
                self.ret()
                return
            elif a in (0x8862, 0xB2BA, 0xB29A, 0xB347):
                self.ret()
            elif a == 0xA018:
                self.voice = z.a + (z.e == 0x16) * 2 + 1
                z.pc = a + 3
            elif a == 0xA687:
                z.pc = a + 3
            elif a == 0xA0B7:
                self.over = True
                return
            elif a == 0x8FF1:
                self.ret()

    def busy(self):
        """The picture that comes now is one of the flight."""
        return self.m[0xF22F] == 1

    def room(self, n):
        """Goes to room n between two passes."""
        z, m = self.z, self.m
        m[0xF22E] = n
        back = z.pc
        z.sp -= 2
        m[z.sp], m[z.sp + 1] = 0x03, 0x00
        z.pc = 0xA636
        z.set_breakpoint(3)
        while z.pc != 3:
            z.ticks_to_stop = 40000000
            z.run()
            if z.pc in (0x8862, 0xB2BA, 0xB29A, 0x8FF1):
                self.ret()
            elif z.pc == 0xA687:
                z.pc += 3
        z.pc = back


PLACES = dict(mode=0x8FF4, timer=0x8FF5, room=0xF22E, from_x=0xF230, from_y=0xF231, from_mode=0xF255, from_timer=0xF256,
              climb=0xF23E, was_x=0xF24E, was_y=0xF24F, entered=0xF27B, lives=0xF254, done=0xF274,
              done_seen=0xF275, mixed=0xF273, mix=0xF272, crumbling=0xF257, step=0x9219, step_count=0x9218, spin=0x921B,
              beat_count=0xA9EC, beat_two=0xA9EA, beat_frame=0xA9EB, riding=0xF277, waiting=0xF25A,
              paid=0xF278, touching=0xA5AA, plane_x=0x9B3B, plane_y=0x9B3C, enemy_x=0x9B3D, enemy_y=0x9B3E)
FLIGHT = dict(ours_left=0x9C08, theirs_left=0x9C09, flight_lost=0x9C0A, blast=0xF27A, path=0x9A5B, path_by=0x9A5D, path_passes=0x9A5C)
CRUSH = dict(crush=0xBAA4, crush_wait=0xBAA5, crush_max=0xBAA8)


def differences(t, lib, st):
    m, out = t.m, []

    def cmp(name, a, b):
        if a != b:
            out.append('%s: original %s, ours %s' % (name, a, b))
    for n, a in PLACES.items():
        cmp(n, m[a], getattr(st, n))
    if st.flight:
        for n, a in FLIGHT.items():
            cmp(n, m[a], getattr(st, n))
    on = (m[0xBAA6] | m[0xBAA7]) != 0
    cmp('crusher', on, st.crush_on != 0)
    if on:
        for n, a in CRUSH.items():
            cmp(n, m[a], getattr(st, n))
    cmp('toggles', [m[0x921A] & 1, m[0x921C] & 1, m[0xA9ED] & 1], [st.toggle, st.tar, st.beat])
    cmp('seed', m[0x9252] | m[0x9253] << 8, st.seed)
    cmp('at', m[0xF233] | m[0xF234] << 8, st.at)
    cmp('slots', bytes(m[0x93E8:0x93EC]).hex(), bytes(st.slot).hex())
    cmp('score', bytes(m[0xF25B:0xF265]).hex(), bytes(st.score).hex())
    cmp('money', bytes(m[0xF265:0xF26F]).hex(), bytes(st.money).hex())
    for i in range(5):
        a = 0xA42E + 13 * i
        o = st.things[i]
        cmp('thing %d' % i, [m[a], m[a + 1], m[a + 2], m[a + 7], m[a + 8], m[a + 9], m[a + 10], m[a + 11], m[a + 12]],
            [o.x, o.y, o.colour, o.picture, o.kind, o.step & 255, o.count, o.limit, o.base])
    a, b = bytes(m[0x5B7C:0x5DBC]), bytes((u8 * 576).in_dll(lib, 'cells'))
    if a != b:
        n = [i for i in range(576) if a[i] != b[i]]
        out.append('cells: %d, first column %d row %d: original %02x, ours %02x' % (len(n), n[0] & 31, n[0] >> 5, a[n[0]], b[n[0]]))
    a = bytes(m[0x9C0B + 3 * i] >> 7 for i in range(236))
    cmp('taken', a.hex(), bytes((u8 * 236).in_dll(lib, 'taken')).hex())
    cmp('random numbers', t.r_at, C.c_uint32.in_dll(lib, 'r_at').value)
    cmp('voice', t.voice, u8.in_dll(lib, 'voices').value)
    return out


def game(lib, seed, passes, seen):
    r = random.Random(seed)
    r_list = [r.randrange(128) for _ in range(4096)]
    st = State.in_dll(lib, 'st')
    C.memset(C.addressof(st), 0, C.sizeof(st))
    C.memmove((u8 * 65536).in_dll(lib, 'memory'), bytes(orig.mem), 65536)
    C.memmove((u8 * 4096).in_dll(lib, 'r_list'), bytes(r_list), 4096)
    C.c_uint32.in_dll(lib, 'r_at').value = 0
    key, fly, voices = (u8.in_dll(lib, n) for n in ('key', 'fly_key', 'voices'))
    key.value = fly.value = voices.value = 0
    t = Theirs(r_list)
    lib.rules_load()
    lib.rules_new()
    held, k, log = 0, 0, []
    for p in range(passes):
        d = differences(t, lib, st)
        if d:
            print('game %d, pass %d, room %d, mode %d timer %d x %d y %d' % (seed, p, st.room, st.mode, st.timer, st.things[0].x, st.things[0].y))
            print('  ' + '\n  '.join(d))
            print('  before:', ' | '.join(log[-4:]))
            return False
        seen['mode'].add(st.mode)
        seen['room'].add(st.room)
        seen['kind'].update(st.things[i].kind for i in range(1, 5))
        seen['flight'] += st.flight != 0
        if not held:
            k = r.choice((0, 1, 2, 1, 2, 4, 8, 17, 18, 17, 18, 16, 9, 10, 5, 6, 8, r.randrange(32)))
            held = r.randrange(1, 30)
        held -= 1
        key.value = t.key = k
        fly.value = t.fly = r.random() < 0.3
        voices.value = t.voice = 0
        if not st.flight and not t.busy() and r.random() < 0.012:
            n = r.randrange(80 - 1)
            slots = bytes(r.choice((0, 0, 3, 4, 5, 7, 10, 11, 12, 0x13, 255, 255)) for _ in range(4))
            x, y = r.randrange(4, 236) & 0xFE, r.randrange(4, 124) & 0xFE
            done = r.choice((0x10, 0x40, 0x41, 0x81, 0xC2, 0xC3))
            m = t.m
            C.memmove(C.addressof(st) + State.slot.offset, slots, 4)
            m[0x93E8:0x93EC] = slots
            st.things[0].x, st.things[0].y = m[0xA42E], m[0xA42F] = x, y
            st.from_x, st.from_y = m[0xF230], m[0xF231] = x, y
            st.done = m[0xF274] = done
            st.lives = m[0xF254] = 0x86
            st.mode = st.timer = m[0x8FF4] = m[0x8FF5] = 0
            st.from_mode = st.from_timer = m[0xF255] = m[0xF256] = 0
            st.room = n
            lib.room_enter()
            t.room(n)
        log.append('k %02x room %d mode %d t %d x %d y %d' % (k, st.room, st.mode, st.timer, st.things[0].x, st.things[0].y))
        t.frame()
        lib.rules_pass()
        over = bool(st.over)
        if t.over or over:
            if t.over != over:
                print('game %d, pass %d: the original is over: %s, ours: %s. won %d lives %02x, original %02x' % (seed, p, t.over, over, st.won, st.lives, t.m[0xF254]))
                print('  before:', ' | '.join(log[-4:]))
                return False
            seen['over'] += 1
            return True
    return True


def main():
    a = [int(v) for v in sys.argv[1:]] + [None] * 3
    games, passes, first = a[0] or 20, a[1] or 4000, a[2] or 0
    lib, seen = build(), dict(mode=set(), room=set(), kind=set(), flight=0, over=0)
    bad = sum(not game(lib, s, passes, seen) for s in range(first, first + games))
    print('%d games, %d differ. modes %s, %d rooms, kinds %s, %d passes of flight, %d games over' % (
        games, bad, sorted(seen['mode']), len(seen['room']), sorted(seen['kind']), seen['flight'], seen['over']))
    sys.exit(bad != 0)


if __name__ == '__main__':
    main()
