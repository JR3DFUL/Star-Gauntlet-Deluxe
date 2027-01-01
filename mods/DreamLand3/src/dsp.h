/* dsp.h - the sound unit: eight voices (packed samples, envelopes, noise, one voice bending the next), echo with its eight point filter. One whole sample at a time, 32000 a second; written from the public descriptions of the hardware */
/* the table for the points between two samples: a sine over x under a window, each four that belong together scaled to 2048. Formula and constants are those of ares (ares/sfc/dsp/gaussian.cpp), ISC licence, (c) 2004-2025 ares team, Near et al; see gauss_LICENSE.txt. Worked out once, before a machine starts */
static s16 dsp_gauss[512];
static double dsp_sin(double x) { double t = x, s = x; for (int i = 1; i < 16; i++) t *= -x * x / ((2 * i) * (2 * i + 1)), s += t; return s; }      /* x from 0 to 3.2 */
static void dsp_table(void) { static double t[512]; const double pi = 3.14159265358979323846; if (dsp_gauss[511]) return;
  for (int n = 0; n < 512; n++) { double k = n + 0.5, h = dsp_sin(pi * k / 1023), c = 1 - 2 * h * h /* cos of twice that */, a = (c - 1) * 0.50, b = (2 * c * c - 2) * 0.08; t[511 - n] = dsp_sin(pi * k * 1.280 / 1024) * (a + b + 1) / k; }
  for (int p = 0; p < 128; p++) { int q[4] = {p, p + 256, 511 - p, 255 - p}; double z = 2048 / (t[q[0]] + t[q[1]] + t[q[2]] + t[q[3]]); for (int i = 0; i < 4; i++) dsp_gauss[q[i]] = (s16)(t[q[i]] * z + 0.5); } }
static const u16 dsp_rate[32] = {0,2048,1536,1280,1024,768,640,512,384,320,256,192,160,128,96,80,64,48,40,32,24,20,16,12,10,8,6,5,4,3,2,1};
static inline int dsp_due(const Dsp *d, int r) { static const u16 off[3] = {536, 0, 1040}; return r && (r > 29 ? (d->count % dsp_rate[r]) == 0 : (d->count + off[r % 3]) % dsp_rate[r] == 0); }
static inline s32 cl16(s32 v) { return v > 32767 ? 32767 : v < -32768 ? -32768 : v; }
enum { V_REL, V_ATT, V_DEC, V_SUS };
static void dsp_unpack(Spc *p, DspVoice *v) {      /* the next four samples of a block of nine bytes: head, eight bytes with two samples each */
  int shift = v->head >> 4, filt = v->head >> 2 & 3; u32 w = (u32)p->ram[(u16)(v->addr + v->at)] << 8 | p->ram[(u16)(v->addr + v->at + 1)];
  for (int i = 0; i < 4; i++) { s32 s = (s32)(w >> (12 - i * 4) & 15); if (s > 7) s -= 16; s = shift <= 12 ? s * (1 << shift) >> 1 : s < 0 ? -2048 : 0; s32 a = v->buf[(v->pos + 11) % 12] >> 1, b = v->buf[(v->pos + 10) % 12] >> 1;
    if (filt == 1) s += a + (-a >> 4); else if (filt == 2) s += a * 2 + (-a * 3 >> 5) - b + (b >> 4); else if (filt == 3) s += a * 2 + (-a * 13 >> 6) - b + (b * 3 >> 4);
    v->buf[v->pos] = (s16)(cl16(s) * 2); v->pos = (u8)((v->pos + 1) % 12); } }
static void dsp_env(const Dsp *d, const u8 *r, DspVoice *v) {
  s32 e = v->env; if (v->mode == V_REL) { e -= 8; v->env = (s16)(e < 0 ? 0 : e); return; }
  int rate, low = r[6]; if (r[5] & 0x80) { if (v->mode == V_ATT) { rate = (r[5] & 15) * 2 + 1; e += rate < 31 ? 0x20 : 0x400; } else { e--; e -= e >> 8; rate = v->mode == V_DEC ? (r[5] >> 3 & 14) + 16 : low & 31; } }
  else { low = r[7]; int m = low >> 5; rate = low & 31; if (m < 4) { e = low << 4; rate = 31; } else if (m == 4) e -= 0x20; else if (m == 5) { e--; e -= e >> 8; } else e += m == 7 && (u16)v->hid >= 0x600 ? 8 : 0x20; }
  if (v->mode == V_DEC && (e >> 8) == (low >> 5)) v->mode = V_SUS; v->hid = (s16)e; if (e < 0 || e > 0x7ff) { e = e < 0 ? 0 : 0x7ff; if (v->mode == V_ATT) v->mode = V_DEC; } if (dsp_due(d, rate)) v->env = (s16)e; }
