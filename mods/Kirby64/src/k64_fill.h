/* k64_fill.h - filling the picture, eight points at a time. Included by k64_draw.c twice: for every processor, and for those with AVX2
   Copyright (C) 2026 Star Gauntlet Deluxe contributors. SPDX-License-Identifier: GPL-3.0-or-later */
static NOINL void FN(fill)(u32 *p, int n, u32 c) { for (int i = 0; i < n; i++) p[i] = c; }
static INL v8f FN(vf)(f32 x) { return (v8f){x, x, x, x, x, x, x, x}; } static INL v8i FN(vi)(s32 x) { return (v8i){x, x, x, x, x, x, x, x}; } static INL v8s FN(vs)(s16 x) { return (v8s){x, x, x, x, x, x, x, x}; }
static INL v8i FN(pick)(v8i m, v8i a, v8i b) { return (m & a) | (~m & b); }
static INL v8s FN(mulc)(v8s x, v8s c, v8s d) {
#if FILL_AVX2
  return (v8s)__builtin_ia32_pmulhrsw128(x, (v8s)(((c > 255) & 255) | (~(c > 255) & c)) << 7) + d;      /* the same: (x * c + 128) >> 8 */
#else
v8i r = (__builtin_convertvector(x, v8i) * __builtin_convertvector(c, v8i) + 128) >> 8; return TOS(r) + d;
#endif
}
static INL v8s FN(u8_)(v8s x) { x = (v8s)((x > 0) & x); v8s m = x > 255; return (v8s)((m & 255) | (~m & x)); }
static INL v8w FN(take)(const u32 *p, v8i i) {
#if FILL_AVX2
  return (v8w)__builtin_ia32_gatherd_d256((v8i){0}, (const int *)p, i, (v8i){-1, -1, -1, -1, -1, -1, -1, -1}, 4);
#else
  v8w c; for (int k = 0; k < 8; k++) c[k] = p[i[k]]; return c;
#endif
}
static INL int FN(none)(v8i m) {
#if FILL_AVX2
  return !__builtin_ia32_movmskps256((v8f)m);
#else
  typedef f32 v4 __attribute__((vector_size(16))); v4 q[2]; memcpy(q, &m, 32); return !(__builtin_ia32_movmskps(q[0]) | __builtin_ia32_movmskps(q[1]));
#endif
}
/* eight points as bytes to four rows of colour parts */
static INL void FN(planes)(v8w c, v8s *o) {
#if FILL_AVX2
  typedef u8 b32 __attribute__((vector_size(32))); typedef u8 b8 __attribute__((vector_size(8))); b32 q = (b32)c; q = __builtin_shufflevector(q, q, 0, 4, 8, 12, 1, 5, 9, 13, 2, 6, 10, 14, 3, 7, 11, 15, 16, 20, 24, 28, 17, 21, 25, 29, 18, 22, 26, 30, 19, 23, 27, 31); v8i w = (v8i)q; w = __builtin_shufflevector(w, w, 0, 4, 1, 5, 2, 6, 3, 7); q = (b32)w;
  o[0] = __builtin_convertvector(__builtin_shufflevector(q, q, 0, 1, 2, 3, 4, 5, 6, 7), v8s); o[1] = __builtin_convertvector(__builtin_shufflevector(q, q, 8, 9, 10, 11, 12, 13, 14, 15), v8s); o[2] = __builtin_convertvector(__builtin_shufflevector(q, q, 16, 17, 18, 19, 20, 21, 22, 23), v8s); o[3] = __builtin_convertvector(__builtin_shufflevector(q, q, 24, 25, 26, 27, 28, 29, 30, 31), v8s);
#else
  o[0] = TOS((v8i)(c & 255)); o[1] = TOS((v8i)(c >> 8 & 255)); o[2] = TOS((v8i)(c >> 16 & 255)); o[3] = TOS((v8i)(c >> 24));
#endif
}
/* a texture at eight places; o: red, green, blue, alpha. Smoothed as the console does it, from three texels */
static INL void FN(fetch)(const Samp *q, v8f fs, v8f ft, int point, v8s *o) { v8i s = TOI(fs * FN(vf)(q->ks) + FN(vf)(65536.f)) - 65536 - q->sl, t = TOI(ft * FN(vf)(q->kt) + FN(vf)(65536.f)) - 65536 - q->tl; v8i s0, t0, s1, t1, u, v;
  if (q->clamps) { v8i m = s < 0, n = s >= q->sh; s = FN(pick)(m, FN(vi)(0), FN(pick)(n, FN(vi)(q->sh), s)); } if (q->clampt) { v8i m = t < 0, n = t >= q->th; t = FN(pick)(m, FN(vi)(0), FN(pick)(n, FN(vi)(q->th), t)); }
  s0 = s >> 5; t0 = t >> 5; u = s & 31; v = t & 31; s1 = s0 + 1; t1 = t0 + 1;
  if (q->wraps) { v8f k = TOF(s0) / FN(vf)((f32)q->wraps); v8i n = TOI(k); n += (v8i)(TOF(n) > k); s0 -= n * q->wraps; s1 = s0 + 1; s1 = FN(pick)(s1 >= q->wraps, FN(vi)(point ? 0 : 0), s1); k = TOF(t0) / FN(vf)((f32)q->wrapt); n = TOI(k); n += (v8i)(TOF(n) > k); t0 -= n * q->wrapt; t1 = t0 + 1; t1 = FN(pick)(t1 >= q->wrapt, FN(vi)(0), t1); }
  else { if (q->ms) { v8i m = (s0 & q->ms) != 0; s0 ^= m; m = (s1 & q->ms) != 0; s1 ^= m; } if (q->mt) { v8i m = (t0 & q->mt) != 0; t0 ^= m; m = (t1 & q->mt) != 0; t1 ^= m; } s0 &= q->masks; s1 &= q->masks; t0 &= q->maskt; t1 &= q->maskt; if (q->clamps) { s32 e = q->sh >> 5; s1 = FN(pick)(s1 > e, FN(vi)(e), s1); s0 = FN(pick)(s0 > e, FN(vi)(e), s0); } if (q->clampt) { s32 e = q->th >> 5; t1 = FN(pick)(t1 > e, FN(vi)(e), t1); t0 = FN(pick)(t0 > e, FN(vi)(e), t0); } }
  const u32 *p = q->px; v8i r0 = t0 * q->w, r1 = t1 * q->w;
  if (point) { v8i i = r0 + s0; v8w c = FN(take)(p, i); FN(planes)(c, o); return; }
  v8i up = (u + v) >= 32, i0 = FN(pick)(up, r1 + s1, r0 + s0), ix = FN(pick)(up, r1 + s0, r0 + s1), iy = FN(pick)(up, r0 + s1, r1 + s0); v8s wx = TOS(FN(pick)(up, 32 - u, u)), wy = TOS(FN(pick)(up, 32 - v, v)); v8w a = FN(take)(p, i0), b = FN(take)(p, ix), c = FN(take)(p, iy);

#if FILL_AVX2
  typedef u8 b32 __attribute__((vector_size(32))); typedef s16 h16 __attribute__((vector_size(32))); typedef char c32 __attribute__((vector_size(32))); const b32 no = {0}; h16 x2 = (h16)(__builtin_convertvector(wx, v8i) * 0x10001), y2 = (h16)(__builtin_convertvector(wy, v8i) * 0x10001), r[2];
#define LO(p, q) __builtin_shufflevector((b32)(p), (b32)(q), 0, 32, 1, 33, 2, 34, 3, 35, 4, 36, 5, 37, 6, 38, 7, 39, 16, 48, 17, 49, 18, 50, 19, 51, 20, 52, 21, 53, 22, 54, 23, 55)
#define HI(p, q) __builtin_shufflevector((b32)(p), (b32)(q), 8, 40, 9, 41, 10, 42, 11, 43, 12, 44, 13, 45, 14, 46, 15, 47, 24, 56, 25, 57, 26, 58, 27, 59, 28, 60, 29, 61, 30, 62, 31, 63)
  { h16 m = (h16)LO(a, no), x = (h16)LO(b, no), y = (h16)LO(c, no), wa = (h16)__builtin_shufflevector((v8i)x2, (v8i)x2, 0, 0, 1, 1, 4, 4, 5, 5), wb = (h16)__builtin_shufflevector((v8i)y2, (v8i)y2, 0, 0, 1, 1, 4, 4, 5, 5); r[0] = m + (((x - m) * wa + (y - m) * wb + 16) >> 5); }
  { h16 m = (h16)HI(a, no), x = (h16)HI(b, no), y = (h16)HI(c, no), wa = (h16)__builtin_shufflevector((v8i)x2, (v8i)x2, 2, 2, 3, 3, 6, 6, 7, 7), wb = (h16)__builtin_shufflevector((v8i)y2, (v8i)y2, 2, 2, 3, 3, 6, 6, 7, 7); r[1] = m + (((x - m) * wa + (y - m) * wb + 16) >> 5); }
#undef LO
#undef HI
  FN(planes)((v8w)__builtin_ia32_packuswb256((fill_v16)r[0], (fill_v16)r[1]), o); }
