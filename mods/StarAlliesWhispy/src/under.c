/* under.c : hands our models to Deluxe's own shadows under characters (see shade.c). One client of Deluxe's kind for each picture (constructor dx b04780, base part 869494, model tied on with afebd4); every frame, right after the
   enemies have put theirs on the manager's list (c7dfb0), ours are added in the same way. What Star Allies' client has, Deluxe's has too, twelve bytes further on; Deluxe adds three things, set so that they change nothing:
   its own strength (260: 0 = the room's, which carries Star Allies' value), getting paler with the height (272..280: 1 = not) and a light direction of its own for characters (269: 0 = the room's light, as in Star Allies) */
enum { SH_SIZE = 304, SH_N = 98 }; static __attribute__((aligned(16))) u8 shc[SH_N][SH_SIZE]; static u64 sh_tied[SH_N]; static int sh_told;
/* The original draws each shadow into a picture of 192 x 192, the big ones (setIsBigTextureSize) of 512 x 512, sixteen at most (sa 251c94), and lays it down as it is. Deluxe's manager has 128 x 128 for all and smooths the picture
   once more; the program that lays it down does the same in both games. Star Allies has one manager for everybody, the players too. So the room's own manager is made with the original's sizes when the room of a fight of ours is
   built (sh_pic: the constructor afb4a4 asks for its two pictures in 897d64) and with the smoothing switched off (its byte 28), and ours go into it.
   A manager of 512 x 512 for the big ones comes beside it when one is asked for, drawn right after the room's and gone with the room. The constructor makes 192 whole sets of buffers, one for each shadow there can be (its count
   at 6584), each of 18 pieces out of a pool of the game's graphics memory (context 2760, +65c60) with a fixed number of labels for its pieces (8c71e0): 123 were left in Flamberge's room. A second full manager does not fit (8c8378
   reads through the empty list of labels). So the room's has 160 sets, and the big one 16, as many as the original's; the count is written just before the constructor asks for its second picture (afcac0), and that is where
   ours is put in its place. The taking down (afcff0) goes by the same count */
static u64 sh_own[2], sh_room; static int sh_size, sh_big_want; static const int SH_PX[2] = {192, 512}, SH_CAP[2] = {48, 16}; static int sh_cap[2], sh_no[2], sh_count; static u64 sh_making;
static ImportFn orig_shpic, orig_shdraw, orig_shlay, orig_shfree;
static u64 sh_room_made;
static void sh_pic(Ctx *c, void *u) { (void)u; u64 back = c->x[30] - G, m = c->x[19]; int theirs = !sh_making && (back == 0xafb580 || back == 0xafcac4), size = theirs ? SH_PX[0] : sh_size;
    if (size && (theirs || sh_making)) { int *d = (int *)c->x[3]; if (d[2] == 128 && d[3] == 128 && d[5] == 128 && d[6] == 128) d[2] = d[3] = d[5] = d[6] = size; else api->log("star: a shadow's picture is asked for in another way: %d %d %d %d\n", d[2], d[3], d[5], d[6]); }
    if (theirs && back == 0xafb580) AT(m, 28, u8) = 0; if (back == 0xafcac4 && AT(m, 6584, int) == 192) { AT(m, 6584, int) = theirs ? 160 : sh_count; if (theirs) sh_room_made = m, api->log("star: %d the room's shadows are made with %d x %d\n", frames_, size, size); sh_count = 0; }
    orig_shpic(c); }
static void sh_also(Ctx *c, ImportFn f, int empty) {      /* the same step for ours, with the same arguments */
    u64 keep[31]; int hit = sh_own[1] && c->x[0] == sh_room; for (int i = 0; hit && i < 31; i++) keep[i] = c->x[i]; f(c); if (!hit) return; u64 back[31]; for (int i = 0; i < 31; i++) back[i] = c->x[i];
    for (int k = 1; k < 2; k++) if (sh_own[k]) { for (int i = 0; i < 31; i++) c->x[i] = keep[i]; c->x[0] = sh_own[k]; f(c); if (empty) AT(sh_own[k], 10732, int) = 0; } for (int i = 0; i < 31; i++) c->x[i] = back[i]; }
