/* k64_n64.h - the console of 1996 as far as Kirby 64 needs it: processor, coprocessors 0 and 1, the chips' registers. The picture is not made here: the drawing lists are handed over as they are
   Copyright (C) 2026 Star Gauntlet Deluxe contributors. SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef N64_H
#define N64_H
#include <stdint.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64; typedef float f32; typedef double f64;
#define N64_RAM 0x400000u
enum { EV_VI, EV_CMP, EV_PI, EV_SI, EV_AI, EV_SP, EV_DP, EVENTS };
enum { K_A = 0x8000, K_B = 0x4000, K_Z = 0x2000, K_START = 0x1000, K_UP = 0x800, K_DOWN = 0x400, K_LEFT = 0x200, K_RIGHT = 0x100, K_L = 0x20, K_R = 0x10, K_CUP = 8, K_CDOWN = 4, K_CLEFT = 2, K_CRIGHT = 1 };
typedef struct N64 N64;
typedef void (*N64Watch)(N64 *n, u32 pc, void *user);
typedef void (*N64Task)(N64 *n, u32 type, void *user); typedef void (*N64Sound)(N64 *n, u32 at, u32 bytes, u32 rate, void *user);
struct N64 {
  /* the state: everything up to `rom` can be kept and put back as it is */
  u64 r[32], hi, lo, f[32]; u64 c0[32]; u32 pc, npc, fcr; u8 bd, ll;
  u64 now, at[EVENTS], cmp_base; u64 insns, idled;
  u32 mi_mode, mi_mask, mi_intr, sp[8], sp_pc, dp[8], vi[14], ai[6], pi[13], si[7], ri[8]; u32 ai_len[2]; u8 ai_full;
  u32 dmem[1024], imem[1024]; u8 pif[64]; u8 eep[512]; u8 eep_new;
  u16 pad[4]; s8 stick[4][2]; u8 plugged[4];
  u32 frames, tasks[8], stop /* where it could not go on */, stop_why;
  u32 ram[N64_RAM / 4 + 2];
  /* not part of the state */
  const u8 *rom; u32 rom_size; N64Watch watch; void *user; const u32 *marks /* a bit for each word of the ram: watch is asked before that instruction */; N64Task task; N64Sound sound /* set: the sound is worked out too, and every piece that the game gives to its loudspeakers is told (address, bytes, samples a second) */; u32 sound_why[2] /* where its program could not go on */; u64 sp_steps; u32 sp_runs;
};
void n64_start(N64 *n, const u8 *rom, u32 size);
void n64_frame(N64 *n);      /* on to the next picture */
/* the game's memory by its own addresses; words as the processor sees them */
static inline u32 n64_w(const N64 *n, u32 a) { return n->ram[(a & 0x3fffff) >> 2]; }
static inline void n64_sw(N64 *n, u32 a, u32 v) { n->ram[(a & 0x3fffff) >> 2] = v; }
static inline u8 n64_b(const N64 *n, u32 a) { return ((const u8 *)n->ram)[(a & 0x3fffff) ^ 3]; }
static inline void n64_sb(N64 *n, u32 a, u8 v) { ((u8 *)n->ram)[(a & 0x3fffff) ^ 3] = v; }
static inline u16 n64_h(const N64 *n, u32 a) { return ((const u16 *)n->ram)[((a & 0x3fffff) >> 1) ^ 1]; }
static inline void n64_sh(N64 *n, u32 a, u16 v) { ((u16 *)n->ram)[((a & 0x3fffff) >> 1) ^ 1] = v; }
static inline f32 n64_f(const N64 *n, u32 a) { union { u32 u; f32 f; } x = {n64_w(n, a)}; return x.f; }
static inline void n64_sf(N64 *n, u32 a, f32 v) { union { f32 f; u32 u; } x = {v}; n64_sw(n, a, x.u); }
#endif
