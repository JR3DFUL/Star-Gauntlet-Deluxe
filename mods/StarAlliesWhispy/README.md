# Star Allies' Whispy Woods in Deluxe

A code mod: Star Allies' own Whispy Woods fight runs inside Deluxe. His original script files are read from your own Star Allies
dump and run unchanged (`src/mint_vm.c`); `src/sa_host.c` is the engine side they expect; `src/star_whispy.c` connects both to Deluxe.

Two extras, off unless asked for:

- `--friend`: player two is Star Allies' Parasol Waddle Dee, run by his own scripts (`src/hero_host.c`, `src/friend.c`). He and Kirby can help each other up.
- `--story`: the fight as in the story. Hold X to raise a Friend Heart, let go to throw it. If it reaches Whispy while he cries, he makes friends and food rains down
  (`src/heart.c`, `src/gift.c`).

Built with `DEFS=-DYGGY`, the same source gives Yggy Woods (needs his own room and models, made with `SA_BOSS=yggy`).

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
| `fx_table.h` | `tools/fx_table_by_file.py` |
| `hero_auto.h` | `tools/heroauto.py` |
| `light.bin` | `tools/port_light.py` |
| `aura_curve.h`, `blur_curve.h`, `fruit_curve.h` | no script in this folder yet; each file's first line or the include names the animation it is read from |
| `names.txt`, `anims.txt` | no script in this folder yet |
| `romfs/` (models, pictures, effects, sound) | the `port_*.py` tools and `render_se.py` |

## Limits

- Made for the base game 1.0.0 of Deluxe.
- The paths `C:\Games\StarAllies` and `C:\Games\KirbyRedream` are fixed in the source and the tools.
- `tools/port_effects.py` needs a few helper scripts that are not in this folder yet.
- So another PC cannot build the whole mod from this folder alone yet.
- Not carried over: the countdown over a fallen player, the picture effects and scoring of picked-up items, a use for the puzzle pieces, Waddle Dees as friends,
  and the victory dance (Deluxe takes over when the dark heart has left).
