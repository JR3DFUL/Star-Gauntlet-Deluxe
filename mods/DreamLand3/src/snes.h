/* snes.h - a small Super Nintendo core with the SA-1 (second processor in the cartridge). Plain C, no C runtime, no globals that change: everything lives in struct SNES, so several machines can run side by side and a
   saved state is a plain copy of the struct (call snes_remap afterwards: it holds pointers into itself). The including DLL must supply memcpy/memset. The same idea as gb.h (Dream Land 2) and nes.h (Adventure). */
#ifndef SNES_CORE_INCLUDED
#define SNES_CORE_INCLUDED
#include <stdint.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;

/* buttons, as the game reads them in 4218 */
enum { SN_R=0x10, SN_L=0x20, SN_X=0x40, SN_A=0x80, SN_RIGHT=0x100, SN_LEFT=0x200, SN_DOWN=0x400, SN_UP=0x800, SN_START=0x1000, SN_SELECT=0x2000, SN_Y=0x4000, SN_B=0x8000 };
enum { SN_LINE = 1364, SN_LINES = 262 };      /* master clocks (21.477 MHz) in a line, lines in a picture */
enum { F_C=1, F_Z=2, F_I=4, F_D=8, F_X=16, F_M=32, F_V=64, F_N=128 };

struct SNES;
typedef struct Cpu65 {      /* one 65816 */
  u16 a, x, y, s, d, pc; u8 pb, db, p, e;
  u8 wait, stop, nmi, irq /* the lines: nmi an edge kept until taken, irq a level */, id /* 0 the console's, 1 the SA-1's */;
  s64 t;                    /* master clock it has reached */
  u64 count;                /* instructions so far */
  u8 idle; u32 idle_at; s32 idle_a, idle_t; s64 idle_seen;      /* 1: it only waits for a byte (idle_at) to change; one turn takes idle_t clocks, its first half idle_a; idle_seen: asleep, but known to have reached this time */
  const u8 *watch; void (*watch_fn)(struct SNES *, struct Cpu65 *, u32 pc, void *user); void *watch_user;      /* optional: called before the instruction at pc (24 bits) if the bit of its low 16 is set in watch (8 KB); the bank is the asked one's to look at */
  u8 *rp[8192], *wp[8192];  /* 2 KB pages: where to read and write directly; 0 = through a function */
} Cpu65;

enum { SN_ABUF = 4096 };      /* the samples of the last eighth of a second, 32000 a second, left and right */
typedef struct DspVoice { s16 buf[12], env, hid; s32 frac; u16 addr; u8 pos, at, head, mode, wait, ended; } DspVoice;
typedef struct Dsp { DspVoice v[8]; s32 count; u16 noise, eat, elen; u8 odd, kon, hat; s16 hist[2][8]; u32 w, clipped; s16 out[SN_ABUF][2]; } Dsp;      /* w: samples made so far */
typedef struct Spc {        /* the sound processor (SPC700) */
  u8 a, x, y, sp, psw; u16 pc; u8 in[4], out[4]; u8 boot, bidx; u16 baddr;      /* boot: 1, 2 waits for data as the console's own start program does; 0 = the game's program runs */
  u8 ctl, dspa, tdiv[3], tcnt[3], tout[3]; s32 tpre[3]; u8 stopped; s64 t /* in 1/1.024 MHz */; u64 count; u8 dsp[128], no_sound; /* 1: no samples are made */ s32 cyc; Dsp d; u8 ram[65536];
} Spc;

typedef struct Dma { u8 ctl, b, ab, ib, line, rep, on; u16 a, n, a2; u8 unused; } Dma;

typedef struct SNES {
  Cpu65 c, s;               /* the console's processor, the SA-1's */
  Spc spc;
  const u8 *rom; u32 rom_size;
  /* console registers */
  u8 nmitimen, memsel, wrio, hdmaen, mdmaen, rdnmi, timeup, hvb, joy_busy; u16 htime, vtime; u8 mula, divb; u16 diva, rddiv, rdmpy; u32 wmadd; u16 joy[4], pad[2]; u8 strobe; u8 joyn[2]; u8 openbus;
  Dma dma[8]; s32 line; s64 line_t; u32 frame; s64 irq_at;
  /* picture unit */
  u8 r[64]; u8 oam[544]; u16 cg[256]; u16 vram[32768]; u16 bgh[4], bgv[4]; u8 bglatch, bglatch2; u16 m7[6]; s16 m7h, m7v; u8 m7latch; u16 vmadd, vmread; u16 oamadd; u8 oamlatch, cgadd, cgflip, cglatch; u16 fixed;
  u8 hlatch, vlatch_f, hflip, vflip; u16 hpos, vpos; s32 mpy; u8 overscan, mosaic_line;
  /* SA-1 */
  u8 sa[0x100];             /* 2200..22FF as written */
  u8 cfr, sfr; u16 hcr, vcr; s64 mr; u8 of; u8 brf_line; u8 cc1; u32 vda; u8 vbit; u8 sa_run; s64 sa_tm0; u8 sa_tm_hit;
  /* memory */
  u8 wram[0x20000], iram[0x800], bw[0x40000]; u32 bw_mask;
  /* the picture: 15 bit colours; 512 across, because this game mixes two pictures by half pixels */
  u16 fb[240][512]; u8 hires_seen; u8 no_draw /* 1: nothing is painted (fast) */, can_idle /* 1: waiting loops are passed over in one go; the result is the same */; u32 modes_seen;
  void (*line_fn)(struct SNES *, void *); void *line_user;      /* if set, called for each line of the picture (n->line, from 1 on) in place of the painting: whoever wants the layers apart */
  /* what was asked of the machine and is not there; for finding out only */
  u32 odd[8]; u32 odd_at[8];
} SNES;

void snes_init(SNES *n, const u8 *rom, u32 size); void snes_remap(SNES *n); void snes_frame(SNES *n, u16 pad1, u16 pad2);
u8 snes_read(SNES *n, int cpu, u32 a); void snes_write(SNES *n, int cpu, u32 a, u8 v);      /* as that processor sees it, without taking time */
#endif
