# Kirby's Adventure (USA) (Rev 1) - how the original keeps its fights

Facts learned from the player's own ROM (786448 bytes with header, CRC-32 of the rest 5ED6F221). Addresses: bank:address, RAM without bank. No game data in here.

## Program flow
- Main loop 3F:E48C. 056A = why a room ends: 1 new room, 2 hub, 3 died, 5 cleared.
- Doors: 13:A06F -> A0EF (records of 5 bytes, pointers bank 12: 8F82 low, 90CB high); a level's boss door 13:A2B0 (level in 0558, table 13:9C4A); A2F9 = after room and place are set.
- Colours of a room: 13:A6C5 puts them at 0182, but only a fade sends them (3E:C95B). A door fades out (01A2 to FC, black); in the new room an object (14:8196) fades in while 01A2 is not 0. Whoever changes the room without a door must set 01A2 = FC, or the whole fight has the colours of the room before.
- Room variables: 055E/055F room, 0560 screen, 0561 place (y | x nibble), 0562-0565 where one comes back, 0558 level, 051C mode, 07F5 scene number (4 = way to the Wizard; 1/2/3 = ending scenes, rooms 11/13/12).
- Continue table 3D:9CAD: progress 7 -> room 0F screen 4 place 47, 8 -> room 10/0/00 with 07F5=4.
- $F4: 1 Extra Game, 2 VS Boss. Extra Game: 0596/0597 (Kirby's health now/most) = 17 (3 bars), lives 2. The healths of the bosses stay the same. Music F859, sound F826.
- Rooms 25-29, 83 ... hold harder kinds of the midbosses (type + 80; hidden arenas, door type 19).

## Objects
Slots 0-17: 1 Kirby, 2-5 what belongs to him, 6-8 his shots, 9-17 all others. Arrays (index = slot): 6050 x fraction, 6062 y fraction, 6074/6086 x, 6098/60AA y, 60E0/60F2 speed x, 6104/6116 speed y,
6128 kind, 61CA health, 61DC facing (0 right), 627E/6290/62A2 routine low/high/bank, 62C6 pose. Camera DD/DE, E0/E1 = the first row of the picture (until 2026-12-31 nes.c lost the vertical scroll, so pictures lay up to 8 lines too low).
- Make 3E:CBA2, remove D655, change routine CCA7. Kirby's own routines are in banks 14-17; a bank >= 20 = something else moves him (Bugzzy 29, Dedede 2D, scenes 36, the sword 21). 14:A24A = tumbling after a hit.
- Hit record (pointer $27, tested by 39:8000 for the object in $6E): 0/1 half width/height; 2 flags (C0 boss or midboss, 20 cannot be hit, 10 shot is not used up, C8 a touch does not harm it); 3 ability it gives;
  4 damage (8 = one bar); 5 score; 6-8 routine when inhaled; 9-11 when its health is gone; 12-14 when hit. Weapon hit 39:8396 with 0508 = damage; 85BA subtracts; 83BB touch of Kirby (840E = no touch).
- The boss' bar: 059A slot (+80 for a level's boss), 059B F0 running / FF lead-in, 059C kind.

## Abilities
Current 05E3 (FF none), clock 05E0, 0598. 14:8115 fills them at every room load from 05EA (ability), 05EB, 05EC: writing 05EA before a room is loaded gives Kirby that ability there. 39:8536 = the game's own save of them.
00 Fire 01 Spark 02 Cutter 03 Sword 04 Fireball 05 Laser 06 Mike 07 Wheel 08 Hammer 09 Parasol 0A Sleep 0B Needle 0C Ice 0D Freeze 0E Hi-Jump 0F Beam 10 Stone 11 Ball 12 Tornado 13 Crash 14 Light 15 Back Drop 16 Throw 17 U.F.O. 18 Star Rod.
Midbosses give: Poppy Bros. Sr. 13, Mr. Frosty 0D, Grand Wheelie 07, Mr. Tick-Tock 06, Bugzzy 15, Bonkers 08, Rolling Turtle 16, Fire Lion 04.

