/* gb.h - a small Game Boy (DMG) core. Plain C, no C runtime, no globals that change: everything lives in
   struct GB, so several machines can run side by side and a save state is a plain memcpy of the struct
   (same process: it holds the ROM pointer and the hook pointers).
   The including DLL must supply memcpy/memset if its compiler asks for them (as any /nodefaultlib DLL). */
#ifndef GB_CORE_INCLUDED
#define GB_CORE_INCLUDED
#include <stdint.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;

/* buttons for gb_frame */
enum { GB_A=0x01, GB_B=0x02, GB_SELECT=0x04, GB_START=0x08, GB_RIGHT=0x10, GB_LEFT=0x20, GB_UP=0x40, GB_DOWN=0x80 };
/* gb->layer: who drew the pixel */
enum { GB_L_BG=0, GB_L_WIN=1, GB_L_SPR=2 /* + OAM number 0..39 */ };

#define GB_W 160
#define GB_H 144
#define GB_CYC_FRAME 70224            /* clocks per picture: 4194304/70224 = 59.7275 Hz */
#define GB_ABUF 4096                  /* stereo samples held until gb_audio fetches them */

typedef struct GBch {                 /* one sound channel */
  u8 on, dac, vol, env_t, duty_pos, wave_buf, sweep_on, sweep_t, neg_used;
  u16 len, freq, sweep_f, lfsr;
  s32 timer;                          /* clocks to its next step */
} GBch;

typedef struct GB {
  /* processor: r[] = B C D E H L F A */
  u8 r[8]; u16 sp, pc;
  u8 ime, ei_pend, halted, haltbug, locked;
  u8 ie, iflag;
  /* timer */
  u16 div; u8 tima, tma, tac, tima_reload;
  /* joypad */
  u8 joyp, buttons;
  /* cartridge: MBC1 */
  const u8 *rom; u32 rom_size; u8 bank1, bank2, mode1, ramen; u16 rombank;
  /* DMA */
  u8 dma, dma_on; u16 dma_pos;
  /* picture */
  u8 lcdc, stat, scy, scx, ly, lyc, bgp, obp0, obp1, wy, wx;
  u8 mode, statline, wy_hit, wline, win_drawn, nspr, lcd_first, ly_reg;
  s32 dot, m3len, px;
  u8 spr[10];                         /* OAM numbers on this line, front one first */
  /* sound */
  u8 nr[0x30];                        /* FF10-FF3F as written */
  GBch ch[4]; u8 seq, apu_on; u32 apu_pend;
  u32 smp_num, smp_den, smp_rem; s32 smp_left, smp_len; s32 acc_l, acc_r; s64 cap_l, cap_r;
  u32 aw, ar;
  /* counters */
  u64 cycles; u32 frame, frame_cyc, vblank_seen;
  u32 lost_vram, lost_oam;            /* CPU writes thrown away because the PPU held the memory */
  /* hooks (optional): called before the instruction at pc if its bit is set in watch[pc>>3] */
  const u8 *watch; void (*watch_fn)(struct GB *, u16 pc, void *user); void *watch_user;
  /* memory */
  u8 wram[0x2000], hram[0x80], vram[0x2000], oam[0xA0], io[0x80];
  u8 sram[0x2000]; u32 sram_off;      /* cartridge RAM (8 KB, one bank; Dream Land 2 keeps its objects there); sram_off: accesses while it was switched off */
  /* result of the picture */
  u8 fb[GB_H][GB_W];                  /* shade 0 (lightest) .. 3 after the palettes */
  u8 layer[GB_H][GB_W];               /* GB_L_* */
  struct { u8 scx, scy, lcdc, bgp, obp0, obp1, wx, wy; } line[GB_H];  /* registers at each line's start */
  s16 abuf[GB_ABUF][2];
} GB;

void gb_init(GB *g, const u8 *rom, u32 size);      /* power on, state as the boot ROM leaves it */
/* runs to the next VBlank (or 70224 clocks if the LCD is off). Returns 1 if a picture was finished. */
int  gb_frame(GB *g, u8 buttons);
/* takes up to max stereo samples (interleaved s16 L,R); returns how many. If out==0 they are dropped.
   60 Hz host: gb_audio_60hz(g,1) (the default) makes one Game Boy frame exactly 800 samples = 48000/60, so one
   gb_frame per 60 Hz frame never runs dry or over; game and pitch are then 0.456 % fast (8 cents).
   gb_audio_60hz(g,0) gives true 48000 Hz time (803.65 samples a frame) for hosts that pace by sound. */
int  gb_audio(GB *g, s16 *out, int max);
void gb_audio_60hz(GB *g, int on);
u8   gb_peek(const GB *g, u16 a);                  /* read without side effects or time */
void gb_poke(GB *g, u16 a, u8 v);                  /* RAM only: writes WRAM/HRAM/VRAM/OAM/cartridge RAM without time */
void gb_step(GB *g);                               /* one instruction (tests, tools) */
/* runs the program's own routine at addr (must return by RET), as if called between two instructions of the
   main program: registers are given/returned in g->r and put back by the caller if wanted. ROM bank stays as
   it is unless bank>=0. Interrupts are held off. Returns 0 if it did not return within maxcyc clocks. */
int  gb_call(GB *g, int bank, u16 addr, u32 maxcyc);
/* decodes one 8x8 tile from VRAM (addr = 0x0000..0x17F0 inside VRAM) to 0-3, row by row */
void gb_tile(const GB *g, u32 addr, u8 out[64]);
#endif
