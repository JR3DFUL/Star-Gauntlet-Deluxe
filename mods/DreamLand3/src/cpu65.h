/* cpu65.h - the 65816, taken in twice by snes.c: once for the console's processor, once for the SA-1's (P(name) gives the names, RD and WR reach the memory and count the time, IO is a step without memory) */
static inline u16 P(rd16)(SNES *n, Cpu65 *c, u32 a) { u16 v = RD(n, c, a); return (u16)(v | RD(n, c, (a + 1) & 0xffffff) << 8); }
static inline u16 P(rd16z)(SNES *n, Cpu65 *c, u32 a) { u16 v = RD(n, c, a & 0xffff); return (u16)(v | RD(n, c, (a + 1) & 0xffff) << 8); }      /* in bank 0, never into the next */
static inline u32 P(rd24z)(SNES *n, Cpu65 *c, u32 a) { u32 v = P(rd16z)(n, c, a); return v | (u32)RD(n, c, (a + 2) & 0xffff) << 16; }
static inline void P(wr16)(SNES *n, Cpu65 *c, u32 a, u16 v) { WR(n, c, a, (u8)v); WR(n, c, (a + 1) & 0xffffff, (u8)(v >> 8)); }
static inline void P(wr16z)(SNES *n, Cpu65 *c, u32 a, u16 v) { WR(n, c, a & 0xffff, (u8)v); WR(n, c, (a + 1) & 0xffff, (u8)(v >> 8)); }
static inline u8 P(f8)(SNES *n, Cpu65 *c) { u8 v = RD(n, c, (u32)c->pb << 16 | c->pc); c->pc++; return v; }
static inline u16 P(f16)(SNES *n, Cpu65 *c) { u16 v = P(f8)(n, c); return (u16)(v | P(f8)(n, c) << 8); }
static inline u32 P(f24)(SNES *n, Cpu65 *c) { u32 v = P(f16)(n, c); return v | (u32)P(f8)(n, c) << 16; }
static inline void P(push)(SNES *n, Cpu65 *c, u8 v) { WR(n, c, c->s, v); c->s--; if (c->e) c->s = (u16)(0x100 | (c->s & 0xff)); }
static inline u8 P(pull)(SNES *n, Cpu65 *c) { c->s++; if (c->e) c->s = (u16)(0x100 | (c->s & 0xff)); return RD(n, c, c->s); }
static inline void P(push16)(SNES *n, Cpu65 *c, u16 v) { P(push)(n, c, (u8)(v >> 8)); P(push)(n, c, (u8)v); }
static inline u16 P(pull16)(SNES *n, Cpu65 *c) { u16 v = P(pull)(n, c); return (u16)(v | P(pull)(n, c) << 8); }
/* the newer instructions do not keep the stack in its page while they run, also not in the old mode (e); only afterwards it is there again */
static inline void P(pushn)(SNES *n, Cpu65 *c, u8 v) { WR(n, c, c->s, v); c->s--; } static inline u8 P(pulln)(SNES *n, Cpu65 *c) { c->s++; return RD(n, c, c->s); }
static inline void P(pushn16)(SNES *n, Cpu65 *c, u16 v) { P(pushn)(n, c, (u8)(v >> 8)); P(pushn)(n, c, (u8)v); } static inline u16 P(pulln16)(SNES *n, Cpu65 *c) { u16 v = P(pulln)(n, c); return (u16)(v | P(pulln)(n, c) << 8); }
static inline void P(home)(Cpu65 *c) { if (c->e) c->s = (u16)(0x100 | (c->s & 0xff)); }
static inline void P(setp)(Cpu65 *c, u8 p) { c->p = c->e ? (u8)(p | 0x30) : p; if (c->p & F_X) { c->x &= 0xff; c->y &= 0xff; } }
static inline void P(nz8)(Cpu65 *c, u8 v) { c->p = (u8)((c->p & ~(F_N | F_Z)) | (v & 0x80) | (v ? 0 : F_Z)); }
static inline void P(nz16)(Cpu65 *c, u16 v) { c->p = (u8)((c->p & ~(F_N | F_Z)) | (v >> 8 & 0x80) | (v ? 0 : F_Z)); }