## Blocks (View.solid), measured with the original Kirby (work/t16.c)
FF, 00-02, 04-0C, 12, 23 (ladder), 24?, 26-ish, 30, 80-FF air; 0D, 17-21, 25-29, 55-62 solid; 0E, 0F, 22 (top of a ladder) carry from above; 10/11 slanted floor; 16 slanted ceiling. Only the Grand Wheelie's room has slanted blocks (one pair in each corner).

## Bosses (index = ADV_BOSS)
| no | name | where | kind | fight | health | room/screen/place |
|---|---|---|---|---|---|---|
| 0 | Poppy Bros. Sr. | 7-2 (first 1-2) | midboss | platforming | 30 | 072/0/29 |
| 1 | Mr. Frosty | 7-2 (first 1-4) | midboss | platforming | 20 | 076/0/29 |
| 2 | Whispy Woods | level 1 | boss | platforming | 60 | 008 |
| 3 | Grand Wheelie | 3-2 (first 2-2) | midboss | platforming | 25 | 0D1/0/C6 |
| 4 | Meta-Knights (11) | 2-3 | midboss | platforming | 55 together | 0B4/0/1A |
| 5 | Mr. Tick-Tock | 3-1 (first 2-4) | midboss | platforming | 25 | 0C8/0/39 |
| 6 | Paint Roller | level 2 | boss | platforming | 60 | 009 |
| 7 | Bugzzy | 3-2 | midboss | platforming | 30 | 0D2/0/39 |
| 8 | Meta-Knights (6) | 3-4 | midboss | platforming | 60 together | 0DB/0/6A |
| 9 | Bonkers | 3-5 | midboss | platforming | 27 | 0E1/0/39 |
| 10 | Mr. Shine & Mr. Bright | level 3 | boss | platforming | 45 + 45 | 00A |
| 11 | Rolling Turtle | 6-1 (first 4-4) | midboss | platforming | 30 | 03E/0/22 |
| 12 | Meta-Knights (9) | 4-5 | midboss | platforming | 54 together | 108/0/7A |
| 13 | Kracko | level 4 | boss | platforming | 60 | 00B |
| 14 | Meta-Knights (11) | 5-4 | midboss | platforming | 55 together | 124/0/49 |
| 15 | Fire Lion | 7-2 (first 5-5) | midboss | platforming | 27 | 07E/0/29 |
| 16 | Heavy Mole | level 5 | boss | platforming, the picture moves by itself | 60 | 00C |
| 17 | Meta-Knights (12) | 6-6 | midboss | platforming | 60 together | 06A/0/8A |
| 18 | Meta Knight | level 6 | boss | platforming, starts when Kirby takes the sword | 60 | 06C |
| 19 | King Dedede | level 7 | boss | platforming | 100 | 00E |
| 20 | Nightmare's Power Orb | Fountain of Dreams | boss, first form | flying, against the clock | 60 | 00F/4/47, 07F5=0 |
| 21 | Nightmare Wizard | the moon | boss, second form | platforming, Star Rod | 60 (only his body, kind 62, can be hurt) | 010/0/00, 07F5=4 |

The original Kirby's middle stays between 16 and 239 pixels from the picture's left and at least 23 from its top.
Kracko (with ADV extra bit 1): the first form breaks the floor, Kirby climbs 11 screens, the real fight is at the top. Without it the fight starts at the top.