#ifdef SHTEST      /* test builds only: everything is held once, and ours are there in every other picture; where each must lie is told */
static int sht_theirs, sht_n, sht_held; static int shade_of(Obj *o, V3 *at, V3 *g);
static void sht_spots(int off, int have) { u64 co = AT(home_, 88, u64), sc = co ? AT(co, 18864, u64) : 0, cs = sc ? AT(sc, 16, u64) : 0; const f32 *v = cs ? AT(cs, 1472, f32 *) : 0; int k = 0; if (!v) return;
    for (int i = -1; i < 96 && k < 6; i++) { Obj *o = i < 0 ? &heroes[0] : &pool_o[i]; V3 at, g; if (i < 0) { at = g = o->pos; g.y = W.ground; } else if (!pic[i].id || !pic[i].model || pic[i].bad || !o->live || pic[i].id != o->id || !shown(o) || !shade_of(o, &at, &g)) continue; f32 q[3], w[3] = {g.x - OX, g.y - OY, g.z}; for (int j = 0; j < 3; j++) q[j] = v[16 + 4 * j] * w[0] + v[17 + 4 * j] * w[1] + v[18 + 4 * j] * w[2] + v[19 + 4 * j]; f32 d = -q[2]; if (d < 0.1f) continue; k++;
        api->log("shq: %d %d %s at %d %d of 1920 1080, field %d wide, %d above, %d of %d, step %d\n", sht_n, off, i < 0 ? "player" : o->type + 15, (int)(960 * (1 + v[0] * q[0] / d)), (int)(540 * (1 - v[5] * q[1] / d)), (int)(960 * v[0] / d), m_(at.y - g.y), have, sht_theirs, frames_); } }
/* what 8791b0 asks before it draws a shape into an outline (pass kind 2): the model shown (828), something left in view 0 (848 -> 72 -> 24), the shape's two bits, and byte 2012 of its material's program list = 0 */
static void sht_node(int i, u64 n, int deep) { if (!n || deep > 2) return; u64 v = peek(peek(n + 848) + 72), list = peek(n + 648), idx = peek(n + 712), vis = peek(n + 256), a = peek(n + 208), b = peek(n + 200); int cnt = (int)peek(list + 12), some = (int)peek(idx + 12), kind[6] = {0}, off = 0, hid = 0; u64 e = peek(list + 16), pv = v ? peek(v) : 0;
    for (int k = 0; k < cnt && k < 200; k++) { u64 x = peek(e + 88 * (u64)k + 8), t = x ? peek(x + 104) : 0, s = peek(vis + 112 * (u64)k); u32 h = s ? (u32)peek(s + 82) : 0, w = h & 0xffff, y = h >> 16; if (t) { u32 z = (u32)peek(t); kind[z < 5 ? z : 5]++; off += (u8)peek(t + 2012) != 0; } if (s && !((u32)peek(a + (w >> 3 & 0x1ffc)) >> (w & 31) & (u32)peek(b + (y >> 3 & 0x1ffc)) >> (y & 31) & 1)) hid++; }
    api->log("shq:    record %d depth %d: shown %d, view %d, %d shapes (%d in the list), kinds %d %d %d %d %d %d, %d left out by 2012, %d hidden, %d below\n", i, deep, (int)(u8)peek(n + 828), pv ? (int)(u32)peek(pv + 24) : -1, cnt, some, kind[0], kind[1], kind[2], kind[3], kind[4], kind[5], off, hid, (int)peek(n + 804));
    int m = (int)peek(n + 804); u64 q = peek(n + 808); for (int k = 0; k < m && k < 4; k++) sht_node(i, peek(q + 8 * (u64)k), deep + 1); }
