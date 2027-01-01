/* dl3_ground.h - the original Kirby of 1997 on ground that comes from outside (see dl3.h, "WORLD"). Included by dl3.c.
   How: every question of the original about the ground reads one map of blocks (7F:4000, a word each) through one table (4707: number in the map -> kind of block), and the shapes of the kinds lie in tables of its program. So nothing of its
   program is touched: the table is made to say "number = kind", the map gets the kinds that fit the blocks around him in each step, and the room gets the size that is needed. Everything else - steps, slopes, landing, dropping
   through, water, the camera - the original does with it. The room itself is a quiet one of its own, without its objects, doors and picture. */
enum { WD_W = 200, WD_H = 80 };      /* the original has room for 0x4000 blocks: of a larger room it gets this much, around him, and it goes along with him */
#define D3_AT_REST(s) ((s) <= 3 || (s) == 0x0f)      /* he stands, walks, runs, or rides on a friend */
#define WD_MARGIN 16      /* open blocks around the outside's room */
static const Dl3Boss world_room = {"", 0, 0, 6, 0, 0, 0, 0, 0};      /* the quiet room */
static void mput(SNES *n, int i, int kind) { n->wram[0x14000 + i * 2] = (u8)kind; n->wram[0x14001 + i * 2] = (u8)(kind >> 8); }
/* Deluxe also has slopes that rise by thirds of a block, which the original has not. They become kinds of their own in a copy of the bank with the shapes, where the numbers and the room are unused: the points that are filled, and the five
   tables that say how far to push him out or down, made by the rule that the original's own twelve slopes follow without exception. How he stands and slides on them is that of its flattest slope */
static const u8 third_kind[24] = {0x60, 0x62, 0x64, 0x66, 0x68, 0x6a, 0x6c, 0x6e, 0x70, 0x72, 0x74, 0x76, 0x78, 0x7a, 0x7c, 0x7e, 0xa0, 0xa2, 0xa4, 0xa6, 0xa8, 0xaa, 0xac, 0xae};      /* six floors, solid, shelf, shelf to drop through; six ceilings; + 100h under water */
static void third_shapes(Dl3 *d) { u8 *b = d->cb; const u32 tab[] = {0x7d42, 0x8d42, 0x8f42, 0x9142, 0x9342, 0x9542 /* how far below this point the ground is */}; memcpy(b, d->n.rom + 0xb0000, 0x10000); u32 at = 0x4800; static const u8 near_[6] = {8, 8, 10, 12, 14, 14};
#define PW(a, v) (b[a] = (u8)(v), b[(a) + 1] = (u8)((v) >> 8))
  for (int s = 0; s < 12; s++) { u8 f[16][16]; int i = s % 6, ceil_ = s > 5; u32 place[6]; for (int x = 0; x < 16; x++) { int c = i < 3 ? x : 15 - x, h = (16 * (i < 3 ? i : 5 - i) + c) / 3 + 1; for (int y = 0; y < 16; y++) f[y][x] = (u8)(ceil_ ? y < h : y >= 16 - h); }
    for (int t = 0; t < (ceil_ ? 5 : 6); t++) { place[t] = at; at += 256; if (at + 256 > 0x7a00 && at < 0xc900) at = 0xc900; }
    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) { int t = 16, u = -1, l = 16, r = -1; for (int k = 0; k < 16; k++) { if (f[k][x]) { if (t > k) t = k; u = k; } if (f[y][k]) { if (l > k) l = k; r = k; } } u32 o = (u32)(y * 16 + x); b[place[0] + o] = f[y][x]; b[place[1] + o] = (u8)(u + 1 > y ? u + 1 - y : 0); b[place[2] + o] = (u8)(y >= t ? t - y - 1 : 0); b[place[3] + o] = (u8)(r + 1 > x ? r + 1 - x : 0); b[place[4] + o] = (u8)(x >= l ? l - x - 1 : 0); if (!ceil_) b[place[5] + o] = (u8)(t - 1 - y); }
    if (ceil_) place[5] = b[0x9542] | (u32)b[0x9543] << 8;
    for (int v = 0; v < (ceil_ ? 1 : 3); v++) for (u32 wet = 0; wet < 0x200; wet += 0x100) { u32 k = third_kind[ceil_ ? 18 + i : v * 6 + i] + wet; int n = near_[i] + (ceil_ ? 12 : 0); PW(0x7f42 + k, n); PW(0x8142 + k, ceil_ ? 0 : n); PW(0x8342 + k, 0); PW(0x8542 + k, 0); PW(0x8742 + k, v); PW(0x8942 + k, v == 2); PW(0x8b42 + k, 1);
      for (int t = 0; t < 6; t++) { u32 q = place[t]; if (v && t && t != 2 && t != 5) q = b[tab[t]] | (u32)b[tab[t] + 1] << 8; PW(tab[t] + k, q); } } }
