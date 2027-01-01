/* n64_sound.h - the console's second processor, as far as the game's own sound program needs it: that program is read from the player's ROM by the game itself, put into the processor's memory, and run here instruction by instruction.
   So every sample is worked out by the original's own rules. Written from the public description of the processor; no code of an emulator. What the program does not use (divisions, a few loads) stops it, and the game goes on without sound.
   Copyright (C) 2026 Star Gauntlet Deluxe contributors. SPDX-License-Identifier: GPL-3.0-or-later */
#include <emmintrin.h>
typedef struct { __m128i v[32], l, m, h /* the sum behind the products: its low, middle and high 16 bits */; u16 co[8], ne[8], lo[8], hi[8], ext[8] /* carry, unequal, the two comparisons, the extra one: 0 or 1 */; s32 r[32]; } Snd;
static s16 snd_s16(s64 x) { return x < -32768 ? -32768 : x > 32767 ? 32767 : (s16)x; }
static u16 snd_low(s64 a) { s64 h = a >> 16; return h < -32768 ? 0 : h > 32767 ? 0xffff : (u16)a; }
static s64 snd_48(s64 a) { return (s64)((u64)a << 16) >> 16; }
static u32 snd_b(const N64 *n, u32 a) { return ((const u8 *)n->dmem)[(a & 0xfff) ^ 3]; } static void snd_sb(N64 *n, u32 a, u32 v) { ((u8 *)n->dmem)[(a & 0xfff) ^ 3] = (u8)v; }
static u32 snd_vb(const u16 *v, int b) { b &= 15; return b & 1 ? v[b >> 1] & 255 : v[b >> 1] >> 8; } static void snd_vsb(u16 *v, int b, u32 x) { u16 *p = &v[(b & 15) >> 1]; *p = (u16)(b & 1 ? (*p & 0xff00) | (x & 255) : (*p & 255) | (x & 255) << 8); }
static u32 snd_flags(const u16 *lo, const u16 *hi) { u32 x = 0; for (int i = 0; i < 8; i++) x |= (u32)(lo[i] & 1) << i | (u32)(hi[i] & 1) << (8 + i); return x; }
/* a word of its program between its vectors and its memory. 0: not one that it has */
static int snd_move(N64 *n, Snd *s, u32 w) {
    int load = w >> 26 == 0x32, kind = w >> 11 & 31, e = w >> 7 & 15, off = (s32)(w << 25) >> 25; u16 *v = (u16 *)&s->v[w >> 16 & 31]; static const u8 UP[6] = {0, 1, 2, 3, 4, 4}; if (kind > 5) return 0; u32 a = (u32)(s->r[w >> 21 & 31] + off * (1 << UP[kind]));
    if (kind == 4 && !(a & 15) && !e) { __m128i *q = (__m128i *)&n->dmem[(a & 0xfff) >> 2]; if (load) _mm_store_si128((__m128i *)v, _mm_shufflehi_epi16(_mm_shufflelo_epi16(_mm_loadu_si128(q), 0xb1), 0xb1)); else _mm_storeu_si128(q, _mm_shufflehi_epi16(_mm_shufflelo_epi16(_mm_load_si128((__m128i *)v), 0xb1), 0xb1)); return 1; }
    if (kind == 3 && !(a & 7) && !(e & 7)) { u32 *q = &n->dmem[(a & 0xfff) >> 2]; u16 *t = v + (e >> 1); if (load) t[0] = (u16)(q[0] >> 16), t[1] = (u16)q[0], t[2] = (u16)(q[1] >> 16), t[3] = (u16)q[1]; else q[0] = (u32)t[0] << 16 | t[1], q[1] = (u32)t[2] << 16 | t[3]; return 1; }
    if (kind == 1 && !(a & 1) && !(e & 1)) { u16 *q = &((u16 *)n->dmem)[((a & 0xfff) >> 1) ^ 1]; if (load) v[e >> 1] = *q; else *q = v[e >> 1]; return 1; }
    if (kind < 4) { int m = 1 << kind; for (int i = 0; i < m; i++) { if (!load) snd_sb(n, a + (u32)i, snd_vb(v, e + i)); else if (e + i < 16) snd_vsb(v, e + i, snd_b(n, a + (u32)i)); } return 1; }
    int in = (int)(a & 15); if (kind == 4) { for (int i = 0; i < 16 - in; i++) { if (!load) snd_sb(n, a + (u32)i, snd_vb(v, e + i)); else if (e + i < 16) snd_vsb(v, e + i, snd_b(n, a + (u32)i)); } }
    else { a &= ~15u; for (int i = 0; i < in; i++) { int b = 16 - in + e + i; if (!load) snd_sb(n, a + (u32)i, snd_vb(v, b)); else if (b < 16) snd_vsb(v, b, snd_b(n, a + (u32)i)); } } return 1; }
