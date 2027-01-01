# Kirby 64: where the parts come from

Everything the player sees and hears is made on their own PC from their own ROM: the original's program runs in a small
machine of our own, its pictures are drawn and its sound is worked out while the fight is played. No game data is in this folder.

| File | Origin |
|---|---|
| `src/k64_n64.c`, `src/k64_n64.h` | The machine. Written for this project from the public description of the console. |
| `src/n64_sound.h` | The console's second processor, as far as the game's own sound program needs it. That program comes from the player's ROM. Written for this project; its vector operations were compared in tests with the vector unit of N64ModernRuntime (which has it from the emulator ares, ISC licence): no difference in 200,000 random cases for each. No code was taken. |
| `src/k64.c`, `src/k64_out.h` | The fights and the players from outside. The way straight to a boss and the guards of the rooms: what HALBERD's "Boss Battles Mode Extended" found out. Which lists the original keeps of bodies, strikes and shots: HALBERD's co-op mod. HALBERD is GPL-3.0-or-later, (C) 2026 HALBERD contributors. |
| `src/k64_draw.c`, `src/k64_fill.h` | The drawing. Written for this project. Where the public description leaves a rule open, the one of RT64 was followed (MIT licence, below). |
| `src/k64_ground.h`, `src/k64_place.h`, `src_dx`, `src_world` | Written for this project. |
| `src_world/host` | From `mods/StarAlliesWhispy` and `mods/DreamLand3` of this project. |
| `src_world/k64_snd.c` | After `mods/DreamLand3/src_world/dl3_snd.c` of this project. |

## What differs from the original, and why

- **The last boss** is fought flying. The original keeps one list for all shots, with room for ten, and its program stops
  when it is full. So each player has four shots on the way at once with one or two players, and two with three or four.
- **Miracle Matter** feels in each of his seven forms only that form's ability, or a piece of that form spat back at him. Both
  are the original's rule. A star that a player makes from a swallowed piece counts as its ability, in this fight only.
- **Several players:** the original has one Kirby. It goes where the first living player goes, unseen, and the original's
  camera follows it. The bosses keep their health.
- **Who is struck** is asked from the original for each player. Deluxe would also let a player lose health who only stands
  beside the one that is struck. So before the game answers the blows of a frame, those
  that are meant for somebody else are taken out of the player's list (Dream Land's `host/near.h`), unless the original
  touches them as well. Should Deluxe take something all the same, it is given back at once.
- **Deep rooms:** some of the original's rooms go down further than Deluxe's room does. When somebody comes near the lower edge, the
  whole room with everybody in it is moved up by whole blocks, and down again later. On the screen nothing jumps.
- **The way to a boss:** each fight begins in the boss's room. The scenes that the story shows before it are left out. Adeleine's
  paintings and the two parts of King Dedede come in the original's order and time, from its own program.
- **The music and sounds** are the original's. They are played about a tenth of a second after the picture, and their pitch is
  up to two thousandths off, so that they keep step with the PC's own clock.

## RT64's licence

RT64 (https://github.com/rt64/rt64):

    MIT License

    Copyright (c) 2024 RT64 Contributors

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all
    copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.