static void P(interrupt)(SNES *n, Cpu65 *c, int nmi) {
  if (!c->e) P(push)(n, c, c->pb);
  P(push16)(n, c, c->pc); P(push)(n, c, c->e ? (u8)(c->p & ~0x10) : c->p); c->p = (u8)((c->p | F_I) & ~F_D); c->pb = 0; IO(c); IO(c);
  c->pc = VECTOR(n, c, nmi ? (c->e ? 0xfffa : 0xffea) : (c->e ? 0xfffe : 0xffee), nmi); }

static void P(adc)(Cpu65 *c, u16 v) {
  if (c->p & F_M) { u32 a = c->a & 0xff, r; v &= 0xff;
    if (c->p & F_D) { r = (a & 15) + (v & 15) + (c->p & 1); if (r > 9) r += 6; r = (a & 0xf0) + (v & 0xf0) + (r > 15 ? 16 : 0) + (r & 15); u8 ov = (u8)(~(a ^ v) & (a ^ r) & 0x80); if (r > 0x9f) r += 0x60; c->p = (u8)((c->p & ~(F_V | F_C)) | (ov ? F_V : 0) | (r > 0xff)); }
    else { r = a + v + (c->p & 1); c->p = (u8)((c->p & ~(F_V | F_C)) | ((~(a ^ v) & (a ^ r) & 0x80) ? F_V : 0) | (r > 0xff)); }
    c->a = (u16)((c->a & 0xff00) | (r & 0xff)); P(nz8)(c, (u8)r); }
  else { u32 a = c->a, r;
    if (c->p & F_D) { u32 k = c->p & 1; r = 0; u32 ov = 0; for (int i = 0; i < 16; i += 4) { u32 d = (a >> i & 15) + (v >> i & 15) + k; if (i == 12) ov = ~(a ^ v) & (a ^ ((d << 12) | r)) & 0x8000; if (d > 9) d += 6; k = d > 15; r |= (d & 15) << i; } c->p = (u8)((c->p & ~(F_V | F_C)) | (ov ? F_V : 0) | k); }
    else { r = a + v + (c->p & 1); c->p = (u8)((c->p & ~(F_V | F_C)) | ((~(a ^ v) & (a ^ r) & 0x8000) ? F_V : 0) | (r > 0xffff)); }
    c->a = (u16)r; P(nz16)(c, c->a); } }
static void P(sbc)(Cpu65 *c, u16 v) {
  if (!(c->p & F_D)) { P(adc)(c, (u16)(c->p & F_M ? (~v & 0xff) : ~v)); return; }
  int w = c->p & F_M ? 8 : 16; u32 m = w == 8 ? 0xff : 0xffff, a = c->a & m, k = !(c->p & 1), r = 0; v &= m; u32 bin = a - v - k; u32 ov = (a ^ v) & (a ^ bin) & (w == 8 ? 0x80u : 0x8000u);
  for (int i = 0; i < w; i += 4) { s32 d = (s32)(a >> i & 15) - (s32)(v >> i & 15) - (s32)k; k = d < 0; if (d < 0) d += 10; r |= (u32)(d & 15) << i; }
  c->p = (u8)((c->p & ~(F_V | F_C)) | (ov ? F_V : 0) | !k); if (w == 8) { c->a = (u16)((c->a & 0xff00) | r); P(nz8)(c, (u8)r); } else { c->a = (u16)r; P(nz16)(c, c->a); } }
static inline void P(cmp)(Cpu65 *c, u16 a, u16 v, int eight) {
  if (eight) { a &= 0xff; v &= 0xff; P(nz8)(c, (u8)(a - v)); } else P(nz16)(c, (u16)(a - v));
  c->p = (u8)((c->p & ~F_C) | (a >= v)); }

