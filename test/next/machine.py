"""Runs the NEX in MAME from an SD card image, for the tests of this folder.

PINESY                 the emulator, MAME's tbblue with -- before its options
PINESY_HARNESS         the folder of pinesy-harness, which makes the card
PINESY_HARNESS_IMAGES  a folder for the card images, outside the project
MONTY_NEX              the NEX. Default: the release build
"""
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
sys.dont_write_bytecode = True


def need(name, what):
    v = os.environ.get(name)
    if not v:
        raise SystemExit('set %s: %s' % (name, what))
    return v


def nex():
    return os.path.abspath(os.environ.get('MONTY_NEX', os.path.join(TOP, 'build', 'release', 'AufWiedersehenMonty.nex')))


def run(script, seconds, wall=400, original=True, extra=(), real=False, **env):
    """Starts the NEX like a player, from NextZXOS, with a Lua script that has the values of
    env as MONTY_*. Returns the output of MAME. real: at the speed of a Next, for the network."""
    sys.path.insert(0, need('PINESY_HARNESS', 'the folder of pinesy-harness'))
    import mkimage
    e = dict(os.environ, SDL_VIDEODRIVER='dummy')
    e.update({'MONTY_' + k: str(v) for k, v in env.items()})
    e['MONTY_MAP'] = os.path.join(os.path.dirname(nex()), 'tmp', 'AufWiedersehenMonty.map')
    sys.path.insert(0, os.path.join(TOP, 'test'))
    from state import State
    e['MONTY_OFFSETS'] = ' '.join('%s=%d' % (n, getattr(State, n).offset) for n, _ in State._fields_)
    e['MONTY_LIB'] = os.path.join(HERE, 'lib.lua')
    with tempfile.TemporaryDirectory(dir=need('PINESY_HARNESS_IMAGES', 'a folder for card images')) as d:
        card = os.path.join(d, 'sd.img')
        files = [(nex(), '/monty/AufWiedersehenMonty.nex')]
        if original:
            files.append((os.path.join(TOP, 'original', 'AUFMONTY.TAP'), '/monty/AUFMONTY.TAP'))
        mkimage.make_image(card, ['.cd "/monty"', '.nexload AufWiedersehenMonty.nex'], files)
        cmd = [need('PINESY', 'the emulator')] + ['--'] * ('pinesy' in os.path.basename(os.environ['PINESY']).lower())
        cmd += ['tbblue', '-hard1', card, '-video', 'none', '-sound', 'none', '-throttle' if real else '-nothrottle', '-skip_gameinfo', '-noplugins',
                '-seconds_to_run', str(seconds), '-autoboot_script', os.path.join(HERE, script), '-autoboot_delay', '0', '-cfg_directory', d,
                '-nvram_directory', d, '-snapshot_directory', e.get('MONTY_SNAPS', d)] + list(extra)
        try:
            return subprocess.run(cmd, env=e, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=wall, text=True).stdout
        except subprocess.TimeoutExpired:
            return 'took over %d s' % wall