#undef PW
}
static void third_map(Dl3 *d) { for (u32 i = 0; i < 32; i++) d->n.s.rp[(0xcb0000 >> 11) + i] = d->cb + i * 0x800; }
static int third(int l, int r) { static const s8 e[4] = {0, 5, 11, 16}; for (int i = 0; i < 3; i++) { if (l == e[i] && r == e[i + 1]) return i; if (r == e[i] && l == e[i + 1]) return 5 - i; } return -1; }
/* the kind of the original's that is a block like this: heights in points from the block's lower edge */
static int kind_like(const Dl3Ground *g) {
  int w = g->water ? 0x100 : 0; if (!g->solid && !g->oneway) return w; int l = g->top_l, r = g->top_r, bl = g->bot_l, br = g->bot_r, k = 0, t = third(l, r); if (t >= 0) return w + third_kind[t + 6 * g->oneway]; if (l == 16 && r == 16 && !g->oneway && (t = third(16 - bl, 16 - br)) >= 0) return w + third_kind[18 + t];
  if (l == 16 && r == 16) { if (bl == br || g->oneway) k = 2; else { int a = 16 - bl, b = 16 - br; k = a < b ? (a >= 8 ? 0x16 : b > 8 ? 0x10 : 0x14) : (b >= 8 ? 0x18 : a > 8 ? 0x12 : 0x1a); } }
  else if (l == r) k = l >= 8 ? 2 : 0; else k = l < r ? (l >= 8 ? 0x0a : r > 8 ? 4 : 8) : (r >= 8 ? 0x0c : l > 8 ? 6 : 0x0e);
  if (!k) return w; if (g->oneway) return k < 0x10 ? w + k + (g->oneway == 2 ? 0x30 : 0x20) : w; return k == 2 ? 2 : w + k; }
static void world_size(Dl3 *d) { SNES *n = &d->n; int w = d->ww, h = d->wh; put(n, 0x3659, w); put(n, 0x365b, w * 2); put(n, 0x365d, w * 16); put(n, 0x365f, h); put(n, 0x3661, h * 2); put(n, 0x3663, h * 16);
  for (int i = 0; i <= h; i++) put(n, 0x4b09 + (u32)i * 2, i * w * 2); put(n, 0x4b07, w * h * 2); for (int i = 0; i < 0x200; i++) put(n, 0x4707 + (u32)i * 2, i * 2 < 0x200 ? i * 2 : 0);
  put(n, 0x37a9, 16); put(n, 0x37ab, w * 16 - 0x110); put(n, 0x37ad, 24); put(n, 0x37af, h * 16 - 0xb8); put(n, 0x37b5, 28); put(n, 0x37b7, w * 16 - 28); put(n, 0x37b9, 32); put(n, 0x37bb, h * 16 - 8); put(n, 0x3657, 0); }      /* how far the camera and he himself go: C2:06EF with 16 and 24 */
