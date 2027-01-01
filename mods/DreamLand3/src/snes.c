/* snes.c - see snes.h. Two processors run in turn, one instruction each, whichever is behind; the picture is made line by line; the sound processor catches up whenever a mailbox is touched and at every line's end. All
 * whole numbers, no clock of the PC: the same buttons always give the same run. */
#include "snes.h"
void *memcpy(void *, const void *, size_t); void *memset(void *, int, size_t);
#define ODD(k, a) (n->odd[k]++, n->odd_at[k] = (a))      /* 0 BRK 1 COP 2 STP 3 sound stops 4 a place that is not there 5 a register not made here */
#include "spc.h"

#ifdef SN_TRACE      /* tools only: is told of every byte a processor reads or writes */
void trace_w(SNES *n, Cpu65 *c, u32 a, u8 v), trace_r(SNES *n, Cpu65 *c, u32 a, u8 v);
#else
#define trace_w(n, c, a, v) (void)0
#define trace_r(n, c, a, v) (void)0
#endif

/* ---- where things lie */
static u32 rom_at(SNES *n, u32 a) {      /* a place of the program, through the four switches 2220 to 2223 */
  u32 k, o; if (a >= 0xc00000) { k = a >> 20 & 3; o = (u32)(n->sa[0x20 + k] & 7) << 20 | (a & 0xfffff); }
  else { k = (a >> 21 & 1) | (a >> 22 & 2); u8 v = n->sa[0x20 + k]; o = (u32)(v & 0x80 ? v & 7 : (int)k) << 20 | (a >> 1 & 0xf8000) | (a & 0x7fff); }
  return o % n->rom_size; }
static u32 bw_page(SNES *n, int cpu) { return (u32)(cpu ? n->sa[0x25] & 0x7f : n->sa[0x24] & 0x1f) << 13; }
void snes_remap(SNES *n) {
  for (int cpu = 0; cpu < 2; cpu++) { Cpu65 *c = cpu ? &n->s : &n->c;
    for (u32 p = 0; p < 8192; p++) { u32 a = p << 11, b = a >> 16, o = a & 0xffff; u8 *r = 0, *w = 0;
      if (!(b & 0x40)) { if (o < 0x2000) { if (!cpu) r = w = n->wram + o; else if (o < 0x800) r = w = n->iram; } else if (o == 0x3000) r = w = n->iram; else if (o >= 0x6000 && o < 0x8000) { if (!(cpu && (n->sa[0x25] & 0x80))) r = w = n->bw + ((bw_page(n, cpu) | (o & 0x1fff)) & n->bw_mask); } else if (o >= 0x8000) r = (u8 *)n->rom + rom_at(n, a); }
      else if (b >= 0xc0) r = (u8 *)n->rom + rom_at(n, a); else if (b >= 0x40 && b < 0x50) r = w = n->bw + (a & 0xfffff & n->bw_mask); else if (!cpu && (b == 0x7e || b == 0x7f)) r = w = n->wram + (a & 0x1ffff);
      c->rp[p] = r; c->wp[p] = w; } } }

/* ---- the lines that ask a processor to stop what it does */
static void lines(SNES *n) {
  n->s.irq = ((n->cfr & n->sa[0x0a] & 0xe0) != 0); n->c.irq = n->timeup || (n->sfr & n->sa[0x01] & 0xa0); }

/* ---- SA-1 */
static u8 bw_bits(SNES *n, u32 a) { return n->sa[0x3f] & 0x80 ? n->bw[(a >> 2) & n->bw_mask] >> ((a & 3) * 2) & 3 : n->bw[(a >> 1) & n->bw_mask] >> ((a & 1) * 4) & 15; }
static void bw_bits_wr(SNES *n, u32 a, u8 v) { if (n->sa[0x3f] & 0x80) { u8 *p = n->bw + ((a >> 2) & n->bw_mask); int s = (a & 3) * 2; *p = (u8)((*p & ~(3 << s)) | (v & 3) << s); } else { u8 *p = n->bw + ((a >> 1) & n->bw_mask); int s = (a & 1) * 4; *p = (u8)((*p & ~(15 << s)) | (v & 15) << s); } }
static u8 rom8(SNES *n, u32 a) { return n->s.rp[a >> 11] ? n->s.rp[a >> 11][a & 0x7ff] : 0; }
static u32 sa24(SNES *n, int r) { return n->sa[r] | (u32)n->sa[r + 1] << 8 | (u32)n->sa[r + 2] << 16; }
static void sa_dma(SNES *n) {
  u32 k = n->sa[0x38] | (u32)n->sa[0x39] << 8, s = sa24(n, 0x32), d = sa24(n, 0x35); int from = n->sa[0x30] & 3, to = n->sa[0x30] >> 2 & 1;
  for (u32 i = 0; i < k; i++, s++, d++) { u8 v = from == 0 ? rom8(n, s & 0xffffff) : from == 1 ? n->bw[s & n->bw_mask] : n->iram[s & 0x7ff]; if (to) n->bw[d & n->bw_mask] = v; else n->iram[d & 0x7ff] = v; }
  n->s.t += (s64)k * (from == 1 || to ? 4 : 2); n->cfr |= 0x20; lines(n); }
