# AufWiedersehenMonty

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/AufWiedersehenMonty.nex`. `make release` builds `build/release/AufWiedersehenMonty.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use; `src/spooge.h` and `src/game.h` have the others.

## How the game works

`docs/map.md` describes the original, and every rule in the code comes from there. `test/README.md` has the tests, `tools/art/README.md` the pictures.

| Path | What it is | Where |
|---|---|---|
| `src/main.c` | the start, the loads, the loop of a game | main memory |
| `src/machine.c` | the interrupt, the clock, the keys, the original's bytes | main memory |
| `src/sound/play.c`, `speaker.asm` | which sound plays, the speaker, the voices | main memory |
| `src/sound/tune.c` | the player of the tunes | main memory |
| `src/rules/state.c` | the state, which the view reads too | main memory |
| `src/view/tables.c` | tables of the view | main memory |
| `src/rules/` | the rules. `pass.c` has the order of a pass, `player.c` Monty, `things.c` the others, `room.c` the rooms | bank 22 |
| `src/view/` | the room and the panel on Layer 2, and the sprites | bank 23 |
| `src/front/front.c` | the title | bank 12 |
| `data/back0.bin` to `back2.bin` | the backdrops, as runs | banks 37 to 39 |

`src/game.h` has the page plan and the interfaces.

### Rules

- `src/rules/` changes the state and never draws. It has no hardware in it and compiles for the computer too. What it needs from the machine, it asks for with the functions at the end of `rules.h`.
- A comment with `Fault` marks a mistake of the original that is here on purpose. Do not correct it.
- The order of the calls of `chance` and `refresh` is part of the rules.
- The code has no copy of the original's tables. `ORIG(address)` reads them.
- The tests read `state_t` from `rules.h`. A field needs a type, a name and no expression but `THINGS`, `SLOTS` or a number.
- The room, the timer and the mode at the moment when he comes into a room are where he starts again.

### Time

A pass is 2 frames at 50 Hz, as in the original. At 60 Hz the interrupt leaves out one frame in 6. The loop makes the next picture, sets `ready`, and waits until the interrupt has it. The interrupt shows it with the sprites half way, and a frame later puts them at their places. It keeps its own copy of these, because the loop is then at work on the next picture. `late` counts frames that had no picture in time.

The sounds of the speaker and the voices stop the CPU, as in the original. They play at 3.5 MHz with the interrupts off, right after a picture was taken. Their loops have the original's T-states.

### Memory

MMU0 to MMU3 are windows during the game, so no ROM and no system variables are there. All loads from the card are before the first call of a bank. The rules have the original's 0x7B00 to 0xBAFF in MMU0 and MMU1. The view has tiles in MMU0, the backdrop in MMU1 and Layer 2 in MMU2. The interrupt uses MMU3 and puts it back.

### Picture

- Layer 2 has two pictures, at pages 18 and 32. A pass draws in the hidden one only what differs from the list of cells that it has. `room_same` and `panel_same` make the hidden one equal to the other after a change of room.
- `PAGE_BACK` has the backdrop of the room with the layout of Layer 2. A cell that becomes empty comes from there.
- `tile_make` gives the 15 tiles of a room their colours when he comes in.
- Items and lives are sprites too. Monty is behind the others, as in the original. Each thing has two patterns, one that shows and one for the next picture.
- Every sprite has five attribute bytes, also a hidden one.
- Layer 2 uses its second palette for the game. The first has the loading screen's colours.

### Rules for a change

- Look at the time of the passes with `test/next/time.py`.
- Test the release build. zsdcc can make other code there than for the debug build.
- `grep -rn 'WORKAROUND('` finds the code that is shaped around a fault of z88dk.
