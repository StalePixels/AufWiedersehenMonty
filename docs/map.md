# The original

This page describes the original game: its tape, its data and its rules. The game in `src/` is made from this page. `tools/map/map.json` has every item with its place in the file, `tools/map/items.py` writes it, and `tools/map/check.py` decodes it to `build/map/items/`.

A number after `0x` with four digits is an address in the memory of the running game. All other numbers are decimal, unless `0x` stands before them.

## The tape

`AUFMONTY.TAP` has a BASIC loader, a block of machine code and six blocks with no header.

| Offset | Length | What | In memory |
|---|---|---|---|
| 24 | 543 | the BASIC loader. It changes the code block a little and starts it | |
| 592 | 727 | the loader of the other blocks | 0x8000 |
| 1323 | 6912 | the loading screen | 0x4000 |
| 8239 | 9472 | data and pictures | 0x5B00 to 0x7FFF |
| 17717 | 31744 | code and data | 0x8400 to 0xFFFF |
| 49465 | 1024 | the start, and the pictures of the cells | 0x8000 to 0x83FF |
| 50493 | 8000 | two voices, for a 128K machine | bank 4 at 0xC000 |
| 58497 | 12000 | two voices, the tunes and their player, for a 128K machine | bank 6 at 0xC000 |

All of it is plain. The game starts at 0x8000. A 48K machine has a tune through the speaker on the title, and no voices and no AY. This page is about the 128K machine.

## Time

A pass of the main loop waits for one interrupt and then has more work than one frame takes. So a pass is 2 frames, 25 in a second. This is so in every room, in the flight and on the title. A change of room takes 5 to 8 frames. A voice stops the game for its own length.

`test/rules/time.sh` measures this.

The order of a pass:

1. In the first pass in a room: a chance of 4 in 16 for one of the four voices.
2. The four others move.
3. Monty: his controls and moves, his picture, the tiles that burn, the tile that crumbles, and the edges of the room.
4. A flight can begin.
5. The crusher moves, and hits.
6. The picture is drawn, and the tune goes on by one tick.
7. The tiles that move get their next step.
8. Items, touches of the others, places with a rule of their own.
9. Lives, the island, the end.

## Pictures

| What | Where | Format |
|---|---|---|
| cast | 0x6000 | 224 pictures of 16 x 16 pixels, 32 bytes each, rows from the top. A picture has no mask: the drawing makes the pixels beside a set pixel black |
| items | 0x7C00 | 32 more of the same, pictures 0xE0 to 0xFF |
| tiles | 0xF400 | 230 of 8 x 8 pixels |
| crusher | 0x8085, 0x83CD | 3 cells of the rod, and 2 times 3 cells of the head, a half cell apart |
| island | 0xB416 | 57 cells. 0xB3A2 has their order: 20, 20 and 18 cells |

The pictures of the cast look to the left. Bit 7 of a thing's step is set when it goes left. The game mirrors the picture when the bit is clear.

## Rooms

There are 80 rooms at 0xBC00, one after the other, each with a 0 at its end, and the room of the title at 0xF366. Room 79 is the sky of the flight.

A room has 15 tile numbers, 15 attributes, then runs: the high half of a byte is a tile (0 for nothing, 1 to 15), the low half how many cells. They fill 18 rows of 32 cells, left to right in the first row, right to left in the next, and so on.

The map of the rooms is at 0xA843, 16 rooms in a row, with 0x63 where there is none. The game looks a room up from the start of the map, so a room that is in the map twice leads on from its first place.

At the edges: x below 4 goes to the room at the left, at x 0xEA. From x 0xEC on, to the right, at x 6. y below 4 goes up, at y 0x78. From y 0x7E on, down, at y 6. Where no room is, he stays where he was.

### What a tile does

The number of the tile decides.

| Tile | What it does |
|---|---|
| 1 to 5 | ice under his feet: he can slide |
| 6 to 15 | a spring: a jump from it is five jumps |
| 16 to 21 | tar: every second pass has no walk |
| 22, 23 | glue: he can stick for 32 passes |
| 24 to 27 | a rope: he holds on to it with his hands |
| 28 to 30 | a hot floor: it makes him jump |
| 100 to 179 | solid, for his sides and his head |
| 100 to 104 | a wall that throws him back in a jump |
| 105 to 110 | a wall with spikes: he dies |
| 111 | a wall with a shock: he dies, and the wall goes away |
| 112 | crumbles after he stood on it or pushed it |
| 176 to 179 | the line of the lift: only a picture |
| 180 to 209 | ladders and ropes to climb |
| 210 to 219 | tiles that move. They burn him at any of his four corners |
| 220 and more | burns him when he stands on it |

