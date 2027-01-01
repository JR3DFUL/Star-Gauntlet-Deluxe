/* k64.h - a fight of Kirby 64 as a machine: the player's own game runs in it, and players from outside fight in the place of its Kirby. One step = one picture of the original, 30 a second.
   Copyright (C) 2026 Star Gauntlet Deluxe contributors. SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef K64_H
#define K64_H
#include "k64_n64.h"
enum { K64_FIGHTS = 25, K64_THINGS = 24, K64_SIDE = 32, K64_PLACES = 2 * K64_SIDE + 1 };
enum { K64_WAIT /* the fight has not begun */, K64_RUN, K64_WON, K64_OVER /* won, and the original's ending is through */, K64_STOPPED /* a mistake of ours: the machine could not go on */ };
enum { K64_FLOORS = 4 };
/* a floor of the room: through = one can jump up through it and drop down through it, else it is solid, `deep` units from its upper edge to the ceiling below it (0: not known) */
typedef struct { f32 y, sy, deep; int through; f32 roof, sroof /* the ceiling over it, and where that is to be seen; above 1e8: there is none */; } K64Floor;
/* a place on the path: what the original answers about it. sx, sy: where it is to be seen, 10 to 310 and 10 to 182 are the picture */
typedef struct { int path, ground; f32 along, x, y, z, sx, sy, unit /* so many points of the picture is one unit of the room there */; int floors; K64Floor level[K64_FLOORS] /* all that can be reached there, from above to below; y is the one that the original's Kirby would come to by walking */; } K64Place;
typedef struct { int slot, serial; f32 x, y, z, r, hp, sx, sy, sr; int touch /* it can hurt */, hit /* it can be struck: 1 by a touch, 2 by a shot */, eat /* it can be drawn in: it says so itself, and it looks for a breath */, ability /* that whoever swallows it gets, the original's number */, caught /* the original has it on its way into a mouth */; } K64Thing;
typedef struct { int who, by; f32 strength; u32 kind; } K64Hurt;
/* where somebody under water can go: his place when it was asked, the way of the path there, how far it is to the walls on both sides of his middle, and the heights of the ground below and the ceiling above him. 1e9: nothing near */
typedef struct { int ok; f32 x, z, wx, wz, back, on, low, high; } K64Free;
typedef struct {
    int number, state, sixtieths /* that this step took */; f32 hp, hp_max; int boss /* the thing that carries the bar */; f64 along /* how far the original's Kirby is from where he began, along the path */; f32 kx, ky, kz, ksx, ksy, unit; K64Place place[K64_PLACES] /* the middle one is his */;
    int nthing; K64Thing thing[K64_THINGS]; int nhurt; K64Hurt hurt[8]; u32 model; int enter /* the original's Kirby is still coming into the room: the players are where he is */; int water /* the room is under water */; struct { f32 along, up; } flow[4] /* the current that each player is in, units of the room in a step */; K64Free free[4]; int flying /* the last boss: no ground, no path; everybody flies in the picture */; int shots[4]; int pushed; f32 pulled, slid /* for the log: in so many steps the original has held or pushed its Kirby, by so much in all; so much has the room slid along the path all the same */; } K64View;
typedef struct { int up, safe; f32 x, y, z /* his feet, in the room */; f32 r, tall /* how large he is there */; int seen /* instead of x, y, z: he is at sx, sy of the picture, as far from the eye as the original's Kirby (the last boss) */, fires; f32 sx, sy; } K64One;
typedef struct { int who, slot /* the thing that is struck */; f32 strength; int ability /* the original's: 1 fire 2 stone 3 ice 4 needle 5 bomb 6 spark 7 cutter, 0 none */, shot, breath /* no blow: somebody breathes in, and this thing is before him */; } K64Strike;
typedef struct { int slot, serial, in /* it is swallowed: the original takes it away */; f32 x, y, z /* where it is, its middle */; } K64Held;      /* a thing that a player has drawn in */
typedef struct { int players; K64One p[4]; int follow /* 1: the original's Kirby is to be put where along, y say */; f64 along; f32 y; int nstrike; K64Strike strike[8]; int nheld; K64Held held[8]; } K64Told;
typedef void (*K64List)(void *user, const u32 *ram, u32 list);      /* a picture is to be drawn; the memory is only so until this returns */
typedef struct K64 K64;
u32 k64_size(void);
int k64_start(K64 *k, const u8 *rom, u32 size, int fight, K64List list, void *user);
/* from now on the sound is worked out too: every piece the original gives to its loudspeakers, a word for each pair (left above, right below), and how many pairs a second. Before the first k64_load */
typedef void (*K64Sound)(void *user, const u32 *pairs, int n, u32 rate); void k64_sound(K64 *k, K64Sound f, void *user);
int k64_load(K64 *k, int sixtieths);      /* so much further on the way to the fight -> 1: it begins */
void k64_step(K64 *k, const K64Told *told, K64View *v);
#endif
