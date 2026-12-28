"""The start-up of the NEX: Layer 2 has the picture of art/loading/screen.png, and without
the tape and without WiFi there is an error on the screen and no game.

    python test/next/start.py [OUT.png]
    python test/next/start.py download

OUT.png gets the picture of the error, to read it. download gets the tape from the server,
at real speed, and compares Layer 2 when it is there.
"""
import glob
import os
import shutil
import sys
import tempfile

import machine

bad = 0
download = sys.argv[1:] == ['download']
with tempfile.TemporaryDirectory() as d:
    from PIL import Image
    out = os.path.join(d, 'layer')
    said = machine.run('start.lua', 100 if download else 30, original=not download, real=download, OUT=out, AT=0)
    want = Image.open(os.path.join(machine.TOP, 'art', 'loading', 'screen.png')).tobytes()
    got = open(out, 'rb').read() if os.path.exists(out) else b''
    print('the loading screen: ' + ('equal' if got == want else 'differs'))
    bad += got != want
    if download:
        sys.exit(bad)
    said = machine.run('start.lua', 60, original=False, extra=['-rs232_esp', ''], OUT=out, AT=1500, SNAPS=d)
    pics = sorted(glob.glob(os.path.join(d, '**', '*.png'), recursive=True))
    if len(sys.argv) > 1 and pics:
        shutil.copy(pics[0], sys.argv[1])
    print('without the tape:', *[x for x in said.splitlines() if x.startswith('start')])
sys.exit(bad)