All tiles hold him up, except 176 to 179 and those that move.

The tiles that move turn their pixels by one in each pass: two to the left, two to the right, two up, two down, one to the left and down, one to the right and down.

Below the room, the game reads its list of changed cells as if it were the room. With something at the top edge, he can stand there for a moment. The new game has nothing there.

## Monty

He is 16 x 16 pixels. His feet are two points, 4 and 10 pixels from his left side, and so is his head. A wall beside him is at 4 pixels to the left or 12 to the right, for each cell of his height.

| Move | Rule |
|---|---|
| walk | 2 pixels a pass. Left and right together do nothing |
| climb | 2 pixels a pass, where a ladder is |
| fall | 3 pixels a pass, then he stands on the next row of cells |
| jump | 24 steps from the table at 0x9023, to the side that he pressed at its start. A knock of his head at step n goes on at step 23 - n |
| spring | 123 steps from the table at 0x8FF8, five jumps, each higher |

A pass has one mode, `M_` in `src/rules/rules.h`. Those that chance starts:

- ice: 11 in 256 passes, and only with a key held. He slides for 24 passes.
- glue: 11 in 256.
- hot floor: 26 in 256.

He dies after 14 passes in a fire, 23 on spikes, 24 when somebody hits him, 41 from a shock. Then he is at the place where he came into the room, with the mode and the timer of that moment. The room stays as it is.

## The others

A room has four, 4 bytes each at 0xAD9A: x (high half, times 16) and y (low half, times 8); how it moves (low half), its step (bits 4 to 6) and its side (bit 7); a limit; its first picture. 0xFC00 has their attributes.

| Kind | How it moves |
|---|---|
| 1, 2 | to and fro, up and down. The limit's low 6 bits are the passes, bit 7 a walk of 3 pictures, bit 6 one of 2 |
| 3 | hops along: a curve of 16 steps at 0xAACD |
| 4 | swings: the same curve on its side |
| 5 | goes 30 passes, then is kind 10 |
| 6 | goes 30 passes, acts, turns back and leaves |
| 7 | goes 30 passes, acts, and lets the next one jump from the left or the right |
| 8 | goes 30 passes, acts, then throws the next one, or acts in another way |
| 10 | acts: a row of pictures from the table at 0xAC5E, one in 2 passes. 0xFE starts it again, 0xDF ends it |
| 11 | waits, then jumps out: 16 steps at 0xABE9 |
| 12 | flies away to the right |

Two things touch when their places are less than 12 pixels apart, both ways. Most of them kill. Not these:

| Picture | What it does |
|---|---|
| 0xD0, 0xD1 | the plane: with SYMBOL SHIFT and an air ticket he flies |
| 0x80 | the car of the lift |
| 0x55 to 0x57 | takes item 0x13 and pays 600 |
| 0x58, 0x59 in room 5 | takes item 0x0A, gives item 0x13 and pays 300 |
| 0x1C | the barrier: with item 3 it pays 3700 and stays open. Without it he must turn back |

## Items

0x9C0B has 236 places of 3 bytes: a room, then 16 bits with the cell in the upper 11 and the item in the lower 5. A room shows four at most. He takes an item when his point 2, 2 is in its upper left cell. He carries four at most: items 0, 3, 4, 5, 7, 0x0A, 0x0B, 0x0C, 0x13 and 0x16. The others do something at once.

| Item | What it does |
|---|---|
| 1 | 75 points. In the original it is also a trainer, which only a changed loader turns on |
| 2 | the common one: 35 points, 50 of money, and one step to the island |
| 6, 0x1A, 0x1C to 0x1F | points: its number times 4. A step to the island |
| 8 | he is drunk for 216 passes, 191 points, tune 6. A step to the island |
| 9 | the controls are mixed for 255 passes, 1038 points |
| 0x10 | the same for 170 passes, 412 points |
| 0x0D, 0x11, 0x1B | a life |
| 0x0E, 0x14, 0x17 to 0x19 | money: its number times 8. A step to the island |
| 0x0F | the third of the others is another picture |
| 0x12 | nothing |
| 0x15 | 177 points and a step to the island. In room 2 he burns |

Some rooms take what he carries when he comes in: room 0x16 item 0x0B for 12 of money, room 0x2C item 0x0C for 1000, room 0x3E item 7 for 750, room 0x0B item 4 for 300. Each is a step to the island.

After 65, 130 and 195 steps to the island he gets a life and a part of its picture. With 195, room 0x4D is the end: 256 passes, then the game is over and won.

