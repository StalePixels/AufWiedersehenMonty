"""How long the work of a pass takes, in every room, in the flight and on the title.

    python test/next/time.py [60]

60 is for a display of 60 Hz. machine.py has the variables that it needs.
"""
import sys
from concurrent.futures import ThreadPoolExecutor

import machine

HZ = sys.argv[1] if len(sys.argv) > 1 else 50
START = '1100:0:60'
RUNS = [('rooms %d to %d' % (a, a + 19), dict(FROM=1300, TO=9000, ROOMS='%d %d' % (a, min(a + 19, 78)), KEYS=START)) for a in (0, 20, 40, 60)]
RUNS += [('the title', dict(FROM=700, TO=1500)),
         ('the flight', dict(FROM=1420, TO=1900, KEYS=START, FLY=1))]

with ThreadPoolExecutor(2) as pool:
    for (name, _), out in zip(RUNS, pool.map(lambda r: machine.run('time.lua', 60, HZ=HZ, **r[1]), RUNS)):
        print(name + ':', *[x for x in out.splitlines() if not x.startswith('Average')] or ['nothing'])