/* the blocks near him, before each step */
static void world_map(Dl3 *d) { SNES *n = &d->n; if (!d->solid) return; int cx = (s16)W(n, O_X) >> 4, cy = (s16)W(n, O_Y) >> 4; for (int y = cy - 14; y <= cy + 14; y++) if (y >= 0 && y < d->wh) for (int x = cx - 20; x <= cx + 20; x++) if (x >= 0 && x < d->ww) { Dl3Ground g; memset(&g, 0, sizeof g); d->solid(d->suser, x + d->orgx, y + d->orgy, &g); mput(n, y * d->ww + x, kind_like(&g)); } }
/* Putting him somewhere and moving him wait for the beginning of the original's loop over its objects (00:EADE): in the middle of it a place is still in its hands and would be written back over ours */
int dl3_world_put(Dl3 *d, int x0, int y0, int w, int h, s32 x, s32 feet) { if (!d->world || !d->ok) return 0; w += 2 * WD_MARGIN; h += 2 * WD_MARGIN; d->put_due = 1; d->px0 = x0 - WD_MARGIN; d->py0 = y0 - WD_MARGIN; d->window = 0; if (w * h > 0x4000) { d->window = 1; if (w > WD_W) d->px0 = (int)(x >> 4) - WD_W / 2, w = WD_W; if (h > WD_H) d->py0 = (int)(feet >> 4) - WD_H / 2, h = WD_H; } d->pw = w; d->ph = h; d->ptx = x; d->pty = feet; d->shx = d->shy = 0; return 1; }
void dl3_world_shift(Dl3 *d, s32 x, s32 y) { if (d->put_due) d->ptx += x, d->pty += y; else d->shx += x, d->shy += y; }
static void put_now(Dl3 *d) { SNES *n = &d->n; int w = d->ww = d->pw, h = d->wh = d->ph; d->put_due = 0; d->orgx = d->px0; d->orgy = d->py0; world_size(d); third_shapes(d); memset(n->wram + 0x14000, 0, (u32)(w * h) * 2); d->offx = (int)d->ptx - (s16)S(d, O_SEEN_X); d->offy = (int)d->pty - 12 - (s16)S(d, O_SEEN_Y);      /* the picture that is seen next is still that of the step before */
  int px = (int)(d->ptx - d->orgx * 16), py = (int)(d->pty - 12 - d->orgy * 16), cx = px - 128, cy = py - 96; static const u16 xs[4] = {0x1922, O_X, 0x1c22, 0}, ys[4] = {0x19a2, O_Y, 0x1ca2, 0}; for (u32 o = 0; o < 6; o += 2) { for (int i = 0; xs[i]; i++) put(n, xs[i] + o, px), put(n, ys[i] + o, py); put(n, O_VX + o, 0); put(n, O_VY + o, 0); }
  cx = cx < 16 ? 16 : cx > w * 16 - 0x110 ? w * 16 - 0x110 : cx; cy = cy < 24 ? 24 : cy > h * 16 - 0xb8 ? h * 16 - 0xb8 : cy; put(n, 0x36ed, cx); put(n, 0x36f1, cy); for (int i = 0; i < 4; i++) put(n, 0x3711 + (u32)i * 8, px), put(n, 0x3715 + (u32)i * 8, py); world_map(d); }
