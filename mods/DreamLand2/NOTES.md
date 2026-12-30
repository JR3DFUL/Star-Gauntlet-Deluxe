# Kirby's Dream Land 2 (USA, Europe): where things are

Read from the player's own ROM: 524288 bytes, CRC32 8DC07C35, MBC1 + RAM + battery (type 03), 32 banks, 8 KB RAM. `bank:address`, hex.

## Program
- boot 0:0150 -> 1A:4000 -> 0:10DE -> **8:4062** main program. 8:407E title loop, 8:4095 choice (DF0A: 0-2 file, 4 boss sequence, 5 bonus games), 8:40AB new game (449B empties the state), 8:40CF map, 8:40E8 panel and Kirby's pictures, 8:40F8 the level's hub record (table 4278), **8:4107 / 44D0 room by record HL**, 8:410A play loop 0:11BE, 8:4112 where to go on by A082-1 (table 4123).
- A082 why a room is left: 1 door, 2 died, 3 to the map, 4 (4286), 5 boss sequence won, 6 ending, 7 Dark Matter beaten, 8 next of the sequence, 9 demo ends.
- play loop: 0496 new sprite list, 086B objects, 04AE list done (DA0F, DA02-05), 0343 waits for the picture, 0:1200 once a frame. VBlank 0:0159; 0177 sprites go out; 0281 its work is done. 05CF far call (HL, A = bank), 05DD bank switch.
- sound effect: E = number, 1E:4299; music: E = number, 1F:4232.

## A room's record (bank 8)
Leading bytes: 20+n level n, 40+n stage n (8 hub, 9 boss); then kind, room, x, y (kind 5: on the star with the Rainbow Sword). Table of rooms 8:511D + 3n -> size in screens, bounds, tiles, objects, doors.
DB60 level, DB61 stage, DB57 room, DB45-4C camera bounds, DB51/52 camera x, DB53/54 camera y, B300.. blocks of the map, C900 + block = collision: low 3 bits 1 solid, 2 carries from above, 4-7 slopes, bit 7 water; FD, FE corners.
DB6A, DD63, DB6E bits of the beaten bosses / Rainbow Drops; DB74 = 1 Dark Matter's room.

## Objects: pages A0 (Kirby), A1 (friend), A2-A4 effects, A5-A7 his shots, A8-B2 enemies and bosses
+00 number (FF free), +03-05 x, +06-08 y, +09/0A, +0B/0C place on the picture, +0D-10 speed, +15 picture, +45 bit 7 looks left, **+4C health**, +5A kind of shot, +5E/5F half box, +60 flags (bit 0 a touch does not end it, 3 not inhalable, 4 shots do nothing, 7 shots pass).
New object 07C4, free 0BBA. Sprites are added at 051C for the page in FF9A.
Blows: 0:2588 (BC = its record; +1 low nibble = what a touch costs), 26B6 shots, **0:2696 takes B points away** (DD2B = side), 2820 survives, 2829/2836 is beaten; 2753 touches Kirby, 27D7 he is hurt. A star takes 10 points. A085/A086 boss' bar, DEE4 the bar shown.

## Kirby
A04C health of 12, A050 state (0 stands, 1 walks, 4 jumps, 5 falls or swims, 6 ducks, 9 mouth and abilities, A inhales, C loses an ability, D blows out), A054 cannot be hurt, A057 mouth, A084 lives.
**A05B ability**: FF none, 0 Burning, 1 Stone, 2 Ice, 3 Needle, 4 Spark, 5 Parasol, 6 Cutter. **A051 his form**: from the ability by table 8:6D3B (0 none, 4 Stone, 2 the others), friend + 4 with a friend. **A071 friend**: 0 none, 1 Rick, 2 Kine, 3 Coo; A072 its health of 6.
How the original gives an ability: 0:3A07 copies A058 (what is swallowed) to A05B and A05A to A05C, A074 = 0; then his pictures come in by 0:1166 (7:7472 works out which). At a stage's start 2:747D takes A051 and A05B, so writing both before 8:40E8 gives it to him from the first picture on (dl2_start_with; all 7, and all 7 with each friend, tried).

## Start of a fight
START until 8:40AB, 449B, ability / friend, pc = 8:40E8, at 8:4107 DB60, DB61 and HL = the record from `dl2_bosses`; the room runs when 0:1200 is reached.

## After the win
Bosses: Rainbow Drop (9E, 9F), tune, then the way out (A0): about 550 frames. King Dedede: his ending, A082 = 6 after 1440 frames; with all seven drops (DD63 = 7F) he goes on to Dark Matter by himself. Dark Matter: first the swordsman (120), then his true form (120), A082 = 7 after 217 frames. Kracko: 35, then 80. Mid bosses: lie there to be inhaled (that gives the ability), or burst.

## King Dedede's grab, and other traps for a Kirby from outside
- Code in bank 1D (29). His object keeps flags in DD12: bit 2 = he holds Kirby, bit 3 = he was hit just now. The object that grabs runs 1D:6125 (its number D7 is shared by other objects, do not go by the number); Kirby's middle within 24 pixels both ways -> 1D:6153 sets bit 2, his flags become BF / C0 (nothing can hit him), Kirby's A054 = 80, and Kirby's own program (1D:5490) throws himself and has 1D:521C clear bit 2. Lasts 26 steps at most, costs 2.
- Without the original's Kirby nobody clears bit 2: he stays untouchable for ever. So with a Kirby from outside the core ends the grab at 6153 (pc = 6177) and tells of it as one touch (dl2_hazards, slot 12). Tested by tools/dl2hold.c (every boss brought to the last hit, then left alone) and tools/dl2d7.c.
- Things change between "can be inhaled" and "cannot" during their life (Kracko, Waiu, Captain Stitch, Master Green: tools/dl2kind.c). In Deluxe the stand-in must be a new one then: opening the inhale receiver of one made shut (F_INHALE with 1) reads a null pointer and ends the game without a report.
- Captain Stitch can be hit in only a third of the steps, by his own flags.
