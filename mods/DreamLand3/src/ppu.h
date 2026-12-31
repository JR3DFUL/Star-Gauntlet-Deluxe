/* ppu.h - one line of the picture: up to four backgrounds, the sprites, windows, colour sums, and the two pictures side by side by half points (2133 bit 3), with which this game mixes colours */
typedef struct Dot { u8 col, z; } Dot;      /* z: higher lies in front, 0 = nothing there */
static u8 win_in(SNES *n, int x, int sel, int logic) {      /* sel: invert 1, on 1, invert 2, on 2 */
  int a = sel & 2, b = sel & 8; if (!a && !b) return 0; int i = (x >= n->r[0x26] && x <= n->r[0x27]) ^ (sel & 1), j = (x >= n->r[0x28] && x <= n->r[0x29]) ^ (sel >> 2 & 1);
  if (a && b) switch (logic & 3) { case 0: return (u8)(i | j); case 1: return (u8)(i & j); case 2: return (u8)(i ^ j); default: return (u8)!(i ^ j); } return (u8)(a ? i : j); }
static void bg_line(SNES *n, int b, int bpp, int base, int zl, int zh, Dot *out, int y, int mode) {
  int big = n->r[5] >> (4 + b) & 1, mos = n->r[6] >> b & 1 ? (n->r[6] >> 4) + 1 : 1; u32 map = (u32)(n->r[7 + b] & 0xfc) << 8, chr = (u32)(n->r[0x0b + (b >> 1)] >> ((b & 1) * 4) & 15) << 12; int sz = n->r[7 + b] & 3, sh = big ? 4 : 3, hs = n->bgh[b], vs = n->bgv[b]; if (mos > 1) y -= (y - 1) % mos;
  int step = bpp * 4; for (int x = 0; x < 256; ) {
    int h = hs, v = vs; if ((mode == 2 || mode == 6) && x + (hs & 7) >= 8) { int c = ((x + (hs & 7)) >> 3) - 1; u32 m3 = (u32)(n->r[9] & 0xfc) << 8, hx = (u32)((n->bgh[2] >> 3) + c) & 31; u16 oh = n->vram[(m3 + (u32)((n->bgv[2] >> 3) & 31) * 32 + hx) & 0x7fff], ov = n->vram[(m3 + (u32)(((n->bgv[2] + 8) >> 3) & 31) * 32 + hx) & 0x7fff]; int bit = 0x2000 << b; if (oh & bit) h = (oh & 0x3f8) | (hs & 7); if (ov & bit) v = ov & 0x3ff; }
    int px = x + h, py = y + v, tx = px >> sh, ty = py >> sh; u32 at = map + (u32)(ty & 31) * 32 + (u32)(tx & 31); if ((sz & 1) && (tx & 32)) at += 0x400; if ((sz & 2) && (ty & 32)) at += sz == 3 ? 0x800 : 0x400;
    u16 e = n->vram[at & 0x7fff]; int fx = e >> 14 & 1, fy = e >> 15, t = e & 0x3ff, row = py & 7; if (big) { if (((px >> 3) & 1) ^ fx) t += 1; if (((py >> 3) & 1) ^ fy) t += 16; } if (fy) row = 7 - row; u32 ca = chr + (u32)(t & 0x3ff) * (u32)step + (u32)row;
    u64 pl = 0; for (int k = 0; k < bpp / 2; k++) pl |= (u64)n->vram[(ca + (u32)k * 8) & 0x7fff] << (k * 16);
    int pal = bpp == 8 ? 0 : base + ((e >> 10 & 7) << bpp), z = e & 0x2000 ? zh : zl;
    for (int i = px & 7; i < 8 && x < 256; i++, x++) { int s = fx ? i : 7 - i, c = 0; for (int k = 0; k < bpp; k++) c |= (int)(pl >> (k * 8 + s) & 1) << k; out[x].col = (u8)(pal + c); out[x].z = c ? (u8)z : 0; } }
  if (mos > 1) for (int x = 0; x < 256; x++) out[x] = out[x - x % mos]; }
