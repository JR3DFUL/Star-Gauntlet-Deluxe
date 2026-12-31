# Kirby's Dream Land in Deluxe

Work in progress. The original Game Boy program of Kirby's Dream Land runs live, from your own copy of the game, inside a code mod for
Kirby's Return to Dream Land Deluxe. Nothing of its fights or of Kirby's moves is rebuilt by hand.

Two ways to mix the games:

- **3D characters in the 2D level**: the original Whispy Woods fight, shown as a flat level without perspective, played with Deluxe's Kirby or with the original one.
- **The 2D character in the 3D world**: the original Kirby walks through Deluxe's own rooms. The original program moves him on Deluxe's ground.

His pixels can be shown as a flat sprite, extruded to a slab, or as voxels.

Nothing in this folder comes out of a game file. You need your own copy of both games: Kirby's Dream Land (USA, Europe), 262144 bytes, CRC32 40f25740.
Never commit a `.gb` file or anything made from one.

| Path | What it is |
| --- | --- |
| `src/` | the small Game Boy core (`gb.c`) and what the outside can see and do (`dl1.h`, `dl1.c`, `dl1_world.c`) |
| `src_dx/` | pixel pictures as solid things in Deluxe's 3D scene, and a camera without perspective |
| `src_world/` | the original Whispy Woods fight played with Deluxe's Kirby (`host/`: the part of the Star Allies mod it shares) |
| `src_mod/` | the original Kirby in Deluxe's world, Deluxe's ground, the sound player |
| `start_dreamland_test.py` | the starter |
| `tools/` | tests of the core without Deluxe |
