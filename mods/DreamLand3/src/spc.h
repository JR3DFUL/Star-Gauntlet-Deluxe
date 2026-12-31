/* spc.h - the sound processor (SPC700) with its clocks and its four mailboxes. The console's own 64 bytes of start program are not here: spc_boot does what they are known to do (say AA BB, take blocks, jump). */
#include "dsp.h"
static const u8 spc_cyc[256] = {2,8,4,5,3,4,3,6,2,6,5,4,5,4,6,8, 2,8,4,5,4,5,5,6,5,5,6,5,2,2,4,6, 2,8,4,5,3,4,3,6,2,6,5,4,5,4,5,4, 2,8,4,5,4,5,5,6,5,5,6,5,2,2,3,8, 2,8,4,5,3,4,3,6,2,6,4,4,5,4,6,6, 2,8,4,5,4,5,5,6,5,5,4,5,2,2,4,3,
  2,8,4,5,3,4,3,6,2,6,4,4,5,4,5,5, 2,8,4,5,4,5,5,6,5,5,5,5,2,2,3,6, 2,8,4,5,3,4,3,6,2,6,5,4,5,2,4,5, 2,8,4,5,4,5,5,6,5,5,5,5,2,2,12,5, 3,8,4,5,3,4,3,6,2,6,4,4,5,2,4,4, 2,8,4,5,4,5,5,6,5,5,5,5,2,2,3,4,
  3,8,4,5,4,5,4,7,2,5,6,4,5,2,4,9, 2,8,4,5,5,6,6,7,4,5,5,5,2,2,6,3, 2,8,4,5,3,4,3,6,2,4,5,3,4,3,4,3, 2,8,4,5,4,5,5,6,3,4,5,4,2,2,4,3};
static u8 sp_rd(SNES *n, u16 a) { Spc *p = &n->spc; if ((a & 0xfff0) != 0xf0) return p->ram[a];
  switch (a & 15) { case 2: return p->dspa; case 3: return p->dsp[p->dspa & 127]; case 4: case 5: case 6: case 7: return p->in[a & 3]; case 13: case 14: case 15: { int k = (a & 15) - 13; u8 v = p->tout[k] & 15; p->tout[k] = 0; return v; } case 8: case 9: return p->ram[a]; default: return 0; } }
static void sp_wr(SNES *n, u16 a, u8 v) { Spc *p = &n->spc; p->ram[a] = v; if ((a & 0xfff0) != 0xf0) return;
  switch (a & 15) { case 1: for (int k = 0; k < 3; k++) if ((v >> k & 1) && !(p->ctl >> k & 1)) p->tcnt[k] = p->tout[k] = 0; if (v & 16) p->in[0] = p->in[1] = 0; if (v & 32) p->in[2] = p->in[3] = 0; p->ctl = v; break;
    case 2: p->dspa = v; break; case 3: if (p->dspa < 128) { p->dsp[p->dspa] = p->dspa == 0x7c ? 0 : v; if (p->dspa == 0x4c) p->d.kon = v; } break; case 4: case 5: case 6: case 7: p->out[a & 3] = v; break; case 10: case 11: case 12: p->tdiv[(a & 15) - 10] = v; break; } }
#define DPA(o) ((u16)(((p->psw & 0x20) << 3) | (u8)(o)))
#define NZ(v) (p->psw = (u8)((p->psw & 0x7d) | ((v) & 0x80) | ((u8)(v) ? 0 : 2)))
static inline u8 sp_f(SNES *n) { return n->spc.ram[n->spc.pc++]; }
static inline u16 sp_f16(SNES *n) { u16 v = sp_f(n); return (u16)(v | sp_f(n) << 8); }
static inline void sp_push(Spc *p, u8 v) { p->ram[0x100 | p->sp--] = v; } static inline u8 sp_pull(Spc *p) { return p->ram[0x100 | ++p->sp]; }
static u8 sp_alu(Spc *p, int k, u8 a, u8 b) {      /* 0 OR 1 AND 2 EOR 3 CMP 4 ADC 5 SBC 7 MOV */
  switch (k) { case 0: a |= b; NZ(a); return a; case 1: a &= b; NZ(a); return a; case 2: a ^= b; NZ(a); return a; case 3: { u8 r = (u8)(a - b); NZ(r); p->psw = (u8)((p->psw & ~1) | (a >= b)); return a; }
    case 5: b = (u8)~b; /* fall through */ case 4: { u32 r = (u32)a + b + (p->psw & 1); p->psw = (u8)((p->psw & 0xb6) | (r > 255) | ((~(a ^ b) & (a ^ r) & 0x80) ? 0x40 : 0) | (((a & 15) + (b & 15) + (p->psw & 1)) > 15 ? 8 : 0)); NZ(r); return (u8)r; }
    default: NZ(b); return b; } }
