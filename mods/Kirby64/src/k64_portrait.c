/* k64_portrait.c - used when the mod is made, on the player's PC and from the player's own ROM: each boss in his room for the "up next" display of the rest rooms. The original's program plays the beginning of the fight;
   taken is a real moment of it in which he is well to be seen, without Kirby. What comes out is game data and stays on that PC.
   Copyright (C) 2026 Star Gauntlet Deluxe contributors. SPDX-License-Identifier: GPL-3.0-or-later */
#include "k64.h"
#include "k64_draw.h"
int _fltused;
void *memcpy(void *d, const void *s, unsigned long long n) { void *r = d; __asm__ volatile("rep movsb" : "+D"(d), "+S"(s), "+c"(n) : : "memory"); return r; }
void *memset(void *d, int c, unsigned long long n) { void *r = d; __asm__ volatile("rep stosb" : "+D"(d), "+c"(n) : "a"(c) : "memory"); return r; }
int memcmp(const void *a, const void *b, unsigned long long n) { const u8 *x = a, *y = b; for (; n--; x++, y++) if (*x != *y) return *x < *y ? -1 : 1; return 0; }
__declspec(dllimport) void *VirtualAlloc(void *, u64, u32, u32); __declspec(dllimport) int VirtualFree(void *, u64, u32);
void *k64_room(unsigned long long n) { return VirtualAlloc(0, n, 0x3000, 4); } void k64_give_back(void *p) { if (p) VirtualFree(p, 0, 0x8000); }
enum { SCALE = 3, WIDE = 320 * SCALE, HIGH = 240 * SCALE, L = 10 * SCALE, T = 10 * SCALE, R = 310 * SCALE, B = 182 * SCALE /* the room's window; under it is the original's own panel */, STEPS = 900 };
static Draw *dr; static int drawn, want; static u32 keep[HIGH][WIDE]; static K64View v; static K64Told none;
static void list_(void *u, const u32 *ram, u32 list) { (void)u; if (!want) return; DrawSplit *c = draw_split(dr); c->model = ram[(0x800df4d0 & 0x3fffff) >> 2]; c->room = 1; draw_read(dr, ram, list); drawn = 1; }
/* out: w x h points, 0xAABBGGRR; the boss stands at about two thirds of the width. -> how many points of it are one of the original's times 100; 0 = not done */
__declspec(dllexport) int k64_portrait(const u8 *rom, u32 size, int fight, u32 *out, int w, int h) {
    if (fight < 0 || fight >= K64_FIGHTS) return 0; K64 *k = k64_room(k64_size()); dr = draw_new(SCALE); if (!k || !dr || !k64_start(k, rom, size, fight, list_, 0)) return 0; want = 0; int i = 0; while (!k64_load(k, 60) && i < 600) i++;
    f32 best = 1e9f, last = 1e9f, bx = 160, by = 100, br = 60; if (i < 600) for (i = 0; i < STEPS && !(best < 24 && i > 90) && !(i > 300 && best < 1e7f); i++) {
        want = last < best - 4 || i == 60; drawn = 0; k64_step(k, &none, &v); if (v.state > K64_RUN) break; last = 1e9f;
        /* what has the most health, all together if there are several; the thing that carries the bar is often none that is to be seen */
        f32 most = 0, a0 = 999, a1 = -999, b0 = 999, b1 = -999; for (int j = 0; j < v.nthing; j++) if (v.thing[j].hp > most) most = v.thing[j].hp; for (int j = 0; j < v.nthing; j++) { const K64Thing *t = &v.thing[j]; if (most <= 0 || t->hp < most) continue; if (t->sx - t->sr < a0) a0 = t->sx - t->sr; if (t->sx + t->sr > a1) a1 = t->sx + t->sr; if (t->sy - t->sr < b0) b0 = t->sy - t->sr; if (t->sy + t->sr > b1) b1 = t->sy + t->sr; }
        const int ok = a1 > a0 && a0 > 8 && a1 < 312 && b0 > 4 && b1 < 200; const f32 cx = (a0 + a1) / 2, cy = (b0 + b1) / 2, half = (a1 - a0 > b1 - b0 ? a1 - a0 : b1 - b0) / 2; if (i >= 20 && ok) last = (cx > 190 ? cx - 190 : 190 - cx) + (cy > 100 ? cy - 100 : 100 - cy) * .7f;
        if (!drawn) continue; draw_band(dr, T, B); if (last < best) best = last, bx = cx, by = cy, br = fight == 8 ? 60 : half; else if (best > 1e8f) best = 1e7f; else continue; int a, b; const u32 *p = draw_picture(dr, &a, &b), *f = draw_front(dr); const DrawSplit *c = draw_split(dr);
        for (int y = T; y < B; y++) for (int x = L; x < R; x++) { u32 q = p[y * WIDE + x], s = c->model && c->fronts && y >= c->y0 && y < c->y1 ? f[y * WIDE + x] : 0, cover = s >> 24, r = 0; for (int z = 0; z < 24; z += 8) { u32 n = (s >> z & 255) + (q >> z & 255) * (255 - cover) / 255; r |= (n > 255 ? 255 : n) << z; } keep[y][x] = r; } }
    draw_free(dr); k64_give_back(k); if (best > 1e8f) return 0;
    f32 high = br * 2.6f; if (high < 60) high = 60; if (high > 300.f * (f32)h / (f32)w) high = 300.f * (f32)h / (f32)w; const f32 per = high * SCALE / (f32)h; /* points of ours to one that comes out */ f32 x0 = bx * SCALE - per * (f32)w * .66f, y0 = by * SCALE - per * (f32)h * .5f;
    if (x0 > R - per * (f32)w) x0 = R - per * (f32)w; if (x0 < L) x0 = L; if (y0 > B - per * (f32)h) y0 = B - per * (f32)h; if (y0 < T) y0 = T;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { f32 a = x0 + per * (f32)x, b = y0 + per * (f32)y, sum = 0, c[3] = {0}; for (int r = (int)b; (f32)r < b + per; r++) for (int q = (int)a; (f32)q < a + per; q++) { f32 l = (f32)q > a ? (f32)q : a, m = (f32)q + 1 < a + per ? (f32)q + 1 : a + per, o = (f32)r > b ? (f32)r : b, n = (f32)r + 1 < b + per ? (f32)r + 1 : b + per, g = (m - l) * (n - o); if (g <= 0) continue; u32 t = keep[r < B ? r : B - 1][q < R ? q : R - 1]; sum += g; for (int z = 0; z < 3; z++) c[z] += g * (f32)(t >> (8 * z) & 255); }
        u32 t = 0xff000000u; for (int z = 0; z < 3; z++) t |= (u32)(sum > 0 ? c[z] / sum + .5f : 0) << (8 * z); out[y * w + x] = t; }
    return (int)(100 * SCALE / per); }