/* a friend on whom nobody rides: he stands where he stands, also when Deluxe moves Kirby */
static int friend_apart(const Dl3 *d, int s) { const SNES *n = &d->n; return s > 1 && W(n, O_TYPE + (u32)s * 2) == T_FRIEND && !(W(n, D3_RIDES) && W(n, 0x16a2) == (u32)s * 2); }
static void shift_now(Dl3 *d, int window) { SNES *n = &d->n; int x = d->shx, y = d->shy; d->shx = d->shy = 0; static const u16 xs[] = {O_X, O_SEEN_X, 0x1c22, 0}, ys[] = {O_Y, O_SEEN_Y, 0x1ca2, 0}; for (int s = 0; s < 64; s++) if (W(n, O_LIFE + (u32)s * 2) < 0x8000 && W(n, 0x0a22 + (u32)s * 2) != 2 && (window || !friend_apart(d, s))) { u32 o = (u32)s * 2; for (int k = 0; xs[k]; k++) put(n, xs[k] + o, W(n, xs[k] + o) + x), put(n, ys[k] + o, W(n, ys[k] + o) + y); }
  for (int k = 0; k < 4; k++) put(n, 0x3711 + (u32)k * 8, W(n, 0x3711 + (u32)k * 8) + x), put(n, 0x3715 + (u32)k * 8, W(n, 0x3715 + (u32)k * 8) + y); int cx = (s16)W(n, 0x36ed) + x, cy = (s16)W(n, 0x36f1) + y, r = d->ww * 16 - 0x110, b = d->wh * 16 - 0xb8; put(n, 0x36ed, cx < 16 ? 16 : cx > r ? r : cx); put(n, 0x36f1, cy < 24 ? 24 : cy > b ? b : cy); world_map(d); }
static void window_along(Dl3 *d) { SNES *n = &d->n; int bx = (s16)W(n, O_X) >> 4, by = (s16)W(n, O_Y) >> 4, dx = d->ww == WD_W && (bx < 40 || bx >= WD_W - 40) ? bx - WD_W / 2 : 0, dy = d->wh == WD_H && (by < 24 || by >= WD_H - 24) ? by - WD_H / 2 : 0; if (!dx && !dy) return;
  d->orgx += dx; d->orgy += dy; d->shx = -dx * 16; d->shy = -dy * 16; memset(n->wram + 0x14000, 0, (u32)(d->ww * d->wh) * 2); for (int i = 0; i < DL3_MAXWISH; i++) d->make[i].x = (s16)(d->make[i].x - dx * 16), d->make[i].y = (s16)(d->make[i].y - dy * 16); shift_now(d, 1); }
/* objects of the original, made by its own routine (C7:0011, X type, Y number, C0 C2 the place) where its loop over the objects begins (00:EADE); returns 1 if something else runs first and comes back here */
/* a routine of the original's is called: what the loop had in its hands is kept, and the routine returns to the loop's beginning */
static void world_call(Dl3 *d, Cpu65 *c, int what) { SNES *n = &d->n; d->kept[0] = c->a; d->kept[1] = c->x; d->kept[2] = c->y; d->kept[3] = c->p; d->kept[4] = dp_(n, c, 0xd2); d->kept[5] = dp_(n, c, 0xc0); d->kept[6] = dp_(n, c, 0xc2); d->make_on = what; u32 back = 0xeadd; for (int k = 16; k >= 0; k -= 8) { n->iram[c->s & 0x7ff] = (u8)(back >> k); c->s--; } }
static int can_give(Dl3 *d); static void place(Dl3 *d, int s, s32 wx, s32 wy);
static int world_make(Dl3 *d, Cpu65 *c) { SNES *n = &d->n; if (!d->make_on) { if (d->put_due) put_now(d); if (d->shx || d->shy) d->offx += d->shx, d->offy += d->shy, shift_now(d, 0); if (d->window) window_along(d); }
  if (d->make_on) { int i = d->make_on - 1; if (i < DL3_MAXWISH) d->make[i].slot = c->p & 1 ? -1 : (s16)(W(n, 0x5573) >> 1); d->make_on = 0; c->a = d->kept[0]; c->x = d->kept[1]; c->y = d->kept[2]; c->p = (u8)d->kept[3]; dq_(n, c, 0xd2, d->kept[4]); dq_(n, c, 0xc0, d->kept[5]); dq_(n, c, 0xc2, d->kept[6]); }
  if (d->ftodue) { d->ftodue = 0; int s = dl3_world_waits(d, 0, 0); if (s) { place(d, s, d->ftox, d->ftoy); u32 o = (u32)s * 2; put(n, 0x1922 + o, W(n, O_X + o)); put(n, 0x19a2 + o, W(n, O_Y + o)); put(n, 0x1c22 + o, W(n, O_X + o)); put(n, 0x1ca2 + o, W(n, O_Y + o)); } }
  if (d->give && can_give(d)) { int a = d->give - 1; d->give = 0; world_call(d, c, DL3_MAXWISH + 1); put(n, 0x54f3, a); dq_(n, c, 0xd2, 0); c->y = 0; c->x = (u16)a; c->p &= (u8)~0x30; if (d->give_quiet) put(n, D3_ABILITY, a), put(n, 0x39df, a), put(n, 0x54f3, 0), put(n, 0x54bd, 0), put(n, 0x54c1, 0); jump(c, d->give_quiet ? 0xc3057d : 0xc30518); return 1; }
  for (int i = 0; i < DL3_MAXWISH; i++) if (d->make[i].due) { d->make[i].due = 0; world_call(d, c, i + 1);
    dq_(n, c, 0xd2, 0); dq_(n, c, 0xc0, d->make[i].x); dq_(n, c, 0xc2, d->make[i].y); c->a = 0x9999; c->x = (u16)d->make[i].type; c->y = d->make[i].number; c->p &= (u8)~0x30; jump(c, P_MAKE); return 1; }
  return 0; }