#else
  for (int k = 0; k < 4; k++) { v8s m = TOS((v8i)(a >> (8 * k) & 255)), x = TOS((v8i)(b >> (8 * k) & 255)), y = TOS((v8i)(c >> (8 * k) & 255)); o[k] = m + (((x - m) * wx + (y - m) * wy + 16) >> 5); } }
#endif
static INL void FN(mix8)(const Mix *m, const v8s *v, v8s *o) { for (int k = 0; k < 4; k++) o[k] = m->c[k] == S_ZERO ? v[m->d[k]] : FN(mulc)(v[m->a[k]] - v[m->b[k]], v[m->c[k]], v[m->d[k]]); }
static INL v8u FN(lerp8)(v8s p, v8s a, v8s m, v8s b) { return (v8u)((v8u)p * (v8u)a + (v8u)m * (v8u)b) >> 8; }
static INL void FN(span)(const Out *d, const Tri *t, const State *s, int y, int x0, int x1, v8s *v, const u32 F) { const int two = F & 1, tex0 = F >> 1 & 1, tex1 = F >> 2 & 1, shade = F >> 3 & 1, persp = F >> 4 & 1, point = F >> 5 & 1, zcmp = F >> 6 & 1, use0 = F >> 7 & 1, rare = F >> 8 & 1, cut = F >> 9 & 1, front = cut && d->front;  u32 *cp = d->col + y * d->w; f32 *zp = d->z + y * d->w; static const v8f STEP = {.5f, 1.5f, 2.5f, 3.5f, 4.5f, 5.5f, 6.5f, 7.5f}; static const v8i N = {0, 1, 2, 3, 4, 5, 6, 7}; f32 fy = y + .5f; const int tex = tex0 | tex1;
  for (int x = x0 & ~7; x < x1; x += 8) { v8i on = (N + x >= x0) & (N + x < x1); v8f fx = STEP + (f32)x; v8f z; f32 zs[8]; memcpy(&z, zp + x, 32); v8f pz = s->zprim ? FN(vf)(s->pz) : fx * t->z.dx + (t->z.a + t->z.dy * fy); if (!s->zprim) pz = (v8f)FN(pick)((v8i)(pz < 0), (v8i)FN(vf)(0), (v8i)pz); (void)zs; v8i near = {0}; if (cut) { near = d->side == 2 ? (v8i)(pz < d->cut) : d->side == 4 ? (v8i)(z < d->cut) : (v8i){-1, -1, -1, -1, -1, -1, -1, -1}; if (front) { on &= near; if (FN(none)(on)) continue; } }
    if (zcmp) { if (s->zmode == 3) { f32 tol = t->dz * 1.f + .06f; on &= (v8i)(pz - tol <= z) & (v8i)(pz + tol >= z); } else on &= (v8i)(pz <= z + (s->zmode == 0 ? .008f : 0)); if (FN(none)(on)) continue; }
    if (shade) for (int k = 0; k < 4; k++) { v8i c = TOI(fx * t->c[k].dx + (t->c[k].a + t->c[k].dy * fy + .5f)); v[S_SHADE + k] = FN(u8_)(TOS(c)); }
    if (tex) { v8f S = fx * t->s.dx + (t->s.a + t->s.dy * fy), T = fx * t->t.dx + (t->t.a + t->t.dy * fy); if (persp) { v8f q = 1.f / (fx * t->q.dx + (t->q.a + t->q.dy * fy)); S *= q; T *= q; } v8f lim = FN(vf)(60000); S = (v8f)FN(pick)((v8i)(S > lim), (v8i)lim, FN(pick)((v8i)(S < -lim), (v8i)-lim, (v8i)S)); T = (v8f)FN(pick)((v8i)(T > lim), (v8i)lim, FN(pick)((v8i)(T < -lim), (v8i)-lim, (v8i)T)); if (tex0) FN(fetch)(&s->s0, S, T, point, v + S_T0); if (tex1) FN(fetch)(&s->s1, S, T, point, v + S_T1); }
    if (rare && s->noise) { u32 r = (d->seed + (u32)y * 40503u + (u32)x * 9973u) * 2654435761u; v8s n; for (int k = 0; k < 8; k++) r = r * 1664525 + 1013904223, n[k] = (s16)(r >> 24); v[S_NOISE] = v[S_NOISE + 1] = v[S_NOISE + 2] = n; }
    v8s o[4]; if (use0) FN(mix8)(&s->m[0], v, v + S_COMB); FN(mix8)(&s->m[1], v, o); for (int k = 0; k < 4; k++) o[k] = FN(u8_)(((o[k] + 128) & 511) - 128);      /* nine bits, as in the chip */
    if (rare && s->alphacmp == 1) { v8s m = o[3] >= s->blend[3]; on &= __builtin_convertvector(m, v8i); } else if (rare && s->alphacmp == 3) { u32 r = (d->seed + (u32)y * 40503u + (u32)x * 9973u) * 2654435761u; v8s n; for (int k = 0; k < 8; k++) r = r * 1664525 + 1013904223, n[k] = (s16)(r >> 24); on &= __builtin_convertvector((v8s)(o[3] >= n), v8i); }
    v8s cover = FN(vs)(256); if (s->edge) { on &= __builtin_convertvector((v8s)(o[3] >= 32), v8i); cover = o[3] + (o[3] >> 7); } v8s al = s->sel && !s->edge ? FN(vs)(255) : o[3];
    if (FN(none)(on)) continue;
    v8w mem; memcpy(&mem, cp + x, 32); v8s M[4]; int have = 0; v8s through = FN(vs)(0) /* how much of what was there shows */;
    for (int c = two ? 0 : 1; c < 2; c++) { const int last = c == 1; if (last && !s->force && !(s->edge && s->aa)) { if (s->p[1] == 0) break; } if (!last && s->ba[0] == 3 && s->bb[0] == 2 && s->p[0] == 0 && s->bm[0] == 0) continue; if (!have) FN(planes)(mem, M), have = 1; v8s a = s->ba[c] == 0 ? al : s->ba[c] == 1 ? FN(vs)(s->fog[3]) : s->ba[c] == 2 ? v[S_SHADE + 3] : FN(vs)(0); a += a >> 7; v8s b = s->bb[c] == 0 ? 256 - a : s->bb[c] == 1 ? (last && !s->force ? 256 - cover : 256 - a) : s->bb[c] == 2 ? FN(vs)(256) : FN(vs)(0); if (last && !s->force) a = s->bb[c] == 1 ? cover : a;
      if (cut) { v8s P = s->p[c] == 0 ? through : FN(vs)(s->p[c] == 1 ? 256 : 0), Q = s->bm[c] == 0 ? through : FN(vs)(s->bm[c] == 1 ? 256 : 0); v8i q = (__builtin_convertvector(P, v8i) * __builtin_convertvector(a, v8i) + __builtin_convertvector(Q, v8i) * __builtin_convertvector(b, v8i)) >> 8; q = FN(pick)(q > 256, FN(vi)(256), q); through = TOS(q); }
      if (s->bb[c] == 2 && !(s->ba[c] == 3)) { for (int k = 0; k < 3; k++) { v8s P = s->p[c] == 0 ? o[k] : s->p[c] == 1 ? M[k] : s->p[c] == 2 ? FN(vs)(s->blend[k]) : FN(vs)(s->fog[k]), Q = s->bm[c] == 0 ? o[k] : s->bm[c] == 1 ? M[k] : s->bm[c] == 2 ? FN(vs)(s->blend[k]) : FN(vs)(s->fog[k]); o[k] = FN(u8_)((v8s)((v8u)((v8u)P * (v8u)a) >> 8) + Q); } }
      else for (int k = 0; k < 3; k++) { v8s P = s->p[c] == 0 ? o[k] : s->p[c] == 1 ? M[k] : s->p[c] == 2 ? FN(vs)(s->blend[k]) : FN(vs)(s->fog[k]), Q = s->bm[c] == 0 ? o[k] : s->bm[c] == 1 ? M[k] : s->bm[c] == 2 ? FN(vs)(s->blend[k]) : FN(vs)(s->fog[k]); o[k] = (v8s)FN(lerp8)(P, a, Q, b); } }
    v8w out = (v8w)TOI(o[0]) | (v8w)TOI(o[1]) << 8 | (v8w)TOI(o[2]) << 16 | 0xff000000u; if (front && have) { v8i q = 255 - (((255 - __builtin_convertvector(M[3], v8i)) * __builtin_convertvector(through, v8i) + 128) >> 8); out = (out & 0xffffffu) | (v8w)q << 24; } v8i put = on; if (cut && !front && have) put &= ~(near & __builtin_convertvector((v8s)(through > 0), v8i)); out = (v8w)FN(pick)(put, (v8i)out, (v8i)mem); memcpy(cp + x, &out, 32); if (s->zupd) { z = (v8f)FN(pick)(on, (v8i)pz, (v8i)z); memcpy(zp + x, &z, 32); } } }