static void sa_cc2(SNES *n, int half) {      /* eight points, one byte each, become a row of a character */
  int bpp = 8 >> (n->sa[0x31] & 3), lb = n->brf_line; u32 d = (n->sa[0x35] | (u32)n->sa[0x36] << 8) & 0x7ff & ~(u32)(bpp * 16 - 1); d += (u32)((lb >> 3) * bpp * 8 + (lb & 7) * 2);
  for (int pl = 0; pl < bpp; pl++) { u8 v = 0; for (int i = 0; i < 8; i++) v = (u8)(v << 1 | (n->sa[0x40 + half * 8 + i] >> pl & 1)); n->iram[(d + (u32)((pl >> 1) * 16 + (pl & 1))) & 0x7ff] = v; }
  n->brf_line = (u8)((lb + 1) & 15); }
static u8 sa_cc1(SNES *n, u32 a) {      /* the console fetches: rows of packed points come out as characters */
  int bpp = 8 >> (n->sa[0x31] & 3); u32 size = (u32)bpp * 8, w = n->sa[0x31] >> 2 & 7; if (w > 5) w = 5; u32 sda = sa24(n, 0x32), off = (a - sda) & n->bw_mask, dd = (n->sa[0x35] | (u32)n->sa[0x36] << 8) & 0x7ff & ~(size * 2 - 1), t = off / size;
  if (!(off & (size - 1))) { u32 tx = t & ((1u << w) - 1), ty = t >> w, bpl = (u32)bpp << w, at = sda + ty * 8 * bpl + tx * (u32)bpp;
    for (u32 y = 0; y < 8; y++, at += bpl) { u8 o[8] = {0}; for (u32 x = 0; x < 8; x++) { u32 bit = x * (u32)bpp; u8 v = (u8)(n->bw[(at + (bit >> 3)) & n->bw_mask] >> (bit & 7)); for (int pl = 0; pl < bpp; pl++) o[pl] = (u8)(o[pl] << 1 | (v >> pl & 1)); }
      for (int pl = 0; pl < bpp; pl++) n->iram[(dd + (t & 1) * size + y * 2 + (u32)((pl >> 1) * 16 + (pl & 1))) & 0x7ff] = o[pl]; } }
  return n->iram[(dd + (off & (size * 2 - 1))) & 0x7ff]; }
static u32 sa_bits(SNES *n) { u32 v = 0; for (u32 i = 0; i < 4; i++) v |= (u32)rom8(n, (n->vda + i) & 0xffffff) << (i * 8); return v >> n->vbit; }
static void sa_bits_on(SNES *n) { u32 k = n->sa[0x58] & 15; if (!k) k = 16; k += n->vbit; n->vda += (k >> 4) * 2; n->vbit = (u8)(k & 15); }
static u8 sa_read(SNES *n, int cpu, u32 r) {
  if (!cpu) { if (r == 0) return (u8)((n->sfr & 0xa0) | (n->sa[0x09] & 0x5f)); if (r == 0x0e) return 0x23; return n->openbus; }
  switch (r) { case 1: return (u8)((n->cfr & 0xf0) | (n->sa[0x00] & 15));
    case 2: { s64 p = (n->s.t - n->line_t) / 4; n->hcr = (u16)(p < 0 ? 0 : p > 340 ? 340 : p); n->vcr = (u16)n->line; return (u8)n->hcr; } case 3: return (u8)(n->hcr >> 8); case 4: return (u8)n->vcr; case 5: return (u8)(n->vcr >> 8);
    case 6: case 7: case 8: case 9: case 10: return (u8)(n->mr >> ((r - 6) * 8)); case 11: return n->of;
    case 12: return (u8)sa_bits(n); case 13: { u8 v = (u8)(sa_bits(n) >> 8); if (n->sa[0x58] & 0x80) sa_bits_on(n); return v; }
    default: return n->openbus; } }
