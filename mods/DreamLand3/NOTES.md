# Dream Land 3: where the parts come from

Everything the player sees and hears is made on their own PC from their own ROM. No game data is in this folder.

| File | Origin |
|---|---|
| `dsp_table` in `src/dsp.h` | The sound unit's table for the points between two samples is worked out at the start and lies nowhere as numbers. **Formula and constants are those of the emulator ares** (`ares/sfc/dsp/gaussian.cpp`), ISC licence, (c) 2004-2025 ares team, Near et al. ISC is compatible with GPL-3.0; its notice stands below and in `src/gauss_LICENSE.txt`. |
| `src/cpu65.h` | Written for this project. Lengths, cycles and flags checked against the table at 6502.org (65C816 opcodes) with a second model of our own. |
| `src/spc.h` | Written for this project. Cycles and flags checked against wiki.superfamicom.org (SPC700 reference) with a second model of our own. The console's 64 bytes of start program are not included; `spc_boot` does their job. |
| `src/dsp.h` | Written for this project, apart from the table above. Rates and clock offsets checked on 2026-12-31 against snes.nesdev.org ("DSP envelopes"): the same. |
| `src/ppu.h`, `src/snes.c` | Written for this project. Checked against snes.nesdev.org (PPU registers), problemkaputt.de (fullsnes) and wiki.superfamicom.org (SA-1). |

No emulator's source file was open while these files were written, but the author (Claude) knows such programs from training. The ares formula was recognised afterwards, by comparing.

## His death
When Deluxe's health is at 0 the original takes its last blow through its own routine and dies its own death to its end, as in Dream Land 2 ("dying" in src_mod/dl3_walk.c; the hooks 10f9a90, e4d468 and 10fcd98 are explained in ../DreamLand2/NOTES.md).
- It is over when the original wants to leave the room (39c1): then its tune has ended, 190 to 260 pictures after the last blow. Gooey alone never makes the original leave: 240 pictures, as long as his sound.
- In a fight of the original's own (src_world/dl3_deluxe.c) the original dies inside the fight; after it Deluxe's count goes right before its fade, without a second tune.

## Notice for the formula of the table

The formula in dsp_table (src/dsp.h) is that of ares (https://github.com/ares-emulator/ares,
ares/sfc/dsp/gaussian.cpp; that file names no other author). Read on 2026-12-31. Its licence (ISC):

Copyright (c) 2004-2025 ares team, Near et al

Permission to use, copy, modify, and/or distribute this software for any purpose
with or without fee is hereby granted, provided that the above copyright notice
and this permission notice appear in all copies.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES WITH
REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND
FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY SPECIAL, DIRECT,
INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS
OF USE, DATA OR PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER
TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF
THIS SOFTWARE.
- In the Star Allies fights he tells the fight when he ducks or slides: *_walk.c sets Deluxe's mark for ducking (Hero.StateChecker, +20) on the unseen Kirby under him, who only stands; 1 is ducking, 2 is sliding. The fight then lets blows go over him. Nowhere else is the mark touched.

## A blow in two parts (1 January 2027)
The fights of older games take a blow's points from Deluxe's Kirby in two steps that follow each other. The original takes the blow it was told of up to several steps later (an unseen enemy touches him). In the step between, his health was set to his share without the blow still on its way, so with the last points he died while Deluxe's Kirby still had 5. Now the blow is added as long as it is on its way (dl.hurt). The other three originals take it in the same step.

## Land at any height (1 January 2027)
The original knows whole blocks, its twelve slopes and the added thirds. Land between (the rooms of Kirby 64) becomes the nearest of these, up to half a block off. While he stands, he is shown at the land's own height (lift in dl3_walk.c); in the air the difference goes back to 0 by a tenth of a block a step. Without such land in the room it is 0.
