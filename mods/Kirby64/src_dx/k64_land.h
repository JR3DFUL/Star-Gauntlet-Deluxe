/* k64_land.h - the original's ground in Deluxe at any height. Deluxe has land that moves: a manager with 64 numbered groups of blocks, each with a place of its own and the step it makes in this frame; the game's own map check carries, stops and
   lifts everybody on it. Which functions and numbers: StarAlliesWhispy/src/land.c, where it was found. Here every run of columns with the same height is one group. Included after pix.c.
   Copyright (C) 2026 Star Gauntlet Deluxe contributors. SPDX-License-Identifier: GPL-3.0-or-later */
enum { LA_NEW, LA_PUT, LA_FUNCTIONS, LA_MOST = 60, LA_DEEP = 8 /* at most so many blocks from the upper edge down */ }; static const u32 la_at[LA_FUNCTIONS] = {0x8c30e4, 0x8c37f0}; static ImportFn la_f[LA_FUNCTIONS];
#define LA_SAME .012f      /* columns no further apart than this are one piece */
static struct { u64 g; int x, w, deep, through; f32 y; int seen; } la_[LA_MOST]; static u64 la_man; static struct { int made, moved, gone, none; } la_stats;
static void la_through(Ctx *c, void *u) { la_f[(int)(u64)u](c); }
static void la_start(const KirbyModApi *a) { for (int i = 0; i < LA_FUNCTIONS; i++) if (!a->hook(DXG + la_at[i], la_through, (void *)(u64)i, &la_f[i])) a->log("k64: land, function %d not found\n", i); }
static void la_call(Ctx *c, int k, u64 a0, void *a1) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = a0; c->x[1] = (u64)a1; la_f[k](c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }
static void la_off(int i) { u64 g = la_[i].g; if (g) DXAT(g, 36, u8) = 0, DXAT(g, 37, u8) = 1, la_stats.gone++; la_[i].g = 0; }
static void la_all_off(void) { for (int i = 0; i < LA_MOST; i++) la_off(i); la_man = 0; }
/* a new room: the old groups went with it */
static void la_forget(void) { for (int i = 0; i < LA_MOST; i++) la_[i].g = 0; la_man = 0; }
static u64 la_manager(void) { u64 m = px_hero ? px_peek(px_hero + 368) : 0, a = m ? px_peek(px_peek(px_peek(m)) + 280) : 0; return a ? a + 32 : 0; }
/* a floor of one column: through = one can jump up through it and drop through it with Down (shape 39 of Deluxe's own), else solid and so many blocks deep */
typedef struct { int x; f32 y; int deep, through, used; } LaColumn;
/* once a frame: all floors of all columns, from left to right. Neighbours of the same height and kind are one piece. A piece that goes on takes those with it who stand on it, unless it jumps by more than a block */
static void la_ground(Ctx *c, LaColumn *p, int n) {
    u64 man = la_manager(); if (!man) return; if (la_man != man) { la_forget(); la_man = man; } for (int i = 0; i < LA_MOST; i++) la_[i].seen = 0; for (int i = 0; i < n; i++) p[i].used = 0;
    for (int a = 0; a < n; a++) { if (p[a].used || p[a].x < 0) continue; int w = 1, deep = p[a].deep, k = -1; f32 lo = p[a].y, hi = lo; p[a].used = 1; for (int b = a + 1; b < n && p[b].x <= p[a].x + w && w < 40; b++) { if (p[b].used || p[b].x != p[a].x + w || p[b].deep != deep || p[b].through != p[a].through) continue; f32 l = p[b].y < lo ? p[b].y : lo, h = p[b].y > hi ? p[b].y : hi; if (h - l > LA_SAME) continue; lo = l; hi = h; p[b].used = 1; w++; }
        f32 top = hi, near = 1.5f; for (int i = 0; i < LA_MOST; i++) if (la_[i].g && !la_[i].seen && la_[i].x == p[a].x && la_[i].w == w && la_[i].deep == deep && la_[i].through == p[a].through) { f32 d = la_[i].y - top; if (d < 0) d = -d; if (d < near) near = d, k = i; }
        if (k < 0) { for (int i = 0; i < LA_MOST && k < 0; i++) if (!la_[i].g) k = i; if (k < 0) { la_stats.none++; break; } u64 g = 0; for (int i = 0; i < 64 && !g; i++) { u64 t = px_peek(man + 32 + 8 * (u64)i); if (t > 0x10000 && !DXAT(t, 36, u8)) g = t; } if (!g) { la_stats.none++; break; }
            static struct { u16 x, y, w, h; u32 n; int ox, oy; u64 cells; int n2, pad; u64 p2; } d; static struct { u8 x, y, shape, attr; } cell[40 * LA_DEEP]; _Static_assert(__builtin_offsetof(__typeof__(d), cells) == 24 && __builtin_offsetof(__typeof__(d), p2) == 40, "land");
            u32 m = 0; for (int q = 0; q < deep; q++) for (int r = 0; r < w; r++) cell[m].x = (u8)r, cell[m].y = (u8)q, cell[m].shape = p[a].through ? 39 : 1, cell[m++].attr = 0; d.x = (u16)p[a].x; d.y = 0; d.w = (u16)w; d.h = (u16)deep; d.n = m; d.ox = d.oy = 0; d.cells = (u64)cell; d.n2 = 0; d.p2 = 0;
            la_call(c, LA_NEW, g, &d); la_[k].g = g; la_[k].x = p[a].x; la_[k].w = w; la_[k].deep = deep; la_[k].through = p[a].through; la_[k].y = -1e9f; DXAT(g, 37, u8) = 0; la_stats.made++; }
        u64 g = la_[k].g; f32 was = la_[k].y, d = top - was; la_[k].seen = 1; if (d != 0) { static f32 at[2]; at[0] = 0; at[1] = top - (f32)deep; la_call(c, LA_PUT, g, at); la_[k].y = top; DXAT(g, 56, f32) = 0; DXAT(g, 60, f32) = d > -1 && d < 1 ? d : 0; la_stats.moved++; } else DXAT(g, 56, f32) = DXAT(g, 60, f32) = 0; }
    for (int i = 0; i < LA_MOST; i++) if (la_[i].g && !la_[i].seen) la_off(i); }
/* the floors of a view as columns: a solid one is as deep as the original's block, or deep enough that nobody gets under it from the lower column beside it */
static int la_columns(const KpMap *m, const K64View *v, int first, f32 right, LaColumn *p, int most) {
    static struct { int n; KpFloor f[K64_FLOORS]; } col[66]; int w = 0, n = 0; for (int i = first; (f32)i < right && w < 66; i++, w++) col[w].n = i < 0 ? 0 : kp_floors(m, v, (f32)i + .5f, col[w].f);
    for (int q = 0; q < w; q++) for (int j = 0; j < col[q].n && n < most; j++) { const KpFloor *f = &col[q].f[j]; f32 deep = f->deep; if (deep <= 0 && !f->through) { deep = 2; for (int s = -1; s < 2; s += 2) { int o = q + s; if (o < 0 || o >= w || !col[o].n) continue; f32 to = f->y - col[o].f[col[o].n - 1].y + 1; if (j == col[q].n - 1 && to > deep) deep = to; } } int b = f->through ? 1 : (int)(deep + .5f); p[n++] = (LaColumn){first + q, f->y, b < 1 ? 1 : b > LA_DEEP ? LA_DEEP : b, f->through, 0}; } return n; }