static void sa_write(SNES *n, int cpu, u32 r, u8 v) {
  static const u8 console_only[2] = {0};  (void)console_only; int con = r < 0x09 || (r >= 0x20 && r <= 0x24) || r == 0x26 || r == 0x28 || r == 0x29, both = r >= 0x31 && r <= 0x37; if (r > 0x5b || (!both && con == cpu)) { ODD(5, 0x2200 + r); return; }
  u8 old = n->sa[r]; n->sa[r] = v;
  switch (r) {
    case 0x00: if ((old & 0x20) && !(v & 0x20)) { Cpu65 *c = &n->s; c->e = 1; c->p = 0x34; c->d = 0; c->db = c->pb = 0; c->s = 0x1ff; c->x &= 0xff; c->y &= 0xff; c->pc = (u16)(n->sa[3] | n->sa[4] << 8); c->wait = c->stop = c->nmi = 0; if (c->t < n->c.t) c->t = n->c.t; } n->sa_run = !(v & 0x60); if (v & 0x80) n->cfr |= 0x80; if (v & 0x10) { n->cfr |= 0x10; if (n->sa[0x0a] & 0x10) n->s.nmi = 1; } lines(n); break;
    case 0x01: case 0x0a: lines(n); break; case 0x02: n->sfr &= (u8)~(v & 0xa0); lines(n); break; case 0x0b: n->cfr &= (u8)~(v & 0xf0); lines(n); break;
    case 0x09: if (v & 0x80) n->sfr |= 0x80; lines(n); break; case 0x11: n->sa_tm0 = n->s.t; break;
    case 0x20: case 0x21: case 0x22: case 0x23: case 0x24: case 0x25: snes_remap(n); break;
    case 0x30: if (!(v & 0x20)) n->cc1 = 0; if (v & 0x80) n->brf_line = 0; break; case 0x31: if (v & 0x80) { n->cc1 = 0; n->brf_line = 0; } break;
    case 0x36: { u8 d = n->sa[0x30]; if ((d & 0xb0) == 0xb0) { n->cc1 = 1; n->sfr |= 0x20; lines(n); } else if ((d & 0xa4) == 0x80) sa_dma(n); break; } case 0x37: if ((n->sa[0x30] & 0xa4) == 0x84) sa_dma(n); break;
    case 0x47: case 0x4f: if ((n->sa[0x30] & 0xb0) == 0xa0) sa_cc2(n, r == 0x4f); break;
    case 0x50: if (v & 2) n->mr = 0; break;
    case 0x54: { s16 a = (s16)(n->sa[0x51] | n->sa[0x52] << 8), b = (s16)(n->sa[0x53] | n->sa[0x54] << 8); u8 m = n->sa[0x50];
      if (m & 2) { n->mr += (s32)a * b; n->of = n->mr > 0x7fffffffffll || n->mr < -0x8000000000ll ? 0x80 : 0; n->mr = (s64)((u64)n->mr << 24) >> 24; } else if (m & 1) { u16 d = (u16)b; if (!d) n->mr = 0; else { s32 q = a / (s32)d, e = a % (s32)d; if (e < 0) { e += d; q--; } n->mr = (s64)((u32)(u16)q | (u32)e << 16); } n->sa[0x51] = n->sa[0x52] = 0; } else n->mr = (u32)((s32)a * b);
      n->sa[0x53] = n->sa[0x54] = 0; break; }
    case 0x58: if (!(v & 0x80)) sa_bits_on(n); break; case 0x5b: n->vda = sa24(n, 0x59) & ~1u; n->vbit = (u8)((n->sa[0x59] & 1) * 8); break; } }

/* ---- the picture unit's registers */
static u16 vm_at(SNES *n) { u16 a = n->vmadd; switch (n->r[0x15] >> 2 & 3) { case 1: return (u16)((a & 0xff00) | (a & 0x1f) << 3 | (a >> 5 & 7)); case 2: return (u16)((a & 0xfe00) | (a & 0x3f) << 3 | (a >> 6 & 7)); case 3: return (u16)((a & 0xfc00) | (a & 0x7f) << 3 | (a >> 7 & 7)); } return a; }
static const u8 vm_step[4] = {1, 32, 128, 128};
static u8 ppu_read(SNES *n, u32 r) { switch (r) {
  case 0x34: return (u8)n->mpy; case 0x35: return (u8)(n->mpy >> 8); case 0x36: return (u8)(n->mpy >> 16);
  case 0x37: n->hpos = (u16)((n->c.t - n->line_t) / 4); n->vpos = (u16)n->line; n->vlatch_f = 1; return n->openbus;
  case 0x38: { u16 a = n->oamadd++; n->oamadd &= 0x3ff; return n->oam[a < 0x200 ? a : 0x200 | (a & 0x1f)]; }
  case 0x39: { u8 v = (u8)n->vmread; if (!(n->r[0x15] & 0x80)) { n->vmread = n->vram[vm_at(n) & 0x7fff]; n->vmadd = (u16)(n->vmadd + vm_step[n->r[0x15] & 3]); } return v; }
  case 0x3a: { u8 v = (u8)(n->vmread >> 8); if (n->r[0x15] & 0x80) { n->vmread = n->vram[vm_at(n) & 0x7fff]; n->vmadd = (u16)(n->vmadd + vm_step[n->r[0x15] & 3]); } return v; }
  case 0x3b: { u8 v = n->cgflip ? (u8)(n->cg[n->cgadd++] >> 8) : (u8)n->cg[n->cgadd]; n->cgflip ^= 1; return v; }
  case 0x3c: { u8 v = n->hflip ? (u8)(n->hpos >> 8) : (u8)n->hpos; n->hflip ^= 1; return v; } case 0x3d: { u8 v = n->vflip ? (u8)(n->vpos >> 8) : (u8)n->vpos; n->vflip ^= 1; return v; }
  case 0x3e: return 1; case 0x3f: { u8 v = (u8)((n->vlatch_f << 6) | 3 | (n->frame & 1) << 7); n->vlatch_f = 0; n->hflip = n->vflip = 0; return v; } default: return n->openbus; } }