/* where the operand lies. wr = 1: always one step more for a sum, as when writing */
static inline u32 P(dp)(SNES *n, Cpu65 *c) { u8 o = P(f8)(n, c); if (c->d & 0xff) IO(c); return (u16)(c->d + o); }
static inline u32 P(dpx)(SNES *n, Cpu65 *c, u16 i) { u8 o = P(f8)(n, c); if (c->d & 0xff) IO(c); IO(c); if (c->e && !(c->d & 0xff)) return (u16)((c->d & 0xff00) | (u8)(o + i)); return (u16)(c->d + o + i); }
static inline u32 P(ab)(SNES *n, Cpu65 *c) { u32 b = (u32)c->db << 16; return b | P(f16)(n, c); }
static inline u32 P(plus)(Cpu65 *c, u32 b, u16 i, int wr) { u32 a = (b + i) & 0xffffff; if (wr || !(c->p & F_X) || (a ^ b) & 0xff00) IO(c); return a; }
static inline u16 P(ptr)(SNES *n, Cpu65 *c, u32 a) { if (!c->e || (c->d & 0xff)) return P(rd16z)(n, c, a); u16 v = RD(n, c, a); return (u16)(v | RD(n, c, (a & 0xff00) | (u8)(a + 1)) << 8); }      /* the pointer of (d,x) and (d),y: in the old mode it stays in its page */
static u32 P(ea)(SNES *n, Cpu65 *c, int col, int wr) {      /* the fifteen ways of the large group, by the low five bits of the instruction */
  switch (col) {
    case 0x01: { u32 a = P(dpx)(n, c, c->x); return (u32)c->db << 16 | P(ptr)(n, c, a); }
    case 0x03: { u8 o = P(f8)(n, c); IO(c); return (u16)(c->s + o); }
    case 0x05: return P(dp)(n, c);
    case 0x07: { u32 a = P(dp)(n, c); return P(rd24z)(n, c, a); }
    case 0x0d: return P(ab)(n, c);
    case 0x0f: return P(f24)(n, c);
    case 0x11: { u32 a = P(dp)(n, c); return P(plus)(c, (u32)c->db << 16 | P(ptr)(n, c, a), c->y, wr); }
    case 0x12: { u32 a = P(dp)(n, c); return (u32)c->db << 16 | P(rd16z)(n, c, a); }
    case 0x13: { u8 o = P(f8)(n, c); IO(c); u32 b = (u32)c->db << 16 | P(rd16z)(n, c, (u16)(c->s + o)); IO(c); return (b + c->y) & 0xffffff; }
    case 0x15: return P(dpx)(n, c, c->x);
    case 0x17: { u32 a = P(dp)(n, c); return (P(rd24z)(n, c, a) + c->y) & 0xffffff; }
    case 0x19: { u32 b = P(ab)(n, c); return P(plus)(c, b, c->y, wr); }
    case 0x1d: { u32 b = P(ab)(n, c); return P(plus)(c, b, c->x, wr); }
    default: return (P(f24)(n, c) + c->x) & 0xffffff; } }      /* 1f */
#define ZERO_BANK(col) ((col) == 0x03 || (col) == 0x05 || (col) == 0x15)

static void P(rmw)(SNES *n, Cpu65 *c, u32 a, int zero, int what) {      /* 0 ASL 1 ROL 2 LSR 3 ROR 4 INC 5 DEC 6 TSB 7 TRB; a = 1 << 24: the accumulator */
  int acc = a >> 24, eight = c->p & F_M; u32 v, r, top = eight ? 0x80 : 0x8000, k = c->p & 1;
  v = acc ? (eight ? c->a & 0xffu : c->a) : eight ? RD(n, c, a) : zero ? P(rd16z)(n, c, a) : P(rd16)(n, c, a); IO(c);
  switch (what) {
    case 0: r = v << 1; c->p = (u8)((c->p & ~1) | !!(v & top)); break; case 1: r = v << 1 | k; c->p = (u8)((c->p & ~1) | !!(v & top)); break;
    case 2: r = v >> 1; c->p = (u8)((c->p & ~1) | (v & 1)); break; case 3: r = v >> 1 | (k ? top : 0); c->p = (u8)((c->p & ~1) | (v & 1)); break;
    case 4: r = v + 1; break; case 5: r = v - 1; break;
    default: { u32 m = eight ? c->a & 0xffu : c->a; c->p = (u8)((c->p & ~F_Z) | ((v & m) ? 0 : F_Z)); r = what == 6 ? v | m : v & ~m; } }
  if (what < 6) { if (eight) P(nz8)(c, (u8)r); else P(nz16)(c, (u16)r); }
  if (acc) { if (eight) c->a = (u16)((c->a & 0xff00) | (r & 0xff)); else c->a = (u16)r; }
  else if (eight) WR(n, c, a, (u8)r); else if (zero) P(wr16z)(n, c, a, (u16)r); else P(wr16)(n, c, a, (u16)r); }

