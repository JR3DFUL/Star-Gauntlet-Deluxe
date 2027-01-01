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
**A05B ability**: FF none, 0 Burning, 1 Parasol, 2 Stone, 3 Cutter, 4 Needle, 5 Spark, 6 Ice (told apart by what they do: tools/dl2cut.c, dl2fall.c; an earlier list here had the names mixed up, the numbers were right). **A051 his form**: from the ability by table 8:6D3B (0 none, 4 Parasol, 2 the others), friend + 4 with a friend. **A071 friend**: 0 none, 1 Rick, 2 Kine, 3 Coo; A072 its health of 6.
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

## The ground under Kirby, and running him in a foreign room (src/dl2_ground.c)
His program asks for the ground at single points, by a handful of routines in bank 0; point in BC (x) and DE (y): 16EF, 1716 (floor, from above), 17A3, 17C7 (ceiling), 184E, 18D7 (sides), 1646 (what a point is, water in bit 7); 1665, 1687, 16AA, 16CD make the points from his body: FFAE-FFB3 = -7, +6, -7, +6, +13, -13.
Kinds of blocks: 1 solid, 2 only from above and DOWN drops him through, 3 only from above without that, 4 and 5 floor slopes of 45 degrees (rising to the right, to the left), 6 and 7 slopes of the ceiling, bit 7 water. Carry = there is something. Slopes of the floor are never walls or ceilings.
0:36DE = he drops through. 0:11D7 = the room's own work (scrolling, objects of the room), left out in a foreign room. 1F:4232 music. 8:73A8 he falls out of the picture. 27D4 hurts him (HL = page of what touched him). 27AD: a touch does nothing while A05D is 1 or 4, or A054 runs.
A quiet object that can be inhaled: 7:07C4 with id 12, record 3:4015; 3:2588 tests it; 2653 takes its ability. Swallowing gives it by the script 1:777F.
A051 his form: 0 nothing, 1 something in the mouth, 3 the flight as a flame (Burning on the move), 2 with an ability, 4 Parasol, 5 and on with a friend. A05B the ability: 0 Burning, 1 Parasol, 2 Stone, 3 Cutter, 4 Needle, 5 Spark, 6 Ice, FF none.
His blow's box: A05D kind (0 breathes in, 1 Burning and Stone, 2 and 3 Parasol, Needle, Spark, 4 only safe, 5 the breath of Ice, FF none), A05E/F x, A060/1 y, FFA2/FFA3 half sizes, A062 points. Shots A5-A7: +39/+3A half sizes, +4C points, +5A kind (star 1, a star of two things 6, Cutter 9). A star has 10 points, one of two things 20, the abilities 2 to 6.

## Deluxe
Water: 8c238c (land manager, point, layer) answers whether a point is water, from bit 11 of the cell in the room grid (src_mod/dx_ground.c); everything asks it (swimming, water gun, bubbles). A bit written into the grid stays for the next fight in the same room: answer there instead.
Masks (table at 159f0a0): 1 Kirby, 2 Blue, 3 Green, 4 Yellow, 5 Dedede, 9 Waddle Dee, 13 Bonkers. Faces Mahoroa1 to 4 = the places N, Y, B, G of the health display.

