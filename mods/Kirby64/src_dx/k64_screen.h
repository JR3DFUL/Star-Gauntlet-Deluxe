/* k64_screen.h - the room of Kirby 64 as two pictures in Deluxe's scene, one behind Deluxe's players and one in front of them. Included after DreamLand/src_dx/pix.c.
   The pictures come from tools/k64_carrier.py: flat models with a picture of their own, whose memory is written here. There are four pairs. A thread of the module writes into a pair that has not been
   shown for a while; the game takes a finished pair over between two of its frames, always both pictures of it at once, together with what belongs to them (where the view was). Nobody waits for anybody.
   No shader of the game that shows a picture without light reads how much each point covers (the fourth channel): they all write a fixed cover. So what lies in front of the players is two sheets: the
   first one multiplies what is there already (1 = left as it is, 0 = covered), the second adds its light to that.
   In sc_quad: SC_COPIES that lie behind, SC_COPIES that add, SC_COPIES that multiply. */
#define SC_COPIES 4
#define SC_ALL (3 * SC_COPIES)
#define SC_W 900
#define SC_H 516
#define SC_REST 3      /* so many frames must a pair have been out of the picture before it is written again: what draws the game's lists is up to two frames behind */
typedef struct { PxCarrier k; u8 *px; int w, h; } ScQuad;
static ScQuad sc_quad[SC_ALL]; static u64 sc_file; static u32 sc_colour[65536]; static int sc_have_colours;
static volatile long sc_ready = -1 /* the pair that is finished and not yet shown */, sc_shown = -1, sc_last[SC_COPIES] /* the frame in which it was last to be seen */, sc_size[SC_COPIES], sc_open /* 1: the models are there and may be written */;
static struct { int shown, late /* the writer found no free pair */, twice /* a finished pair came before the last was shown */; f32 write_ms, write_most; } sc_stats;

static void sc_forget(void) { sc_open = 0; sc_ready = sc_shown = -1; for (int i = 0; i < SC_COPIES; i++) sc_last[i] = -99; for (unsigned i = 0; i < sizeof sc_quad; i++) ((u8 *)sc_quad)[i] = 0; sc_file = 0; }
static int sc_make(Ctx *c, int i) {
    PxCarrier *k = &sc_quad[i].k; if (k->model) return 1; if (k->bad) return 0;
    if (!sc_file) { static u64 res; res = 0; pf_arg[1] = (u64)&res; px_call(c, PF_GETFILE, 3, (u64[]){DXAT(px_comp, 80, u64), (u64)"Step/Weapon/PixScreen/Model", 0}); sc_file = res; if (!res) { px_api->log("k64: the screens are not there\n"); k->bad = 1; return 0; } }
    static f32 zero[3]; static u64 ref; static char name[8] = "ScrA"; ref = sc_file; name[3] = (char)('A' + i); u64 r = px_call(c, PF_RECIPE, 0, 0); px_call(c, PF_ENTRY, 2, (u64[]){r, (u64)name}); px_call(c, PF_SLOTS, 2, (u64[]){r, 1});
    k->loc = px_call(c, PF_LOC, 1, (u64[]){(u64)zero}); k->model = px_call(c, PF_MODEL, 3, (u64[]){r, (u64)&ref, k->loc}); if (!k->model) { k->bad = 1; return 0; }
    u64 g = k->model + 48, q = px_peek(px_peek(g + 256)), ra = px_peek(q + 0x40), size = px_peek(ra + 48); if (DXAT(g, 240, u16) != 1 || px_peek(ra + 8) != PX_MAGIC || !px_peek(ra + 40)) { px_api->log("k64: screen %d has no mark\n", i); k->bad = 1; return 0; }
    k->copy[0].res = q; k->copy[0].v = (PixVert *)px_peek(ra + 16); k->copy[0].cap = 1; k->copy[0].quads = 1; sc_quad[i].px = (u8 *)px_peek(ra + 40); sc_quad[i].w = (int)size; sc_quad[i].h = (int)(size >> 32);
    if (sc_quad[i].w != SC_W || sc_quad[i].h != SC_H) { px_api->log("k64: screen %d is %d x %d\n", i, sc_quad[i].w, sc_quad[i].h); k->bad = 1; return 0; } k->made = 1; return 1; }
