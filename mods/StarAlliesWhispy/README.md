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
| `romfs/` (models, pictures, effects, sound) | the `port_*.py` tools and `render_se.py` |

## Limits

- Made for the base game 1.0.0 of Deluxe.
- The paths `C:\Games\StarAllies` and `C:\Games\KirbyRedream` are fixed in the source and the tools.
- `tools/port_effects.py` needs a few helper scripts that are not in this folder yet.
- So another PC cannot build the whole mod from this folder alone yet.

## Notes
- Ground that moves: the floors of Pon & Con's room let a player through from below (shape 26 and up in the scripts). They are no wall, so the code that keeps Kirby out of a tree's trunk (carried_ground) passes them over. No other fight's scripts make such floors.
- Names with numbers: the scripts put names together with "%02d", for the five pillars of Pon & Con's room and for the places of King Dedede's fruit, L01 to L47. FixedString.FromFormat fills up with zeros, as the original does; without them the pillars and the first nine fruits are not found.