static void m7_line(SNES *n, Dot *out, Dot *out2, int y, int z, int z2l, int z2h) {
  int sel = n->r[0x1a], mos = n->r[6] & 1 ? (n->r[6] >> 4) + 1 : 1; if (mos > 1) y -= (y - 1) % mos; if (sel & 2) y = 255 - y; s32 a = (s16)n->m7[0], b = (s16)n->m7[1], c = (s16)n->m7[2], d = (s16)n->m7[3], cx = (s16)(n->m7[4] << 3) >> 3, cy = (s16)(n->m7[5] << 3) >> 3;
  s32 h = n->m7h - cx, v = n->m7v - cy; h = h & 0x2000 ? h | ~1023 : h & 1023; v = v & 0x2000 ? v | ~1023 : v & 1023; s32 ox = ((a * h) & ~63) + ((b * v) & ~63) + ((b * y) & ~63) + cx * 256, oy = ((c * h) & ~63) + ((d * v) & ~63) + ((d * y) & ~63) + cy * 256;
  for (int x = 0; x < 256; x++) { int sx = sel & 1 ? 255 - x : x; s32 px = (ox + a * sx) >> 8, py = (oy + c * sx) >> 8; u8 t = 0, col; if ((px | py) & ~1023) { if (sel & 0x80) { if (!(sel & 0x40)) { out[x].z = 0; if (out2) out2[x].z = 0; continue; } } else t = 1; } else t = 1;
    u8 tile = t ? (u8)n->vram[(py >> 3 & 127) * 128 + (px >> 3 & 127)] : 0; col = (u8)(n->vram[tile * 64 + (py & 7) * 8 + (px & 7)] >> 8); out[x].col = col; out[x].z = col ? (u8)z : 0; if (out2) { out2[x].col = col & 127; out2[x].z = (col & 127) ? (u8)(col & 128 ? z2h : z2l) : 0; } }
  if (mos > 1) for (int x = 0; x < 256; x++) { out[x] = out[x - x % mos]; if (out2) out2[x] = out2[x - x % mos]; } }
static void obj_line(SNES *n, const u8 *zs, Dot *out, int y) {
  static const u8 wh[8][4] = {{8,8,16,16},{8,8,32,32},{8,8,64,64},{16,16,32,32},{16,16,64,64},{32,32,64,64},{16,32,32,64},{16,32,32,32}}; const u8 *s = wh[n->r[1] >> 5]; u32 base = (u32)(n->r[1] & 7) << 13, gap = (u32)((n->r[1] >> 3 & 3) + 1) << 12;
  int first = n->r[3] & 0x80 ? (n->oamadd >> 2) & 127 : 0; u8 pick[32]; int k = 0; for (int x = 0; x < 256; x++) out[x].z = 0;
  for (int i = 0; i < 128 && k < 32; i++) { int o = (first + i) & 127, hi = n->oam[0x200 + (o >> 2)] >> ((o & 3) * 2) & 3, w = s[hi & 2], h = s[(hi & 2) + 1], x = n->oam[o * 4] - (hi & 1 ? 256 : 0), dy = (y - 1 - n->oam[o * 4 + 1]) & 255; if (dy < h && (x > -w || x == -256)) pick[k++] = (u8)o; }
  int tiles = 34; for (int i = k - 1; i >= 0; i--) {      /* the last ones first: the first ones lie over them */
    const u8 *e = n->oam + pick[i] * 4; int o = pick[i], hi = n->oam[0x200 + (o >> 2)] >> ((o & 3) * 2) & 3, w = s[hi & 2], h = s[(hi & 2) + 1], x = e[0] - (hi & 1 ? 256 : 0), dy = (y - 1 - e[1]) & 255, at = e[3]; if (at & 0x80) dy = w == h ? h - 1 - dy : dy < w ? w - 1 - dy : w + (w - 1 - (dy - w));
    for (int c = 0; c < w / 8; c++) { int sx = x + c * 8; if (sx <= -8 || sx >= 256) continue; if (tiles-- <= 0) return; int tc = at & 0x40 ? w / 8 - 1 - c : c; u32 t = (u32)(((e[2] + tc) & 15) | (((e[2] >> 4) + (dy >> 3)) & 15) << 4), ca = base + (at & 1 ? gap : 0) + t * 16 + (u32)(dy & 7); u32 pl = n->vram[ca & 0x7fff] | (u32)n->vram[(ca + 8) & 0x7fff] << 16;
      for (int p = 0; p < 8; p++) { int xx = sx + p; if (xx < 0 || xx > 255) continue; int b = at & 0x40 ? p : 7 - p, v = (int)(pl >> b & 1) | (int)(pl >> (b + 8) & 1) << 1 | (int)(pl >> (b + 16) & 1) << 2 | (int)(pl >> (b + 24) & 1) << 3; if (v) { out[xx].col = (u8)(128 + ((at >> 1 & 7) << 4) + v); out[xx].z = zs[at >> 4 & 3]; } } } } }