/* the corners: 300 x 172 of the original's points, 64 of them one unit; w, h = how much of the picture is in use (a smaller drawing uses its upper left part) */
static void sc_corners(ScQuad *s, int w, int h) { static const u16 X = 0x40b0, Y = 0x3d60, minus = 0x8000; PixVert *v = s->k.copy[0].v, q; for (int i = 0; i < 4; i++) { q.t[i] = PM_SIDE[0].t[i]; q.b[i] = PM_SIDE[0].b[i]; } q.n = PM_SIDE[0].n; q.p[2] = 0; q.p[3] = 0x3c00;
    for (int i = 0; i < 4; i++) { int right = i == 1 || i == 2, top = i > 1; q.p[0] = right ? X : X | minus; q.p[1] = top ? Y : Y | minus; q.uv[0] = right ? (u16)(65535 * w / SC_W) : 0; q.uv[1] = top ? 0 : (u16)(65535 * h / SC_H); v[i] = q; } px_count(&s->k.copy[0], 1); }

/* ---- the writer's side (any thread) */
/* a pair to write into, -1 = none is free */
static int sc_free(void) { if (!sc_open) return -1; for (int i = 0; i < SC_COPIES; i++) if (i != sc_shown && i != sc_ready && px_no - sc_last[i] >= SC_REST) return i; sc_stats.late++; return -1; }
static const u8 SC_STREW[4][4] = {{0, 4, 1, 5}, {6, 2, 7, 3}, {1, 5, 0, 4}, {7, 3, 6, 2}};
static inline u32 sc_at(u32 c, u32 d) { u32 r = (c & 255) + d, g = (c >> 8 & 255) + (d >> 1), b = (c >> 16 & 255) + d; r = r > 255 ? 255 : r; g = g > 255 ? 255 : g; b = b > 255 ? 255 : b; return r >> 3 << 11 | g >> 2 << 5 | b >> 3; }
static inline u8 *sc_line(u8 *to, int y) { return to + (y / 128) * ((SC_W * 4 + 63) / 64) * 8192 + (y % 128) / 8 * 512 + ((y & 7) >> 1 << 6 | (y & 1) << 4); }
/* what the shader makes of a byte of the picture: its light, for red, green and blue (the curve is the shader's own), and the way back */
#define SC_BACK 2048
static f32 sc_light[3][256]; static u8 sc_byte[3][SC_BACK + 1]; static u32 sc_same /* the picture value that leaves everything as it is */;
static inline f32 sc_root(f32 x) { __asm__("sqrtss %0, %0" : "+x"(x)); return x; }
static void sc_tables(void) { static int done; if (done) return; done = 1; static const f32 K[3] = {0, .5450982f, .8117647f};
    for (int v = 0; v < 256; v++) { f32 x = v / 255.f, y = x / 12.92f; if (v > 10) { x = (x + .055f) / 1.055f; f32 q = x * x, t = 1; for (int i = 0; i < 24; i++) t = (4 * t + q / (t * t * t * t)) * .2f; y = q * t; } for (int k = 0; k < 3; k++) sc_light[k][v] = y * (y + K[k]) * (y + K[k]); }
    for (int k = 0; k < 3; k++) { int v = 0; for (int i = 0; i <= SC_BACK; i++) { f32 l = (f32)i / SC_BACK; l *= l * 1.1f; while (v < 255 && sc_light[k][v + 1] - l < l - sc_light[k][v]) v++; sc_byte[k][i] = (u8)v; } }
    sc_same = 0xff000000u; for (int k = 0; k < 3; k++) { int best = 0; for (int v = 0; v < 256; v++) { f32 a = sc_light[k][v] - 1, b = sc_light[k][best] - 1; if (a * a < b * b) best = v; } sc_same |= (u32)best << 8 * k; } }