static int snd_rare(Snd *s, u32 w) {
    static const u8 LANE[16][8] = {{0,1,2,3,4,5,6,7},{0,1,2,3,4,5,6,7},{0,0,2,2,4,4,6,6},{1,1,3,3,5,5,7,7},{0,0,0,0,4,4,4,4},{1,1,1,1,5,5,5,5},{2,2,2,2,6,6,6,6},{3,3,3,3,7,7,7,7},{0,0,0,0,0,0,0,0},{1,1,1,1,1,1,1,1},{2,2,2,2,2,2,2,2},{3,3,3,3,3,3,3,3},{4,4,4,4,4,4,4,4},{5,5,5,5,5,5,5,5},{6,6,6,6,6,6,6,6},{7,7,7,7,7,7,7,7}};
    u16 t[8], a[8], *d = (u16 *)&s->v[w >> 6 & 31], o[8], *al = (u16 *)&s->l, *am = (u16 *)&s->m, *ah = (u16 *)&s->h; s64 c[8]; const u16 *tv = (u16 *)&s->v[w >> 16 & 31], *av = (u16 *)&s->v[w >> 11 & 31]; int e = w >> 21 & 15; for (int i = 0; i < 8; i++) t[i] = tv[LANE[e][i]], a[i] = av[i], c[i] = (s64)((u64)ah[i] << 48 | (u64)am[i] << 32 | (u64)al[i] << 16) >> 16;
#define ALL for (int i = 0; i < 8; i++)
#define S(x) ((s32)(s16)(x))
#define LOW(x) (c[i] = (c[i] & ~(s64)0xffff) | (u16)(x))
    switch (w & 63) {
    case 0x00: ALL c[i] = (s64)S(a[i]) * S(t[i]) * 2 + 0x8000, o[i] = (u16)snd_s16(c[i] >> 16); break;
    case 0x01: ALL c[i] = (s64)S(a[i]) * S(t[i]) * 2 + 0x8000, o[i] = c[i] < 0 ? 0 : c[i] >> 16 > 32767 ? 0xffff : (u16)(c[i] >> 16); break;
    case 0x04: ALL c[i] = (u32)a[i] * (u32)t[i] >> 16, o[i] = (u16)c[i]; break;
    case 0x05: ALL c[i] = (s64)S(a[i]) * t[i], o[i] = (u16)(c[i] >> 16); break;
    case 0x06: ALL c[i] = (s64)a[i] * S(t[i]), o[i] = (u16)c[i]; break;
    case 0x07: ALL c[i] = (s64)(S(a[i]) * S(t[i])) * 65536, o[i] = (u16)snd_s16(c[i] >> 16); break;
    case 0x08: ALL c[i] = snd_48(c[i] + (s64)S(a[i]) * S(t[i]) * 2), o[i] = (u16)snd_s16(c[i] >> 16); break;
    case 0x09: ALL c[i] = snd_48(c[i] + (s64)S(a[i]) * S(t[i]) * 2), o[i] = c[i] < 0 ? 0 : c[i] >> 16 > 32767 ? 0xffff : (u16)(c[i] >> 16); break;
    case 0x0c: ALL c[i] = snd_48(c[i] + ((u32)a[i] * (u32)t[i] >> 16)), o[i] = snd_low(c[i]); break;
    case 0x0d: ALL c[i] = snd_48(c[i] + (s64)S(a[i]) * t[i]), o[i] = (u16)snd_s16(c[i] >> 16); break;
    case 0x0e: ALL c[i] = snd_48(c[i] + (s64)a[i] * S(t[i])), o[i] = snd_low(c[i]); break;
    case 0x0f: ALL c[i] = snd_48(c[i] + (s64)(S(a[i]) * S(t[i])) * 65536), o[i] = (u16)snd_s16(c[i] >> 16); break;
    case 0x10: ALL { s32 x = S(a[i]) + S(t[i]) + s->co[i]; LOW(x); o[i] = (u16)snd_s16(x); s->co[i] = s->ne[i] = 0; } break;
    case 0x11: ALL { s32 x = S(a[i]) - S(t[i]) - s->co[i]; LOW(x); o[i] = (u16)snd_s16(x); s->co[i] = s->ne[i] = 0; } break;
    case 0x13: ALL { s32 x = S(a[i]) < 0 ? -S(t[i]) : a[i] ? S(t[i]) : 0; LOW(x); o[i] = (u16)snd_s16(x); } break;
    case 0x14: ALL { u32 x = (u32)a[i] + t[i]; o[i] = (u16)x; LOW(x); s->co[i] = (u16)(x >> 16); s->ne[i] = 0; } break;
    case 0x15: ALL { s32 x = (s32)a[i] - t[i]; o[i] = (u16)x; LOW(x); s->co[i] = x < 0; s->ne[i] = x != 0; } break;
    case 0x1d: ALL o[i] = (u16)(e == 8 ? c[i] >> 32 : e == 9 ? c[i] >> 16 : e == 10 ? c[i] : 0); break;
    case 0x20: case 0x21: case 0x22: case 0x23: ALL { int k = w & 3, x = S(a[i]), y = S(t[i]), q = k == 0 ? x < y || (x == y && s->ne[i] && s->co[i]) : k == 1 ? x == y && !s->ne[i] : k == 2 ? x != y || s->ne[i] : x > y || (x == y && !(s->ne[i] && s->co[i])); o[i] = q ? a[i] : t[i]; LOW(o[i]); s->lo[i] = (u16)q; s->hi[i] = s->co[i] = s->ne[i] = 0; } break;
    case 0x24: ALL { if (s->co[i]) { u32 x = (u32)a[i] + t[i]; int zero = !(x & 0xffff), carry = x > 0xffff; if (!s->ne[i]) s->lo[i] = (u16)(s->ext[i] ? zero || !carry : zero && !carry); o[i] = s->lo[i] ? (u16)-t[i] : a[i]; } else { if (!s->ne[i]) s->hi[i] = a[i] >= t[i]; o[i] = s->hi[i] ? t[i] : a[i]; } LOW(o[i]); s->co[i] = s->ne[i] = s->ext[i] = 0; } break;
    case 0x25: ALL { int x = S(a[i]), y = S(t[i]); if ((x ^ y) < 0) { int q = x + y; s->hi[i] = y < 0; s->lo[i] = q <= 0; s->ext[i] = q == -1; s->co[i] = 1; s->ne[i] = q != 0 && q != -1; o[i] = q <= 0 ? (u16)-t[i] : a[i]; } else { int q = x - y; s->lo[i] = y < 0; s->hi[i] = q >= 0; s->ext[i] = s->co[i] = 0; s->ne[i] = q != 0; o[i] = q >= 0 ? t[i] : a[i]; } LOW(o[i]); } break;
    case 0x26: ALL { int x = S(a[i]), y = S(t[i]); if ((x ^ y) < 0) { s->hi[i] = y < 0; s->lo[i] = x + y + 1 <= 0; o[i] = s->lo[i] ? (u16)~t[i] : a[i]; } else { s->lo[i] = y < 0; s->hi[i] = x >= y; o[i] = s->hi[i] ? t[i] : a[i]; } LOW(o[i]); s->co[i] = s->ne[i] = s->ext[i] = 0; } break;
    case 0x27: ALL { o[i] = s->lo[i] ? a[i] : t[i]; LOW(o[i]); s->co[i] = s->ne[i] = 0; } break;
    case 0x28: ALL o[i] = a[i] & t[i], LOW(o[i]); break; case 0x29: ALL o[i] = (u16)~(a[i] & t[i]), LOW(o[i]); break; case 0x2a: ALL o[i] = a[i] | t[i], LOW(o[i]); break; case 0x2b: ALL o[i] = (u16)~(a[i] | t[i]), LOW(o[i]); break; case 0x2c: ALL o[i] = a[i] ^ t[i], LOW(o[i]); break; case 0x2d: ALL o[i] = (u16)~(a[i] ^ t[i]), LOW(o[i]); break;
    case 0x37: case 0x3f: return 1;
    default: return 0; }
    for (int i = 0; i < 8; i++) d[i] = o[i], al[i] = (u16)c[i], am[i] = (u16)(c[i] >> 16), ah[i] = (u16)(c[i] >> 32); return 1; }