static void dsp_sample(Spc *p) {
  Dsp *d = &p->d; u8 *g = p->dsp; s32 mix[2] = {0, 0}, ech[2] = {0, 0}, last = 0; int flg = g[0x6c]; if (--d->count < 0) d->count = 0x77ff; d->odd ^= 1; u8 kon = 0, koff = 0; if (d->odd) { kon = d->kon; d->kon = 0; koff = g[0x5c]; }
  if (dsp_due(d, flg & 31)) d->noise = (u16)((((d->noise << 13) ^ (d->noise << 14)) & 0x4000) | d->noise >> 1);
  for (int k = 0; k < 8; k++) { u8 *r = g + k * 16; DspVoice *v = &d->v[k]; int bit = 1 << k; s32 pitch = r[2] | (r[3] & 63) << 8, out = 0; if (k && (g[0x2d] & bit)) { pitch += ((last >> 5) * pitch) >> 10; if (pitch < 0) pitch = 0; } u16 dir = (u16)((g[0x5d] << 8) + r[4] * 4);
    if (v->wait) { v->env = 0; v->hid = 0; if (v->wait == 5) { v->addr = (u16)(p->ram[dir] | p->ram[(u16)(dir + 1)] << 8); v->at = 1; v->pos = 0; v->frac = 0; v->ended = 0; v->head = p->ram[v->addr]; } else if (v->wait > 1) { dsp_unpack(p, v); v->at = (u8)(v->at + 2); } v->wait--; }      /* a new note: five samples of silence, twelve samples unpacked ahead */
    else { if (g[0x3d] & bit) out = (s16)(d->noise * 2); else { int f = v->frac >> 4 & 255, i = v->pos + (v->frac >> 12); const s16 *t = dsp_gauss; out = (t[255 - f] * v->buf[i % 12] >> 11) + (t[511 - f] * v->buf[(i + 1) % 12] >> 11) + (t[256 + f] * v->buf[(i + 2) % 12] >> 11); out = (s16)out; out = cl16(out + (t[f] * v->buf[(i + 3) % 12] >> 11)) & ~1; }
      out = (out * v->env >> 11) & ~1; if ((flg & 0x80) || v->ended) { v->mode = V_REL; v->env = 0; }
      s32 f = v->frac + pitch; if (f > 0x7fff) f = 0x7fff; if (f >= 0x4000) { f -= 0x4000; if (v->at >= 9) { if (v->head & 1) { v->addr = (u16)(p->ram[(u16)(dir + 2)] | p->ram[(u16)(dir + 3)] << 8); g[0x7c] |= (u8)bit; if (!(v->head & 2)) v->ended = 1; } else v->addr = (u16)(v->addr + 9); v->at = 1; v->head = p->ram[v->addr]; } dsp_unpack(p, v); v->at = (u8)(v->at + 2); } v->frac = f; }
    r[8] = (u8)(v->env >> 4); r[9] = (u8)(out >> 8); last = out; if (koff & bit) v->mode = V_REL; if (!v->wait) dsp_env(d, r, v); if (kon & bit) { v->wait = 5; v->mode = V_ATT; g[0x7c] &= (u8)~bit; }
    for (int c = 0; c < 2; c++) { s32 a = out * (s8)r[c] >> 7; mix[c] = cl16(mix[c] + a); if (g[0x4d] & bit) ech[c] = cl16(ech[c] + a); } }
  u16 at = (u16)((g[0x6d] << 8) + d->eat); d->hat = (u8)((d->hat + 1) & 7); s32 o[2];
  for (int c = 0; c < 2; c++) { u16 a = (u16)(at + c * 2); d->hist[c][d->hat] = (s16)((s16)(p->ram[a] | p->ram[(u16)(a + 1)] << 8) >> 1); s32 s = 0; for (int i = 0; i < 8; i++) { s32 q = d->hist[c][(d->hat + 1 + i) & 7] * (s8)g[i * 16 + 15] >> 6; if (i == 7) s = (s16)s; s += q; } s = cl16(s) & ~1;
    o[c] = cl16((mix[c] * (s8)g[c * 16 + 0x0c] >> 7) + (s * (s8)g[c * 16 + 0x2c] >> 7)); if (!(flg & 0x20)) { s32 b = cl16(ech[c] + (s * (s8)g[0x0d] >> 7)) & ~1; p->ram[a] = (u8)b; p->ram[(u16)(a + 1)] = (u8)(b >> 8); } }
  if (!d->eat) d->elen = (u16)((g[0x7d] & 15) << 11); d->eat = (u16)(d->eat + 4); if (d->eat >= d->elen) d->eat = 0; if (flg & 0x40) o[0] = o[1] = 0;
  for (int c = 0; c < 2; c++) { d->out[d->w & (SN_ABUF - 1)][c] = (s16)o[c]; if (o[c] == 32767 || o[c] == -32768) d->clipped++; } d->w++; }