/* things from outside that he may inhale: each is a real enemy of the original's (type 10h number 0, which only walks), held at its place, without its picture, with the size of the outside's thing; it touches nobody and only his breath reaches it.
   Once caught its own program draws it in, and what it gives is said when it is in his mouth (54F3) */
static int offer_slot(const Dl3 *d, int s) { if (d->world) for (int i = 0; i < DL3_MAXOFFER; i++) if (d->of[i].used && d->of[i].slot == s) return i; return -1; }
static int alive(const Dl3 *d, int s) { return s > 0 && W(&d->n, O_LIFE + (u32)s * 2) < 0x8000; }
static void place(Dl3 *d, int s, s32 wx, s32 wy) { SNES *n = &d->n; int x = (int)(wx - d->orgx * 16), y = (int)(wy - d->orgy * 16); u32 o = (u32)s * 2; put(n, O_X + o, x); put(n, O_SEEN_X + o, x); put(n, O_Y + o, y); put(n, O_SEEN_Y + o, y); put(n, O_VX + o, 0); put(n, O_VY + o, 0); put(n, 0x1e22 + o, 0); put(n, 0x1ea2 + o, 0); }
#define HURTER DL3_MAXOFFER
#define FRIENDW (DL3_MAXOFFER + 1)
static void world_before(Dl3 *d) { SNES *n = &d->n; d->nstrike = 0; d->asks = 0; if (d->breath) d->breath--; d->wevents = 0; if (d->ww) third_map(d); if (d->hurt_slot && !alive(d, d->hurt_slot)) d->hurt_slot = 0; world_map(d); int kx = (s16)W(n, O_X) + d->orgx * 16, ky = (s16)W(n, O_Y) + d->orgy * 16;
  for (int i = 0; i < DL3_MAXOFFER; i++) { struct Dl3Offer *q = &d->of[i]; if (!q->used) continue; int far_ = absd((int)q->x - kx) > 120 || absd((int)q->y - ky) > 96;
    if (q->slot < 0 && d->make[i].slot > 0) { q->slot = d->make[i].slot; d->make[i].slot = 0; } if (q->slot > 0 && !q->state && !alive(d, q->slot)) q->slot = 0;
    if (q->slot > 0 && !q->state && (!q->seen || far_)) { d->take[q->slot] = 1; d->takes = 1; q->slot = 0; }      /* out_take: gone, as the original does it */
    if (!q->seen && !q->state && q->slot >= 0) { q->used = 0; continue; } if (q->state && !q->seen) q->used = 0; q->seen = 0; if (q->state) continue;
    if (!q->slot && !far_) { d->make[i].due = 1; d->make[i].type = T_ENEMY; d->make[i].number = 0; d->make[i].x = (s16)(q->x - d->orgx * 16); d->make[i].y = (s16)(q->y - d->orgy * 16); d->make[i].slot = 0; q->slot = -1; }
    else if (q->slot > 0) place(d, q->slot, q->x, q->y); }
  if (d->hurt && !d->hurt_now) { d->hurt_now = 1; d->make[HURTER].due = 1; d->make[HURTER].type = T_ENEMY; d->make[HURTER].number = 0; d->make[HURTER].slot = 0; d->make[HURTER].x = (s16)(W(n, O_X) + (d->hurt_right ? 4 : -4)); d->make[HURTER].y = (s16)W(n, O_Y); }
  else if (d->hurt_now) { int s = d->make[HURTER].slot; if (s > 0 && alive(d, s) && d->hurt && d->hurt_now < 6) { d->hurt_slot = s; place(d, s, kx + (d->hurt_right ? 4 : -4), ky); d->hurt_now++; } else if (s) { if (s > 0 && alive(d, s)) d->take[s] = 1, d->takes = 1; d->hurt = d->hurt_now = 0; d->make[HURTER].slot = 0; } } }