/* the common kinds, each with a loop of its own: two passes 1, texture 2, second texture 4, colour per point 8, perspective 16, unsmoothed 32, depth 64, first pass used 128; 256 = noise or a test on the alpha */
#define KINDS(K) K(90) K(219) K(2) K(82) K(155) K(34) K(88) K(26) K(151) K(24) K(223) K(66) K(346) K(475) K(258) K(338) K(282) K(290)
#define K(n) static NOINL void FN(span_##n)(const Out *d, const Tri *t, const State *s, int y, int x0, int x1, v8s *v) { FN(span)(d, t, s, y, x0, x1, v, n); }
KINDS(K)
#undef K
static NOINL void FN(span_any)(const Out *d, const Tri *t, const State *s, int y, int x0, int x1, v8s *v) { FN(span)(d, t, s, y, x0, x1, v, s->kind); }
static NOINL void FN(span_cut)(const Out *d, const Tri *t, const State *s, int y, int x0, int x1, v8s *v) { FN(span)(d, t, s, y, x0, x1, v, s->kind | 512); }
typedef void (*FN(SpanFn))(const Out *, const Tri *, const State *, int, int, int, v8s *);
static FN(SpanFn) FN(span_for)(u32 k) { switch (k) {
#define K(n) case n: return FN(span_##n);
KINDS(K)
#undef K
#undef KINDS
  } return FN(span_any); }
