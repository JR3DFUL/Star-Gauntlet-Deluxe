# Star Allies' Whispy Woods in Deluxe

A code mod: Star Allies' own Whispy Woods fight runs inside Deluxe. His original script files are read from your own Star Allies
dump and run unchanged (`src/mint_vm.c`); `src/sa_host.c` is the engine side they expect; `src/star_whispy.c` connects both to Deluxe.

Two extras, off unless asked for:

- `--friend [dee|joe]`: player two is a Star Allies character, run by his own scripts (`src/hero_host.c`, `src/friend.c`): Parasol Waddle Dee (also when no name is given) or
  Knuckle Joe. The list is `src/cast.h`. He and Kirby can help each other up; a countdown shows how long that is still possible (`src/ui.c`).
- `--story`: the fight as in the story. Hold X to raise a Friend Heart, let go to throw it. If it reaches Whispy while he cries, he makes friends and food rains down
  (`src/heart.c`, `src/gift.c`). The hearts work in the arena too, which is different from Star Allies: it is a way to get health for those who know it.

Build the version to play with `DEFS=-DSHIP`: it leaves out what only tests use. With `-DYGGY` added, the same source gives Yggy Woods (needs his own room and models, made with `SA_BOSS=yggy`; `../StarAlliesYggy` has the starter).

Nothing in this folder comes out of a game file. You need your own dumps of both games. Everything made from them stays on your PC.

## Files

| Path | What it is |
| --- | --- |
| `src/` | the DLL's source |
| `tools/` | converters that turn files of your Star Allies dump into files Deluxe can load |
| `build.sh` | builds `star_whispy.dll` (Git Bash; set `LLVM` and `GEN`, see the file) |
| `start_whispy_test.py` | starts the game with the mod on; needs `../StarGauntletDoorTest` beside it |

## Made from the game, never commit

| File | Made by |
| --- | --- |
| `fx_anim.h` | `tools/anim_fx.py` |
| `fx_table.h`, `fx_table_yggy.h`, `fx_rows_ability.h` | `tools/fx_table_by_file.py` |
| `hero_auto.h` | `tools/heroauto.py` |
| `light.bin` | `tools/port_light.py` |
| `aura_curve.h`, `blur_curve.h`, `fruit_curve.h` | no script in this folder yet; each file's first line or the include names the animation it is read from |
| `anims.txt` | `tools/tools_anims.py` (new lines); `tools/make_anims.py` corrects the lengths of a finished list |
| `names.txt` | no script in this folder yet |
| `data/vib.bin` (shakes of the controllers) | `tools/vib.py` |
| `romfs/` (models, pictures, effects, sound) | the `port_*.py` tools and `render_se.py` |

## Limits

- Made for the base game 1.0.0 of Deluxe.
- The paths `C:\Games\StarAllies` and `C:\Games\KirbyRedream` are fixed in the source and the tools.
- `tools/port_effects.py` needs a few helper scripts that are not in this folder yet.
- So another PC cannot build the whole mod from this folder alone yet.

