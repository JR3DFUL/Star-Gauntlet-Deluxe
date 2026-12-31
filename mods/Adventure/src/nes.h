/* nes.h - a small NES (NTSC, 2A03 + 2C02) core with the MMC3 board. Plain C, no C runtime, no globals that change: everything lives in
   struct NES, so several machines can run side by side and a save state is a plain copy of the struct
   (same process: it holds the ROM pointers and the hook pointers).
   The including DLL must supply memcpy/memset if its compiler asks for them (as any /nodefaultlib DLL). */
#ifndef NES_CORE_INCLUDED
#define NES_CORE_INCLUDED
#include <stdint.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;

/* buttons for nes_frame, in the order the controller sends them */
enum { NES_A=0x01, NES_B=0x02, NES_SELECT=0x04, NES_START=0x08, NES_UP=0x10, NES_DOWN=0x20, NES_LEFT=0x40, NES_RIGHT=0x80 };
#define NES_W 256
#define NES_H 240
#define NES_ABUF 4096                 /* samples held until nes_audio fetches them */
enum { NES_IRQ_FRAME=1, NES_IRQ_DMC=2, NES_IRQ_MAP=4 };

typedef struct NESenv { u8 start, div, decay; } NESenv;

typedef struct NES {
  /* processor */
  u8 a, x, y, s, p; u16 pc;
  u8 nmi_edge, irq, int_now, int_prev, locked, stall;
  u64 cycles;
  /* cartridge: MMC3 */
  const u8 *prg, *chr; u32 prg_size, chr_size; u8 fourscreen;
  u8 sel, reg[8], mirror, ramprot, irq_latch, irq_cnt, irq_reload, irq_on, a12;
  u32 prgoff[4], chroff[8]; u16 ntoff[4];
  /* picture */
  u8 ctrl, mask, status, oamaddr, w, fx, rdbuf, iobus; u16 v, t;
  s32 line, dot, pend, ev; u8 odd, spr0now;
  u16 bg_lo, bg_hi, at_lo, at_hi;
  u8 nspr, sprn[8], spry[8]; s16 mapdot[2]; u8 nmapdot;
  u8 sl[256], sn[256];                /* the sprites of the line being drawn: colour | behind<<5 | opaque<<7; number */
  /* controller */
  u8 buttons, buttons2, strobe, shift, shift2;
  /* sound */
  u8 ar[0x18]; u8 apu_en; s32 apu_pend, apu_ev, fc_t; u8 fc_step, fc_mode;
  NESenv env[3]; u8 len[4]; s32 tm[5]; u8 seq[3]; u8 sw_div[2], sw_reload[2]; u8 lin, lin_reload; u16 lfsr; u16 per[3];
  u8 dmc_out, dmc_sh, dmc_bits, dmc_buf, dmc_full, dmc_silent; u16 dmc_addr, dmc_left;
  u32 smp_num, smp_den, smp_rem; s32 smp_left, smp_len; s64 acc, hp1, hp2, lp; s32 last_in;
  u32 aw, rd;
  /* counters */
  u32 frame, vblank_seen, badop, mapirqs, dma_n, dmc_n;
  /* hooks (optional): called before the instruction at pc if its bit is set in watch[pc>>3] */
  const u8 *watch; void (*watch_fn)(struct NES *, u16 pc, void *user); void *watch_user;
  u8 nopic;                           /* 1: the pictures are not wanted (the machine runs the same, fb/bg/layer stay as they are) */
  /* memory */
  u8 ram[0x800], wram[0x2000], nt[0x1000], pal[32], oam[256];
  /* result of the picture */
  struct { u16 v; u8 fx, ctrl, mask, reg[6], sel; } ln[NES_H];   /* at each line's start */
  u8 fb[NES_H][NES_W];                /* the console's colour number 0..63 */
  u8 bg[NES_H][NES_W];                /* the background alone: colour number | 0x40 if it is one of colours 1-3 (0 = the common backdrop) */
  u8 layer[NES_H][NES_W];             /* 0 background, 1 + sprite number */
  s16 abuf[NES_ABUF];
} NES;

int  nes_init(NES *g, const u8 *ines, u32 size);   /* power on; ines = the whole file with its header. 0 = not an MMC3 game */
void nes_reset(NES *g);
/* runs to the next VBlank (about 29780.5 processor cycles) */
void nes_frame(NES *g, u8 buttons);
/* takes up to max samples (mono, 48000 a second when one frame is shown 60 times a second: exactly 800 for every nes_frame, 0.16 % slow); returns how many. out==0 drops them */
int  nes_audio(NES *g, s16 *out, int max);
u8   nes_peek(const NES *g, u16 a);                /* read without side effects or time; registers read as 0 */
void nes_poke(NES *g, u16 a, u8 v);                /* RAM and battery RAM only */
void nes_step(NES *g);                             /* one instruction (or one interrupt entry) */
/* runs the program's own routine at addr until its RTS, as if called between two instructions of the main program. Registers are given and returned in g->a, x, y (the
   caller puts them back if wanted). Interrupts are held off. The banks stay as they are. Returns 0 if it did not return within maxcyc cycles. */
int  nes_call(NES *g, u16 addr, u32 maxcyc);
void nes_tile(const NES *g, u32 chr, u8 out[64]);  /* one 8x8 tile from CHR ROM (byte offset) to 0-3, row by row */
/* the 2C02's colours: 0xRRGGBB of colour number 0..63 (own table, worked out from the chip's signal levels: tools/palette.py) */
extern const u32 nes_rgb[64];
#endif