static inline u32 sc_from(int k, f32 light) { f32 x = light <= 0 ? 0 : sc_root(light / 1.1f) * SC_BACK + .5f; return (u32)sc_byte[k][x >= SC_BACK ? SC_BACK : (int)x] << 8 * k; }
/* rows y0 to y1 of a picture (red, green, blue, cover from the low byte up) into the memory of a pair: blocks of 64 bytes and 8 lines, 16 of them on top of each other, as the console's pictures lie.
   Every colour goes through the table; what the table's 5, 6 and 5 bits leave out is strewn over 4 x 4 points */
static void sc_write(int pair, const u32 *px, int stride, int w, int y0, int y1) { u8 *to = sc_quad[pair].px;
    for (int y = y0; y < y1; y++) { u8 *line = sc_line(to, y); const u32 *p = px + (u64)y * (u64)stride; const u8 *d = SC_STREW[y & 3];
        for (int x = 0; x < w; x += 16, line += 8192, p += 16) for (int k = 0; k < 4; k++) { const u32 *s = p + 4 * k; u32 *o = (u32 *)(line + (k >> 1 << 8 | (k & 1) << 5)); for (int i = 0; i < 4; i++) o[i] = sc_colour[sc_at(s[i], d[i])] | 0xff000000u; } } }
/* the same for what lies in front (its colours already times their cover). Where a point covers only partly, the original mixes the colours as they look, the game mixes light: so both sheets are reckoned
   such that over the picture behind (back) the very colour of the original comes out */
static void sc_write_front(int pair, const u32 *px, const u32 *back, int stride, int w, int y0, int y1) { u8 *add = sc_quad[pair + SC_COPIES].px, *mul = sc_quad[pair + 2 * SC_COPIES].px;
    for (int y = y0; y < y1; y++) { u8 *la = sc_line(add, y), *lm = sc_line(mul, y); const u32 *p = px + (u64)y * (u64)stride, *q = back + (u64)y * (u64)stride; const u8 *d = SC_STREW[y & 3];
        for (int x = 0; x < w; x += 16, la += 8192, lm += 8192, p += 16, q += 16) for (int k = 0; k < 4; k++) { const u32 *s = p + 4 * k, *t = q + 4 * k; u32 at = (u32)(k >> 1 << 8 | (k & 1) << 5), *a = (u32 *)(la + at), *m = (u32 *)(lm + at);
            if (!(s[0] | s[1] | s[2] | s[3])) { a[0] = a[1] = a[2] = a[3] = 0; m[0] = m[1] = m[2] = m[3] = sc_same; continue; }
            for (int i = 0; i < 4; i++) { u32 c = s[i], free = 255 - (c >> 24); if (!c) { a[i] = 0; m[i] = sc_same; continue; } if (!free) { a[i] = sc_colour[sc_at(c, d[i])] | 0xff000000u; m[i] = 0xff000000u; continue; }
                u32 left = 0, all = 0; for (int j = 0; j < 24; j += 8) { u32 l = ((t[i] >> j & 255) * free + 127) / 255, n = l + (c >> j & 255); left |= l << j; all |= (n > 255 ? 255 : n) << j; }
                u32 b0 = sc_colour[sc_at(t[i], 0)], l0 = sc_colour[sc_at(left, 0)], n0 = sc_colour[sc_at(all, 0)], av = 0xff000000u, mv = 0xff000000u;
                for (int j = 0; j < 3; j++) { f32 was = sc_light[j][b0 >> 8 * j & 255], l = sc_light[j][l0 >> 8 * j & 255], n = sc_light[j][n0 >> 8 * j & 255], f = was > .0005f ? l / was : (f32)free * (f32)free / 65025.f; f = f > 1 ? 1 : f; mv |= sc_from(j, f); av |= sc_from(j, n - f * was); }
                a[i] = av; m[i] = mv; } } } }