static void world_after(Dl3 *d) { SNES *n = &d->n; for (int i = 0; i < DL3_MAXOFFER; i++) { struct Dl3Offer *q = &d->of[i]; if (!q->used) continue; if (q->slot < 0 && !d->make[i].due) { q->slot = d->make[i].slot > 0 ? d->make[i].slot : 0; d->make[i].slot = 0; } if (q->slot <= 0 || q->state == 2) continue;
    int how = W(n, 0x0a22 + (u32)q->slot * 2); if (how == 2 || how == 3) { q->state = 1; q->sx = (s16)W(n, O_SEEN_X + (u32)q->slot * 2) + d->orgx * 16; q->sy = (s16)W(n, O_SEEN_Y + (u32)q->slot * 2) + d->orgy * 16; } else if (q->state && (how == 9 || !alive(d, q->slot))) { q->state = 2; put(n, 0x54f3, q->ability); } } }
/* the places of C1:1CAE where an object asks who touches it; 1 = done */
static int world_asks(Dl3 *d, Cpu65 *c, u32 pc) { SNES *n = &d->n; int s = dp_(n, c, 0xd2) >> 1, i; if (pc == 0xc127d3) { int how = n->rom[0xb0000 + c->a] & 0xf0; if (how == 0x10 || how == 0x20) d->breath = 5; /* every other two steps while he alone breathes in; the grip of Rick and Chuchu is the second kind */ if (d->nstrike < DL3_MAXSTRIKE) d->strike[d->nstrike].slot = (u8)(c->y >> 1), d->strike[d->nstrike++].record = c->a; return 1; }
  if (pc == 0xc11d2a && (i = offer_slot(d, s)) >= 0 && !d->of[i].state) { const struct Dl3Offer *q = &d->of[i]; dq_(n, c, 0x76, (int)(q->x - d->orgx * 16)); dq_(n, c, 0x78, (int)(q->y - d->orgy * 16)); dq_(n, c, 0x64, q->hw); dq_(n, c, 0x66, q->hh); return 1; }
  if (pc == 0xc11daa && ((i = offer_slot(d, s)) >= 0 || (d->hurt_now && s == d->make[HURTER].slot))) { u32 r = 0xb0000 + W(n, 0x53eb + c->x), k = n->rom[r] & 0xf0; if (i < 0 || (k != 0x10 && k != 0x20)) jump(c, 0xc11db3); return 1; }
  if (pc == 0xc11d41 && offer_slot(d, s) >= 0) { jump(c, 0xc11d54); return 1; }
  if (pc == 0xc12223 && d->hurt_now && s == d->make[HURTER].slot) { c->a = (u16)-d->hurt; d->hurt = 0; return 1; }
  return 1; }
