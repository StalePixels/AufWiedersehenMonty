# Auf Wiedersehen Monty Enhancer

The Spectrum game Auf Wiedersehen Monty, by Gremlin Graphics, on the ZX Spectrum Next, with 256-colour pictures, hardware sprites and a backdrop behind every room. The game plays as the original does on a 128K Spectrum: the rooms, the texts, the tunes and the voices come from the original tape image. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/ello-ello.png" width="256" height="192" alt="Monty jumps between the platforms of Ello-Ello"> <img src="docs/screenshots/paris.png" width="256" height="192" alt="Monty under the Eiffel Tower"> <img src="docs/screenshots/title.png" width="256" height="192" alt="The title, with two Montys">

## What you need

- A ZX Spectrum Next. 1 MB is enough.
- `AUFMONTY.TAP`, 70498 bytes. The program looks for it in its own folder. If it is not there, the program gets it with the WiFi module.

Put `AufWiedersehenMonty.nex` in a folder on the SD card and open it in the Browser.

## The game

Monty the mole is on the run through Europe. He wants to buy the island of Montos and live there. Collect Eurocheques and everything else that has a price. The island in the panel grows in three parts. When it is complete, find your way to Greece and go home.

He carries four things at most. Some people want one of them, and some doors do too. With an air ticket he can fly: stand on a plane and press SYMBOL SHIFT.

| | Left, right | Up, down | Jump |
|---|---|---|---|
| 1 Keyboard | Q, W | P, L | SPACE |
| 2 Kempston | joystick | joystick | fire |
| 3 Cursor | 5, 8 | 7, 6 | 0 |
| 4 Interface II | 6, 7 | 9, 8 | 0 |

On the title, choose the controls with 1 to 4 and start with 0. K gives you one tune for the whole game, J a tune for each part of Europe. 3 and 4 together end a game.

## Build

You need git, make, Python 3.9 or later, and Docker with the image `z88dk/z88dk:latest`.

```
git submodule update --init
make release
```

The result is `build/release/AufWiedersehenMonty.nex`. `make` alone builds the debug version. The build does not need the tape.

To change a picture you need the tape in `original/`, and Pillow. [tools/art/README.md](tools/art/README.md) says how. [docs/map.md](docs/map.md) describes the original, and [AGENTS.md](AGENTS.md) how the program works.

Nothing of the original is in this repository or in the NEX.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