/* the ones that the sound program lives on, eight numbers at once. The rest and everything unusual: snd_rare */
static __m128i snd_less(__m128i a, __m128i b) { return _mm_xor_si128(_mm_cmpeq_epi16(_mm_subs_epu16(b, a), _mm_setzero_si128()), _mm_set1_epi16(-1)); }      /* without signs */
static void snd_add(Snd *s, __m128i h, __m128i m, __m128i l) { __m128i a = _mm_add_epi16(s->l, l), c = snd_less(a, l), b = _mm_add_epi16(s->m, m), c2 = snd_less(b, m), b2 = _mm_sub_epi16(b, c), c3 = _mm_and_si128(c, _mm_cmpeq_epi16(b2, _mm_setzero_si128())); s->l = a; s->m = b2; s->h = _mm_sub_epi16(_mm_sub_epi16(_mm_add_epi16(s->h, h), c2), c3); }
static __m128i snd_upper(const Snd *s) { return _mm_packs_epi32(_mm_unpacklo_epi16(s->m, s->h), _mm_unpackhi_epi16(s->m, s->h)); }
static __m128i snd_lower(const Snd *s) { __m128i in = _mm_cmpeq_epi16(s->h, _mm_srai_epi16(s->m, 15)), big = _mm_xor_si128(_mm_srai_epi16(s->h, 15), _mm_set1_epi16(-1)); return _mm_or_si128(_mm_and_si128(in, s->l), _mm_andnot_si128(in, big)); }
static int snd_vector(Snd *s, u32 w) {
    const __m128i zero = _mm_setzero_si128(), a = s->v[w >> 11 & 31]; __m128i t = s->v[w >> 16 & 31], *d = &s->v[w >> 6 & 31], lo, hi; const int e = w >> 21 & 15;
    switch (e) { case 0: case 1: break; case 2: t = _mm_shufflehi_epi16(_mm_shufflelo_epi16(t, 0xa0), 0xa0); break; case 3: t = _mm_shufflehi_epi16(_mm_shufflelo_epi16(t, 0xf5), 0xf5); break; case 4: t = _mm_shufflehi_epi16(_mm_shufflelo_epi16(t, 0), 0); break; case 5: t = _mm_shufflehi_epi16(_mm_shufflelo_epi16(t, 0x55), 0x55); break; case 6: t = _mm_shufflehi_epi16(_mm_shufflelo_epi16(t, 0xaa), 0xaa); break; case 7: t = _mm_shufflehi_epi16(_mm_shufflelo_epi16(t, 0xff), 0xff); break; default: t = _mm_set1_epi16(((s16 *)&t)[e & 7]); }
    switch (w & 63) {
    case 0x00: lo = _mm_mullo_epi16(a, t); hi = _mm_mulhi_epi16(a, t); s->h = _mm_srai_epi16(hi, 15); s->m = _mm_or_si128(_mm_slli_epi16(hi, 1), _mm_srli_epi16(lo, 15)); s->l = _mm_slli_epi16(lo, 1); snd_add(s, zero, zero, _mm_set1_epi16(-32768)); *d = snd_upper(s); return 1;
    case 0x08: lo = _mm_mullo_epi16(a, t); hi = _mm_mulhi_epi16(a, t); snd_add(s, _mm_srai_epi16(hi, 15), _mm_or_si128(_mm_slli_epi16(hi, 1), _mm_srli_epi16(lo, 15)), _mm_slli_epi16(lo, 1)); *d = snd_upper(s); return 1;
    case 0x04: s->l = _mm_mulhi_epu16(a, t); s->m = s->h = zero; *d = s->l; return 1;
    case 0x05: s->l = _mm_mullo_epi16(a, t); s->m = _mm_sub_epi16(_mm_mulhi_epu16(a, t), _mm_and_si128(_mm_srai_epi16(a, 15), t)); s->h = _mm_srai_epi16(s->m, 15); *d = s->m; return 1;
    case 0x06: s->l = _mm_mullo_epi16(a, t); s->m = _mm_sub_epi16(_mm_mulhi_epu16(a, t), _mm_and_si128(_mm_srai_epi16(t, 15), a)); s->h = _mm_srai_epi16(s->m, 15); *d = s->l; return 1;
    case 0x07: s->l = zero; s->m = _mm_mullo_epi16(a, t); s->h = _mm_mulhi_epi16(a, t); *d = snd_upper(s); return 1;
    case 0x0c: snd_add(s, zero, zero, _mm_mulhi_epu16(a, t)); *d = snd_lower(s); return 1;
    case 0x0d: hi = _mm_sub_epi16(_mm_mulhi_epu16(a, t), _mm_and_si128(_mm_srai_epi16(a, 15), t)); snd_add(s, _mm_srai_epi16(hi, 15), hi, _mm_mullo_epi16(a, t)); *d = snd_upper(s); return 1;
    case 0x0e: hi = _mm_sub_epi16(_mm_mulhi_epu16(a, t), _mm_and_si128(_mm_srai_epi16(t, 15), a)); snd_add(s, _mm_srai_epi16(hi, 15), hi, _mm_mullo_epi16(a, t)); *d = snd_lower(s); return 1;
    case 0x0f: snd_add(s, _mm_mulhi_epi16(a, t), _mm_mullo_epi16(a, t), zero); *d = snd_upper(s); return 1;
    case 0x10: { __m128i c = _mm_loadu_si128((__m128i *)s->co), q = _mm_adds_epi16(a, t), sum = _mm_add_epi16(a, t); c = _mm_andnot_si128(_mm_and_si128(_mm_cmpeq_epi16(q, _mm_set1_epi16(-32768)), _mm_cmpgt_epi16(sum, _mm_set1_epi16(-1))), c); s->l = _mm_add_epi16(sum, _mm_loadu_si128((__m128i *)s->co)); *d = _mm_adds_epi16(q, c); _mm_storeu_si128((__m128i *)s->co, zero); _mm_storeu_si128((__m128i *)s->ne, zero); return 1; }
    case 0x14: s->l = _mm_add_epi16(a, t); _mm_storeu_si128((__m128i *)s->co, _mm_srli_epi16(snd_less(s->l, t), 15)); _mm_storeu_si128((__m128i *)s->ne, zero); *d = s->l; return 1;
    case 0x1d: *d = e == 8 ? s->h : e == 9 ? s->m : e == 10 ? s->l : zero; return 1;
    case 0x28: *d = s->l = _mm_and_si128(a, t); return 1; case 0x2a: *d = s->l = _mm_or_si128(a, t); return 1; case 0x2c: *d = s->l = _mm_xor_si128(a, t); return 1;
    default: return snd_rare(s, w); } }
