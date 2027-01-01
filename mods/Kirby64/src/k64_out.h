/* k64_out.h - one to four players from outside in place of the original's Kirby. The original keeps lists of the players' bodies and strikes, and each enemy tries itself against them in its turn:
   so a player is a body in the list, a blow a strike in it, and what comes of it is the original's own doing. Its Kirby (object 0) is kept where the first player is, for all that looks for him, and does nothing.
   Which lists there are and what is in them: HALBERD, recomp/mods/co-op (GPL-3.0-or-later), and our own look at them (tools/hits.c).
   Copyright (C) 2026 Star Gauntlet Deluxe contributors. Copyright (C) 2026 HALBERD contributors. SPDX-License-Identifier: GPL-3.0-or-later */
enum { O_CLEAR = (int)0x801114e0, O_BODIES = (int)0x80110150, O_SHOTS = (int)0x80110b00, O_EFFECTS = (int)0x80110fd4, O_HURT = (int)0x801105e8, O_ALONG = (int)0x800f98ec, O_POINT = (int)0x800f9020, O_LOST = (int)0x8011d40c };
#define O_X 0x800e25d0u
#define O_Y 0x800e2790u
#define O_Z 0x800e2950u
#define O_NOW 0x540u      /* the same for the place he is at; O_X.. are the next one */
#define O_NODE 0x800e5f90u
#define O_PROG 0x800e6bd0u
#define O_SHAPES 0x8012d198u
#define O_NSHAPE 0x8012d190u
typedef struct { int up, safe; f32 x, y, z /* middle of the body */; f32 r; } K64Player;
typedef struct { int who; f32 x, y, z, r, strength; int ability /* the original's: 1 fire 2 stone 3 ice 4 needle 5 bomb 6 spark 7 cutter, 0 none */; int shot /* 1: a shot (the list of his shots; the last boss knows only these) */, breath; } K64Blow;
typedef struct { int who, by; f32 strength; u32 kind; } K64Pain;
static struct { int on, keep /* the original's own shots stay in its list (the last boss) */, nplayer, nblow, npain, put, steps, given, who[5]; K64Player p[4]; K64Blow blow[10]; K64Pain pain[8]; } out;
static void o_shape(N64 *n, u32 entry, f32 x, f32 y, f32 z, f32 r) { u32 k = n64_w(n, O_NSHAPE), s = O_SHAPES + 0x28 * k; for (int i = 0; i < 10; i++) n64_sw(n, s + 4 * i, 0); n64_sw(n, s, 0x01000000); n64_sw(n, s + 4, 0x01000000); n64_sf(n, s + 12, x); n64_sf(n, s + 16, y); n64_sf(n, s + 20, z); n64_sf(n, s + 24, r); n64_sw(n, entry + 0x1c, 1); n64_sw(n, entry + 0x20, s); n64_sw(n, O_NSHAPE, k + 1); }
/* before the first enemy tries itself against the players in this step */
static void o_put(N64 *n) { static const u32 B = 0x8012d590, NB = 0x8012d584, E = 0x8012d7b0, NS = 0x8012d588, NE = 0x8012d58c; if (out.put) return; out.put = 1; if (!out.keep) n64_sw(n, O_NSHAPE, 0), n64_sw(n, NS, 0); n64_sw(n, NB, 0); n64_sw(n, NE, 0); out.steps++;
  for (int i = 0; i < out.nplayer; i++) { const K64Player *p = &out.p[i]; u32 k = n64_w(n, NB), e = B + 0x24 * k; if (!p->up) continue; for (int j = 0; j < 9; j++) n64_sw(n, e + 4 * j, 0); n64_sf(n, e + 4, 1); n64_sw(n, e + 12, 1); n64_sw(n, e + 16, p->safe ? 0x80000000u : 0); out.who[k] = i; o_shape(n, e, p->x, p->y, p->z, p->r); n64_sw(n, NB, k + 1); }
  for (int i = 0; i < out.nblow; i++) { const K64Blow *b = &out.blow[i]; u32 count = b->shot ? NS : NE, k = n64_w(n, count), e = (b->shot ? 0x8012d648u : E) + 0x24 * k; if (k >= 9) continue; for (int j = 0; j < 9; j++) n64_sw(n, e + 4 * j, 0); n64_sf(n, e + 4, b->strength); n64_sw(n, e + 8, b->shot ? 0x01030000 : b->breath ? 0x02020000 : 0x02010000); n64_sw(n, e + 12, b->ability == 1 ? 2 : b->ability == 6 ? 3 : 1); n64_sw(n, e + 16, b->shot ? 0 : 0x80000000u); n64_sw(n, e + 20, (u32)b->ability); o_shape(n, e, b->x, b->y, b->z, b->r); n64_sw(n, count, k + 1); out.given++; }
  out.nblow = 0; }
/* -> 1: seen to */
static int o_watch(N64 *n, u32 pc) { if (!out.on) return 0; switch ((int)pc) { case O_LOST /* a pit: where a player may be is seen to outside */: n->r[2] = 0; n->pc = (u32)n->r[31]; n->npc = n->pc + 4; n->bd = 0; return 1; case O_CLEAR: out.put = 0; return 1; case O_BODIES: case O_SHOTS: case O_EFFECTS: o_put(n); return 1;
  case O_HURT: { u32 a = (u32)n->r[4], b = (u32)n->r[5]; int k = (int)((b - 0x8012d590u) / 0x24); if (out.npain < 8 && k >= 0 && k < 5) out.pain[out.npain++] = (K64Pain){out.who[k], (int)n64_w(n, a), n64_f(n, a + 8), n64_w(n, a + 12)}; n->r[2] = 0; n->pc = (u32)n->r[31]; n->npc = n->pc + 4; n->bd = 0; return 1; } } return 0; }