static u8 sp_shift(Spc *p, int k, u8 v) { u8 c = p->psw & 1, r; switch (k) { case 0: r = (u8)(v << 1); p->psw = (u8)((p->psw & ~1) | v >> 7); break; case 1: r = (u8)(v << 1 | c); p->psw = (u8)((p->psw & ~1) | v >> 7); break; case 2: r = v >> 1; p->psw = (u8)((p->psw & ~1) | (v & 1)); break; case 3: r = (u8)(v >> 1 | c << 7); p->psw = (u8)((p->psw & ~1) | (v & 1)); break; case 4: r = (u8)(v - 1); break; default: r = (u8)(v + 1); } NZ(r); return r; }
static inline int sp_br(SNES *n, int yes) { s8 o = (s8)sp_f(n); if (yes) { n->spc.pc = (u16)(n->spc.pc + o); return 2; } return 0; }
static int spc_step(SNES *n) {      /* one instruction; how many clocks it took */
  Spc *p = &n->spc; if (p->stopped) return 64; p->count++; u8 op = sp_f(n); int cy = spc_cyc[op], hi = op >> 4, lo = op & 15; u16 a;
  if (lo == 1) { a = (u16)(0xffde - 2 * hi); sp_push(p, (u8)(p->pc >> 8)); sp_push(p, (u8)p->pc); p->pc = (u16)(p->ram[a] | p->ram[a + 1] << 8); return cy; }
  if (lo == 2) { a = DPA(sp_f(n)); u8 v = sp_rd(n, a), m = (u8)(1 << (hi >> 1)); sp_wr(n, a, hi & 1 ? (u8)(v & ~m) : (u8)(v | m)); return cy; }
  if (lo == 3) { a = DPA(sp_f(n)); int b = sp_rd(n, a) >> (hi >> 1) & 1; return cy + sp_br(n, b != (hi & 1)); }
  if (lo >= 4 && lo <= 9 && hi != 12 && hi != 13 && !((hi == 15 && lo >= 8) || (hi == 14 && lo == 9))) {
    int k = hi >> 1; if (lo == 9 || (lo == 8 && (hi & 1))) {      /* memory with memory or with a value */
      if (hi == 9 && lo == 8) { u8 v = sp_f(n); a = DPA(sp_f(n)); sp_wr(n, a, sp_alu(p, 4, sp_rd(n, a), v)); return cy; }
      u8 v; if (lo == 8) { v = sp_f(n); a = DPA(sp_f(n)); } else if (hi & 1) { v = sp_rd(n, DPA(p->y)); a = DPA(p->x); } else { v = sp_rd(n, DPA(sp_f(n))); a = DPA(sp_f(n)); }
      u8 r = sp_alu(p, k, sp_rd(n, a), v); if (k != 3) sp_wr(n, a, r); return cy; }
    switch (lo | (hi & 1) << 4) { case 0x04: a = DPA(sp_f(n)); break; case 0x05: a = sp_f16(n); break; case 0x06: a = DPA(p->x); break; case 0x07: { u8 o = (u8)(sp_f(n) + p->x); a = (u16)(p->ram[DPA(o)] | p->ram[DPA(o + 1)] << 8); break; } case 0x08: a = p->pc++; p->a = sp_alu(p, k, p->a, p->ram[a]); return cy;
      case 0x14: a = DPA(sp_f(n) + p->x); break; case 0x15: a = (u16)(sp_f16(n) + p->x); break; case 0x16: a = (u16)(sp_f16(n) + p->y); break; default: { u8 o = sp_f(n); a = (u16)((p->ram[DPA(o)] | p->ram[DPA(o + 1)] << 8) + p->y); } }
    p->a = sp_alu(p, k, p->a, sp_rd(n, a)); return cy; }
  if ((lo == 11 || lo == 12) && hi < 12) { int k = hi >> 1; if (lo == 12 && (hi & 1)) { p->a = sp_shift(p, k, p->a); return cy; } a = lo == 12 ? sp_f16(n) : (hi & 1) ? DPA(sp_f(n) + p->x) : DPA(sp_f(n)); sp_wr(n, a, sp_shift(p, k, sp_rd(n, a))); return cy; }
  switch (op) {
    case 0x00: return cy; case 0x10: return cy + sp_br(n, !(p->psw & 0x80)); case 0x30: return cy + sp_br(n, p->psw & 0x80); case 0x50: return cy + sp_br(n, !(p->psw & 0x40)); case 0x70: return cy + sp_br(n, p->psw & 0x40); case 0x90: return cy + sp_br(n, !(p->psw & 1)); case 0xb0: return cy + sp_br(n, p->psw & 1); case 0xd0: return cy + sp_br(n, !(p->psw & 2)); case 0xf0: return cy + sp_br(n, p->psw & 2); case 0x2f: sp_br(n, 1); return cy;
    case 0x20: p->psw &= (u8)~0x20; return cy; case 0x40: p->psw |= 0x20; return cy; case 0x60: p->psw &= (u8)~1; return cy; case 0x80: p->psw |= 1; return cy; case 0xa0: p->psw |= 4; return cy; case 0xc0: p->psw &= (u8)~4; return cy; case 0xe0: p->psw &= (u8)~0x48; return cy; case 0xed: p->psw ^= 1; return cy;
    case 0x0a: case 0x2a: case 0x4a: case 0x6a: case 0x8a: case 0xaa: case 0xca: case 0xea: { a = sp_f16(n); int b = a >> 13; a &= 0x1fff; u8 v = sp_rd(n, a), t = v >> b & 1, c = p->psw & 1; switch (hi) { case 0: c |= t; break; case 2: c |= !t; break; case 4: c &= t; break; case 6: c &= !t; break; case 8: c ^= t; break; case 10: c = t; break; case 12: sp_wr(n, a, (u8)((v & ~(1 << b)) | c << b)); return cy; default: sp_wr(n, a, (u8)(v ^ 1 << b)); return cy; } p->psw = (u8)((p->psw & ~1) | c); return cy; }
    case 0x1a: case 0x3a: { u8 o = sp_f(n); u16 v = (u16)(sp_rd(n, DPA(o)) | sp_rd(n, DPA(o + 1)) << 8); v = (u16)(v + (op == 0x3a ? 1 : -1)); sp_wr(n, DPA(o), (u8)v); sp_wr(n, DPA(o + 1), (u8)(v >> 8)); p->psw = (u8)((p->psw & 0x7d) | (v >> 8 & 0x80) | (v ? 0 : 2)); return cy; }
    case 0x5a: case 0x7a: case 0x9a: case 0xba: { u8 o = sp_f(n); u32 v = sp_rd(n, DPA(o)) | (u32)sp_rd(n, DPA(o + 1)) << 8, ya = p->a | (u32)p->y << 8, r;
      if (op == 0xba) r = v; else if (op == 0x5a) { r = ya - v; p->psw = (u8)((p->psw & 0x7c) | (ya >= v) | (r >> 8 & 0x80) | ((r & 0xffff) ? 0 : 2)); return cy; } else { u32 b = op == 0x7a ? v : (~v & 0xffff), c = op == 0x9a; r = ya + b + c; p->psw = (u8)((p->psw & 0xb6) | (r > 0xffff) | ((~(ya ^ b) & (ya ^ r) & 0x8000) ? 0x40 : 0) | (((ya & 0xfff) + (b & 0xfff) + c) > 0xfff ? 8 : 0)); }
      p->a = (u8)r; p->y = (u8)(r >> 8); p->psw = (u8)((p->psw & 0x7d) | (p->y & 0x80) | ((r & 0xffff) ? 0 : 2)); return cy; }
    case 0xda: { u8 o = sp_f(n); sp_wr(n, DPA(o), p->a); sp_wr(n, DPA(o + 1), p->y); return cy; } case 0xfa: { u8 v = sp_rd(n, DPA(sp_f(n))); sp_wr(n, DPA(sp_f(n)), v); return cy; } case 0x8f: { u8 v = sp_f(n); sp_wr(n, DPA(sp_f(n)), v); return cy; }
    case 0xcb: sp_wr(n, DPA(sp_f(n)), p->y); return cy; case 0xdb: sp_wr(n, DPA(sp_f(n) + p->x), p->y); return cy; case 0xeb: p->y = sp_rd(n, DPA(sp_f(n))); NZ(p->y); return cy; case 0xfb: p->y = sp_rd(n, DPA(sp_f(n) + p->x)); NZ(p->y); return cy;
    case 0xcc: sp_wr(n, sp_f16(n), p->y); return cy; case 0xec: p->y = sp_rd(n, sp_f16(n)); NZ(p->y); return cy; case 0xdc: p->y--; NZ(p->y); return cy; case 0xfc: p->y++; NZ(p->y); return cy;
    case 0x0d: sp_push(p, p->psw); return cy; case 0x2d: sp_push(p, p->a); return cy; case 0x4d: sp_push(p, p->x); return cy; case 0x6d: sp_push(p, p->y); return cy; case 0x8e: p->psw = sp_pull(p); return cy; case 0xae: p->a = sp_pull(p); return cy; case 0xce: p->x = sp_pull(p); return cy; case 0xee: p->y = sp_pull(p); return cy;
    case 0x1d: p->x--; NZ(p->x); return cy; case 0x3d: p->x++; NZ(p->x); return cy; case 0x5d: p->x = p->a; NZ(p->x); return cy; case 0x7d: p->a = p->x; NZ(p->a); return cy; case 0x8d: p->y = sp_f(n); NZ(p->y); return cy; case 0x9d: p->x = p->sp; NZ(p->x); return cy; case 0xbd: p->sp = p->x; return cy; case 0xcd: p->x = sp_f(n); NZ(p->x); return cy; case 0xdd: p->a = p->y; NZ(p->a); return cy; case 0xfd: p->y = p->a; NZ(p->y); return cy;
    case 0xad: sp_alu(p, 3, p->y, sp_f(n)); return cy; case 0xc8: sp_alu(p, 3, p->x, sp_f(n)); return cy; case 0x1e: sp_alu(p, 3, p->x, sp_rd(n, sp_f16(n))); return cy; case 0x3e: sp_alu(p, 3, p->x, sp_rd(n, DPA(sp_f(n)))); return cy; case 0x5e: sp_alu(p, 3, p->y, sp_rd(n, sp_f16(n))); return cy; case 0x7e: sp_alu(p, 3, p->y, sp_rd(n, DPA(sp_f(n)))); return cy;
    case 0x0e: case 0x4e: { a = sp_f16(n); u8 v = sp_rd(n, a); NZ((u8)(p->a - v)); sp_wr(n, a, op == 0x0e ? v | p->a : v & ~p->a); return cy; }
    case 0x2e: { u8 v = sp_rd(n, DPA(sp_f(n))); return cy + sp_br(n, v != p->a); } case 0xde: { u8 v = sp_rd(n, DPA(sp_f(n) + p->x)); return cy + sp_br(n, v != p->a); } case 0x6e: { a = DPA(sp_f(n)); u8 v = (u8)(sp_rd(n, a) - 1); sp_wr(n, a, v); return cy + sp_br(n, v); } case 0xfe: p->y--; return cy + sp_br(n, p->y);
    case 0x9e: { u32 ya = p->a | (u32)p->y << 8, x = p->x; p->psw = (u8)((p->psw & 0xb7) | (p->y >= x ? 0x40 : 0) | ((p->y & 15) >= (x & 15) ? 8 : 0)); if (p->y < x * 2) { p->a = (u8)(ya / x); p->y = (u8)(ya % x); } else { p->a = (u8)(255 - (ya - x * 512) / (256 - x)); p->y = (u8)(x + (ya - x * 512) % (256 - x)); } NZ(p->a); return cy; }
    case 0xcf: { u32 r = (u32)p->y * p->a; p->a = (u8)r; p->y = (u8)(r >> 8); NZ(p->y); return cy; } case 0x9f: p->a = (u8)(p->a >> 4 | p->a << 4); NZ(p->a); return cy;
    case 0xdf: if ((p->psw & 1) || p->a > 0x99) { p->a += 0x60; p->psw |= 1; } if ((p->psw & 8) || (p->a & 15) > 9) p->a += 6; NZ(p->a); return cy; case 0xbe: if (!(p->psw & 1) || p->a > 0x99) { p->a -= 0x60; p->psw &= (u8)~1; } if (!(p->psw & 8) || (p->a & 15) > 9) p->a -= 6; NZ(p->a); return cy;
    case 0x0f: { sp_push(p, (u8)(p->pc >> 8)); sp_push(p, (u8)p->pc); sp_push(p, p->psw); p->psw = (u8)((p->psw | 0x10) & ~4); p->pc = (u16)(p->ram[0xffde] | p->ram[0xffdf] << 8); return cy; } case 0x1f: a = (u16)(sp_f16(n) + p->x); p->pc = (u16)(p->ram[a] | p->ram[(u16)(a + 1)] << 8); return cy; case 0x5f: p->pc = sp_f16(n); return cy;
    case 0x3f: a = sp_f16(n); sp_push(p, (u8)(p->pc >> 8)); sp_push(p, (u8)p->pc); p->pc = a; return cy; case 0x4f: a = (u16)(0xff00 | sp_f(n)); sp_push(p, (u8)(p->pc >> 8)); sp_push(p, (u8)p->pc); p->pc = a; return cy; case 0x6f: p->pc = sp_pull(p); p->pc |= (u16)(sp_pull(p) << 8); return cy; case 0x7f: p->psw = sp_pull(p); p->pc = sp_pull(p); p->pc |= (u16)(sp_pull(p) << 8); return cy;
    case 0xaf: sp_wr(n, DPA(p->x), p->a); p->x++; return cy; case 0xbf: p->a = sp_rd(n, DPA(p->x)); p->x++; NZ(p->a); return cy;
    case 0xc4: sp_wr(n, DPA(sp_f(n)), p->a); return cy; case 0xc5: sp_wr(n, sp_f16(n), p->a); return cy; case 0xc6: sp_wr(n, DPA(p->x), p->a); return cy; case 0xc7: { u8 o = (u8)(sp_f(n) + p->x); sp_wr(n, (u16)(p->ram[DPA(o)] | p->ram[DPA(o + 1)] << 8), p->a); return cy; } case 0xc9: sp_wr(n, sp_f16(n), p->x); return cy;
    case 0xd4: sp_wr(n, DPA(sp_f(n) + p->x), p->a); return cy; case 0xd5: sp_wr(n, (u16)(sp_f16(n) + p->x), p->a); return cy; case 0xd6: sp_wr(n, (u16)(sp_f16(n) + p->y), p->a); return cy; case 0xd7: { u8 o = sp_f(n); sp_wr(n, (u16)((p->ram[DPA(o)] | p->ram[DPA(o + 1)] << 8) + p->y), p->a); return cy; } case 0xd8: sp_wr(n, DPA(sp_f(n)), p->x); return cy; case 0xd9: sp_wr(n, DPA(sp_f(n) + p->y), p->x); return cy;
    case 0xe9: p->x = sp_rd(n, sp_f16(n)); NZ(p->x); return cy; case 0xf8: p->x = sp_rd(n, DPA(sp_f(n))); NZ(p->x); return cy; case 0xf9: p->x = sp_rd(n, DPA(sp_f(n) + p->y)); NZ(p->x); return cy;
    default: p->stopped = 1; n->odd[3]++; n->odd_at[3] = (u32)(p->pc - 1); return cy; } }      /* ef SLEEP, ff STOP */