/* whole blocks of eight lines with nothing in front */
static void sc_clear(int pair, int y0, int y1) { for (int l = 1; l < 3; l++) { u64 v = l == 2 ? (u64)sc_same << 32 | sc_same : 0; for (int y = y0 & ~7; y < y1; y += 8) { u8 *line = sc_line(sc_quad[pair + l * SC_COPIES].px, y); for (int x = 0; x < (SC_W * 4 + 63) / 64; x++, line += 8192) for (int i = 0; i < 64; i++) ((u64 *)line)[i] = v; } } }
static void sc_done(int pair, int size /* 3: three times the original's, 2: two times */) { sc_size[pair] = size; if (sc_ready >= 0) sc_stats.twice++; __atomic_store_n(&sc_ready, (long)pair, __ATOMIC_RELEASE); }

/* ---- the game's side, once a frame between pix_begin and pix_end: first sc_take, then sc_place */
/* -> the pair to be seen from now on, -1 = none yet; *fresh = 1: it is a new one */
static int sc_take(Ctx *c, int *fresh) {
    static int room; *fresh = 0; if (room != px_rooms) { room = px_rooms; sc_forget(); } if (!px_comp) return -1;
    if (!sc_open) { for (int i = 0; i < SC_ALL; i++) if (!sc_make(c, i)) return -1; sc_tables(); for (int i = 0; i < SC_COPIES; i++) sc_clear(i, 0, SC_H); __atomic_store_n(&sc_open, 1, __ATOMIC_RELEASE); px_api->log("k64: %d screens of %d x %d are ready, the memory of the first at %llx, of the second at %llx\n", SC_ALL, SC_W, SC_H, (u64)sc_quad[0].px, (u64)sc_quad[1].px); }
    long r = __atomic_exchange_n(&sc_ready, -1, __ATOMIC_ACQUIRE); if (r >= 0) { sc_shown = r; int w = SC_W * sc_size[r] / 3, h = SC_H * sc_size[r] / 3; for (int l = 0; l < SC_ALL; l += SC_COPIES) sc_corners(&sc_quad[r + l], w, h); sc_stats.shown++; *fresh = 1; } if (sc_shown >= 0) sc_last[sc_shown] = px_no; return (int)sc_shown; }
/* at = the middle of the picture, high = how many blocks high it is, behind and front: where the two stand */
static void sc_place(Ctx *c, PixV3 at, f32 high, f32 behind, f32 front) { if (sc_shown < 0) return; f32 s = high * 64 / 172; static const f32 X[3] = {1, 0, 0}, Y[3] = {0, 1, 0}, Z[3] = {0, 0, 1}; px_put(c, &sc_quad[sc_shown].k, (PixV3){at.x, at.y, behind}, s, X, Y, Z); px_put(c, &sc_quad[sc_shown + SC_COPIES].k, (PixV3){at.x, at.y, front}, s, X, Y, Z); px_put(c, &sc_quad[sc_shown + 2 * SC_COPIES].k, (PixV3){at.x, at.y, front}, s, X, Y, Z); }
static int sc_on; static ImportFn sc_orig_add; static void sc_add(Ctx *c, void *u) { u64 list = c->x[1], m = px_body(); (void)u; if (sc_on && sc_shown >= 0 && m && c->x[0] == m + 72) for (int l = 0; l < 3; l++) px_plain(c, sc_orig_add, sc_quad[sc_shown + (l ? 3 - l : 0) * SC_COPIES].k.model + 48, list);      /* behind, multiply, add; the order of the last two is also in the model (renderOrder) */ sc_orig_add(c); }
static void sc_start(const KirbyModApi *a) { sc_forget(); if (!a->hook(DXG + 0x878208, sc_add, 0, &sc_orig_add)) a->log("k64: the list of what is drawn was not found\n"); }