/* a function of the original called from the watcher, that is, in the game's own thread: everything of the processor is put back as it was, no event happens meanwhile */
static u32 o_ends[N64_RAM / 128]; static void o_ended(N64 *n, u32 pc, void *u) { (void)pc; (void)u; n->stop = 1; }
static u32 o_call(N64 *n, u32 f, u32 a0, u32 a1, u32 a2) { static struct { u64 r[32], hi, lo, f[32], c0[32], at[EVENTS]; } k; u64 now = n->now; u32 pc = n->pc, npc = n->npc, fcr = n->fcr, stop = n->stop, v; u8 bd = n->bd; const u32 *m = n->marks; N64Watch w = n->watch; static const u32 END = 0x80000340; u32 was = n64_w(n, END), was2 = n64_w(n, END + 4);
  memcpy(k.r, n->r, sizeof k.r); memcpy(k.f, n->f, sizeof k.f); memcpy(k.c0, n->c0, sizeof k.c0); memcpy(k.at, n->at, sizeof k.at); k.hi = n->hi; k.lo = n->lo; for (int i = 0; i < EVENTS; i++) n->at[i] = NEVER; o_ends[0x340 >> 7] |= 1u << (0x340 >> 2 & 31); n->marks = o_ends; n->watch = o_ended; n64_sw(n, END, 0x1000ffff); n64_sw(n, END + 4, 0);
  n->r[4] = (u64)(s64)(s32)a0; n->r[5] = (u64)(s64)(s32)a1; n->r[6] = (u64)(s64)(s32)a2; n->r[31] = (u64)(s64)(s32)END; n->r[29] -= 0x60; n->pc = f; n->npc = f + 4; n->bd = 0; n->c0[C_STATUS] &= ~1ull; run(n, n->frames); v = (u32)n->r[2];
  n64_sw(n, END, was); n64_sw(n, END + 4, was2); memcpy(n->r, k.r, sizeof k.r); memcpy(n->f, k.f, sizeof k.f); memcpy(n->c0, k.c0, sizeof k.c0); memcpy(n->at, k.at, sizeof k.at); n->hi = k.hi; n->lo = k.lo; n->pc = pc; n->npc = npc; n->fcr = fcr; n->bd = bd; n->marks = m; n->watch = w; n->stop = stop; n->now = now; return v; }
static u32 o_bits(f32 f) { u32 u; memcpy(&u, &f, 4); return u; }
/* the original's Kirby put `along` further on his path, his feet at the height y */
static int o_path(N64 *n, f32 *x, f32 *z) { u32 at = (u32)n->r[29] - 0x40, k[3] = {n64_w(n, at), n64_w(n, at + 4), n64_w(n, at + 8)}; int bad = (int)o_call(n, O_POINT, at, n64_w(n, O_NODE), n64_w(n, O_PROG)); *x = n64_f(n, at); *z = n64_f(n, at + 8); for (int i = 0; i < 3; i++) n64_sw(n, at + 4 * i, k[i]); return !bad; }      /* the place that his place on the path stands for */
static int o_move(N64 *n, f32 along, f32 y) { u32 at = (u32)n->r[29] - 0x40; int end = 0; if (along) end = (int)o_call(n, O_ALONG, 0, o_bits(along), 0); u32 k[3] = {n64_w(n, at), n64_w(n, at + 4), n64_w(n, at + 8)}; int bad = (int)o_call(n, O_POINT, at, n64_w(n, O_NODE), n64_w(n, O_PROG)); f32 x = n64_f(n, at), z = n64_f(n, at + 8); for (int i = 0; i < 3; i++) n64_sw(n, at + 4 * i, k[i]); if (bad) return end | 2;
  /* his body too, as it was a step before: its middle, its two sides, its top and its foot. The original looks along the lines from there to the new place, and would hold him at the edge of a step that he has long jumped over out here */
  { const u32 b = 0x8012e968; f32 r = n64_f(n, b + 0x1c), fx = n64_f(n, b + 0x34), bx = n64_f(n, b + 0x3c), fz = n64_f(n, b + 0x38), bz = n64_f(n, b + 0x40), dx = x - n64_f(n, b + 0x28), dz = z - n64_f(n, b + 0x30); if (r > 1 && r < 100) { n64_sf(n, b + 4, x); n64_sf(n, b + 8, y); n64_sf(n, b + 0xc, z); n64_sf(n, b + 0x28, x); n64_sf(n, b + 0x2c, y + n64_f(n, b + 0x10)); n64_sf(n, b + 0x30, z); n64_sf(n, b + 0x34, fx + dx); n64_sf(n, b + 0x38, fz + dz); n64_sf(n, b + 0x3c, bx + dx); n64_sf(n, b + 0x40, bz + dz); n64_sf(n, b + 0x44, y + n64_f(n, b + 0x14)); n64_sf(n, b + 0x48, y + n64_f(n, b + 0x18)); } }
  n64_sf(n, O_X, x); n64_sf(n, O_X + O_NOW, x); n64_sf(n, O_Y, y); n64_sf(n, O_Y + O_NOW, y); n64_sf(n, O_Z, z); n64_sf(n, O_Z + O_NOW, z); return end; }