/* a whole task of the second processor, from its start to where it says it is through -> how many instructions; 0: it met one that is not here (*at, *word) */
static u32 snd_run(N64 *n, u32 *at, u32 *word) {
    static Snd s; memset(&s, 0, sizeof s); u32 pc = n->sp_pc & 0xffc, next = (pc + 4) & 0xffc, count = 0;
    for (; count < 4000000; count++) {
        u32 w = n->imem[pc >> 2]; *at = pc; *word = w; pc = next; next = (pc + 4) & 0xffc; int a = w >> 21 & 31, b = w >> 16 & 31, d = w >> 11 & 31, sh = w >> 6 & 31; s32 *r = s.r, im = (s16)w; u32 ad = (u32)(r[a] + im), to = (pc + (u32)im * 4) & 0xffc;
        switch (w >> 26) {
        case 0: switch (w & 63) { case 0: r[d] = (s32)((u32)r[b] << sh); break; case 2: r[d] = (s32)((u32)r[b] >> sh); break; case 3: r[d] = r[b] >> sh; break; case 4: r[d] = (s32)((u32)r[b] << (r[a] & 31)); break; case 6: r[d] = (s32)((u32)r[b] >> (r[a] & 31)); break; case 7: r[d] = r[b] >> (r[a] & 31); break;
            case 8: next = (u32)r[a] & 0xffc; break; case 9: { u32 q = (u32)r[a] & 0xffc; r[d] = (s32)next; next = q; } break; case 13: n->sp_pc = pc; return count + 1; case 32: case 33: r[d] = (s32)((u32)r[a] + (u32)r[b]); break; case 34: case 35: r[d] = (s32)((u32)r[a] - (u32)r[b]); break;
            case 36: r[d] = r[a] & r[b]; break; case 37: r[d] = r[a] | r[b]; break; case 38: r[d] = r[a] ^ r[b]; break; case 39: r[d] = ~(r[a] | r[b]); break; case 42: r[d] = r[a] < r[b]; break; case 43: r[d] = (u32)r[a] < (u32)r[b]; break; default: return 0; } break;
        case 1: if (b == 16 || b == 17) { int q = r[a] < 0; r[31] = (s32)next; if (q == (b == 16)) next = to; } else if (b < 2) { if ((r[a] < 0) == (b == 0)) next = to; } else return 0; break;
        case 3: r[31] = (s32)next; /* and on */ case 2: next = w << 2 & 0xffc; break; case 4: if (r[a] == r[b]) next = to; break; case 5: if (r[a] != r[b]) next = to; break; case 6: if (r[a] <= 0) next = to; break; case 7: if (r[a] > 0) next = to; break;
        case 8: case 9: r[b] = (s32)ad; break; case 10: r[b] = r[a] < im; break; case 11: r[b] = (u32)r[a] < (u32)im; break; case 12: r[b] = r[a] & (w & 0xffff); break; case 13: r[b] = r[a] | (s32)(w & 0xffff); break; case 14: r[b] = r[a] ^ (s32)(w & 0xffff); break; case 15: r[b] = (s32)(w << 16); break;
        case 16: if (a == 0) r[b] = (s32)(d < 8 ? io_r(n, 0x04040000u + 4 * (u32)d) : io_r(n, 0x04100000u + 4 * (u32)(d - 8))); else if (a == 4) { u32 x = (u32)r[b]; if (d == 4) { /* its own signs; it cannot start itself */ sp_status(n, x & ~3u); } else if (d < 8) io_w(n, 0x04040000u + 4 * (u32)d, x); else return 0; } else return 0; break;
        case 18: { int e = w >> 7 & 15; if (a & 16) { if (!snd_vector(&s, w)) return 0; break; }
            if (a == 0) r[b] = (s16)(snd_vb((u16 *)&s.v[d], e) << 8 | snd_vb((u16 *)&s.v[d], e + 1)); else if (a == 4) { snd_vsb((u16 *)&s.v[d], e, (u32)r[b] >> 8); if (e < 15) snd_vsb((u16 *)&s.v[d], e + 1, (u32)r[b]); }
            else if (a == 2) r[b] = (s16)((d & 3) == 0 ? snd_flags(s.co, s.ne) : (d & 3) == 1 ? snd_flags(s.lo, s.hi) : snd_flags(s.ext, s.ext) & 255); else if (a == 6) { u16 *x = (d & 3) == 0 ? s.co : (d & 3) == 1 ? s.lo : s.ext, *y = (d & 3) == 0 ? s.ne : (d & 3) == 1 ? s.hi : 0; for (int i = 0; i < 8; i++) { x[i] = (u16)(r[b] >> i & 1); if (y) y[i] = (u16)(r[b] >> (8 + i) & 1); } } else return 0; } break;
        case 32: r[b] = (s8)snd_b(n, ad); break; case 36: r[b] = (s32)snd_b(n, ad); break; case 33: r[b] = (s16)(snd_b(n, ad) << 8 | snd_b(n, ad + 1)); break; case 37: r[b] = (s32)(snd_b(n, ad) << 8 | snd_b(n, ad + 1)); break;
        case 35: if (!(ad & 3)) r[b] = (s32)n->dmem[(ad & 0xfff) >> 2]; else r[b] = (s32)(snd_b(n, ad) << 24 | snd_b(n, ad + 1) << 16 | snd_b(n, ad + 2) << 8 | snd_b(n, ad + 3)); break;
        case 40: snd_sb(n, ad, (u32)r[b]); break; case 41: snd_sb(n, ad, (u32)r[b] >> 8); snd_sb(n, ad + 1, (u32)r[b]); break; case 43: if (!(ad & 3)) n->dmem[(ad & 0xfff) >> 2] = (u32)r[b]; else for (u32 i = 0; i < 4; i++) snd_sb(n, ad + i, (u32)r[b] >> (24 - 8 * i)); break;
        case 50: case 58: if (!snd_move(n, &s, w)) return 0; break;
        default: return 0; }
        r[0] = 0; }
    return 0; }
#undef ALL
#undef S
#undef LOW