/* an ability from elsewhere than his mouth. Loud: what the original does when he has swallowed something (C3:0518, with its sound); quiet: only the change itself, as its makers' own switch for trying them out does it (C3:05C4) */
int dl3_world_give(Dl3 *d, int ability, int quiet) { if (!d->world || ability < 0 || ability > 8) return 0; d->give = ability + 1; d->give_quiet = quiet; return 1; }
static int can_give(Dl3 *d) { const SNES *n = &d->n; int s = W(n, O_STATE); return !W(n, 0x54ed) && !W(n, 0x54f9) && !W(n, 0x0a22) && !W(n, 0x0922) && !d->hurt && !d->hurt_now && s != 0x1d && D3_AT_REST(s); }
/* a new room, a new life: everything from the beginning as it was when "fresh" was taken (a copy of this struct right after dl3_start_world), then dl3_world_put; the ability is given again, quietly */
static void hooks(Dl3 *d, const u8 *rom);
void dl3_world_again(Dl3 *d, const Dl3 *fresh) { const u8 *rom = fresh->n.rom; int a = d->world && d->give ? d->give - 1 : W(&d->n, D3_ABILITY); u32 frame = d->frame; memcpy(d, fresh, sizeof *d); d->frame = frame; hooks(d, rom); if (a) dl3_world_give(d, a, 1); }
static int no_body(const SNES *n, u32 y) { return W(n, 0x5511 + y) == 0xffff || W(n, 0x1522 + y) >= 0x8000 || W(n, 0x1822 + y) >= 0x8000; }      /* C1:260A: nothing of him that could be touched (Stone) */
int dl3_world_guard(const Dl3 *d) { const SNES *n = &d->n; int rides = W(n, D3_RIDES) && W(n, D3_FRIEND) < 0x8000; u32 o = rides ? 4 : 0; return no_body(n, o) || W(n, 0x551d + o) || W(n, 0x0a22 + o) || (rides && W(n, 0x16a2) != 4) /* a friend from a waiting room: only from the next room on he is one who can be hit */ || W(n, 0x5517) || d->hurt || d->hurt_now; }      /* C1:2086, C1:21B0 */
int dl3_world_breath(const Dl3 *d) { return d->breath; }
int dl3_world_at_door(const Dl3 *d) { return d->asks; }
static int world_over(const Dl3 *d) { return d->world && d->ww && W(&d->n, 0x39c1); }      /* the original wants to leave the room: he has fallen */
int dl3_world_offer(Dl3 *d, int id, s32 x, s32 y, int hw, int hh, int ability) { int k = -1; for (int i = 0; i < DL3_MAXOFFER; i++) { if (d->of[i].used && d->of[i].id == id) { k = i; break; } if (!d->of[i].used && k < 0) k = i; } if (k < 0) return -1; struct Dl3Offer *q = &d->of[k]; if (!q->used) memset(q, 0, sizeof *q), d->make[k].slot = 0; q->used = q->seen = 1; q->id = id; q->ability = ability; if (!q->state) q->x = x, q->y = y; q->hw = (s16)hw; q->hh = (s16)hh; int r = q->state; if (r == 2) q->used = 0; return r; }
int dl3_world_pull(const Dl3 *d, int id, s32 *x, s32 *y) { for (int i = 0; i < DL3_MAXOFFER; i++) if (d->of[i].used && d->of[i].id == id && d->of[i].state == 1) { *x = d->of[i].sx; *y = d->of[i].sy; return 1; } return 0; }
int dl3_world_full(const Dl3 *d) { return W(&d->n, 0x54ed) != 0; }
void dl3_world_health(Dl3 *d, int k) { if (k < 0) k = 0; if (k > 10) k = 10; put(&d->n, D3_KIRBY, k); put(&d->n, O_HEALTH, k); }
int dl3_world_hurt(Dl3 *d, int points, int from_right) { if (!d->world || d->hurt || d->hurt_now || points < 1 || W(&d->n, 0x0a22) || W(&d->n, 0x551d)) return 0; d->hurt = points; d->hurt_right = from_right; return 1; }
int dl3_world_strikes(const Dl3 *d, Dl3Strike *to, int max) { const SNES *n = &d->n; int k = 0; for (int i = 0; i < d->nstrike && k < max; i++) { int o = d->strike[i].slot * 2; u32 r = d->strike[i].record; if (o > 126 || W(n, O_LIFE + (u32)o) >= 0x8000 || (d->hurt_slot && o == d->hurt_slot * 2)) continue; const u8 *q = n->rom + 0xb0000 + r;
#define RW(k) ((s16)(q[k] | q[(k) + 1] << 8))
    int f = RW(0), dx = RW(2); if ((f & 0xf0) == 0x10 || (f & 0xf0) == 0x20) continue; if (W(n, 0x15a2 + (u32)o) >= 0x8000) dx = -dx; to[k++] = (Dl3Strike){(u8)(o >> 1), (u8)(f & 15), (u8)(f >> 4 & 15), (u16)r, d->serial[o >> 1], (s16)((s16)W(n, O_SEEN_X + (u32)o) + dx + d->orgx * 16), (s16)((s16)W(n, O_SEEN_Y + (u32)o) + RW(4) + d->orgy * 16), RW(6), RW(8), RW(10)}; } return k; }
