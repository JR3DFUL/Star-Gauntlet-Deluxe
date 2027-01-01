/* k64_n64.c - see k64_n64.h. Written from the public knowledge of the console; no code of an emulator or of the game
   Copyright (C) 2026 Star Gauntlet Deluxe contributors. SPDX-License-Identifier: GPL-3.0-or-later */
#include "k64_n64.h"
#include <string.h>
#include <math.h>
#define NEVER (~(u64)0)
#define VI_TIME 781250u      /* the count register goes at 46.875 MHz: that many in a sixtieth of a second */
enum { C_COUNT = 9, C_COMPARE = 11, C_STATUS = 12, C_CAUSE = 13, C_EPC = 14, C_ERR = 30 };
enum { I_SP = 1, I_SI = 2, I_AI = 4, I_VI = 8, I_PI = 16, I_DP = 32 };
static void irq(N64 *n) { if (n->mi_intr & n->mi_mask) n->c0[C_CAUSE] |= 0x400; else n->c0[C_CAUSE] &= ~(u64)0x400; }
static void raise_(N64 *n, u32 w) { n->mi_intr |= w; irq(n); }
static void cmp_set(N64 *n) { u32 d = (u32)n->c0[C_COMPARE] - (u32)n->now; n->at[EV_CMP] = n->now + (d ? d : 0x100000000ull); }
static u32 rom_w(const N64 *n, u32 a) { a &= ~3u; if (a + 4 > n->rom_size) return 0; const u8 *p = n->rom + a; return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static void trap(N64 *n, u32 code, u32 ce) { u64 s = n->c0[C_STATUS]; n->c0[C_CAUSE] = (n->c0[C_CAUSE] & 0xff00) | code << 2 | ce << 28;
  if (!(s & 2)) { n->c0[C_EPC] = (u64)(s64)(s32)(n->bd ? n->pc - 4 : n->pc); if (n->bd) n->c0[C_CAUSE] |= 0x80000000u; } n->c0[C_STATUS] |= 2; n->pc = 0x80000180; n->npc = n->pc + 4; n->bd = 0; }

/* ---- the controllers and the memory for the game's save: the little program behind the serial port */
static void pif_run(N64 *n) { u8 *p = n->pif; int i = 0, ch = 0; if (!(p[63] & 1)) return; p[63] = 0;
  while (i < 63) { u8 t = p[i]; if (t == 0xfe) break; if (t == 0xff || t == 0xfd) { i++; if (t == 0xfd) ch++; continue; } if (t == 0) { ch++; i++; continue; } t &= 0x3f; if (i + 1 >= 63) break; u8 *rx = p + i + 1; int rn = *rx & 0x3f; u8 *tx = p + i + 2, *o = tx + t; if (i + 2 + t + rn > 63) break; u8 cmd = tx[0]; int ok = 1;
    if (ch < 4) { if (!n->plugged[ch]) ok = 0; else if (cmd == 0 || cmd == 0xff) { if (rn > 2) o[0] = 5, o[1] = 0, o[2] = 0; } else if (cmd == 1) { if (rn > 3) o[0] = (u8)(n->pad[ch] >> 8), o[1] = (u8)n->pad[ch], o[2] = (u8)n->stick[ch][0], o[3] = (u8)n->stick[ch][1]; } else ok = 0; }
    else if (ch == 4) { if (cmd == 0 || cmd == 0xff) { if (rn > 2) o[0] = 0, o[1] = 0x80, o[2] = 0; } else if (cmd == 4 && rn == 8) memcpy(o, n->eep + (tx[1] & 63) * 8, 8); else if (cmd == 5 && t >= 10) { memcpy(n->eep + (tx[1] & 63) * 8, tx + 2, 8); n->eep_new = 1; if (rn) o[0] = 0; } else ok = 0; }
    else ok = 0;
    if (!ok) *rx |= 0x80; ch++; i += 2 + t + rn; } }

/* ---- the drawing and sound processor: a task that begins is told and counts as done after a moment */
static u32 snd_run(N64 *n, u32 *at, u32 *word); static u32 io_r(N64 *n, u32 a); static void io_w(N64 *n, u32 a, u32 v); static void sp_status(N64 *n, u32 v);
static void sp_go(N64 *n) { if (n->sp[4] & 1) return; u32 type = n->dmem[0xfc0 >> 2]; if (type == 2 && n->sound) { u32 at, word; n->sp_runs++; u32 k = snd_run(n, &at, &word); n->sp_steps += k; if (!k) n->sound = 0, n->sound_why[0] = at, n->sound_why[1] = word; } n->tasks[type & 7]++; if (n->task) n->task(n, type, n->user); n->at[EV_SP] = n->now + 4000; if (type == 1) n->at[EV_DP] = n->now + 6000; }
static void sp_dma(N64 *n, u32 v, int out) { u32 len = (v & 0xff8) + 8, cnt = (v >> 12 & 255) + 1, skip = v >> 20 & 0xff8, m = n->sp[0] & 0xff8, d = n->sp[1] & 0xfffff8; u32 *q = n->sp[0] & 0x1000 ? n->imem : n->dmem;
  for (u32 k = 0; k < cnt; k++) { for (u32 i = 0; i < len; i += 4) { u32 *a = &q[(m & 0xfff) >> 2], x = d & 0xffffff; if (x < N64_RAM) { if (out) n->ram[x >> 2] = *a; else *a = n->ram[x >> 2]; } m += 4; d += 4; } d += skip; } }
static void sp_status(N64 *n, u32 v) { u32 s = n->sp[4]; if (v & 1) s &= ~1u; if (v & 2) s |= 1; if (v & 4) s &= ~2u; if (v & 8) n->mi_intr &= ~(u32)I_SP; if (v & 16) n->mi_intr |= I_SP; if (v & 32) s &= ~32u; if (v & 64) s |= 32; if (v & 128) s &= ~64u; if (v & 256) s |= 64;
  for (int i = 0; i < 8; i++) { if (v >> (9 + 2 * i) & 1) s &= ~(128u << i); if (v >> (10 + 2 * i) & 1) s |= 128u << i; } n->sp[4] = s; irq(n); if (v & 1) sp_go(n); }

/* ---- the chips' registers */
static u32 io_r(N64 *n, u32 a) { u32 k = a >> 20, r = a >> 2 & 7;
  switch (k) {
    case 0x040: if (a < 0x04001000) return n->dmem[a >> 2 & 1023]; if (a < 0x04002000) return n->imem[a >> 2 & 1023]; if (a == 0x04080000) return n->sp_pc; if (r == 7) { u32 v = n->sp[7]; n->sp[7] = 1; return v; } if (r == 5 || r == 6) return 0; return n->sp[r];
    case 0x041: return r == 3 ? n->dp[3] : n->dp[r];
    case 0x043: return r == 0 ? n->mi_mode : r == 1 ? 0x02020102 : r == 2 ? n->mi_intr : n->mi_mask;
    case 0x044: if ((a >> 2 & 15) == 4) { u64 left = n->at[EV_VI] > n->now ? n->at[EV_VI] - n->now : 0; u32 l = (u32)((VI_TIME - (left > VI_TIME ? VI_TIME : left)) * 525 / VI_TIME); return l & 0x3ff; } return n->vi[(a >> 2 & 15) % 14];
    case 0x045: if (r == 1) { if (!n->ai_len[0]) return 0; u64 left = n->at[EV_AI] == NEVER || n->at[EV_AI] < n->now ? 0 : n->at[EV_AI] - n->now; u32 rate = 48681812 / ((n->ai[4] & 0x3fff) + 1); return (u32)(left * rate / 46875000 * 4) & ~7u; } if (r == 3) return (n->ai_full ? 0x80000001u : 0) | (n->ai_len[0] ? 0x40000000u : 0); return n->ai[r % 6];
    case 0x046: if (r == 4 && a < 0x04600014) return (n->at[EV_PI] != NEVER ? 1 : 0) | (n->mi_intr & I_PI ? 8 : 0); return n->pi[(a >> 2 & 15) % 13];
    case 0x047: return n->ri[r];
    case 0x048: if (r == 6) return (n->at[EV_SI] != NEVER ? 1 : 0) | (n->mi_intr & I_SI ? 0x1000 : 0); return n->si[r % 7];
    case 0x1fc: if (a >= 0x1fc007c0 && a < 0x1fc00800) { const u8 *p = n->pif + (a & 0x3c); return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; } return 0; }
  if (a >= 0x10000000 && a < 0x1fc00000) return rom_w(n, a - 0x10000000); return 0; }
static void ai_next(N64 *n) { if (!n->ai_len[0]) { n->at[EV_AI] = NEVER; return; } u32 rate = 48681812 / ((n->ai[4] & 0x3fff) + 1); n->at[EV_AI] = n->now + (u64)(n->ai_len[0] / 4) * 46875000 / rate; }
static void io_w(N64 *n, u32 a, u32 v) { u32 k = a >> 20, r = a >> 2 & 7;
  switch (k) {
    case 0x040: if (a < 0x04001000) { n->dmem[a >> 2 & 1023] = v; return; } if (a < 0x04002000) { n->imem[a >> 2 & 1023] = v; return; } if (a == 0x04080000) { n->sp_pc = v & 0xffc; return; } if (r == 0 || r == 1) n->sp[r] = v; else if (r == 2) sp_dma(n, v, 0); else if (r == 3) sp_dma(n, v, 1); else if (r == 4) sp_status(n, v); else if (r == 7) n->sp[7] = 0; return;
    case 0x041: if (r == 3) { u32 s = n->dp[3]; if (v & 1) s &= ~1u; if (v & 2) s |= 1; if (v & 4) s &= ~2u; if (v & 8) s |= 2; if (v & 16) s &= ~4u; if (v & 32) s |= 4; n->dp[3] = s; return; } n->dp[r] = v; if (r == 1) n->dp[2] = v; return;
    case 0x043: if (r == 0) { n->mi_mode = v & 0x7f; if (v & 0x800) { n->mi_intr &= ~(u32)I_DP; irq(n); } } else if (r == 3) { for (int i = 0; i < 6; i++) { if (v >> (2 * i) & 1) n->mi_mask &= ~(1u << i); if (v >> (2 * i + 1) & 1) n->mi_mask |= 1u << i; } irq(n); } return;
    case 0x044: r = (a >> 2 & 15) % 14; if (r == 4) { n->mi_intr &= ~(u32)I_VI; irq(n); return; } n->vi[r] = v; return;
    case 0x045: if (r == 3) { n->mi_intr &= ~(u32)I_AI; irq(n); return; } n->ai[r % 6] = v; if (r == 1 && (v & 0x3fff8)) { if (n->sound) n->sound(n, n->ai[0] & 0xfffff8, v & 0x3fff8, 48681812 / ((n->ai[4] & 0x3fff) + 1), n->user); u32 l = v & 0x3fff8; if (!n->ai_len[0]) { n->ai_len[0] = l; ai_next(n); raise_(n, I_AI); } else { n->ai_len[1] = l; n->ai_full = 1; } } return;
    case 0x046: r = (a >> 2 & 15) % 13; if (r == 4) { if (v & 2) n->mi_intr &= ~(u32)I_PI, irq(n); return; } n->pi[r] = v;
      if (r == 3) { u32 d = n->pi[0] & 0xfffffe, c = (n->pi[1] & 0x1ffffffe) - 0x10000000, l = (v & 0xffffff) + 1; for (u32 i = 0; i < l; i++) if (d + i < N64_RAM) ((u8 *)n->ram)[(d + i) ^ 3] = c + i < n->rom_size ? n->rom[c + i] : 0; n->pi[0] += l; n->pi[1] += l; n->at[EV_PI] = n->now + 500 + l * 9; } else if (r == 2) n->at[EV_PI] = n->now + 500; return;
    case 0x047: n->ri[r] = v; return;
    case 0x048: r %= 7; if (r == 6) { n->mi_intr &= ~(u32)I_SI; irq(n); return; } n->si[r] = v; if (r == 1 || r == 4) { u32 d = n->si[0] & 0x3ffff8; u8 *q = (u8 *)n->ram; if (r == 1) { pif_run(n); for (u32 i = 0; i < 64; i++) q[(d + i) ^ 3] = n->pif[i]; } else for (u32 i = 0; i < 64; i++) n->pif[i] = q[(d + i) ^ 3]; n->at[EV_SI] = n->now + 3000; } return;
    case 0x1fc: if (a >= 0x1fc007c0 && a < 0x1fc00800) { u8 *p = n->pif + (a & 0x3c); p[0] = (u8)(v >> 24), p[1] = (u8)(v >> 16), p[2] = (u8)(v >> 8), p[3] = (u8)v; raise_(n, I_SI); } return; } }

#include "n64_sound.h"
/* ---- the memory: only the two direct windows; the game uses no page table */
static u32 bad(N64 *n, u32 a, u32 why) { if (!n->stop) n->stop = n->pc | 1, n->stop_why = why | (a & 0xfffffff0); return 0; }
#define DIRECT(a) (((a) >> 30) == 2)
#define PHYS(a) ((a) & 0x1fffffff)
static inline u32 rw(N64 *n, u32 a) { u32 p = PHYS(a); if (DIRECT(a)) { if (p < N64_RAM) return n->ram[p >> 2]; if (p >= 0x03f00000) return io_r(n, p & ~3u); return 0; } return bad(n, a, 1); }
static inline void ww(N64 *n, u32 a, u32 v) { u32 p = PHYS(a); if (DIRECT(a)) { if (p < N64_RAM) n->ram[p >> 2] = v; else if (p >= 0x03f00000) io_w(n, p & ~3u, v); } else bad(n, a, 2); }
static inline u8 rb(N64 *n, u32 a) { u32 p = PHYS(a); if (DIRECT(a) && p < N64_RAM) return ((u8 *)n->ram)[p ^ 3]; return (u8)(rw(n, a) >> (8 * (~a & 3))); }
static inline u16 rh(N64 *n, u32 a) { u32 p = PHYS(a); if (DIRECT(a) && p < N64_RAM) return *(u16 *)((u8 *)n->ram + (p ^ 2)); return (u16)(rw(n, a) >> (a & 2 ? 0 : 16)); }
static inline void wb(N64 *n, u32 a, u8 v) { u32 p = PHYS(a); if (DIRECT(a) && p < N64_RAM) { ((u8 *)n->ram)[p ^ 3] = v; return; } ww(n, a, (u32)v << (8 * (~a & 3))); }
static inline void wh(N64 *n, u32 a, u16 v) { u32 p = PHYS(a); if (DIRECT(a) && p < N64_RAM) { *(u16 *)((u8 *)n->ram + (p ^ 2)) = v; return; } ww(n, a, (u32)v << (a & 2 ? 0 : 16)); }
static inline u64 rd(N64 *n, u32 a) { u64 h = rw(n, a); return h << 32 | rw(n, a + 4); }
static inline void wd(N64 *n, u32 a, u64 v) { ww(n, a, (u32)(v >> 32)); ww(n, a + 4, (u32)v); }

/* ---- the float unit */
typedef union { u32 u; s32 s; f32 f; } W4; typedef union { u64 u; s64 s; f64 f; } W8;
static inline u32 fr32(N64 *n, u32 i) { if (n->c0[C_STATUS] >> 26 & 1) return (u32)n->f[i]; return i & 1 ? (u32)(n->f[i - 1] >> 32) : (u32)n->f[i]; }
static inline void fw32(N64 *n, u32 i, u32 v) { if (n->c0[C_STATUS] >> 26 & 1) { n->f[i] = (n->f[i] & 0xffffffff00000000ull) | v; return; } if (i & 1) n->f[i - 1] = (n->f[i - 1] & 0xffffffffu) | (u64)v << 32; else n->f[i] = (n->f[i] & 0xffffffff00000000ull) | v; }
static inline u64 fr64(N64 *n, u32 i) { return n->c0[C_STATUS] >> 26 & 1 ? n->f[i] : n->f[i & ~1u]; }
static inline void fw64(N64 *n, u32 i, u64 v) { if (n->c0[C_STATUS] >> 26 & 1) n->f[i] = v; else n->f[i & ~1u] = v; }
static f64 round_as(f64 x, u32 how) { switch (how) { case 1: return trunc(x); case 2: return ceil(x); case 3: return floor(x); } f64 r = floor(x), d = x - r; if (d > .5 || (d == .5 && fmod(r, 2) != 0)) r += 1; return r; }
static u32 to_w(f64 x, u32 how) { x = round_as(x, how); if (x != x || x >= 2147483648.0 || x < -2147483648.0) return 0x7fffffff; return (u32)(s32)x; }
static u64 to_l(f64 x, u32 how) { x = round_as(x, how); if (x != x || x >= 9223372036854775808.0 || x < -9223372036854775808.0) return 0x7fffffffffffffffull; return (u64)(s64)x; }
static int fcmp(f64 a, f64 b, u32 c) { int un = a != a || b != b; return ((c & 1) && un) || ((c & 2) && !un && a == b) || ((c & 4) && !un && a < b); }
#define S32(x) ((u64)(s64)(s32)(x))
static int cop1(N64 *n, u32 op) { u32 fmt = op >> 21 & 31, ft = op >> 16 & 31, fs = op >> 11 & 31, fd = op >> 6 & 31, fn = op & 63;
  switch (fmt) { case 0: if (ft) n->r[ft] = S32(fr32(n, fs)); return 1; case 1: if (ft) n->r[ft] = fr64(n, fs); return 1; case 2: if (ft) n->r[ft] = fs == 31 ? S32(n->fcr) : fs == 0 ? 0xb00 : 0; return 1; case 4: fw32(n, fs, (u32)n->r[ft]); return 1; case 5: fw64(n, fs, n->r[ft]); return 1; case 6: if (fs == 31) n->fcr = (u32)n->r[ft] & 0x183ffff; return 1;
    case 16: { W4 a = {fr32(n, fs)}, b = {fn < 4 || fn >= 48 ? fr32(n, ft) : 0}, d = {0}; switch (fn) { case 0: d.f = a.f + b.f; break; case 1: d.f = a.f - b.f; break; case 2: d.f = a.f * b.f; break; case 3: d.f = a.f / b.f; break; case 4: d.f = sqrtf(a.f); break; case 5: d.u = a.u & 0x7fffffff; break; case 6: fw32(n, fd, a.u); return 1; case 7: d.u = a.u ^ 0x80000000u; break;
        case 8: case 9: case 10: case 11: { static const u8 h[4] = {0, 1, 2, 3}; fw64(n, fd, to_l(a.f, h[fn & 3])); return 1; } case 12: case 13: case 14: case 15: fw32(n, fd, to_w(a.f, fn & 3)); return 1; case 33: { W8 q; q.f = a.f; fw64(n, fd, q.u); return 1; } case 36: fw32(n, fd, to_w(a.f, n->fcr & 3)); return 1; case 37: fw64(n, fd, to_l(a.f, n->fcr & 3)); return 1;
        default: if (fn >= 48) { if (fcmp(a.f, b.f, fn & 15)) n->fcr |= 1u << 23; else n->fcr &= ~(1u << 23); return 1; } return 0; } fw32(n, fd, d.u); return 1; }
    case 17: { W8 a = {fr64(n, fs)}, b = {fr64(n, ft)}, d = {0}; switch (fn) { case 0: d.f = a.f + b.f; break; case 1: d.f = a.f - b.f; break; case 2: d.f = a.f * b.f; break; case 3: d.f = a.f / b.f; break; case 4: d.f = sqrt(a.f); break; case 5: d.u = a.u & 0x7fffffffffffffffull; break; case 6: d = a; break; case 7: d.u = a.u ^ 0x8000000000000000ull; break;
        case 8: case 9: case 10: case 11: fw64(n, fd, to_l(a.f, fn & 3)); return 1; case 12: case 13: case 14: case 15: fw32(n, fd, to_w(a.f, fn & 3)); return 1; case 32: { W4 q; q.f = (f32)a.f; fw32(n, fd, q.u); return 1; } case 36: fw32(n, fd, to_w(a.f, n->fcr & 3)); return 1; case 37: fw64(n, fd, to_l(a.f, n->fcr & 3)); return 1;
        default: if (fn >= 48) { if (fcmp(a.f, b.f, fn & 15)) n->fcr |= 1u << 23; else n->fcr &= ~(1u << 23); return 1; } return 0; } fw64(n, fd, d.u); return 1; }
    case 20: { s32 a = (s32)fr32(n, fs); if (fn == 32) { W4 q; q.f = (f32)a; fw32(n, fd, q.u); } else if (fn == 33) { W8 q; q.f = a; fw64(n, fd, q.u); } else return 0; return 1; }
    case 21: { s64 a = (s64)fr64(n, fs); if (fn == 32) { W4 q; q.f = (f32)a; fw32(n, fd, q.u); } else if (fn == 33) { W8 q; q.f = (f64)a; fw64(n, fd, q.u); } else return 0; return 1; } }
  return 0; }

/* ---- the processor */
static void mulu(u64 a, u64 b, u64 *h, u64 *l) { u64 a0 = (u32)a, a1 = a >> 32, b0 = (u32)b, b1 = b >> 32, p = a0 * b0, q = a1 * b0 + (p >> 32), s = a0 * b1 + (u32)q; *l = s << 32 | (u32)p; *h = a1 * b1 + (q >> 32) + (s >> 32); }
static void events(N64 *n) { u64 t = n->now;
  if (t >= n->at[EV_VI]) { n->at[EV_VI] += VI_TIME; n->frames++; raise_(n, I_VI); }
  if (t >= n->at[EV_CMP]) { n->at[EV_CMP] += 0x100000000ull; n->c0[C_CAUSE] |= 0x8000; }
  if (t >= n->at[EV_PI]) { n->at[EV_PI] = NEVER; raise_(n, I_PI); }
  if (t >= n->at[EV_SI]) { n->at[EV_SI] = NEVER; raise_(n, I_SI); }
  if (t >= n->at[EV_AI]) { n->ai_len[0] = n->ai_len[1]; n->ai_len[1] = 0; n->ai_full = 0; ai_next(n); raise_(n, I_AI); }
  if (t >= n->at[EV_SP]) { n->at[EV_SP] = NEVER; n->sp[4] |= 0x203; /* halted, broke, and the tasks' own sign that they are done (signal 2) */ if (n->sp[4] & 0x40) raise_(n, I_SP); }
  if (t >= n->at[EV_DP]) { n->at[EV_DP] = NEVER; raise_(n, I_DP); } }
static u64 next_event(const N64 *n) { u64 t = NEVER; for (int i = 0; i < EVENTS; i++) if (n->at[i] < t) t = n->at[i]; return t; }
#define RS n->r[op >> 21 & 31]
#define RT n->r[op >> 16 & 31]
#define RD n->r[op >> 11 & 31]
#define SA (op >> 6 & 31)
#define IMM ((u64)(s64)(s16)op)
#define ADDR ((u32)(RS + IMM))
#define TO(t) do { npc = (t); bd = 1; } while (0)
#define BR (pc + 4 + ((u32)(s32)(s16)op << 2))
#define LIKELY(c) do { if (c) TO(BR); else { n->pc = pc + 8; n->npc = pc + 12; n->bd = 0; n->r[0] = 0; goto on; } } while (0)
#define TRAP(code, ce) do { trap(n, code, ce); n->r[0] = 0; goto on; } while (0)
static void run(N64 *n, u32 frame) {
  while (n->frames == frame && !n->stop) { events(n); if (n->frames != frame) break; u64 end = next_event(n);
    while (n->now < end && !n->stop) {
      { u64 s = n->c0[C_STATUS]; if ((s & 7) == 1 && s & n->c0[C_CAUSE] & 0xff00) { trap(n, 0, 0); } }
      u32 pc = n->pc, npc = n->npc + 4, op, bd = 0; if (!DIRECT(pc) || PHYS(pc) >= N64_RAM) { bad(n, pc, 3); break; }
      if (n->marks && n->marks[PHYS(pc) >> 7] >> (PHYS(pc) >> 2 & 31) & 1) { n->watch(n, pc, n->user); if (n->pc != pc) continue; }
      op = n->ram[PHYS(pc) >> 2]; n->now++; n->insns++;
      switch (op >> 26) {
        case 0: switch (op & 63) {
          case 0: RD = S32((u32)RT << SA); break; case 2: RD = S32((u32)RT >> SA); break; case 3: RD = S32((s64)RT >> SA); break; case 4: RD = S32((u32)RT << (RS & 31)); break; case 6: RD = S32((u32)RT >> (RS & 31)); break; case 7: RD = S32((s64)RT >> (RS & 31)); break;
          case 8: TO((u32)RS); break; case 9: { u32 t = (u32)RS; RD = S32(pc + 8); TO(t); } break; case 12: TRAP(8, 0); case 13: TRAP(9, 0); case 15: break;
          case 16: RD = n->hi; break; case 17: n->hi = RS; break; case 18: RD = n->lo; break; case 19: n->lo = RS; break; case 20: RD = RT << (RS & 63); break; case 22: RD = RT >> (RS & 63); break; case 23: RD = (u64)((s64)RT >> (RS & 63)); break;
          case 24: { s64 v = (s64)(s32)RS * (s32)RT; n->lo = S32(v); n->hi = S32(v >> 32); } break; case 25: { u64 v = (u64)(u32)RS * (u32)RT; n->lo = S32(v); n->hi = S32(v >> 32); } break;
          case 26: { s32 a = (s32)RS, b = (s32)RT; if (!b) n->lo = a < 0 ? 1 : ~(u64)0, n->hi = S32(a); else if (a == (s32)0x80000000 && b == -1) n->lo = S32(a), n->hi = 0; else n->lo = S32(a / b), n->hi = S32(a % b); } break;
          case 27: { u32 a = (u32)RS, b = (u32)RT; if (!b) n->lo = ~(u64)0, n->hi = S32(a); else n->lo = S32(a / b), n->hi = S32(a % b); } break;
          case 28: { u64 a = RS, b = RT, h, l; mulu(a, b, &h, &l); if ((s64)a < 0) h -= b; if ((s64)b < 0) h -= a; n->hi = h; n->lo = l; } break; case 29: mulu(RS, RT, &n->hi, &n->lo); break;
          case 30: { s64 a = (s64)RS, b = (s64)RT; if (!b) n->lo = a < 0 ? 1 : ~(u64)0, n->hi = (u64)a; else if (b == -1) n->lo = 0 - (u64)a, n->hi = 0; else n->lo = (u64)(a / b), n->hi = (u64)(a % b); } break; case 31: { u64 a = RS, b = RT; if (!b) n->lo = ~(u64)0, n->hi = a; else n->lo = a / b, n->hi = a % b; } break;
          case 32: case 33: RD = S32((u32)RS + (u32)RT); break; case 34: case 35: RD = S32((u32)RS - (u32)RT); break; case 36: RD = RS & RT; break; case 37: RD = RS | RT; break; case 38: RD = RS ^ RT; break; case 39: RD = ~(RS | RT); break;
          case 42: RD = (s64)RS < (s64)RT; break; case 43: RD = RS < RT; break; case 44: case 45: RD = RS + RT; break; case 46: case 47: RD = RS - RT; break;
          case 48: if ((s64)RS >= (s64)RT) TRAP(13, 0); break; case 49: if (RS >= RT) TRAP(13, 0); break; case 50: if ((s64)RS < (s64)RT) TRAP(13, 0); break; case 51: if (RS < RT) TRAP(13, 0); break; case 52: if (RS == RT) TRAP(13, 0); break; case 54: if (RS != RT) TRAP(13, 0); break;
          case 56: RD = RT << SA; break; case 58: RD = RT >> SA; break; case 59: RD = (u64)((s64)RT >> SA); break; case 60: RD = RT << (SA + 32); break; case 62: RD = RT >> (SA + 32); break; case 63: RD = (u64)((s64)RT >> (SA + 32)); break;
          default: bad(n, op, 4); } break;
        case 1: { s64 a = (s64)RS; u32 k = op >> 16 & 31; if (k & 16) n->r[31] = S32(pc + 8); switch (k & 15) { case 0: if (a < 0) TO(BR); else bd = 2; break; case 1: if (a >= 0) TO(BR); else bd = 2; break; case 2: LIKELY(a < 0); break; case 3: LIKELY(a >= 0); break; default: bad(n, op, 5); } } break;
        case 3: n->r[31] = S32(pc + 8); case 2: TO((pc & 0xf0000000) | (op & 0x3ffffff) << 2); break;
        case 4: if (RS == RT) { if (op == 0x1000ffff && !n->ram[(PHYS(pc) >> 2) + 1] && end > n->now) { n->idled += end - n->now; n->now = end; } TO(BR); } else bd = 2; break; case 5: if (RS != RT) TO(BR); else bd = 2; break; case 6: if ((s64)RS <= 0) TO(BR); else bd = 2; break; case 7: if ((s64)RS > 0) TO(BR); else bd = 2; break;
        case 8: case 9: RT = S32((u32)RS + (u32)IMM); break; case 10: RT = (s64)RS < (s64)IMM; break; case 11: RT = RS < IMM; break; case 12: RT = RS & (u16)op; break; case 13: RT = RS | (u16)op; break; case 14: RT = RS ^ (u16)op; break; case 15: RT = S32(op << 16); break;
        case 16: { u32 k = op >> 21 & 31, d = op >> 11 & 31; if (k == 0 || k == 1) { u64 v = d == C_COUNT ? (u32)n->now : d == 1 ? 31 : n->c0[d]; RT = k ? v : S32(v); } else if (k == 4 || k == 5) { u64 v = k == 4 ? S32(RT) : RT; if (d == C_COMPARE) { n->c0[d] = (u32)v; n->c0[C_CAUSE] &= ~(u64)0x8000; cmp_set(n); end = next_event(n); } else if (d == C_COUNT) { u64 q = (n->now & ~0xffffffffull) | (u32)v; (void)q; /* the game's own start sets it to nothing; here it goes on */ } else if (d == C_CAUSE) n->c0[d] = (n->c0[d] & ~(u64)0x300) | (v & 0x300); else n->c0[d] = v; }
            else if (k & 16) { u32 f = op & 63; if (f == 24) { if (n->c0[C_STATUS] & 4) { n->pc = (u32)n->c0[C_ERR]; n->c0[C_STATUS] &= ~(u64)4; } else { n->pc = (u32)n->c0[C_EPC]; n->c0[C_STATUS] &= ~(u64)2; } n->npc = n->pc + 4; n->bd = 0; n->ll = 0; n->r[0] = 0; continue; } /* the page table: kept empty */ } else bad(n, op, 6); } break;
        case 17: if (!(n->c0[C_STATUS] >> 29 & 1)) TRAP(11, 1); if ((op >> 21 & 31) == 8) { int t = n->fcr >> 23 & 1, w = op >> 16 & 1; if (op >> 17 & 1) LIKELY(t == w); else if (t == w) TO(BR); else bd = 2; } else if (!cop1(n, op)) bad(n, op, 7); break;
        case 20: LIKELY(RS == RT); break; case 21: LIKELY(RS != RT); break; case 22: LIKELY((s64)RS <= 0); break; case 23: LIKELY((s64)RS > 0); break; case 24: case 25: RT = RS + IMM; break;
        case 26: { u32 a = ADDR, s = (a & 7) * 8; u64 v = rd(n, a & ~7u); RT = s ? (v << s) | (RT & (((u64)1 << s) - 1)) : v; } break; case 27: { u32 a = ADDR, s = (7 - (a & 7)) * 8; u64 v = rd(n, a & ~7u); RT = s ? (v >> s) | (RT & ~(~(u64)0 >> s)) : v; } break;
        case 32: RT = (u64)(s64)(s8)rb(n, ADDR); break; case 33: RT = (u64)(s64)(s16)rh(n, ADDR); break; case 34: { u32 a = ADDR, s = (a & 3) * 8; u32 v = rw(n, a & ~3u); RT = S32(s ? (v << s) | ((u32)RT & ((1u << s) - 1)) : v); } break; case 35: RT = S32(rw(n, ADDR)); break; case 36: RT = rb(n, ADDR); break; case 37: RT = rh(n, ADDR); break;
        case 38: { u32 a = ADDR, s = (3 - (a & 3)) * 8; u32 v = rw(n, a & ~3u); RT = S32(s ? (v >> s) | ((u32)RT & ~(~0u >> s)) : v); } break; case 39: RT = rw(n, ADDR); break;
        case 40: wb(n, ADDR, (u8)RT); break; case 41: wh(n, ADDR, (u16)RT); break; case 42: { u32 a = ADDR, s = (a & 3) * 8; u32 v = rw(n, a & ~3u); ww(n, a & ~3u, s ? ((u32)RT >> s) | (v & ~(~0u >> s)) : (u32)RT); } break; case 43: ww(n, ADDR, (u32)RT); if (n->at[0] < end || PHYS(ADDR) >= N64_RAM) end = next_event(n); break;
        case 44: { u32 a = ADDR, s = (a & 7) * 8; u64 v = rd(n, a & ~7u); wd(n, a & ~7u, s ? (RT >> s) | (v & ~(~(u64)0 >> s)) : RT); } break; case 45: { u32 a = ADDR, s = (7 - (a & 7)) * 8; u64 v = rd(n, a & ~7u); wd(n, a & ~7u, s ? (RT << s) | (v & (((u64)1 << s) - 1)) : RT); } break;
        case 46: { u32 a = ADDR, s = (3 - (a & 3)) * 8; u32 v = rw(n, a & ~3u); ww(n, a & ~3u, s ? ((u32)RT << s) | (v & ((1u << s) - 1)) : (u32)RT); } break; case 47: break;
        case 48: RT = S32(rw(n, ADDR)); n->ll = 1; break; case 56: if (n->ll) ww(n, ADDR, (u32)RT); RT = n->ll; break;
        case 49: if (!(n->c0[C_STATUS] >> 29 & 1)) TRAP(11, 1); fw32(n, op >> 16 & 31, rw(n, ADDR)); break; case 53: if (!(n->c0[C_STATUS] >> 29 & 1)) TRAP(11, 1); fw64(n, op >> 16 & 31, rd(n, ADDR)); break; case 55: RT = rd(n, ADDR); break;
        case 57: if (!(n->c0[C_STATUS] >> 29 & 1)) TRAP(11, 1); ww(n, ADDR, fr32(n, op >> 16 & 31)); break; case 61: if (!(n->c0[C_STATUS] >> 29 & 1)) TRAP(11, 1); wd(n, ADDR, fr64(n, op >> 16 & 31)); break; case 63: wd(n, ADDR, RT); break;
        default: bad(n, op, 8); }
      n->r[0] = 0; n->pc = n->npc; n->npc = npc; n->bd = bd != 0; on:; } } }

void n64_frame(N64 *n) { run(n, n->frames); }
void n64_start(N64 *n, const u8 *rom, u32 size) { memset(n, 0, sizeof *n); n->rom = rom; n->rom_size = size; for (int i = 0; i < EVENTS; i++) n->at[i] = NEVER; n->at[EV_VI] = VI_TIME; n->sp[4] = 1; n->plugged[0] = 1;
  /* as the console's own start leaves it: the first megabyte in the memory, the machine's kind at 80000300 */
  u32 e = (rom_w(n, 8) - 0x100000) & 0x3ffffc /* this kind of cartridge names a place a megabyte further on */; for (u32 i = 0; i < 0x100000; i += 4) if (e + i < N64_RAM) n->ram[(e + i) >> 2] = rom_w(n, 0x1000 + i);
  n->ram[0x200 >> 2] = 0xac290000;      /* a word that the start's second part leaves there; the game looks for it */
  n64_sw(n, 0x300, 1); n64_sw(n, 0x304, 0); n64_sw(n, 0x308, 0xb0000000); n64_sw(n, 0x30c, 0); n64_sw(n, 0x310, 3); n64_sw(n, 0x318, N64_RAM); for (int i = 0; i < 16; i++) n->imem[i] = 0x3c0dbfc0; memcpy(n->dmem, n->ram, 0); for (u32 i = 0; i < 16; i++) n->dmem[i] = rom_w(n, i * 4);
  n->c0[C_STATUS] = 0x34000000; n->c0[15] = 0xb00; n->c0[16] = 0x7006e463; n->r[11] = S32(0xa4000040); n->r[20] = 1; n->r[22] = 0x78; n->r[29] = S32(0xa4001ff0); n->pc = 0x80000000 | e; n->npc = n->pc + 4; n->ri[3] = 0x14; n->vi[3] = 0x200; cmp_set(n); }