static void ppu_write(SNES *n, u32 r, u8 v) { n->r[r] = v; switch (r) {
  case 0x02: case 0x03: n->oamadd = (u16)((n->r[2] | (n->r[3] & 1) << 8) << 1); break;
  case 0x04: { u16 a = n->oamadd; if (a >= 0x200) n->oam[0x200 | (a & 0x1f)] = v; else if (a & 1) { n->oam[a - 1] = n->oamlatch; n->oam[a] = v; } else n->oamlatch = v; n->oamadd = (u16)((a + 1) & 0x3ff); break; }
  case 0x0d: n->m7h = (s16)((u16)((v << 8 | n->m7latch) << 3)) >> 3; n->m7latch = v; /* fall through */ case 0x0f: case 0x11: case 0x13: { int b = (int)(r - 0x0d) >> 1; n->bgh[b] = (u16)((v << 8 | (n->bglatch & 0xf8) | (n->bglatch2 & 7)) & 0x3ff); n->bglatch = v; n->bglatch2 = v; break; }
  case 0x0e: n->m7v = (s16)((u16)((v << 8 | n->m7latch) << 3)) >> 3; n->m7latch = v; /* fall through */ case 0x10: case 0x12: case 0x14: { int b = (int)(r - 0x0e) >> 1; n->bgv[b] = (u16)((v << 8 | n->bglatch) & 0x3ff); n->bglatch = v; break; }
  case 0x16: n->vmadd = (u16)((n->vmadd & 0xff00) | v); n->vmread = n->vram[vm_at(n) & 0x7fff]; break; case 0x17: n->vmadd = (u16)((n->vmadd & 0xff) | v << 8); n->vmread = n->vram[vm_at(n) & 0x7fff]; break;
  case 0x18: { u16 *p = n->vram + (vm_at(n) & 0x7fff); *p = (u16)((*p & 0xff00) | v); if (!(n->r[0x15] & 0x80)) n->vmadd = (u16)(n->vmadd + vm_step[n->r[0x15] & 3]); break; } case 0x19: { u16 *p = n->vram + (vm_at(n) & 0x7fff); *p = (u16)((*p & 0xff) | v << 8); if (n->r[0x15] & 0x80) n->vmadd = (u16)(n->vmadd + vm_step[n->r[0x15] & 3]); break; }
  case 0x1b: case 0x1c: case 0x1d: case 0x1e: case 0x1f: case 0x20: n->m7[r - 0x1b] = (u16)(v << 8 | n->m7latch); n->m7latch = v; if (r <= 0x1c) n->mpy = (s32)(s16)n->m7[0] * (s8)(n->m7[1] >> 8); break;
  case 0x21: n->cgadd = v; n->cgflip = 0; break; case 0x22: if (n->cgflip) n->cg[n->cgadd++] = (u16)((v & 0x7f) << 8 | n->cglatch); else n->cglatch = v; n->cgflip ^= 1; break;
  case 0x32: if (v & 0x20) n->fixed = (u16)((n->fixed & ~0x1f) | (v & 31)); if (v & 0x40) n->fixed = (u16)((n->fixed & ~0x3e0) | (v & 31) << 5); if (v & 0x80) n->fixed = (u16)((n->fixed & ~0x7c00) | (v & 31) << 10); break; } }
#include "ppu.h"

