# The pictures

`tools/art/all.sh` paints every picture from the original's pixels, then makes the palettes and the masks. It needs the tape in `original/` and a Python with Pillow, in `PYTHON` when it is not `python3`. Correct a colour in a program here, not in `art/`.

| File | What it paints |
|---|---|
| `palette.py` | nothing. It has all colours: `world` for Layer 2, `cast` for the sprites |
| `common.py` | nothing. It has the light: a set pixel is lighter at an upper left edge and darker at a lower right one |
| `tiles.py` | the tiles of the rooms, the crusher, the island |
| `cast.py` | everybody and every item. `LOOKS` has a material for each part of a picture |
| `loading.py` | the loading screen |
| `backdrops.py` | what is behind the rooms, drawn from nothing, in `data/` |

A tile has shades and no colours, because each room gives it an ink and a paper. 0 to 7 is a step of the ink's ramp, 8 to 14 one of the paper's, and 15 is air. `tile_make` in `src/view/room.c` gives it the colours of the room.

`python3 tools/art/backdrops.py FOLDER` also writes the backdrops as PNGs, to look at. `scene_of` in `src/view/tables.c` has the backdrop of each room. The order must be that of `ALL` in `backdrops.py`.

Index 227 is transparent. The backdrops use 128 to 191 of the world's palette and are dark, so that what is in front of them stands out.