static inline void P(branch)(SNES *n, Cpu65 *c, int yes) { s8 o = (s8)P(f8)(n, c); if (yes) { IO(c); u16 was = c->pc; c->pc = (u16)(was + o); if (c->e && ((was ^ c->pc) & 0xff00)) IO(c); } }
#define LDX_(reg, addr, zero) do { u32 q_ = (addr); if (c->p & F_X) { c->reg = RD(n, c, q_); P(nz8)(c, (u8)c->reg); } else { c->reg = zero ? P(rd16z)(n, c, q_) : P(rd16)(n, c, q_); P(nz16)(c, c->reg); } } while (0)
#define CPX_(reg, addr, zero) do { u32 q_ = (addr); if (c->p & F_X) P(cmp)(c, c->reg, RD(n, c, q_), 1); else P(cmp)(c, c->reg, zero ? P(rd16z)(n, c, q_) : P(rd16)(n, c, q_), 0); } while (0)
#define STI_(val, flag, addr, zero) do { u32 q_ = (addr); u16 v_ = (val); if (c->p & (flag)) WR(n, c, q_, (u8)v_); else if (zero) P(wr16z)(n, c, q_, v_); else P(wr16)(n, c, q_, v_); } while (0)

/* LDA place, BEQ back to it: the program waits until somebody writes there. Noted here (after one whole turn that found 0), so that run_to can pass the time without playing every turn */
static inline void P(idle)(SNES *n, Cpu65 *c) {
  u32 pc = (u32)c->pb << 16 | c->pc; const u8 *p = c->rp[pc >> 11]; if (!p || (pc & 0x7ff) > 0x7fa || !n->can_idle) return; p += pc & 0x7ff; if (p[0] != 0xad || p[3] != 0xf0 || p[4] != 0xfb) return;
  if (c->watch && (c->watch[c->pc >> 3] >> (c->pc & 7) & 1)) return; u32 a = (u32)c->db << 16 | p[1] | (u32)p[2] << 8; u8 *q = c->rp[a >> 11]; if (!q || (a & 0x7ff) == 0x7ff || !c->wp[a >> 11]) return; q += a & 0x7ff; if (q[0] || (!(c->p & F_M) && q[1])) return;
  s64 t = c->t; for (int i = 0; i < 3; i++) (void)RD(n, c, pc + (u32)i); (void)RD(n, c, a); if (!(c->p & F_M)) (void)RD(n, c, a + 1); c->idle_a = (s32)(c->t - t); (void)RD(n, c, pc + 3); (void)RD(n, c, pc + 4); IO(c); c->idle_t = (s32)(c->t - t); c->t = t; c->idle_at = a; c->idle = 1; }