/* ---- the console's other registers */
static u8 con_read(SNES *n, u32 a) { switch (a) {
  case 0x4016: { u8 v = (u8)(n->joyn[0] < 16 ? n->pad[0] >> (15 - n->joyn[0]) & 1 : 1); if (!n->strobe) n->joyn[0]++; return v; } case 0x4017: { u8 v = (u8)(n->joyn[1] < 16 ? n->pad[1] >> (15 - n->joyn[1]) & 1 : 1); if (!n->strobe) n->joyn[1]++; return v | 0x1c; }
  case 0x4210: { u8 v = (u8)(n->rdnmi | 2); n->rdnmi = 0; return v; } case 0x4211: { u8 v = n->timeup ? 0x80 : 0; n->timeup = 0; lines(n); return v; }
  case 0x4212: { s64 h = n->c.t - n->line_t; return (u8)(n->hvb | (h >= 1096 || h < 4 ? 0x40 : 0) | (n->joy_busy ? 1 : 0)); } case 0x4213: return n->wrio;
  case 0x4214: return (u8)n->rddiv; case 0x4215: return (u8)(n->rddiv >> 8); case 0x4216: return (u8)n->rdmpy; case 0x4217: return (u8)(n->rdmpy >> 8);
  case 0x4218: case 0x4219: case 0x421a: case 0x421b: case 0x421c: case 0x421d: case 0x421e: case 0x421f: return (u8)(n->joy[(a - 0x4218) >> 1] >> ((a & 1) * 8)); }
  if (a >= 0x4300 && a < 0x4380) { Dma *d = &n->dma[a >> 4 & 7]; switch (a & 15) { case 0: return d->ctl; case 1: return d->b; case 2: return (u8)d->a; case 3: return (u8)(d->a >> 8); case 4: return d->ab; case 5: return (u8)d->n; case 6: return (u8)(d->n >> 8); case 7: return d->ib; case 8: return (u8)d->a2; case 9: return (u8)(d->a2 >> 8); case 10: return d->line; default: return d->unused; } }
  return n->openbus; }
static void dma_go(SNES *n, u8 on);
static void irq_when(SNES *n) {      /* when in this line the clock for the picture's place rings, or never */
  int m = n->nmitimen >> 4 & 3; n->irq_at = 0x7fffffffffffffffll; if (!m || ((m & 2) && n->line != (n->vtime & 0x1ff))) return; s64 t = n->line_t + (m & 1 ? (s64)(n->htime & 0x1ff) * 4 + 14 : 10); if (t > n->c.t || (m & 1) == 0) n->irq_at = t; if (n->irq_at < n->c.t && (m & 1) == 0 && n->c.t > n->line_t + 40) n->irq_at = 0x7fffffffffffffffll; }
static void con_write(SNES *n, u32 a, u8 v) { switch (a) {
  case 0x4016: n->strobe = v & 1; if (v & 1) n->joyn[0] = n->joyn[1] = 0; return;
  case 0x4200: if (!(n->nmitimen & 0x80) && (v & 0x80) && (n->rdnmi & 0x80)) n->c.nmi = 1; n->nmitimen = v; if (!(v & 0x30)) { n->timeup = 0; lines(n); } irq_when(n); return; case 0x4201: n->wrio = v; return; case 0x4202: n->mula = v; return; case 0x4203: n->rdmpy = (u16)(n->mula * v); n->rddiv = v; return;
  case 0x4204: n->diva = (u16)((n->diva & 0xff00) | v); return; case 0x4205: n->diva = (u16)((n->diva & 0xff) | v << 8); return; case 0x4206: if (v) { n->rddiv = n->diva / v; n->rdmpy = n->diva % v; } else { n->rddiv = 0xffff; n->rdmpy = n->diva; } return;
  case 0x4207: n->htime = (u16)((n->htime & 0x100) | v); irq_when(n); return; case 0x4208: n->htime = (u16)((n->htime & 0xff) | (v & 1) << 8); irq_when(n); return; case 0x4209: n->vtime = (u16)((n->vtime & 0x100) | v); irq_when(n); return; case 0x420a: n->vtime = (u16)((n->vtime & 0xff) | (v & 1) << 8); irq_when(n); return;
  case 0x420b: dma_go(n, v); return; case 0x420c: n->hdmaen = v; return; case 0x420d: n->memsel = v & 1; return; }
  if (a >= 0x4300 && a < 0x4380) { Dma *d = &n->dma[a >> 4 & 7]; switch (a & 15) { case 0: d->ctl = v; break; case 1: d->b = v; break; case 2: d->a = (u16)((d->a & 0xff00) | v); break; case 3: d->a = (u16)((d->a & 0xff) | v << 8); break; case 4: d->ab = v; break; case 5: d->n = (u16)((d->n & 0xff00) | v); break; case 6: d->n = (u16)((d->n & 0xff) | v << 8); break;
    case 7: d->ib = v; break; case 8: d->a2 = (u16)((d->a2 & 0xff00) | v); break; case 9: d->a2 = (u16)((d->a2 & 0xff) | v << 8); break; case 10: d->line = v; break; default: d->unused = v; } } }
