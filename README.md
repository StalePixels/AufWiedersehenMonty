# Auf Wiedersehen Monty Enhancer

The Spectrum game Auf Wiedersehen Monty, by Gremlin Graphics, on the ZX Spectrum Next, with 256-colour pictures, hardware sprites and a backdrop behind every room. The game plays as the original does on a 128K Spectrum: the rooms, the texts, the tunes and the voices come from the original tape image. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/ello-ello.png" width="256" height="192" alt="Monty jumps between the platforms of Ello-Ello"> <img src="docs/screenshots/paris.png" width="256" height="192" alt="Monty under the Eiffel Tower"> <img src="docs/screenshots/title.png" width="256" height="192" alt="The title, with two Montys">

## Get the game

The game is on SPUN, the Next's package manager: [Auf Wiedersehen Monty Enhancer](https://spun.nextbestnetwork.com/catalogue/zuj6n2). On a Next with SPUN:

```
.spun get zuj6n2
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/zuj6n2/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/auf_wiedersehen_monty](https://www.stalepixels.com/dev/spooge/auf_wiedersehen_monty/).

## Start it

Open `AufWiedersehenMonty.nex` in the NextZXOS Browser. The first run downloads the original tape image through the Next's WiFi and saves it as `AUFMONTY.TAP`, beside the NEX. Later runs need no network. You can also put the file there yourself. The program checks its size and its CRC32 at each start, and never writes over a file that is on the card.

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