## Being hit (0:2588-2836), measured on the player's own ROM
- Flags +60: bit7 shots pass; bit6 the star lives on; bit5 the air puff does nothing; bit4 shots do nothing (a star still bursts); bit3 not inhalable; bit2 A05D kind 2 (parasol) does nothing; bit1 body blows (A05D kinds 1 and 3) do nothing; bit0 a touch does not end it. +61 bit6: a touch does nothing.
- Every boss goes between 2D (star and body blows count) and 3F (nothing counts: while he reels, and in some moves). Share of 3F: Mr. Shine & Mr. Bright about 60 %, Captain Stitch 4484 of 6500 steps.
- Record byte 0 of a thing = what swallowing it gives. Shine & Bright's stars 0 (Burning) and 3 (Cutter), Mr. Frosty's ice 6 (Ice), everything else of the 15 fights nothing.
- A beaten mid boss lies there with flags 00 from 65 steps after the last hit for about 244 steps and can be inhaled: Efreeti Burning, Jumper Shoot Parasol, Master Green Spark, Blocky Stone, Mr. Frosty Ice, Waiu Cutter, Captain Stitch Needle. Walking into him bursts him and costs nothing.
- Dark Matter's room: Kirby has form 0D (Rainbow Sword), no breath. B = two strokes: box +8,0 half 12x20 for 8 steps, then +18,0 half 16x16 for 12 steps; 2 points each, A05D kind 3. The orbs (object D9, flags 00) struck by any blow become the thrown-back shot (object 02 in A5-A7): 10 points.
- A star: 10 points, a bigger one 20. In Deluxe a star is 52: 5.2 of Deluxe's points are one of the original's.
- "Taken by the breath": 2611 (the thing's own script for that, then off into the mouth).
- The rooms of Efreeti, Jumper Shoot, Master Green, Blocky, Mr. Frosty and Captain Stitch have wall blocks in the picture's first and last column: Kirby walks 23..137 there, 8..152 elsewhere; Master Green's has a ceiling.
- Where Kirby starts (DB51-relative): most rooms 24; mid bosses 40; Shine & Bright 72; Nruff 88; Master Green 113.
- A thing that is struck by a body blow or bursts on Kirby runs its own script 5 (2836). Sweet Stuff's things (cd) then become a star (object 02 in A5-A7, 0E:4BD1) that flies on at the boss for 10 points: under water, where Kirby cannot breathe in, that is how he is beaten (state 0C, A05D 3 = the squirt).
- Something in the mouth = A051 is 1. A057 bit 7 only says that the last breath had caught something and stays on after it.

## Giving Deluxe's Kirby an ability
e18108 (manager = hero+544, number) makes what steers it; e19330 (manager) puts hat and weapon on him; +128 = 2, +140 = 1 before, +72 = 1 after; fa8d70 shows its name; none again: e17c50. As ebece0 does at a stage's start and e4c0cc after swallowing. Without e19330 the hand's list of models (hero+304 -> +24, +38856) is empty, Scn.Step.Hero.MintModel.BindGearRHand (76e34c) leaves its pointer (16432c8) at 0 and Scn.Step.Gobj.GearAnim.Start (778c74) reads address 38: the end of the game at the first stroke.

## Music and pauses
1F:4232 with FF ends the music (as the original does at its own start). The room mode (dl2_start_world) must call it before its music calls are left out, or the title's music (2E) plays on for ever in Deluxe's rooms. Checked by tools/dl2hush.c.
A pause of the fight is told by the controller being read 15 times without a step, never by the clock: a PC that stops for a quarter of a second is no pause. Checked by tools/dl2slip.c and by -DTEST_STALL=113.
Deluxe's own Kirby goes along unseen: his sound sources are at hero+656 (8 .. 1304 his own, from 1304 on the game's), every start of a sound goes through 10fcd98 (source, bank, name).

## Weak blows in Deluxe
A row of Deluxe's table of attacks is 56 bytes; the points are the u16 at +4, byte 9 is the class of the blow. A boss drops every blow of class 1 as long as he has health (afa2b0); everybody else takes it. Kinds 5 (10 points) and 15 (16 points) are of class 1, so blows of 1 to 3 points of the original never hurt a boss. Now kinds 193 (12 points) and 6 (16 points), both of class 2.
Class 1 is kept for what the original's bosses do not feel either: a shot of kind 0 (0:2730, flag bit 5 of the thing) and a blow of kind 2 (0:26A9, flag bit 2). Flags 2D and 3F are all a boss ever has.