static void P(step)(SNES *n, Cpu65 *c) {
  if (c->stop) { c->t += 1 << 20; return; }
  if (c->nmi) { c->nmi = 0; c->wait = 0; P(interrupt)(n, c, 1); return; }
  if (c->irq) { c->wait = 0; if (!(c->p & F_I)) { P(interrupt)(n, c, 0); return; } }
  if (c->wait) { IDLE(n, c); return; }
  u32 at = (u32)c->pb << 16 | c->pc; if (c->watch && c->watch[c->pc >> 3] >> (c->pc & 7) & 1) { c->watch_fn(n, c, at, c->watch_user); if (c->pc != (u16)at || c->pb != at >> 16) return; }
  c->count++; u8 op = P(f8)(n, c); int col = op & 0x1f, m8 = c->p & F_M;
  /* the large group: ORA AND EOR ADC STA LDA CMP SBC */
  if (((op & 3) == 1 && col != 0x09) || (op & 3) == 3 ? (col != 0x0b && col != 0x1b && (op & 3) != 0) : col == 0x12) {
    int what = op >> 5; if (what == 4) { u32 a = P(ea)(n, c, col, 1); STI_(c->a, F_M, a, ZERO_BANK(col)); return; }
    u32 a = P(ea)(n, c, col, 0); u16 v = m8 ? RD(n, c, a) : ZERO_BANK(col) ? P(rd16z)(n, c, a) : P(rd16)(n, c, a); u16 *A = &c->a;
    switch (what) { case 3: P(adc)(c, v); return; case 6: P(cmp)(c, *A, v, m8); return; case 7: P(sbc)(c, v); return;
      case 5: if (m8) { *A = (u16)((*A & 0xff00) | v); P(nz8)(c, (u8)v); } else { *A = v; P(nz16)(c, v); } return;
      case 0: *A |= v; break; case 1: *A &= m8 ? (u16)(v | 0xff00) : v; break; default: *A ^= v; }
    if (m8) P(nz8)(c, (u8)*A); else P(nz16)(c, *A); return; }
  switch (op) {
    /* the same with the value itself */
    case 0x09: case 0x29: case 0x49: case 0x69: case 0xa9: case 0xc9: case 0xe9: { u16 v = m8 ? P(f8)(n, c) : P(f16)(n, c); u16 *A = &c->a;
      switch (op >> 5) { case 3: P(adc)(c, v); return; case 6: P(cmp)(c, *A, v, m8); return; case 7: P(sbc)(c, v); return; case 5: if (m8) { *A = (u16)((*A & 0xff00) | v); P(nz8)(c, (u8)v); } else { *A = v; P(nz16)(c, v); } return;
        case 0: *A |= v; break; case 1: *A &= m8 ? (u16)(v | 0xff00) : v; break; default: *A ^= v; }
      if (m8) P(nz8)(c, (u8)*A); else P(nz16)(c, *A); return; }
    case 0x89: { u16 v = m8 ? P(f8)(n, c) : P(f16)(n, c), a = m8 ? c->a & 0xff : c->a; c->p = (u8)((c->p & ~F_Z) | ((a & v) ? 0 : F_Z)); return; }
    case 0x24: case 0x2c: case 0x34: case 0x3c: { u32 a = op == 0x24 ? P(dp)(n, c) : op == 0x2c ? P(ab)(n, c) : op == 0x34 ? P(dpx)(n, c, c->x) : 0; if (op == 0x3c) { a = P(ab)(n, c); a = P(plus)(c, a, c->x, 0); }
      if (m8) { u8 v = RD(n, c, a); c->p = (u8)((c->p & 0x3d) | (v & 0xc0) | ((v & c->a & 0xff) ? 0 : F_Z)); } else { u16 v = op & 8 ? P(rd16)(n, c, a) : P(rd16z)(n, c, a); c->p = (u8)((c->p & 0x3d) | (v >> 8 & 0xc0) | ((v & c->a) ? 0 : F_Z)); } return; }
    /* shifts and counting */
#define RMW(b, w) case b + 0x06: P(rmw)(n, c, P(dp)(n, c), 1, w); return; case b + 0x0e: P(rmw)(n, c, P(ab)(n, c), 0, w); return; case b + 0x16: P(rmw)(n, c, P(dpx)(n, c, c->x), 1, w); return; case b + 0x1e: { u32 a = P(ab)(n, c); P(rmw)(n, c, P(plus)(c, a, c->x, 1), 0, w); return; }
    RMW(0x00, 0) RMW(0x20, 1) RMW(0x40, 2) RMW(0x60, 3) RMW(0xc0, 5) RMW(0xe0, 4)
#undef RMW
    case 0x0a: P(rmw)(n, c, 1 << 24, 0, 0); return; case 0x2a: P(rmw)(n, c, 1 << 24, 0, 1); return; case 0x4a: P(rmw)(n, c, 1 << 24, 0, 2); return; case 0x6a: P(rmw)(n, c, 1 << 24, 0, 3); return; case 0x1a: P(rmw)(n, c, 1 << 24, 0, 4); return; case 0x3a: P(rmw)(n, c, 1 << 24, 0, 5); return;
    case 0x04: P(rmw)(n, c, P(dp)(n, c), 1, 6); return; case 0x0c: P(rmw)(n, c, P(ab)(n, c), 0, 6); return; case 0x14: P(rmw)(n, c, P(dp)(n, c), 1, 7); return; case 0x1c: P(rmw)(n, c, P(ab)(n, c), 0, 7); return;
#define STEP_(reg, by) IO(c); if (c->p & F_X) { c->reg = (u8)(c->reg + (by)); P(nz8)(c, (u8)c->reg); } else { c->reg = (u16)(c->reg + (by)); P(nz16)(c, c->reg); } return;
    case 0xe8: STEP_(x, 1) case 0xca: STEP_(x, -1) case 0xc8: STEP_(y, 1) case 0x88: STEP_(y, -1)
#undef STEP_
    /* X and Y */
    case 0xa2: if (c->p & F_X) { c->x = P(f8)(n, c); P(nz8)(c, (u8)c->x); } else { c->x = P(f16)(n, c); P(nz16)(c, c->x); } return;
    case 0xa0: if (c->p & F_X) { c->y = P(f8)(n, c); P(nz8)(c, (u8)c->y); } else { c->y = P(f16)(n, c); P(nz16)(c, c->y); } return;
    case 0xa6: LDX_(x, P(dp)(n, c), 1); return; case 0xae: LDX_(x, P(ab)(n, c), 0); return; case 0xb6: LDX_(x, P(dpx)(n, c, c->y), 1); return; case 0xbe: { u32 a = P(ab)(n, c); LDX_(x, P(plus)(c, a, c->y, 0), 0); return; }
    case 0xa4: LDX_(y, P(dp)(n, c), 1); return; case 0xac: LDX_(y, P(ab)(n, c), 0); return; case 0xb4: LDX_(y, P(dpx)(n, c, c->x), 1); return; case 0xbc: { u32 a = P(ab)(n, c); LDX_(y, P(plus)(c, a, c->x, 0), 0); return; }
    case 0x86: STI_(c->x, F_X, P(dp)(n, c), 1); return; case 0x8e: STI_(c->x, F_X, P(ab)(n, c), 0); return; case 0x96: STI_(c->x, F_X, P(dpx)(n, c, c->y), 1); return;
    case 0x84: STI_(c->y, F_X, P(dp)(n, c), 1); return; case 0x8c: STI_(c->y, F_X, P(ab)(n, c), 0); return; case 0x94: STI_(c->y, F_X, P(dpx)(n, c, c->x), 1); return;
    case 0x64: STI_(0, F_M, P(dp)(n, c), 1); return; case 0x74: STI_(0, F_M, P(dpx)(n, c, c->x), 1); return; case 0x9c: STI_(0, F_M, P(ab)(n, c), 0); return; case 0x9e: { u32 a = P(ab)(n, c); STI_(0, F_M, P(plus)(c, a, c->x, 1), 0); return; }
    case 0xe0: { u16 v = c->p & F_X ? P(f8)(n, c) : P(f16)(n, c); P(cmp)(c, c->x, v, c->p & F_X); return; } case 0xc0: { u16 v = c->p & F_X ? P(f8)(n, c) : P(f16)(n, c); P(cmp)(c, c->y, v, c->p & F_X); return; }
    case 0xe4: CPX_(x, P(dp)(n, c), 1); return; case 0xec: CPX_(x, P(ab)(n, c), 0); return; case 0xc4: CPX_(y, P(dp)(n, c), 1); return; case 0xcc: CPX_(y, P(ab)(n, c), 0); return;
    /* from one register to another */
#define TO_IDX(reg, v) IO(c); if (c->p & F_X) { c->reg = (u8)(v); P(nz8)(c, (u8)c->reg); } else { c->reg = (v); P(nz16)(c, c->reg); } return;
    case 0xaa: TO_IDX(x, c->a) case 0xa8: TO_IDX(y, c->a) case 0xba: TO_IDX(x, c->s) case 0x9b: TO_IDX(y, c->x) case 0xbb: TO_IDX(x, c->y)
#undef TO_IDX
    case 0x8a: case 0x98: { u16 v = op == 0x8a ? c->x : c->y; IO(c); if (m8) { c->a = (u16)((c->a & 0xff00) | (v & 0xff)); P(nz8)(c, (u8)v); } else { c->a = v; P(nz16)(c, v); } return; }
    case 0x9a: IO(c); c->s = c->e ? (u16)(0x100 | (c->x & 0xff)) : c->x; return; case 0x1b: IO(c); c->s = c->e ? (u16)(0x100 | (c->a & 0xff)) : c->a; return; case 0x3b: IO(c); c->a = c->s; P(nz16)(c, c->a); return;
    case 0x5b: IO(c); c->d = c->a; P(nz16)(c, c->d); return; case 0x7b: IO(c); c->a = c->d; P(nz16)(c, c->a); return; case 0xeb: IO(c); IO(c); c->a = (u16)(c->a >> 8 | c->a << 8); P(nz8)(c, (u8)c->a); return;
    case 0xfb: { IO(c); u8 k = c->p & 1; c->p = (u8)((c->p & ~1) | c->e); c->e = k; if (k) { P(setp)(c, (u8)(c->p | 0x30)); c->s = (u16)(0x100 | (c->s & 0xff)); } return; }
    /* flags */
    case 0x18: IO(c); c->p &= (u8)~F_C; return; case 0x38: IO(c); c->p |= F_C; return; case 0x58: IO(c); c->p &= (u8)~F_I; return; case 0x78: IO(c); c->p |= F_I; return; case 0xb8: IO(c); c->p &= (u8)~F_V; return; case 0xd8: IO(c); c->p &= (u8)~F_D; return; case 0xf8: IO(c); c->p |= F_D; return;
    case 0xc2: { u8 v = P(f8)(n, c); IO(c); P(setp)(c, (u8)(c->p & ~v)); return; } case 0xe2: { u8 v = P(f8)(n, c); IO(c); P(setp)(c, (u8)(c->p | v)); return; }
    /* the stack */
    case 0x48: IO(c); if (!m8) P(push)(n, c, (u8)(c->a >> 8)); P(push)(n, c, (u8)c->a); return; case 0xda: IO(c); if (!(c->p & F_X)) P(push)(n, c, (u8)(c->x >> 8)); P(push)(n, c, (u8)c->x); return; case 0x5a: IO(c); if (!(c->p & F_X)) P(push)(n, c, (u8)(c->y >> 8)); P(push)(n, c, (u8)c->y); return;
    case 0x68: IO(c); IO(c); if (m8) { u8 v = P(pull)(n, c); c->a = (u16)((c->a & 0xff00) | v); P(nz8)(c, v); } else { c->a = P(pull16)(n, c); P(nz16)(c, c->a); } return;
    case 0xfa: IO(c); IO(c); if (c->p & F_X) { c->x = P(pull)(n, c); P(nz8)(c, (u8)c->x); } else { c->x = P(pull16)(n, c); P(nz16)(c, c->x); } return; case 0x7a: IO(c); IO(c); if (c->p & F_X) { c->y = P(pull)(n, c); P(nz8)(c, (u8)c->y); } else { c->y = P(pull16)(n, c); P(nz16)(c, c->y); } return;
    case 0x08: IO(c); P(push)(n, c, c->p); return; case 0x28: IO(c); IO(c); P(setp)(c, P(pull)(n, c)); return; case 0x8b: IO(c); P(push)(n, c, c->db); return; case 0xab: IO(c); IO(c); c->db = P(pulln)(n, c); P(home)(c); P(nz8)(c, c->db); return; case 0x4b: IO(c); P(push)(n, c, c->pb); return;
    case 0x0b: IO(c); P(pushn16)(n, c, c->d); P(home)(c); return; case 0x2b: IO(c); IO(c); c->d = P(pulln16)(n, c); P(home)(c); P(nz16)(c, c->d); return; case 0xf4: { u16 v = P(f16)(n, c); P(pushn16)(n, c, v); P(home)(c); return; } case 0xd4: { u32 a = P(dp)(n, c); u16 v = P(rd16z)(n, c, a); P(pushn16)(n, c, v); P(home)(c); return; } case 0x62: { u16 v = P(f16)(n, c); IO(c); P(pushn16)(n, c, (u16)(c->pc + v)); P(home)(c); return; }
    /* ways through the program */
    case 0x10: P(branch)(n, c, !(c->p & F_N)); return; case 0x30: P(branch)(n, c, c->p & F_N); return; case 0x50: P(branch)(n, c, !(c->p & F_V)); return; case 0x70: P(branch)(n, c, c->p & F_V); return;
    case 0x90: P(branch)(n, c, !(c->p & F_C)); return; case 0xb0: P(branch)(n, c, c->p & F_C); return; case 0xd0: P(branch)(n, c, !(c->p & F_Z)); return; case 0xf0: P(branch)(n, c, c->p & F_Z); if ((c->p & F_Z) && !c->e) P(idle)(n, c); return; case 0x80: P(branch)(n, c, 1); return;
    case 0x82: { u16 o = P(f16)(n, c); IO(c); c->pc = (u16)(c->pc + o); return; }
    case 0x4c: c->pc = P(f16)(n, c); return; case 0x5c: { u32 a = P(f24)(n, c); c->pc = (u16)a; c->pb = (u8)(a >> 16); return; } case 0x6c: { u16 a = P(f16)(n, c); c->pc = P(rd16z)(n, c, a); return; } case 0xdc: { u16 a = P(f16)(n, c); u32 v = P(rd24z)(n, c, a); c->pc = (u16)v; c->pb = (u8)(v >> 16); return; }
    case 0x7c: { u16 a = (u16)(P(f16)(n, c) + c->x); IO(c); u16 v = RD(n, c, (u32)c->pb << 16 | a); c->pc = (u16)(v | RD(n, c, (u32)c->pb << 16 | (u16)(a + 1)) << 8); return; }
    case 0x20: { u16 a = P(f16)(n, c); IO(c); P(push16)(n, c, (u16)(c->pc - 1)); c->pc = a; return; } case 0x22: { u32 a = P(f24)(n, c); IO(c); P(pushn)(n, c, c->pb); P(pushn16)(n, c, (u16)(c->pc - 1)); P(home)(c); c->pc = (u16)a; c->pb = (u8)(a >> 16); return; }
    case 0xfc: { u16 a = P(f16)(n, c); P(pushn16)(n, c, (u16)(c->pc - 1)); P(home)(c); a = (u16)(a + c->x); IO(c); u16 v = RD(n, c, (u32)c->pb << 16 | a); c->pc = (u16)(v | RD(n, c, (u32)c->pb << 16 | (u16)(a + 1)) << 8); return; }
    case 0x60: IO(c); IO(c); IO(c); c->pc = (u16)(P(pull16)(n, c) + 1); return; case 0x6b: IO(c); IO(c); c->pc = (u16)(P(pulln16)(n, c) + 1); c->pb = P(pulln)(n, c); P(home)(c); return;
    case 0x40: IO(c); IO(c); P(setp)(c, P(pull)(n, c)); c->pc = P(pull16)(n, c); if (!c->e) c->pb = P(pull)(n, c); return;
    case 0x00: case 0x02: { P(f8)(n, c); if (!c->e) P(push)(n, c, c->pb); P(push16)(n, c, c->pc); P(push)(n, c, c->p); c->p = (u8)((c->p | F_I) & ~F_D); c->pb = 0; c->pc = P(rd16z)(n, c, op ? (c->e ? 0xfff4 : 0xffe4) : (c->e ? 0xfffe : 0xffe6)); n->odd[op ? 1 : 0]++; n->odd_at[op ? 1 : 0] = at | (u32)c->id << 24; return; }
    /* a block of memory, one byte at a time; the instruction stays until A is through */
    case 0x44: case 0x54: { u8 to = P(f8)(n, c), from = P(f8)(n, c); c->db = to; u8 v = RD(n, c, (u32)from << 16 | c->x); WR(n, c, (u32)to << 16 | c->y, v); IO(c); IO(c); int by = op == 0x54 ? 1 : -1; if (c->p & F_X) { c->x = (u8)(c->x + by); c->y = (u8)(c->y + by); } else { c->x = (u16)(c->x + by); c->y = (u16)(c->y + by); } if (c->a--) c->pc = (u16)(c->pc - 3); return; }
    case 0xea: IO(c); return; case 0x42: P(f8)(n, c); return; case 0xcb: IO(c); IO(c); c->wait = 1; return; case 0xdb: IO(c); IO(c); c->stop = 1; n->odd[2]++; n->odd_at[2] = at | (u32)c->id << 24; return; } }
#undef LDX_
#undef CPX_
#undef STI_
#undef ZERO_BANK