static u8 bbus_read(SNES *n, u32 r) { if (r < 0x40) return ppu_read(n, r); if (r < 0x80) { spc_run(n, n->c.t); return n->spc.out[r & 3]; } if (r == 0x80) { u8 v = n->wram[n->wmadd]; n->wmadd = (n->wmadd + 1) & 0x1ffff; return v; } return n->openbus; }
static void bbus_write(SNES *n, u32 r, u8 v) { if (r < 0x34) { ppu_write(n, r, v); return; } if (r >= 0x40 && r < 0x80) { spc_run(n, n->c.t); n->spc.in[r & 3] = v; return; }
  switch (r) { case 0x80: n->wram[n->wmadd] = v; n->wmadd = (n->wmadd + 1) & 0x1ffff; break; case 0x81: n->wmadd = (n->wmadd & 0x1ff00) | v; break; case 0x82: n->wmadd = (n->wmadd & 0x100ff) | (u32)v << 8; break; case 0x83: n->wmadd = (n->wmadd & 0xffff) | (u32)(v & 1) << 16; break; } }

static u8 slow_read(SNES *n, int cpu, u32 a) {
  u32 b = a >> 16, o = a & 0xffff; if (!(b & 0x40)) { if (o >= 0x2200 && o < 0x2400) { if (o < 0x2300) return n->openbus; return sa_read(n, cpu, o - 0x2300); }
      if (!cpu) { if (o >= 0x2100 && o < 0x2200) return bbus_read(n, o & 0xff); if (o >= 0x4000 && o < 0x4400) return con_read(n, o); } else if (o >= 0x6000 && o < 0x8000) return bw_bits(n, (u32)(n->sa[0x25] & 0x7f) << 13 | (o & 0x1fff)); }
  else if (cpu && b >= 0x60 && b < 0x70) return bw_bits(n, a & 0xfffff);
  ODD(4, a | (u32)cpu << 24); return n->openbus; }
static void slow_write(SNES *n, int cpu, u32 a, u8 v) {
  u32 b = a >> 16, o = a & 0xffff; if (!(b & 0x40)) { if (o >= 0x2200 && o < 0x2300) { sa_write(n, cpu, o - 0x2200, v); return; }
      if (!cpu) { if (o >= 0x2100 && o < 0x2200) { bbus_write(n, o & 0xff, v); return; } if (o >= 0x4000 && o < 0x4400) { con_write(n, o, v); return; } } else if (o >= 0x6000 && o < 0x8000) { bw_bits_wr(n, (u32)(n->sa[0x25] & 0x7f) << 13 | (o & 0x1fff), v); return; } }
  else if (cpu && b >= 0x60 && b < 0x70) { bw_bits_wr(n, a & 0xfffff, v); return; }
  ODD(4, a | (u32)cpu << 24 | 1u << 28); }
u8 snes_read(SNES *n, int cpu, u32 a) { Cpu65 *c = cpu ? &n->s : &n->c; u8 *p = c->rp[a >> 11]; return p ? p[a & 0x7ff] : slow_read(n, cpu, a); }
void snes_write(SNES *n, int cpu, u32 a, u8 v) { Cpu65 *c = cpu ? &n->s : &n->c; u8 *p = c->wp[a >> 11]; if (p) p[a & 0x7ff] = v; else slow_write(n, cpu, a, v); }

/* ---- transfers */
static const u8 dma_way[8][4] = {{0,0,0,0},{0,1,0,1},{0,0,0,0},{0,0,1,1},{0,1,2,3},{0,1,0,1},{0,0,0,0},{0,0,1,1}}; static const u8 dma_many[8] = {1,2,2,4,4,4,2,4};
static u8 dma_get(SNES *n, u32 a) { if (n->cc1 && (a >> 20) == 4) return sa_cc1(n, a & 0xfffff); return snes_read(n, 0, a); }
static void dma_go(SNES *n, u8 on) { n->c.t += 24; for (int i = 0; i < 8; i++) if (on >> i & 1) { Dma *d = &n->dma[i]; int k = 0, m = d->ctl & 7, by = d->ctl & 8 ? 0 : d->ctl & 16 ? -1 : 1; n->c.t += 8;
  do { u32 a = (u32)d->ab << 16 | d->a, b = (u32)(u8)(d->b + dma_way[m][k++ & 3]); if (d->ctl & 0x80) snes_write(n, 0, a, bbus_read(n, b)); else bbus_write(n, b, dma_get(n, a)); d->a = (u16)(d->a + by); n->c.t += 8; } while (--d->n); } }