## Rick, Kine and Coo (src/dl2_friends.h, src_mod/dl2_friend.c)
In the original a friend sits in the bag of a beaten enemy (object 1E, roll 4/2/3 of 9 for Rick, Kine, Coo), which opens when no other enemy has health left. Here one of them waits in every rest room of a boss run, idling by his own script (1A:449C, drawn by 0DFF) on the floor at x 10.25, left of the door; the two stands of abilities are right of it. A second Dl2 runs only him.
- Rest room: the hub sets DL1_KEEP, and the room is 27 x 15. The choice is made when a stage begins or star_leave(0) has said that a room is over; it waits up to 60 steps for the room to be known. The one he already has is never offered.
- Taken by the original's own touch question (1A:453C, asked in 0:11D7); script 2:7340 lifts him up, 26 steps. Another friend replaces the first with full health.
- A071/A072: friend 1..3 and his health 0..6. A blow takes half of it (rounded up) from A072, his own 12 (A04C) stay. At 0 the friend runs away (1:4157) and he goes on alone. Deluxe's display shows the friend's health while there is one. Nobody falls while a friend is with him: dead_check (e721e0).
- From room to room: DL2_FRIEND=1..3 and DL2_FRIEND_HEALTH=<friend A-F><own A-L>. A new run clears DL2_FRIEND (hub.c, begin_run).
- The door: with a friend Up opens it from the ground right below too (e807a0 is asked as if he stood 3 blocks higher). Jumping up works as well: 49 pixels for 48.
- Only player one: only that one gets the original program. Gooey (the original gives him for a friend one already has) is left out.
- Calls of the original's routines from outside must keep the registers of the main program; the long ones (2422, 3576, 357F) must run at 0:11D7, not at the border of a frame.
- Tests: -DTEST_FRIEND (he goes to him by himself, one after the other).

## How many of his shots count (dl2_hits.c)

- The original (0:255B) asks for his body and then for each of his three shots, one after the other, and takes the points of every one that touches in that step. It stops early only for a thing with a script of its own for a blow (word 8 of its record); in the 15 fights no thing has one. After that the struck one reels and nothing counts.
- So up close all three blades of Coo's Cutter count (6 points), from about 66 pixels on only one (2 points). Every other move has one hit per press (Rick's Cutter a second one on its way back, some 50 steps later).
- In Deluxe's rooms each shot is a part of its own (three shots and his body: four parts, as many as a contact object has). `on_pair` (0x8e7bb0) adds the points of all parts that touch in one step to the strongest one, the only one Deluxe takes the damage from.
- The struck one takes nothing more from this Kirby for `HIT_AGAIN` steps after a blow, as the reeling does in the original: Rick's Spark sends out 16 shots in 30 steps, Parasol strikes once per press. Each struck one has a time of its own, and a second player's blows count meanwhile.
- Who it is: the number at +32 of the struck one's record, given when he is made (0x8e87c0). Not the address: a new apple of Whispy's lies in the place of the last one within 44 steps.
- A blow that a boss does not feel (class 1) makes nobody reel for a real one.
- Dream Land 2's own fights run the original program and need none of this.

## His death in Deluxe's world
When Deluxe's health is at 0 the original takes its last blow through its own routine and dies its own death to its end, wherever Deluxe takes its unseen Kirby meanwhile ("dying" in dl2_walk.c).
- Length in steps: 222 (1992), 287 (1993), 288 (1995).
- Tune: Deluxe asks 10f9a90 for "_NO_SOUND" at once (e4d9cc) and 60 steps later for BGM_NOLP_DEAD1 (from efbb90, return address efbbf8). The second question is turned into the first one again, so only the original's tune is heard.
- End of the stage: Deluxe's death state e4d468 (this +8 = player, +16 = its counter); the player's parameters (+200) hold the step of the fade at +2708 and of the end at +2716, 244 steps after the death in a boss room. The counter waits right before the fade until the original is done, 400 steps at most.
- Deluxe's own death sound SE_Hero_Dead starts at step 0 from the source hero+656, 1304 (one of the game's sources): left out by its name, for player one only.
- In a fight of his own game (dl2_deluxe.c) the original dies inside the fight. When its death is over (about 287 steps) Deluxe's count goes right before the fade: no second death and no second tune, the stage is over 46 steps later.
- In the Star Allies fights he tells the fight when he ducks or slides: *_walk.c sets Deluxe's mark for ducking (Hero.StateChecker, +20) on the unseen Kirby under him, who only stands; 1 is ducking, 2 is sliding. The fight then lets blows go over him. Nowhere else is the mark touched.
