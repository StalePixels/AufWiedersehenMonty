"""The colours of the program. world is for Layer 2 and cast for the sprites. """
from common import palette, ramp

# --- world ------------------------------------------------------------------
# 0 to 127: a ramp of 8 for each colour of the Spectrum, then the same for the bright ones.
WORLD = {}
SPECTRUM = [
    ramp((0, 0, 0), (1, 1, 2), (3, 3, 4)),              # black: slate
    ramp((0, 0, 1), (0, 1, 5), (3, 5, 7)),
    ramp((1, 0, 0), (4, 1, 0), (7, 4, 3)),              # red: brick
    ramp((1, 0, 1), (4, 1, 4), (7, 4, 6)),
    ramp((0, 1, 0), (1, 3, 1), (4, 6, 2)),              # green: moss
    ramp((0, 1, 1), (1, 3, 4), (4, 6, 6)),
    ramp((1, 0, 0), (4, 3, 1), (7, 6, 3)),              # yellow: sandstone
    ramp((1, 1, 1), (4, 4, 4), (7, 7, 6)),
    ramp((0, 0, 0), (2, 2, 3), (4, 4, 5)),
    ramp((0, 0, 2), (1, 3, 7), (5, 7, 7)),
    ramp((2, 0, 0), (6, 1, 0), (7, 5, 3)),
    ramp((2, 0, 2), (6, 2, 5), (7, 5, 7)),
    ramp((0, 2, 0), (1, 5, 1), (6, 7, 3)),
    ramp((0, 1, 2), (1, 5, 6), (6, 7, 7)),
    ramp((2, 1, 0), (6, 4, 0), (7, 7, 4)),
    ramp((1, 1, 2), (5, 5, 6), (7, 7, 7)),
]
for c, r in enumerate(SPECTRUM):
    for s, v in enumerate(r):
        WORLD[c * 8 + s] = v

# 128 to 191: the backdrops. All are dark, so that what is in front stands out.
NIGHT, DUSK, FIELD, EARTH, STONE, SNOW, SEA, LAMP = (128 + 8 * i for i in range(8))
for at, r in (
        (NIGHT, ramp((0, 0, 1), (0, 1, 2), (1, 2, 4))),
        (DUSK, ramp((1, 0, 2), (3, 1, 2), (4, 2, 1))),
        (FIELD, ramp((0, 0, 0), (0, 1, 1), (1, 3, 1))),
        (EARTH, ramp((0, 0, 0), (1, 0, 0), (2, 1, 1))),
        (STONE, ramp((0, 0, 0), (1, 1, 1), (2, 2, 3))),
        (SNOW, ramp((0, 1, 2), (2, 2, 4), (4, 4, 5))),
        (SEA, ramp((0, 0, 1), (0, 1, 3), (1, 3, 4))),
        (LAMP, ramp((2, 1, 0), (4, 3, 1), (5, 4, 2)))):
    for s, v in enumerate(r):
        WORLD[at + s] = v

# 192 to 223, 232 to 239: letters, a step for each row of a letter.
WHITE, GOLD, SKY, LEAF, ROSE = 192, 200, 208, 216, 232
for at, r in (
        (WHITE, ramp((7, 7, 7), (5, 5, 6), (3, 3, 5))),
        (GOLD, ramp((7, 7, 4), (7, 5, 0), (5, 2, 0))),
        (SKY, ramp((6, 7, 7), (2, 5, 7), (1, 2, 5))),
        (LEAF, ramp((6, 7, 4), (2, 6, 1), (0, 3, 1))),
        (ROSE, ramp((7, 6, 5), (7, 2, 2), (4, 0, 1)))):
    for s, v in enumerate(r):
        WORLD[at + s] = v
# 240 to 247: the panel.
BLACK, PANEL, PANEL_LIGHT, PANEL_DARK = 240, 241, 242, 243
WORLD.update({240: (0, 0, 0), 241: (1, 1, 2), 242: (2, 2, 4), 243: (0, 0, 1)})

# --- cast -------------------------------------------------------------------
CAST, AT = {}, {}
for n, (name, r) in enumerate((
        ('ink', ramp((0, 0, 0), (1, 1, 1), (3, 3, 3))),
        ('grey', ramp((1, 1, 1), (3, 3, 4), (6, 6, 7))),
        ('white', ramp((2, 2, 3), (5, 5, 6), (7, 7, 7))),
        ('skin', ramp((2, 0, 0), (6, 3, 2), (7, 6, 5))),
        ('pink', ramp((3, 0, 1), (7, 3, 4), (7, 6, 6))),
        ('red', ramp((1, 0, 0), (6, 0, 0), (7, 4, 3))),
        ('orange', ramp((2, 0, 0), (7, 3, 0), (7, 6, 2))),
        ('gold', ramp((2, 1, 0), (6, 4, 0), (7, 7, 3))),
        ('yellow', ramp((3, 2, 0), (7, 6, 0), (7, 7, 5))),
        ('lime', ramp((0, 2, 0), (3, 6, 0), (7, 7, 3))),
        ('green', ramp((0, 1, 0), (0, 4, 1), (4, 7, 3))),
        ('teal', ramp((0, 1, 1), (0, 4, 4), (4, 7, 6))),
        ('cyan', ramp((0, 1, 3), (1, 5, 7), (6, 7, 7))),
        ('blue', ramp((0, 0, 2), (1, 2, 6), (4, 6, 7))),
        ('navy', ramp((0, 0, 1), (1, 1, 3), (3, 4, 6))),
        ('purple', ramp((1, 0, 2), (4, 1, 5), (6, 4, 7))),
        ('brown', ramp((1, 0, 0), (3, 1, 0), (6, 4, 2))),
        ('fur', ramp((1, 0, 0), (4, 2, 1), (7, 5, 3))),
        ('tan', ramp((2, 1, 0), (5, 3, 1), (7, 6, 4))))):
    AT[name] = 8 * n
    for s, v in enumerate(r):
        CAST[8 * n + s] = v

WORLD_PAL = palette(WORLD)
CAST_PAL = palette(CAST)
SHADES = palette({**{i: (1 + i * 6 // 7,) * 3 for i in range(8)}, **{8 + i: (i, i // 2, 0) for i in range(8)}})