## Found while testing in Deluxe
- Orb (20): only in this room the game keeps Kirby's height relative to the picture in the zero page ($B9/$CB = 6099/60AB minus $E0/$E1); everywhere else both are the same. The picture goes down about 0.2 pixels a frame; at 848 pixels (step ~4178) the fight is lost, whoever plays.
- Heavy Mole (16): the picture goes on by itself; who does not follow is lost (original Kirby without input: step 1124 to 1141).
- Deluxe's Kirby is moved by the game from where he was to where he is put, and a wall between stops him: no walls for the first 14 frames and for 3 after the room has been moved (open_).
- Deluxe's numbers of abilities (names at 0x15e75b8, relocated, from 0 = Normal at entry 24): 1 Sword, 2 Cutter, 3 Leaf, 5 Fire, 6 Needle, 7 Beam, 8 Spark, 9 Stone, 10 Sleep, 11 Parasol, 14 Tornado, 13 High Jump, 15 Bomb, 17 Hammer, 18 Ice, 25 Mike.
- Bugzzy (7) and Rolling Turtle (11) have touch damage 0: they take hold of Kirby. adv_hazards hands them out all the same (without a box Deluxe's Kirby could not hit them).
- A stand-in's receiver for the inhale is never opened again once it has been shut (adv_host.c, inhaling): that stopped the game every time. A new stand-in takes its place.
- In the Orb's room and in the first frames of the Wizard's the game works with Kirby's height in the picture ($B9/$CB); adv_outside keeps that difference.

Weapons, one hit each (0508 = strength in the hand, 61CA of a shot = its strength): puff 2, slide 2, Laser 3, Beam 3, U.F.O. 3, Cutter 4, Fireball 4, Wheel 4, Ice 4, Fire 5, Sword 5, Parasol 6, Freeze 6, Tornado 6, Spark 8, Needle 8, Hi-Jump 8, Star Rod 7 by the swing and 10 by its star, Hammer 10, Stone 10, Mike 10, star 10, Ball 16, Throw 18, Crash 29. Against the Orb the Star Rod's star takes 1.
After a hit a boss cannot be hit for some 30 to 100 frames (his record changes, flag 20): Poppy, Frosty, Wheelie, Tick-Tock, Bonkers, Fire Lion 34, Turtle, Bugzzy 32, Whispy 30, Shine and Bright 54, Paint Roller 55, Heavy Mole 55-61, Kracko 85-101, Dedede 91-93, the Orb none. Shots go through him then.
An ability from the start: 05EA number, 05EB state (3 Sword, 4 Hammer, 5 Parasol, 6 Star Rod, 0D U.F.O., 0E the Orb's rod, 2 all others), before a room is loaded (14:8115). Meta Knight: the sword (5) is not lost by a hit. The rod's stars: 4 pixels a frame, every 20 frames (Orb) or 11 (Wizard).
Deluxe side: an ability is put on by e18108(manager = hero+544, number), then manager+128 = 2, +140 = 1, e19330(manager) (what he wears and holds; without it the first blow with the sword stops the game: Gobj.GearAnim.Start on nothing), then the name on his display fa8d70(gauge, number). hero+140 = who he is, below 4 a Kirby.
A move of the whole room (rebase) sweeps Deluxe's Kirby through what lies between: no ground for that one step.
Lost places of the picture (feet, in pixels): Heavy Mole y < 16, y > 200, x < 16, x >= 240; the Orb y < 8.
The Orb after the win (work/t50.c): with nothing pressed the original's Kirby stays at the same height of the picture until the end, and the picture goes on down; in the other 21 fights he stands on ground from the win to the room's end, normal and Extra. Lost in the air (work/t51.c): 60 frames still, then a leap of some 50 pixels, then out of the picture. The lower end of the Orb's room has ground (work/t52.c): from about step 3570 on Kirby stands there, 889 in the room, and the picture leaves him behind.
Shine and Bright: the two are always objects 15 and 16; the bar's own object (10) only repeats the health of the one that is down, so it does not count: 60, not 90.

## The Kirby of 1993 outside of his own rooms (src/adv_ground.c, src_mod/)
The original program runs in an empty room of its own (0x90) that never scrolls and makes no enemies (051E = 0: 3F:E6F3 does nothing); its questions about the ground are answered from outside:
- 3F:EF90 what is at a point (X/$4B x, Y/$4C y; the number comes back in A at EFE4). 3F:F6FB what is at a point for one of the four measuring routines (F14D ceiling, F241 floor, F39E left, F4E2 right; number in A at F766, $11/$12 = place inside the block).
- Numbers: 00 air, 0D solid, 0E from above, DOWN drops through it, 0F from above only, 10 "/" 45 degrees, 11 "\" 45 degrees, 12 low and 13 high half rising, 14 low and 15 high half falling, 16 and 17 ceiling slopes, 22 top of a ladder, 23 ladder; + 30 the same under water. Slopes of a third do not exist: answered as 45 degrees with $11/$12 set so that the height is right.
- 05C0 to 05C7 limits of the camera, 05C8 to 05CD Kirby's own (without them he falls to his death at once).
- 0501 to 0508 the weapon of the frame: kind (FF none, 0 breathing in, 1 slide, ... 4 in his hand, 5 body, untouchable), place, half size, strength. Shots: slots 6 to 8, kind in 6200 + slot (0 star, 1 fire, 2 Cutter, 3 Laser, 5 puff, 6 Beam, 8 U.F.O.'s big one, 13 Star Rod; 4 Mike and 7 Crash strike everything in the picture), strength in 61CA + slot.
- 05E0 state (1 = mouth full), 05E1 what he does (8 climbs, 0D flies), 05E2 ability in his mouth, 05E3 ability, 05E5 being drawn in, 0597 health 0 to 2F.
- He gets an ability by his own swallowing script (18:B32E through 3E:CCA7); a thing to breathe in is a real object of his (hit record of an ordinary enemy, 630E = 22, script held by 62A2 >= 80).
- Strengths: puff 2, slide 2, water gun 2, Laser, Beam, U.F.O. 3 (big shot 25), Cutter, Fireball, Wheel, Ice 4, Fire, Sword 5, Parasol, Freeze, Tornado 6, Star Rod 7 and its star 10, Spark, Needle, Hi-Jump 8, star, Hammer, Stone, Mike 10, Ball 16, Throw 18, Crash 29. Light does nothing in a lit room; Back Drop and Throw need somebody who has been drawn in.
In Deluxe: the mask is Kirby (Blue) = number 2 in the table 159f0a0, label KirbyBlue in Omen.msbt of all 15 languages. A contact object has four parts for blows (8e72c8).

### Found late (the Kirby outside)
- Greatest falling speed: script 14:B82B switches his weight off; whoever puts him somewhere must keep the speed (6105/6117), or he hangs.
- Back Drop / Throw: weapon kind 3 (0501 = 3) takes hold; the thing's hit record bytes 15..17 name its own script for that (common one 16:A9CE); held = shot type 11 (10 points), thrown = type 9 (18 points).
- In Deluxe's rooms (src_mod/adv_hits.c): that breath (kind 3, 1 point) is no blow, no boss of the original loses anything by it; the thing in his hands is one (10), and so is the thrown one (18). For one step after the catch the thing lies outside of everything: left out. The ball (16) takes nothing from Whispy Woods while it only touches the trunk, the Wheel (4) does: so in the original too.
- An ability taken: the original stops all other things in the list 6032/613A for about 64 steps (3E:DFE5 sets 80 in 62A2, 3E:DFFB takes it away). A star on its way stands still for so long. Its own way, stays.
- Music: every room chooses by itself on the way in (F859, seen 12 steps after the start: 0C bosses and knights, 14/32/2A minibosses). FF ends it: used once when the world mode starts, or the piece from the start of the game would play on in Deluxe's rooms.
- Deluxe's unseen Kirby: sound sources hero+656, 8 .. 1304 his own; silent through 10fcd98 while the original's walks (adv_walk.c) or fights (adv_deluxe.c).
- Pause in a fight: counted by controller reads without a step (15), not by the clock.
- On Landia (Deluxe's fight "Lor EX & Magolor", room 427): level ground at a height that is not a whole block is unknown to the original, he falls without end in it. adv_world_ride gives him a floor of his own (gorgx/gorgy = the ground's origin) and only moves his place outside (orgx/orgy).

## Weak blows in Deluxe
A row of Deluxe's table of attacks is 56 bytes; the points are the u16 at +4, byte 9 is the class of the blow. A boss drops every blow of class 1 as long as he has health (afa2b0); everybody else takes it. Kinds 5 (10 points) and 15 (16 points) are of class 1, so blows of 1 to 3 points of the original never hurt a boss. Now kinds 193 (12 points) and 6 (16 points), both of class 2.
Class 1 is kept for what the original's bosses and mid bosses do not feel either (flags C0 of the hit record): the puff (shot 5, 39:80E0), the slide (1, 39:8366) and 6 (39:83A7). The water gun (type 4 in his hand, 2 points) does count there (39:8390).

## Where he gets the abilities Deluxe does not have
Found by letting the original run through 107 screens, and by beating every mid boss and swallowing him with its own Kirby. Object numbers: Fireball 17 and Fire Lion, Laser 16, Wheel 36 and Grand Wheelie, Freeze 3B and Mr. Frosty, Ball 2D, Light 37, U.F.O. 28, Back Drop only Bugzzy, Throw only the Rolling Turtle, Star Rod 42 (last fights).
- Beaten mid bosses (H1): one lies there for 310 to 360 frames, then he is gone. Vanished in the mouth, 05E0 = 1 after 14 frames, the ability after DOWN. adv_deluxe.c keeps the ability after the win too, and the fight waits while he breathes one in or has him in his mouth (at most 20 s).
- The turtle's room has water on the floor (block 30): there B is the water gun (05E1 = 0C, breathing is 09). Nobody could breathe him in there in the tests.
- Rest rooms (H2, src/adv_idle.c, src_mod/adv_wait.c): in 16 of 21 rooms one creature waits at x 8.75, odds 4 Laser, 4 Ball, 4 Light, 3 Throw (the beaten turtle), 1 U.F.O. A second Adv goes to a room where the original has it (Adv.visit) and writes down what the original draws, until it repeats; that takes about half a second in a thread of its own. The core has no state outside of Adv, so two can run at once.
- It is offered to the original Kirby by adv_world_offer: pulled, swallowed and given by the original's own routines; it hurts nobody. With an ability he has to let go of it first (SELECT), as in the original.
- Only player one gets the original program, so a creature of 1993 and a friend of 1995 are never there together; their places are apart all the same.
- Tests: -DTEST_WAIT (he goes there and swallows it, one after the other).

## His death in Deluxe's world
When Deluxe's health is at 0 the original takes its last blow through its own routine and dies its own death to its end, wherever Deluxe takes its unseen Kirby meanwhile ("dying" in adv_walk.c).
- Length in steps: 222 (1992), 287 (1993), 288 (1995).
- Tune: Deluxe asks 10f9a90 for "_NO_SOUND" at once (e4d9cc) and 60 steps later for BGM_NOLP_DEAD1 (from efbb90, return address efbbf8). The second question is turned into the first one again, so only the original's tune is heard.
- End of the stage: Deluxe's death state e4d468 (this +8 = player, +16 = its counter); the player's parameters (+200) hold the step of the fade at +2708 and of the end at +2716, 244 steps after the death in a boss room. The counter waits right before the fade until the original is done, 400 steps at most.
- Deluxe's own death sound SE_Hero_Dead starts at step 0 from the source hero+656, 1304 (one of the game's sources): left out by its name, for player one only.
- In a fight of his own game (adv_deluxe.c) the original dies inside the fight. When its death is over (about 287 steps) Deluxe's count goes right before the fade: no second death and no second tune, the stage is over 46 steps later.
- In the Star Allies fights he tells the fight when he ducks or slides: *_walk.c sets Deluxe's mark for ducking (Hero.StateChecker, +20) on the unseen Kirby under him, who only stands; 1 is ducking, 2 is sliding. The fight then lets blows go over him. Nowhere else is the mark touched.
