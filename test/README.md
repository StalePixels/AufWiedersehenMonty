# Tests

They need Python 3.10 or later with the packages `z80` and `Pillow`, clang (or `CC`), and the tape in `original/`. Those in `next/` also need an emulator.

| Test | What it compares |
|---|---|
| `rules/rules.py [GAMES] [PASSES] [SEED]` | the original's own code on a Z80 in Python with `src/rules/` on this computer: the whole state after every pass of random games, with the same keys and random numbers |
| `rules/time.sh LOG "FIRST LAST" [KEYS] [MUSIC]` | nothing. It logs how long the passes of the original take, in MAME's 128K Spectrum |
| `sound/tunes.py [TICKS]` | the original's player with `src/sound/tune.c`: all that goes to the AY, for the 13 tunes |
| `next/lockstep.py [PASSES] [SEED ...]` | the rules in the NEX with the same C code on this computer. It finds faults of the compiler |
| `next/view.py` | Layer 2 and the sprite memory in every room with `art/` and `data/` |
| `next/time.py [60]` | nothing. It gives the time that a pass takes in every room, in the flight and on the title. A pass has 40 ms. A voice stops the game for 300 to 700 ms |
| `next/sound.py [TICKS]` | what goes to the AY of the Next with `src/sound/tune.c` on this computer |
| `next/start.py` | the start-up: Layer 2 with the loading screen's picture, and the message when the tape is missing |
| `next/look.py OUT.png SECONDS NAME=VALUE ...` | nothing. It takes pictures. `look.lua` and `lib.lua` say what it can set |
| `next/profile.lua` | nothing. It shows which functions take the time |

The tests in `next/` need these variables, and name the one that is missing:

| Variable | What |
|---|---|
| `PINESY` | the emulator: MAME's `tbblue`, with `--` before its options when its name has `pinesy` in it |
| `PINESY_HARNESS` | the folder of pinesy-harness, which makes the card images |
| `PINESY_HARNESS_IMAGES` | a folder for card images, outside the project |
| `MONTY_NEX` | the NEX. Without it, the release build. The link map is in `tmp/` beside it |

`time.sh` needs `MONTY_ROMS`, the folder of MAME's ROM set `spec128`.

`tools/masks.py png` makes `art/` again from the masks and the tape.

After a change in `src/rules/`, run `rules.py`, then `lockstep.py`. After a change in `src/view/`, run `view.py` and `time.py`. After a change in `src/sound/tune.c`, run `tunes.py`.
