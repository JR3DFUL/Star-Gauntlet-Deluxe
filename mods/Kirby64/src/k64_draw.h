/* k64_draw.h - the drawing lists of the console of 1996 made into a picture, without its chips: first the list is read (points, light, textures, one thread), then the picture is filled in bands (any number of threads)
   Copyright (C) 2026 Star Gauntlet Deluxe contributors. SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef K64_DRAW_H
#define K64_DRAW_H
#include "k64_n64.h"
enum { DRAW_SCALE_MAX = 4 };
typedef struct Draw Draw;
/* the picture in two: a Kirby is left out, and what lies before him comes into a picture of its own (colours already times alpha; 0 = nothing) */
typedef struct { u32 model /* his model's address; 0: all in one picture */; int room /* 1: only the room's window, without the panel under it */; f32 z, near_, far_; int order, tris /* of his in this picture; with none, depth and order stay as they were */, fronts, y0, y1 /* the lines with something before him */; } DrawSplit;
Draw *draw_new(int scale); void draw_free(Draw *d);                  /* a picture of 320 x 240 times scale */
void draw_read(Draw *d, const u32 *ram, u32 list);                   /* what is to be drawn; the memory is not needed any more afterwards */
void draw_band(Draw *d, int y0, int y1);                             /* lines y0 to y1 - 1 of the picture */
DrawSplit *draw_split(Draw *d); const u32 *draw_front(const Draw *d);
const u32 *draw_picture(const Draw *d, int *w, int *h);              /* 0xAABBGGRR */
typedef struct { u32 cmds, tris, seen, states, textures, made, texels, odd; u32 odd_op[16]; u64 pixels; } DrawStats; extern DrawStats draw_stats;
#endif
