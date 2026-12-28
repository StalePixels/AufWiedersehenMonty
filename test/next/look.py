"""Runs look.lua and puts its pictures on one sheet: look.py OUT.png SECONDS NAME=VALUE ..."""
import glob
import os
import sys
import tempfile

import machine

out, seconds, *env = sys.argv[1:]
with tempfile.TemporaryDirectory() as d:
    said = machine.run('look.lua', int(seconds), SNAPS=d, **dict(v.split('=', 1) for v in env))
    print('\n'.join(x for x in said.splitlines() if not x.startswith('Average')))
    from PIL import Image
    pics = [Image.open(p).convert('RGB') for p in sorted(glob.glob(os.path.join(d, '**', '*.png'), recursive=True))][:-1]
    if pics:
        w, h = pics[0].size
        cols = min(3, len(pics))
        sheet = Image.new('RGB', (cols * (w + 8), ((len(pics) + cols - 1) // cols) * (2 * h + 8)))
        for i, p in enumerate(pics):
            sheet.paste(p.resize((w, 2 * h), 0), (i % cols * (w + 8), i // cols * (2 * h + 8)))
        sheet.save(out)