static void hdma_next(SNES *n, Dma *d) { d->line = snes_read(n, 0, (u32)d->ab << 16 | d->a2++); n->c.t += 8; d->rep = 1; if (!d->line) { d->on = 0; return; } if (d->ctl & 0x40) { d->n = snes_read(n, 0, (u32)d->ab << 16 | d->a2++); d->n |= (u16)(snes_read(n, 0, (u32)d->ab << 16 | d->a2++) << 8); n->c.t += 16; } }
static void hdma_begin(SNES *n) { if (n->hdmaen) n->c.t += 18; for (int i = 0; i < 8; i++) { Dma *d = &n->dma[i]; d->on = n->hdmaen >> i & 1; if (d->on) { d->a2 = d->a; hdma_next(n, d); } } }
static void hdma_line(SNES *n) { int any = 0; for (int i = 0; i < 8; i++) { Dma *d = &n->dma[i]; if (!(n->hdmaen >> i & 1) || !d->on) continue; any = 1; n->c.t += 8; int m = d->ctl & 7;
    if (d->rep) for (int k = 0; k < dma_many[m]; k++) { u32 a = d->ctl & 0x40 ? (u32)d->ib << 16 | d->n++ : (u32)d->ab << 16 | d->a2++, b = (u32)(u8)(d->b + dma_way[m][k]); if (d->ctl & 0x80) snes_write(n, 0, a, bbus_read(n, b)); else bbus_write(n, b, snes_read(n, 0, a)); n->c.t += 8; }
    d->line--; d->rep = d->line >> 7; if (!(d->line & 0x7f)) hdma_next(n, d); } if (any) n->c.t += 18; }

/* ---- the two processors */
static inline s32 con_speed(SNES *n, u32 a) { u32 b = a >> 16, o = a & 0xffff; if (b & 0x40) return b >= 0xc0 && n->memsel ? 6 : 8; if (o >= 0x8000) return b >= 0x80 && n->memsel ? 6 : 8; if (o >= 0x6000 || o < 0x2000) return 8; return o >= 0x4000 && o < 0x4200 ? 12 : 6; }
static inline u8 con_rd(SNES *n, Cpu65 *c, u32 a) { c->t += con_speed(n, a); u8 *p = c->rp[a >> 11]; n->openbus = p ? p[a & 0x7ff] : slow_read(n, 0, a); trace_r(n, c, a, n->openbus); return n->openbus; }
static inline void con_wr(SNES *n, Cpu65 *c, u32 a, u8 v) { c->t += con_speed(n, a); n->openbus = v; trace_w(n, c, a, v); u8 *p = c->wp[a >> 11]; if (p) p[a & 0x7ff] = v; else slow_write(n, 0, a, v); }
static inline s32 sa_speed(u32 a) { u32 b = a >> 16; return (b >= 0x40 && b < 0x70) || (!(b & 0x40) && (a & 0xe000) == 0x6000) ? 4 : 2; }
static inline u8 sa_rd(SNES *n, Cpu65 *c, u32 a) { c->t += sa_speed(a); u8 *p = c->rp[a >> 11]; u8 v = p ? p[a & 0x7ff] : slow_read(n, 1, a); trace_r(n, c, a, v); return v; }
static inline void sa_wr(SNES *n, Cpu65 *c, u32 a, u8 v) { c->t += sa_speed(a); trace_w(n, c, a, v); u8 *p = c->wp[a >> 11]; if (p) p[a & 0x7ff] = v; else slow_write(n, 1, a, v); }
static u16 con_vector(SNES *n, Cpu65 *c, u32 at, int nmi) { (void)c; if (nmi && (n->sa[9] & 0x10)) return (u16)(n->sa[0x0c] | n->sa[0x0d] << 8); if (!nmi && (n->sa[9] & 0x40)) return (u16)(n->sa[0x0e] | n->sa[0x0f] << 8); return (u16)(snes_read(n, 0, at) | snes_read(n, 0, at + 1) << 8); }
static u16 sa_vector(SNES *n, Cpu65 *c, u32 at, int nmi) { (void)c; (void)at; int r = nmi ? 5 : 7; return (u16)(n->sa[r] | n->sa[r + 1] << 8); }
#define P(x) con_##x
#define RD con_rd
#define WR con_wr
#define IO(c) ((c)->t += 6)
#define IDLE(n, c) ((c)->t += 12)
#define VECTOR con_vector
#include "cpu65.h"
#undef P
#undef RD
#undef WR
#undef IO
#undef IDLE
#undef VECTOR
#define P(x) sa1_##x
#define RD sa_rd
#define WR sa_wr
#define IO(c) ((c)->t += 2)
#define IDLE(n, c) ((c)->t += 8)
#define VECTOR sa_vector
#include "cpu65.h"

static void sa_timer(SNES *n) {      /* the SA-1's own clock for the picture's place (2210 to 2215), looked at once a line */
  u8 m = n->sa[0x10]; if (!(m & 3) || (m & 0x80)) return; int v = n->sa[0x14] | (n->sa[0x15] & 1) << 8; if ((m & 2) && v != n->line) return; n->cfr |= 0x40; lines(n); }