static void FN(layer)(Draw *d, int b0, int b1, int side) { Out o = {side == 2 ? d->front : d->col, side == 2 ? d->fz : d->z, d->w, side == 2, 0, d->cut.z, d->frame * 77777u}; /* side 1: all of it, 2: before him */ const int whole = !d->cut.model; if (side == 2) for (int y = b0; y < b1; y++) FN(fill)(d->front + y * d->w, d->w, 0), FN(fill)((u32 *)d->fz + y * d->w, d->w, 0x44800000u); FN(SpanFn) go = FN(span_any); v8s v[SLOTS]; int was = -1; for (int i = 0; i < d->ntri; i++) { const Tri *t = &d->tri[i]; if (!whole && (side == 2 ? t->side < 2 : !t->side)) continue; if (t->y1 <= b0 || t->y0 >= b1) continue; const State *s = &d->st[t->state]; int y0 = t->y0 > b0 ? t->y0 : b0, y1 = t->y1 < b1 ? t->y1 : b1;
    if (s->target) { if (!s->fill) continue; int x0 = (int)ceilf(t->x[0] - .5f), x1 = (int)ceilf(t->x[1] - .5f); if (x0 < s->x0) x0 = s->x0; if (x1 > s->x1) x1 = s->x1; for (int y = y0; y < y1; y++) FN(fill)((u32 *)d->z + y * d->w + x0, x1 - x0, 0x44800000u); continue; }
    if (s->fill) { int x0 = (int)ceilf(t->x[0] - .5f), x1 = (int)ceilf(t->x[1] - .5f); if (x0 < s->x0) x0 = s->x0; if (x1 > s->x1) x1 = s->x1; for (int y = y0; y < y1; y++) FN(fill)(d->col + y * d->w + x0, x1 - x0, s->fillc); continue; }
    if (was != t->state) { was = t->state; for (int k = 0; k < SLOTS; k++) v[k] = FN(vs)(s->k[k]); go = FN(span_for)(s->kind); } FN(SpanFn) run = !whole && t->side > 1 ? FN(span_cut) : go; o.side = t->side;
    if (t->rect) { int x0 = (int)ceilf(t->x[0] - .5f), x1 = (int)ceilf(t->x[1] - .5f); if (x0 < s->x0) x0 = s->x0; if (x1 > s->x1) x1 = s->x1; for (int y = y0; y < y1; y++) if (x0 < x1) run(&o, t, s, y, x0, x1, v); continue; }
    for (int y = y0; y < y1; y++) { f32 fy = y + .5f, l = 1e9f, r = -1e9f; for (int e = 0; e < 3; e++) { f32 ya = t->y[e], yb = t->y[(e + 1) % 3], xa = t->x[e], xb = t->x[(e + 1) % 3]; if ((ya <= fy) == (yb <= fy)) continue; f32 x = xa + (xb - xa) * ((fy - ya) / (yb - ya)); if (x < l) l = x; if (x > r) r = x; } if (r <= l) continue; if (l < -4) l = -4; if (r > d->w + 4) r = (f32)d->w + 4; int x0 = (int)ceilf(l - .5f), x1 = (int)ceilf(r - .5f); if (x0 < s->x0) x0 = s->x0; if (x1 > s->x1) x1 = s->x1; if (x0 < x1) run(&o, t, s, y, x0, x1, v); } } }
static void FN(band)(Draw *d, int b0, int b1) { FN(layer)(d, b0, b1, 1); if (d->cut.model && d->cut.fronts && b1 > d->cut.y0 && b0 < d->cut.y1) FN(layer)(d, b0, b1, 2); }