static void sh_draw(Ctx *c, void *u) { (void)u; u64 m = c->x[0]; int have = m == sh_room && running ? AT(m, 10732, int) : 0, off = 0; if (have && sht_held && stop_end > drawn_) { off = ++sht_n & 3; sht_spots(off, have); if (off) AT(m, 10732, int) = off == 2 ? 0 : off == 3 ? have : sht_theirs < have ? sht_theirs : have; } sh_also(c, orig_shdraw, 1); if (have && sht_n && sht_n < 9) { int z = AT(m, 6492, int); api->log("shq: way %d: %d on the list, %d to draw, %d and %d records, order %x %x\n", off, have, z, AT(m, 6516, int), AT(m, 6540, int), (u32)AT(m, 1624, int), (u32)AT(m, 1824, int)); for (int i = 0; i < z && i < 4; i++) { u64 e = AT(m, 6496, u64) + 216 * (u64)i, q = AT(m, 6520, u64) + 48 * (u64)i; api->log("shq:   record %d model %d flag %d, first numbers %d %d %d %d, box %d %d %d %d\n", i, AT(e, 208, u64) != 0, AT(e, 180, u8), m_(AT(e, 0, f32)), m_(AT(e, 4, f32)), m_(AT(e, 8, f32)), m_(AT(e, 12, f32)), m_(AT(q, 0, f32)), m_(AT(q, 4, f32)), m_(AT(q, 8, f32)), m_(AT(q, 12, f32))); if (sht_n < 5) sht_node(i, AT(e, 208, u64), 0); if (sht_n < 5) { u64 g = AT(m, 6544, u64) + 148 * (u64)i; api->log("shq:   ground %d:", i); for (int k = 0; k < 37; k++) api->log(" %d", m_(AT(g, 4 * k, f32))); api->log("\n"); } } } }
#else
static void sh_draw(Ctx *c, void *u) { (void)u; sh_also(c, orig_shdraw, 1); }      /* afd394: where each one lies, and its outline's view */
#endif
static void sh_lay(Ctx *c, void *u) { (void)u; sh_also(c, orig_shlay, 0); }      /* afe300: the outlines, and onto the ground */
/* ours go before the room's own do: called from room_end (star_whispy.c), which is told of every room's end, and before a new fight begins in a room of its own */
static void under_let(void);
static void under_free(Ctx *c) { under_let(); sh_own[0] = 0; int n = 0; for (int k = 1; k < 2; k++) if (sh_own[k]) { u64 m = sh_own[k]; sh_own[k] = 0; n++; u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = m; orig_shfree(c); c->x[0] = m; fn[F_SH_DELETE](c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; } sh_room = 0; if (n) api->log("star: our shadows' pictures went with the room\n"); }
static void sh_pass(Ctx *c, void *u) { (void)u; orig_shfree(c); }      /* only for the way to the original */
static u64 plain_(Ctx *c, int k, u64 a, u64 b, u64 d) { u64 keep[31], v; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = a; c->x[1] = b; c->x[2] = d; fn[k](c); v = c->x[0]; for (int i = 0; i < 31; i++) c->x[i] = keep[i]; return v; }
static u64 sh_man(void) { u64 co = room_gone ? 0 : home_; return co ? peek(co + 336) : 0; }
/* what the pool has left: labels and bytes */
static int pool_left(int *bytes) { u64 h = peek(G + 0x1632000 + 1224); h = h ? peek(h + 8) : 0; h = h ? peek(h + 8) : 0; h = h ? peek(h + 2760) : 0; h = h ? peek(h + 0x65c60) : 0; h = h ? peek(h) : 0; *bytes = 0; u64 kind = h ? peek(h) : 0, w = h && kind != G + 0x15a1d90 ? peek(h + 344) : h; if (!w || peek(w) != G + 0x15a1d90) { static int told; if (!told++) api->log("star: the pool of the shadows is of another kind: %x %x\n", (u32)(kind - G), w ? (u32)(peek(w) - G) : 0); return -1; } h = w;      /* the pool itself lies in a shell (898dd4: +344) */
    int n = 0; u64 sum = 0; int units = AT(h, 412, int); if (units > 0) n = units, sum = (u64)units * AT(h, 376, u64); /* small pieces: whole units first (8c799c), a label only when there are none left */ for (u64 q = peek(h + 240); q && n < 200000; q = peek(q + 24)) n++; int k = 0; for (u64 q = peek(h + 208); q && k < 200000; q = peek(q + 24), k++) sum += peek(q + 8); *bytes = sum > 0x7fffffff ? 0x7fffffff : (int)sum; return n; }
/* in the step, before anything is drawn */
static void under_make(Ctx *c) { u64 man = sh_man(); if (!man || !orig_shpic || !orig_shdraw || !orig_shlay || !orig_shfree) return; if (sh_room && sh_room != man) { static int n; if (n++ < 3) api->log("star: the room's shadows changed without a word\n"); return; }
    if (!sh_own[0]) { sh_own[0] = sh_room = man; sh_cap[0] = AT(man, 6584, int); int by, l = pool_left(&by); api->log("star: %d our shadows go into the room's own, %d at most%s; the pool has %d labels and %d bytes left\n", frames_, sh_cap[0], sh_room_made == man ? "" : ", made BEFORE we were asked: 128 and smoothed", l, by); }
    for (int k = 1; k < 2; k++) if (!sh_own[k] && !sh_no[k] && sh_big_want) {
        int by, by2, l = pool_left(&by), most = l / 2 / 20, mb = by / 2 / 8192, n = SH_CAP[k]; if (n > most) n = most; if (n > mb) n = mb; if (n < 4) { sh_no[k] = 1; api->log("star: %d no room for shadows of %d x %d: %d labels, %d bytes left\n", frames_, SH_PX[k], SH_PX[k], l, by); continue; }
        u64 m = plain_(c, F_SH_NEW, 10744, 0, 0); if (!m) return; sh_size = SH_PX[k]; sh_making = m; sh_count = n; plain_(c, F_SH_MAN, m, home_, G + 0x1632000 + 1640); sh_size = 0; sh_making = 0; if (sh_count) api->log("star: the count of shadows was not where it should be\n");
        sh_cap[k] = AT(m, 6584, int); AT(m, 28, u8) = 0; AT(m, 10732, int) = 0; sh_room = man; sh_own[k] = m; int l2 = pool_left(&by2); api->log("star: %d pictures of %d x %d for shadows, %d at most; the pool had %d labels and %d bytes left, now %d and %d\n", frames_, SH_PX[k], SH_PX[k], sh_cap[k], l, by, l2, by2); } }
static void under_reset(void) { for (int i = 0; i < SH_N; i++) { if (sh_tied[i] && AT(shc[i], 208, u64)) api->log("star: shadow %d was still tied to a model of the last fight\n", i); sh_tied[i] = 0; } m_set(shc, 0, sizeof shc); sh_told = sh_big_want = sh_no[0] = sh_no[1] = 0; }
/* takes ours out of the models' lists again: to be called before this memory goes */
static void under_let(void) { for (int i = 0; i < SH_N; i++) { u8 *n = shc[i] + 192; if (sh_tied[i] && AT(n, 16, u64)) { u64 a = AT(n, 0, u64), b = AT(n, 8, u64); if (peek(a + 8) == P(n) && peek(b) == P(n)) AT(a, 8, u64) = b, AT(b, 0, u64) = a; AT(n, 0, u64) = AT(n, 8, u64) = P(n); AT(n, 16, u64) = AT(n, 24, u64) = 0; } sh_tied[i] = 0; } }
#ifdef SHTEST
static void sht_hold(Ctx *c) { V3 at, g; if (sht_held || frames_ < 700 || !whispy || W.stop > 0 || !shade_of(whispy, &at, &g) || at.y - g.y > 4) return; sht_held = 1; call(c, F_STOP, 2, (u64[]){AT(AT(the_boss, 0, u64), 160, u64), 600}); stop_end = drawn_ + 600; W.stop = 600; api->log("shq: held at %d\n", frames_); }
#endif
static int under_put(Ctx *c, int i, u64 model, Obj *o) {
    V3 at, gr; if (o->sh.big) sh_big_want = 1; if (!shade_of(o, &at, &gr)) return 0; u8 *q = shc[i]; int k = o->sh.big && sh_own[1]; u64 man = sh_own[k]; if (!man) return 0;
    if (sh_tied[i] != model) { if (!AT(q, 0, u64)) { AT(q, 0, u64) = home_; plain(c, F_SH_BASE, P(q) + 8, 0, 0); } plain(c, F_SH_TIE, P(q), model + 48, 0); sh_tied[i] = model; }
    if (!AT(q, 216, u64)) return 0;
    AT(q, 224, f32) = at.x - OX; AT(q, 228, f32) = at.y - OY; AT(q, 232, f32) = at.z; AT(q, 236, f32) = gr.x - OX; AT(q, 240, f32) = gr.y - OY; AT(q, 244, f32) = gr.z;
    AT(q, 248, f32) = o->sh.mr != 0 ? o->sh.mr : 5; AT(q, 252, f32) = o->sh.mh != 0 ? o->sh.mh : 5; AT(q, 256, f32) = o->sh.vr != 0 ? o->sh.vr : 2.5f; AT(q, 260, f32) = 0;
    AT(q, 264, u8) = 1; AT(q, 265, u8) = 0; AT(q, 266, u8) = (u8)o->sh.all; AT(q, 267, u8) = (u8)o->sh.tall; AT(q, 268, u8) = (u8)o->sh.up; AT(q, 269, u8) = 0; AT(q, 272, f32) = AT(q, 276, f32) = 0; AT(q, 280, f32) = 1; AT(q, 284, u8) = 0;
    int n = AT(man, 10732, int); if (n >= sh_cap[k] || n >= AT(man, 10728, int)) return -1; AT(AT(man, 10736, u64), 8 * n, u64) = P(q); AT(man, 10732, int) = n + 1; return 1;
}
#ifdef SPOTS      /* test builds only: where on the screen each thing of this kind is, step by step */
static void spots(void) { u64 co = AT(home_, 88, u64), sc = co ? AT(co, 18864, u64) : 0, cs = sc ? AT(sc, 16, u64) : 0; const f32 *v = cs ? AT(cs, 1472, f32 *) : 0; if (!v) return;
    for (int i = 0; i < 96; i++) { Obj *o = &pool_o[i]; if (!o->live || !(has(o->type, "MoonShot") || has(o->type, "SherbetGroundIce"))) continue; f32 q[3], w[3] = {o->pos.x - OX, o->pos.y - OY, o->pos.z}; for (int j = 0; j < 3; j++) q[j] = v[16 + 4 * j] * w[0] + v[17 + 4 * j] * w[1] + v[18 + 4 * j] * w[2] + v[19 + 4 * j]; f32 d = -q[2]; if (d < 0.1f) continue;
        api->log("spot: %d %d %d %d %d\n", frames_, i, (int)(960 * (1 + v[0] * q[0] / d)), (int)(540 * (1 - v[5] * q[1] / d)), (int)(960 * v[0] / d)); } }
#endif
/* a script gives a player's shadow its ground (Hero.Shadow.setFixGroundHeight, sa 114d70 on: who hangs on a vine throws it on the floor below, not where Deluxe looks for a floor). Deluxe's own entry for him is the one
   whose place is his; its ground is +236..+244 as in ours */
static void hang_ground(u64 man, int n) {
    for (int w = 0; w < 4; w++) { Obj *o = &heroes[w]; if (!o->live || !o->sh.fix || own_(w)) continue; u64 best = 0; f32 near = 2.25f;
        for (int i = 0; i < n; i++) { u64 q = peek(AT(man, 10736, u64) + 8 * (u64)i); if (!q) continue; f32 dx = AT(q, 224, f32) - (o->pos.x - OX), dy = AT(q, 228, f32) - (o->pos.y + .5f - OY), d = dx * dx + dy * dy; if (d < near) near = d, best = q; }
        static int told; if (best) { if (told++ < 12) api->log("star: %d the shadow of player %d: ground %d, the script says %d\n", frames_, w + 1, m_(AT(best, 240, f32) + OY), m_(o->sh.fixy)); AT(best, 240, f32) = o->sh.fixy - OY; } } }
static void under_all(Ctx *c) {
#ifdef SPOTS
    if (home_ && running) spots();
#endif
    u64 man = sh_man(); if (!man || !running || man != sh_room) return; if (sh_own[1]) AT(sh_own[1], 10732, int) = 0;
    int before = AT(man, 10732, int), n = 0, full = 0; hang_ground(man, before);
#ifdef SHTEST
    sht_theirs = before; sht_hold(c);
#endif
    static int most; static int seen[SH_N];
    for (int i = 0; i < 96; i++) { Obj *o = &pool_o[i]; if (!pic[i].id || !pic[i].model || pic[i].bad || !o->live || pic[i].id != o->id || !shown(o)) continue; int r = under_put(c, i, pic[i].model, o); n += r > 0; full += r < 0;
        if (r > 0 && seen[i] != o->id && sh_told < 60) { sh_told++; seen[i] = o->id; u8 *q = shc[i]; api->log("star: %d shadow under %s: %d high, model %d x %d, patch %d%s%s%s%s\n", frames_, o->type + 15, m_(AT(q, 228, f32) - AT(q, 240, f32)), m_(AT(q, 248, f32)), m_(AT(q, 252, f32)), m_(AT(q, 256, f32)), o->sh.big ? ", big picture" : "", o->sh.all ? ", all" : "", o->sh.tall ? ", tall" : "", o->sh.up ? ", from above" : ""); } }
    for (int i = 0; i < 2; i++) if (friend_shown(i) && fpic[i].model) { int r = under_put(c, 96 + i, fpic[i].model, i ? &hxs[1].gear[1] : &heroes[1]); n += r > 0; full += r < 0; }
    if (before + n > most || full || frames_ % 1800 == 0) { most = before + n > most ? before + n : most; static int k; if (k++ < 60) api->log("star: %d shadows on the ground: %d of the game's, %d of ours%s\n", frames_, before, n, full ? ", FULL" : ""); }
}
static void under_hooks(void) { int a = api->hook(G + 0x897d64, sh_pic, 0, &orig_shpic), b = api->hook(G + 0xafd394, sh_draw, 0, &orig_shdraw), d = api->hook(G + 0xafe300, sh_lay, 0, &orig_shlay), e = api->hook(G + 0xafcecc, sh_pass, 0, &orig_shfree); if (!a || !b || !d || !e) api->log("star: shadows under characters: a step was not found (%d %d %d %d)\n", a, b, d, e); }