static u16 mix(u16 a, u16 b, int sub, int half) { u16 r = 0; for (int s = 0; s < 15; s += 5) { int v = sub ? (a >> s & 31) - (b >> s & 31) : (a >> s & 31) + (b >> s & 31); if (v < 0) v = 0; if (half) v >>= 1; if (v > 31) v = 31; r = (u16)(r | v << s); } return r; }
static void draw_line(SNES *n) {
  int y = n->line; if (y > 239) return; u16 *o = n->fb[y - 1]; int bright = n->r[0] & 15, mode = n->r[5] & 7; if (n->r[0] & 0x80) { memset(o, 0, 1024); return; } n->modes_seen |= 1u << mode;
  static const u8 depth[8][4] = {{2,2,2,2},{4,4,2,0},{4,4,0,0},{8,4,0,0},{8,2,0,0},{4,2,0,0},{4,0,0,0},{0,0,0,0}};
  static const u8 zb[8][4][2] = {{{8,11},{7,10},{2,5},{1,4}},{{8,11},{7,10},{1,5},{0,0}},{{3,7},{1,5},{0,0},{0,0}},{{3,7},{1,5},{0,0},{0,0}},{{3,7},{1,5},{0,0},{0,0}},{{3,7},{1,5},{0,0},{0,0}},{{3,7},{0,0},{0,0},{0,0}},{{3,3},{1,5},{0,0},{0,0}}};
  static const u8 zo[2][4] = {{3,6,9,12},{2,4,6,8}}; Dot l[5][256]; int on = (n->r[0x2c] | n->r[0x2d]) & 31, used = 0;
  if (mode == 7) { if (on & 3) { m7_line(n, l[0], n->r[0x33] & 0x40 ? l[1] : 0, y, 3, 1, 5); used |= n->r[0x33] & 0x40 ? 3 : 1; } } else for (int b = 0; b < 4; b++) if (depth[mode][b] && (on >> b & 1)) { bg_line(n, b, depth[mode][b], mode == 0 ? b * 32 : 0, zb[mode][b][0], mode == 1 && b == 2 && (n->r[5] & 8) ? 13 : zb[mode][b][1], l[b], y, mode); used |= 1 << b; }
  if (on & 16) { obj_line(n, zo[mode > 1], l[4], y); used |= 16; }
  u8 wsel[6] = {n->r[0x23] & 15, n->r[0x23] >> 4, n->r[0x24] & 15, n->r[0x24] >> 4, n->r[0x25] & 15, n->r[0x25] >> 4}, wlog[6] = {n->r[0x2a] & 3, n->r[0x2a] >> 2 & 3, n->r[0x2a] >> 4 & 3, n->r[0x2a] >> 6, n->r[0x2b] & 3, n->r[0x2b] >> 2 & 3};
  int wm = n->r[0x2c] & n->r[0x2e], ws = n->r[0x2d] & n->r[0x2f], cw = n->r[0x30], cs = n->r[0x31], two = (n->r[0x33] & 8) || mode == 5 || mode == 6; if (two) n->hires_seen = 1;
  for (int x = 0; x < 256; x++) {
    int mz = 0, ml = 5, mc = 0, sz = 0, sl = 5, sc = 0; for (int b = 0; b < 5; b++) if (used >> b & 1) { Dot d = l[b][x]; if (!d.z) continue; int hid = ((wm | ws) >> b & 1) && win_in(n, x, wsel[b], wlog[b]);
      if (d.z > mz && (n->r[0x2c] >> b & 1) && !(hid && (wm >> b & 1))) mz = d.z, ml = b, mc = d.col; if (d.z > sz && (n->r[0x2d] >> b & 1) && !(hid && (ws >> b & 1))) sz = d.z, sl = b, sc = d.col; }
    int in = win_in(n, x, wsel[5], wlog[5]), black = cw >> 6 == 3 || (cw >> 6 == 1 && !in) || (cw >> 6 == 2 && in), no = (cw >> 4 & 3) == 3 || ((cw >> 4 & 3) == 1 && !in) || ((cw >> 4 & 3) == 2 && in);
    u16 m = black ? 0 : n->cg[mc] & 0x7fff, s = n->cg[sc] & 0x7fff, raw = m; if (!no && (cs >> ml & 1) && !(ml == 4 && mc < 192)) { int sub = cw & 2; u16 w = sub && sl != 5 ? s : n->fixed; m = mix(m, w, cs & 128, (cs & 64) && !black && !(sub && sl == 5)); }
    u16 left = m; if (two) { left = s; if (!no && (cs >> sl & 1) && !(sl == 4 && sc < 192)) left = mix(s, cw & 2 ? raw : n->fixed, cs & 128, cs & 64); }
    if (!bright) m = left = 0; else if (bright < 15) { m = (u16)((m & 31) * (bright + 1) / 16 | ((m >> 5 & 31) * (bright + 1) / 16) << 5 | ((m >> 10 & 31) * (bright + 1) / 16) << 10); left = two ? (u16)((left & 31) * (bright + 1) / 16 | ((left >> 5 & 31) * (bright + 1) / 16) << 5 | ((left >> 10 & 31) * (bright + 1) / 16) << 10) : m; }
    o[2 * x] = left; o[2 * x + 1] = m; } }