## Notes
- Ground that moves: the floors of Pon & Con's room let a player through from below (shape 26 and up in the scripts). They are no wall, so the code that keeps Kirby out of a tree's trunk (carried_ground) passes them over. No other fight's scripts make such floors.
- Names with numbers: the scripts put names together with "%02d", for the five pillars of Pon & Con's room and for the places of King Dedede's fruit, L01 to L47. FixedString.FromFormat fills up with zeros, as the original does; without them the pillars and the first nine fruits are not found.
- From where a box counts: a box the scripts give without a bone hangs on its owner's place itself, which is his feet, and not on his middle. The original's program makes its node from GObj.Location (sa 195bd0, 247a5c, 24650c: kind 1) and asks that for pos() in every step (158710 calls 61718; the middle would be 61758). The round body everybody gets who sets none is different: the program puts the middle into that one itself (195bdc to 195c40). Until this was read, every such box was added to the middle and lay too high: by 1.0 at Whispy Woods, Yggy, Pon & Con and King Dedede's first phase, by 1.2 at the three sisters, by 0.5 at Meta Knight's body. A single star on the ground passed beneath Pon and Con. Checked against the models: every point of King Dedede in his standing pose lies from 0.01 to 2.04 over his feet, his box from 0 to 2; the sisters' from 0.05 to 2.83, their box from -0.25 to 2.75. BOX_X and BOX_Y (sa_host.c) are the one place for it; everything that reads boxes uses them (areas, sub_areas, sub_meet, led_strike, strikes, friend_strikes). A box on a bone or on another place has been worked out by boxes_follow and is kept from the middle, so its place is the same as before. The boxes of Kirby's own abilities are left as they were.
- How big a player is for blows (players.c hero_body, hero_host.c body_box): as in Scn.Step.Hero.BodyCollSizeSetting, over his feet: standing 0.1 to 0.8 high and 0.7 wide; ducking and sliding 0.025 to 0.225 high and 0.6 wide; Crash's charge and the spider's cocoon have sizes of their own. Before, everybody counted as a circle of 0.4 around 0.5, so ducking and sliding helped against nothing. Deluxe's players duck when Deluxe itself gives them the small shape; the Kirbys of older games say it with Deluxe's mark for ducking (1 ducking, 2 sliding), which their *_walk.c sets in these fights only; the friend's own scripts ask for their size (BodyCollSizeCtrl).
- Hermite curves (Math.HermiteMaxToMin, MinToMax, MinToMin): the original's formulas (sa 731a4, 73174, 73144), which have no limit to 0..1.
- A player turned against the others (tempt.c): Void's ring of friends and Morpho's dance do it (blow types 26 and 27), to everybody but player one, whom the original's program refuses (sa 221c08). 80 frames he turns round himself, then the original's own script Hero.TemptedBrain presses his buttons: towards the first player, a jump now and then, an attack every 90 to 150 frames. His blows strike the other players with strength 4, and theirs strike him. He gets free by pressing (30 for each new press, 3 less for each frame without one, 600 are enough), by a friend's heart, when he goes down and when the boss is beaten. Where the blows of Deluxe's players are is read from Deluxe's own collision list (rounded lines). A sign over his head tells him to press; it is the one Deluxe shows when a player is caught (Info.HeroPanel.helpShake*), the twin of the original's helpRotateStick*. He is coloured as the original's script says (Common.FlashScriptTempted). A friend's heart brings him to himself in the original's short scene (recover.c: Common.StateRecoverTemptationPre, StateRecoverTemptation): everything else stands still, the picture behind him goes dark, he cheers, and nothing hurts him for 30 frames after it. Shaking the controller itself, which counts 10 in the original, does not count here.
- Stomach ache (ache.c): some things cost health when they are swallowed and gave no ability (Vacuum.Receiver.setDamageSource): Yggy Woods' cherries (Whispy himself never throws any) and King Dedede's food 2, Void's spell 7. Deluxe has nothing like it, so the original's own Hero.Common.StateStomachache runs in the player's ghost, for 30 steps. Spat out, they cost nothing.
- Blows on the others (body_own.c): each of them asks the game for the first blow that hurts a boss (dx afa2b0), as Deluxe's living boss does. A touch is a blow of a lower class and costs them nothing; the original's hero has no such blow either.
- Models made by a script (GModel, such as the mages in the last room, each with one of three hairs): a smaller record than one of the things. Hidden parts have places of their own there (boss_host.c hidden_of, sa_host.c mesh_show; boss_pic.c gm_parts takes them to the picture), and its colours are forgotten when the record is used again and when the room ends. Code that wants an Obj has to ask is_gm first. Every table with places "in use" has to be freed in sa_reset or wait_begin: a room can end in the middle of a script, and then nobody gives them back.
- Guard and ability (guard.c, guard2.c): each attack of a boss says how much of it a guard lets through (setGuardBreakRate: 0, 0.1, 0.2 or 1, the last one means that a guard does not count) and whether it takes the ability away (setDenudeLv). What an attack does not set comes from the character's root setting, and that from the default of its kind: a boss's body has strength 5, level 0 and rate 0, its strikes 7, level 1 and 0.1; a weapon's body and strikes 7, level 1 and 0. Before, one fixed rate stood for all of them. The strength is turned into Deluxe's health first and then cut by the guard; Deluxe's least loss of 1 stays, if the rate is not 0. The Kirbys of older games keep their own rules.
- Shaking controllers (vib.c, tools/vib.py): the original's shakes, started by its own scripts, played through Deluxe's own player for them. The setup puts them into `data/vib.bin`.