/* A processor that only waits (P(idle)): the time is added up turn by turn and nothing else happens, exactly as if every turn had been played */
static inline int still(SNES *n, Cpu65 *c) { const u8 *q = c->rp[c->idle_at >> 11] + (c->idle_at & 0x7ff); (void)n; return !(q[0] | (c->p & F_M ? 0 : q[1])) && !c->nmi && !(c->irq && !(c->p & F_I)); }
static void pass(Cpu65 *c, s64 to, int half) {      /* from the start of a turn (half 0) or from its middle until the time to is reached */
  if (c->t >= to) return; u16 pc = (u16)(c->pc - (half ? 3 : 0)); s64 t = c->t - (half ? c->idle_a : 0), k = (to - t) / c->idle_t; t += k * c->idle_t; k *= 2;
  if (t < to) { if (t + c->idle_a >= to) { t += c->idle_a; k++; pc = (u16)(pc + 3); } else { t += c->idle_t; k += 2; } } c->count += (u64)(k - half); c->t = t; c->pc = pc; }
static inline int middle(SNES *n, Cpu65 *c) { (void)n; const u8 *p = c->rp[((u32)c->pb << 16 | c->pc) >> 11] + (c->pc & 0x7ff); return *p == 0xf0; }
static void sa_catch(SNES *n) { if (n->s.idle) pass(&n->s, n->s.idle_seen, middle(n, &n->s)); }
static void run_to(SNES *n, s64 to) {
  Cpu65 *c = &n->c, *s = &n->s;
  while (c->t < to) { if (n->irq_at <= c->t) { n->timeup = 1; n->irq_at = 0x7fffffffffffffffll; lines(n); }
    if (s->idle && (!n->sa_run || !still(n, s))) { sa_catch(n); s->idle = 0; }
    if (c->idle) { if (!still(n, c) || middle(n, c)) c->idle = 0; else if (s->idle || !n->sa_run) { s64 z = n->irq_at < to ? n->irq_at : to; pass(c, z, 0); if (middle(n, c)) c->idle = 0; if (s->idle) s->idle_seen = c->t; else if (s->t < c->t) s->t = c->t; continue; } }
    con_step(n, c);
    if (n->sa_run) { if (s->idle) { if (still(n, s)) { s->idle_seen = c->t; continue; } sa_catch(n); s->idle = 0; } while (s->t < c->t) { sa1_step(n, s); if (s->idle) { s->idle_seen = c->t; break; } } } else if (s->t < c->t) s->t = c->t; } }

void snes_init(SNES *n, const u8 *rom, u32 size) { dsp_table();
  memset(n, 0, sizeof *n); n->rom = rom; n->rom_size = size; n->bw_mask = 0x7fff; memset(n->wram, 0x55, sizeof n->wram); n->sa[0x00] = 0x20; for (int i = 0; i < 4; i++) n->sa[0x20 + i] = (u8)i; n->sa[0x28] = 15; n->s.id = 1; n->wrio = 0xff; n->r[0] = 0x80;
  for (int i = 0; i < 8; i++) { memset(&n->dma[i], 0xff, sizeof(Dma)); n->dma[i].on = 0; } n->spc.boot = 1; n->spc.dsp[0x6c] = 0xe0; n->spc.d.noise = 0x4000; n->spc.t = 0; n->irq_at = 0x7fffffffffffffffll; n->can_idle = 1;
  snes_remap(n); Cpu65 *c = &n->c; c->e = 1; c->p = 0x34; c->s = 0x1ff; c->pc = (u16)(snes_read(n, 0, 0xfffc) | snes_read(n, 0, 0xfffd) << 8); c->t = 186; }
void snes_frame(SNES *n, u16 pad1, u16 pad2) {      /* from the picture's first line to the next picture's */
  n->pad[0] = pad1; n->pad[1] = pad2;
  for (n->line = 0; n->line < SN_LINES; n->line++) {
    int last = n->r[0x33] & 4 ? 240 : 225; irq_when(n); sa_timer(n);
    if (n->line == 0) { n->hvb = 0; n->rdnmi = 0; run_to(n, n->line_t + 24); hdma_begin(n); }
    if (n->line == last) { n->hvb = 0x80; n->rdnmi = 0x80; if (!(n->r[0] & 0x80)) n->oamadd = (u16)((n->r[2] | (n->r[3] & 1) << 8) << 1); if (n->nmitimen & 0x80) n->c.nmi = 1; if (n->nmitimen & 1) { n->joy[0] = n->pad[0]; n->joy[1] = n->pad[1]; n->joy[2] = n->joy[3] = 0; n->joyn[0] = n->joyn[1] = 16; n->joy_busy = 3; } }
    else if (n->joy_busy) n->joy_busy--;
    run_to(n, n->line_t + 1104);
    if (n->line < last) { if (n->line) { if (n->line_fn) n->line_fn(n, n->line_user); else if (!n->no_draw) draw_line(n); } hdma_line(n); }
    run_to(n, n->line_t + SN_LINE); n->line_t += SN_LINE; spc_run(n, n->line_t); }
  sa_catch(n); n->frame++; }