static void spc_boot(SNES *n) {      /* what the console's start program does with the mailboxes */
  Spc *p = &n->spc; if (p->a != p->in[0]) { p->a = p->in[0]; return; }      /* a number is taken at the second look only: the data in the other mailboxes come a moment after it */
  switch (p->boot) {
    case 1: p->out[0] = 0xaa; p->out[1] = 0xbb; if (p->in[0] != 0xcc) return; goto block;
    case 2: if (p->in[0]) return; p->boot = 3; p->bidx = 0; /* fall through */
    default: { if (p->in[0] == p->bidx) { p->ram[p->baddr++] = p->in[1]; p->out[0] = p->bidx++; return; } if ((s8)(p->in[0] - p->bidx) <= 0) return; } }      /* the number after the next: a new block, or go */
block: p->baddr = (u16)(p->in[2] | p->in[3] << 8); p->out[0] = p->in[0]; if (p->in[1]) { p->boot = 2; return; }
  p->boot = 0; p->pc = p->baddr; p->sp = 0xef; p->a = p->x = p->y = 0; p->psw = 2; }
static void spc_run(SNES *n, s64 master) {      /* 1.024 MHz against 21.477 MHz: 1024/21477 */
  Spc *p = &n->spc; s64 to = master * 1024 / 21477;
  while (p->t < to) { int k; if (p->boot) { spc_boot(n); k = 8; } else k = spc_step(n); p->t += k; p->cyc += k; while (p->cyc >= 32) { p->cyc -= 32; if (!p->no_sound) dsp_sample(p); }
    for (int i = 0; i < 3; i++) { int per = i == 2 ? 16 : 128; p->tpre[i] += k; while (p->tpre[i] >= per) { p->tpre[i] -= per; if (p->ctl >> i & 1) { if (++p->tcnt[i] == p->tdiv[i]) { p->tcnt[i] = 0; p->tout[i]++; } } } } } }
#undef DPA
#undef NZ