void dl3_world_struck(Dl3 *d, int s) { if (alive(d, s)) put(&d->n, 0x0b22 + (u32)s * 2, W(&d->n, 0x0b22 + (u32)s * 2) + 1); }
/* a friend stands there and waits, made by the original's own routine, as those who wait in its rooms. X beside him and he rides, X again and he gets off: the original's own way (C4:3D7F, C5:0B22). His own friend cannot be there twice (C5:000A) */
int dl3_world_friend(Dl3 *d, int f, s32 x, s32 feet) { if (!d->world || f < 0 || f > 5 || d->make[FRIENDW].due || (W(&d->n, D3_RIDES) && W(&d->n, D3_FRIEND) == (u32)f)) return 0; d->make[FRIENDW].due = 1; d->make[FRIENDW].type = T_FRIEND; d->make[FRIENDW].number = (u16)(f << 8); d->make[FRIENDW].slot = 0; d->make[FRIENDW].x = (s16)(x - d->orgx * 16); d->make[FRIENDW].y = (s16)(feet - 12 - d->orgy * 16); return 1; }
int dl3_world_rides(const Dl3 *d) { return W(&d->n, D3_RIDES) && W(&d->n, D3_FRIEND) < 6 ? (int)W(&d->n, D3_FRIEND) : -1; }
/* the friend on whom nobody rides: his slot (0 = there is none) and his middle; and to another place with him */
int dl3_world_waits(const Dl3 *d, s32 *x, s32 *y) { const SNES *n = &d->n; for (int s = 63; s > 1; s--) if (alive(d, s) && friend_apart(d, s)) { if (x) *x = (s16)W(n, O_SEEN_X + (u32)s * 2) + d->orgx * 16; if (y) *y = (s16)W(n, O_SEEN_Y + (u32)s * 2) + d->orgy * 16; return s; } return 0; }
void dl3_world_friend_to(Dl3 *d, s32 x, s32 feet) { d->ftodue = 1; d->ftox = x; d->ftoy = feet - 12; }
int dl3_at_rest(const Dl3 *d) { return D3_AT_REST(S(d, O_STATE)); }