He starts with 6 lives, in room 0x48 at 0x80, 0x68.

## Places with a rule of their own

- **The lift.** In room 0x1B a touch of the car puts him in it. It goes 2 to the right in each pass and 1 up in every second one, through room 0x1C to 0x1D. Without item 5 he falls out at x 0x80 in room 0x1C, and loses a life.
- **The crusher.** 0xBA37 has 11 of 4 bytes: a room, how far down in half cells, a place. It goes a half cell in each pass, waits 1 to 128 passes when it is up, and kills only on its way down.
- **The flight.** 900 passes. A plane flies with the controls, 3 to the right, 2 to the left, 2 up and down, and drifts back by 1. The enemy follows one of four paths at 0x9A61: a start, then steps of a direction, a size and a number of passes. Each shoots when the other is 30 pixels in front of it, within 4, and less than 12 above or below. The enemy has 20 hits and then comes again: 100 points. Monty has 60 hits. When they are gone he flies on, and at the end he is back where he started with a life less. 0x977C has where a flight goes from each room. Where that is 0xFF, the ticket is lost.

## Chance

The seed has 16 bits. For each number, the low byte times 256 plus 0x29 is added to the seed. Then the number is the Z80's R register XOR a byte of the game's own code XOR the low byte of that byte's address. The byte is at 0x8460 plus the low byte of the seed.

Two of the others look at the R register alone, for bit 0 and for bit 3.

## Controls

| Choice | Left, right, up, down, jump |
|---|---|
| 1 keyboard | Q, W, P, L, SPACE |
| 2 Kempston | the stick |
| 3 cursor | 5, 8, 7, 6, 0 |
| 4 Interface 2 | 6, 7, 9, 8, 0 |

3 and 4 together end the game. On the title, K is one tune for the whole game and J a tune for each room. 0 starts.

On the title he stands still for 767 passes. Then he dances, as if he was drunk.

## Sound

The CPU makes the sounds of the speaker, and the game stands still for them.

| Sound | What it is |
|---|---|
| a step | 5 waves, long and short in turn |
| a jump | 10 waves in each pass, the slower the faster he moves |
| ice, spring, fire | some waves of a length from the timer, five that get longer, or lengths from the first bytes of the ROM |
| a hit | 256 steps of a tone with the first bytes of the ROM |
| crusher, shot, plane | bits 3 and 4 of a counter |

A voice is a row of half bytes, the high one first. Each goes to the volume of all three voices of the AY. A sample lasts 189 + 14 * n T-states, n being 6, or 13 for the second voice.

### The tunes

Bank 6 has 13 tunes. The table of their addresses is at 0xD0AD, and 0xD7ED has the tune of each room. The player runs once in a pass, so 25 times a second. Tune 0 starts again when a tune ends. Tune 6 is for the drink.

A tune starts with two lengths of 2 bytes, those of the first voice and of the first two together. Then come the three voices. The tune ends with the first of them.

A voice is events of 2 bytes:

- 0 and a length: a rest.
- 0x80 plus a note, and a length. The length is in halves of a tick. 0xFF as the length is no note: it sets where a slide starts.
- 1 to 25 and an argument: a command.

| Command | What it does |
|---|---|
| 1 | the loudest volume. Without bit 7, for all three voices |
| 2 | how fast a note gets louder and softer, from the table at 0xD72F |
| 3 | noise, and the AY's envelope with bit 7 |
| 5 | a gate: ticks on and off |
| 6 | ticks of each half of a trill or a vibrato |
| 8 | a trill with the octave (2) or with the second note |
| 9 | ticks before a note bends |
| 10 | the volume that a note stays at |
| 11, 13, 15 | vibrato, the size of a slide, its direction |
| 12 | what the high byte of the period gets in each tick |
| 16 to 19 | two loops: 17 and 19 are where they start, 16 and 18 go back |
| 20, 24 | the key, and a change of it |
| 21, 22, 25 | the shape of the envelope, a detune, the second note |

At the end of a tune the player means to write 0 to three volumes, and writes 0xFD to two of them. The new game writes 0.

## Faults that the new game keeps

- Up and down together count as both, one after the other.
- With both sides pressed on ice, what is left of the last look at a cell decides whether he goes left too.
- A cell that crumbles, at a corner that is looked at first, saves him from a tile that burns.
- A flight from a room with no way takes the ticket.
- When he is shot down, he flies on to the end of the flight and loses the life there.

## What the new game leaves out

- The tune of a 48K machine.
- After the fall from the lift, the original writes two bytes into its own table of flights or into the data of a room.
