/* dl1_walk.c - the original Kirby of Kirby's Dream Land (Game Boy) in the 3D world of Kirby's Return to Dream Land Deluxe.
   The original program moves him (src/dl1.c, from the player's own copy of the game); the ground under him is Deluxe's (dx_ground.c); he is drawn as a flat picture, a slab or voxels (src_dx/pix.c).
   Deluxe's own Kirby is not seen but goes along at the same place: the camera, doors, items, touches and Deluxe's enemies keep working through him.
     - inhaling: while the original Kirby breathes in, the unseen one does too; what he catches lands in the original's mouth; when that one spits, so does he.
     - a blow the unseen one takes goes through the original's own hurt routine; health is Deluxe's.
   Minus switches the look. Own code; nothing of either game is in this file. */
#include "../src/dl1.h"
#ifndef PIX_C
#define PIX_C "../src_dx/pix.c"
#endif
#include PIX_C
#include "dx_ground.c"
#include "dl1_snd.c"
#ifndef DL1_LOOK
#define DL1_LOOK 2
#endif
int _fltused; void *memset(void *d, int c, u64 n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; } void *memcpy(void *d, const void *s, u64 n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }
__declspec(dllimport) u32 GetFileSize(void *, u32 *); __declspec(dllimport) int WriteFile(void *, const void *, u32, u32 *, void *);
static const KirbyModApi *api; static int wm(f32 v) { return (int)(v * 1000); }
static Dl1 dl; static Dl1View dv; static u8 rom[262144]; static int rom_ok, on, look = 2, frames, seen_at; static u8 gb_buttons; static u64 grid_was; static PixV3 put_at; static int hp_was, mouth_was, want_a, want_b, want_up, full_wait;
__declspec(dllimport) int SetEnvironmentVariableA(const char *, const char *);
#include "../src/dl1_powers.h"
#define HP(h) DXAT(DXAT(h, 592, u64), 0, int)
#define HP_MAX(h) DXAT(DXAT(h, 592, u64), 4, int)
#include "dl1_hits.c"
static s32 px_of(f32 v) { return (s32)(v * 4096.f); }      /* blocks -> 1/256 pixel */
/* the way to the Lor Starcutter: Kirby rides on Landia (Deluxe's "ability" 27). Deluxe leads and the controller is Landia's; the original stands on her back: under his feet, wherever they are, is ground */
#define RIDE 27
static int ride; static f32 ride_y;
static void land(void *u, s32 bx, s32 by, Dl1Ground *g) { (void)u; if (ride) { s32 v = (s32)(ride_y * 16 + 64.5f) - 64, top = v - (-by - 1) * 16; if (top <= 0) return; g->solid = 1; g->top_l = g->top_r = (s8)(top > 16 ? 16 : top); return; } DxCell c = dxg_cell(bx, -by - 1); if (bx < 0 || (dxg_grid && bx >= dxg_w)) { g->solid = 1; g->top_l = g->top_r = 16; return; }      /* the room's ends */
    g->water = (u8)c.water; if (!c.land) return; g->top_l = (s8)(c.tl * 16 + .5f); g->top_r = (s8)(c.tr * 16 + .5f); g->bot_l = (s8)(c.bl * 16 + .5f); g->bot_r = (s8)(c.br * 16 + .5f); if (c.kind) g->oneway = c.ladder ? 2 : (u8)c.kind; else g->solid = 1; }      /* Dream Land has no ladders: where one leads down through a floor, DOWN drops him through it */
static int env_no(const char *n, int d) { char b[16]; u32 k = GetEnvironmentVariableA(n, b, 16); return k && k < 16 && b[0] >= '0' && b[0] <= '9' ? b[0] - '0' : d; }
static int read_rom(void) { char p[300]; u32 k = GetEnvironmentVariableA("DL1_ROM", p, 300), n = 0; if (!k || k >= 300) return 0; void *f = CreateFileA(p, 0x80000000u, 1, 0, 3, 0, 0); if (f == (void *)-1) return 0; int ok = GetFileSize(f, 0) == sizeof rom && ReadFile(f, rom, sizeof rom, &n, 0) && n == sizeof rom; CloseHandle(f); return ok; }

/* the original's sprites of one thing, put together as the hardware does: further left is in front, then the lower number */
static void thing(const Dl1Group *g, f32 z) {
    enum { N = 96 }; static u8 b[N * N]; int w = g->maxx - g->minx, h = g->maxy - g->miny, key[DL1_MAXCELL], ord[DL1_MAXCELL]; if (w < 1 || h < 1 || w > N || h > N) return; memset(b, 0, (u64)(w * h));
    for (int i = 0; i < g->ncell; i++) { int k = (g->cell[i].dx + 256) * 64 + g->cell[i].oam, j = i; while (j && key[j - 1] < k) key[j] = key[j - 1], ord[j] = ord[j - 1], j--; key[j] = k; ord[j] = i; }
    for (int n = 0; n < g->ncell; n++) { const Dl1Cell *q = &g->cell[ord[n]]; for (int i = 0; i < 64; i++) if (q->px[i]) b[(q->dy + i / 8 - g->miny) * w + q->dx + i % 8 - g->minx] = (u8)(q->pal * 3 + q->px[i]); }
    static const u32 SHADES[4][4] = {{0xf8f8f8, 0xb0b0b0, 0x606060, 0x181818}, {0xf8f8f8, 0xb0b0b0, 0x606060, 0x181818}, {0xfff0f4, 0xf8a8c0, 0xb85078, 0x401828}, {0xe8f4ff, 0x88b4f0, 0x3860a8, 0x101838}}; static int pal_n, pal_t; if (pal_t++ % 60 == 0) pal_n = env_no("DL1_PALETTE", 0) & 3; const u32 *SHADE = SHADES[pal_n]; u32 pal[7] = {0}; for (int p = 0; p < 2; p++) for (int i = 1; i < 4; i++) pal[p * 3 + i] = SHADE[dv.obp[p][i] & 3];
    PixThing t = {0}; t.px = b; t.w = w; t.h = h; t.pal = pal; t.ncol = 7; t.at = (PixV3){(g->x / 256.f + (g->minx + g->maxx) * .5f) / 16, -((g->y >> 8) + g->maxy) / 16.f, z};      /* heights in whole pixels, as the original shows them */ t.scale = 1 / 16.f; t.look = look; t.thick = 4; pix_draw(1 + g->slot, &t);
#ifdef WALK_DUMP      /* test only: where he should be on the screen and what he should look like, for a script that measures the pictures */
    if (g->kind == DL1_K_KIRBY && w <= 32 && h <= 32 && frames % 4 == 0) { static struct { int frame, x, y, x2, y2, w, h, look; u8 shade[1024]; } o; static void *f; f32 x, y, x2, y2; u32 n; PixV3 a = {t.at.x - w / 32.f, t.at.y + h / 16.f, z}, e = {t.at.x + w / 32.f, t.at.y, z}; if (!f) f = CreateFileA("C:\\Games\\StarAllies\\dev\\out\\walk.bin", 0x40000000u, 1, 0, 2, 0, 0);
        if (pix_screen(a, &x, &y) && pix_screen(e, &x2, &y2)) { o.frame = frames; o.x = wm(x); o.y = wm(y); o.x2 = wm(x2); o.y2 = wm(y2); o.w = w; o.h = h; o.look = look; for (int i = 0; i < w * h; i++) o.shade[i] = b[i] ? (u8)(1 + (dv.obp[(b[i] - 1) / 3][(b[i] - 1) % 3 + 1] & 3)) : 0; WriteFile(f, &o, sizeof o, &n, 0); } }
#endif
}

/* a scene of Deluxe's leads its Kirby itself (Hero.BossDemoCtrl, startBossDemoModeNormal 76aae8 to endBossDemoMode 76ab10: the way to a boss, its entrance): then he is let go, and the original walks after him */
static int led; static int led_by_deluxe(u64 h) { u64 m = dxg_peek(dxg_peek(h) + 384); return m ? DXAT(m, 648, u8) != 0 : 0; }
/* the title screen is a small room with a Kirby too: nothing is touched before a stage begins (10f0354; the title does not go through it) */
static ImportFn orig_stage; static int begun, fresh /* a stage has begun: he starts where Deluxe puts him, however near that is to where he was */; static void stage(Ctx *c, void *u) { (void)u; begun = 1; fresh = 1; orig_stage(c); }
/* Deluxe's doors (0xdd3250, once per frame for each; its place is at +88 of what +376 or +384 points to). In Dream Land, Up in front of a door goes in and does not fly: so then Up is the door's alone */
static ImportFn orig_door; static int door_at = -100; static void door(Ctx *c, void *u) { u64 d = c->x[0]; (void)u; orig_door(c); if (!on || !d) return;
    for (int i = 376; i <= 384; i += 8) { u64 q = dxg_peek(d + i), v = q ? dxg_peek(q + 88) : 0; union { u32 u; f32 f; } x = {(u32)v}, y = {(u32)(v >> 32)}; f32 a = x.f - put_at.x, b = y.f - put_at.y; if (v && a > -.6f && a < .6f && b > -1 && b < 1) door_at = frames; } }
static u8 bot; static int by_door(void) { return dv.konground && frames - door_at < 3; }
static ImportFn valid_again; static void on_valid(Ctx *c, void *u) { (void)u; valid_again(c); }
static void no_ability(u64 m); static u64 his_powers;      /* the unseen Kirby's ability manager */
#ifdef HP_WATCH
#include "hp_watch.h"
#endif
static void walk(Ctx *c) {
    static u8 state_; seen_at++; frames++; u64 h = pix_hero(); int ground_ok = dxg_frame(h ? dxg_peek(h) : 0); { static int was = -1, now; now = (h != 0) | ground_ok << 1; if (now != was) { u64 ctx = h ? dxg_peek(h) : 0, man = dxg_peek(ctx + 280); api->log("dl1: frame %d, Kirby %s, ground %s (%d x %d; %d%d%d)\n", seen_at, h ? "there" : "not there", ground_ok ? "there" : "not there", dxg_w, dxg_h, ctx != 0, man != 0, dxg_peek(man + 16) != 0); was = now; } }
#ifdef WALK_SPY      /* test only: what Deluxe does with its own Kirby */
    if (h && begun) { PixV3 q = pix_hero_at(); u64 m = dxg_peek(dxg_peek(h) + 384); static PixV3 l; if (frames % 60 == 0 || q.x - l.x > .5f || q.x - l.x < -.5f) api->log("spy: %d Kirby %d %d %d, health %d, demo %x, boss %d health %d, grid %p\n", frames, wm(q.x), wm(q.y), wm(q.z), HP(h), m ? DXAT(m, 648, u32) : 0, px_boss != 0, px_boss ? DXAT(px_boss, 1032, u64) ? *(int *)DXAT(px_boss, 1032, u64) : -1 : -1, (void *)dxg_grid); l = q; } on = 0; return;
#endif
    { static u64 who; if (h && who && h != who) fresh = 1; if (h) who = h; }
    if (!rom_ok || !h || !begun) return; if (fresh && ground_ok) fresh = on = 0; PixV3 k = pix_hero_at(); int low = on && put_at.y - k.y > .15f; if (!ground_ok) { on = 0; pix_hide_kirby(0); pix_begin(c); pix_end(c); return; }
    if (on && frames % 10 == 0 && (k.y - put_at.y > .1f || put_at.y - k.y > .1f)) { static int n; if (n++ < 60) api->log("dl1: %d the unseen one is at %d %d instead of %d %d\n", frames, wm(k.x), wm(k.y), wm(put_at.x), wm(put_at.y)); }
    { int was = led; { u64 q = dxg_peek(h + 544); int r = q && (int)dxg_peek(q + 48) == RIDE; if (r != ride) api->log("dl1: %d %s\n", frames, r ? "up onto Landia" : "down from Landia"), on = 0; ride = r; ride_y = k.y; } led = led_by_deluxe(h) || ride; if (led != was) api->log("dl1: %d Deluxe %s, Kirby at %d %d\n", frames, led ? "leads Kirby itself" : "lets Kirby go again", wm(k.x), wm(k.y)); if (led || was) put_at = k; }
    if (ride) { gb_buttons = 0; if (on && HP(h) > 0) dl1_world_put(&dl, px_of(k.x), px_of(-k.y)); put_at = k; }
    else if (led) { f32 a = k.x - dv.kx / 4096.f, b = k.y + (dv.ky / 256.f + 8) / 16; gb_buttons = a > .2f ? GB_RIGHT : a < -.2f ? GB_LEFT : 0; if (a > 2 || a < -2 || b > 2 || b < -2) on = 0; }
    f32 dx = k.x - put_at.x, dy = k.y - put_at.y; int moved = dx > 1.5f || dx < -1.5f || dy > 1.5f || dy < -1.5f;
    if (!on || grid_was != dxg_grid || moved) {      /* a new room, a door, a new life: Deluxe has put him somewhere */
        api->log("dl1: %d Kirby stands at %d %d (room %d x %d, %s)\n", frames, wm(k.x), wm(k.y), dxg_w, dxg_h, !on ? "start" : moved ? "carried there" : "new room"); dl1_world(&dl, land, 0); dl1_world_put(&dl, px_of(k.x), px_of(-k.y)); power_due = DL1_P_NONE; if (!power_resting() && power_kept() != DL1_P_NONE && power_kept() != dl1_power(&dl)) power_due = power_kept(); on = 1; grid_was = dxg_grid; put_at = k; hp_was = HP(h); mouth_was = 0; }
#ifdef HP_WATCH
    hw_look(c, DXAT(h, 592, u64));
#endif
    int hp = HP(h), top = HP_MAX(h); if (hp < hp_was && hp > 0) { int r = dl1_world_hurt(&dl, 1, pix_hero_right()); api->log("dl1: %d hurt by Deluxe, %d to %d: %d\n", frames, hp_was, hp, r); } if (hp <= 0 && hp_was > 0) dl1_world_health(&dl, 0), api->log("dl1: %d no health left\n", frames);
    if (hp > 0 && top > 0) { int n = (hp * 6 + top - 1) / top; if (dv.health != n && dv.health) dl1_world_health(&dl, n < 1 ? 1 : n); } hp_was = hp;
    /* his mouth: what the unseen Kirby has caught */
    u64 m = dxg_peek(h + 528); int mouth = m ? (int)dxg_peek(m + 40) : 0; int full = dv.kstate == DL1_KS_FULL || dv.kstate == DL1_KS_FULLAIR;
    { u64 q = his_powers = dxg_peek(h + 544); static int had; int now = q ? (int)dxg_peek(q + 48) : 0; if (now != had) api->log("dl1: %d the unseen one's ability: %d\n", frames, now); had = now; }
    no_ability(m); if (mouth != mouth_was) api->log("dl1: %d his mouth: %d\n", frames, mouth);
    if (mouth && !mouth_was) full_wait = 40, api->log("dl1: %d Deluxe's Kirby has something in his mouth (%d)\n", frames, mouth); if (!mouth) full_wait = 0; mouth_was = mouth;
    if (full_wait && !full) { full_wait--; s32 side = dv.kfacing ? -10 * 256 : 10 * 256; int r = dl1_world_offer(&dl, 1, dv.kx + side, dv.ky, 4 * 256, 4 * 256); if (r == 2) full_wait = 0; }
#ifndef BOT_AT
#define BOT_AT 24.5f
#endif
#ifdef WALK_BOT      /* test only: through the ship's door by his place, not by time; then up to the boss, breathe in, spit, again */
    if (!led) { static int t, near; f32 x = dv.kx / 4096.f, go = dxg_w == 112 ? 42.45f : BOT_AT; t++; if (dxg_w != 112 && t % 900 > 700) go = 22.5f;
        static int dir = 1, still, turns; static f32 best, low_y; if (dxg_w != 112 && put_at.y > 5) { if ((put_at.x - best) * dir > .3f) best = put_at.x, still = 0; else still++; if (still > 50) dir = -dir, still = 0, best = put_at.x, turns++; if (put_at.y < low_y - .5f || put_at.y > low_y + 6) low_y = put_at.y, turns = 0; go = x + 5 * dir; }      /* the way down to him, from wall to wall */ f32 d = go - x; int fullm = dv.kstate == DL1_KS_FULL || dv.kstate == DL1_KS_FULLAIR; bot = 0;
        if (d > .25f) bot = GB_RIGHT, near = 0; else if (d < -.25f) bot = GB_LEFT, near = 0; else { near++; if (dxg_w == 112) bot = near > 30 && near % 90 < 8 ? GB_UP : 0; else if (dv.kfacing) bot = GB_RIGHT; else bot = fullm ? (t % 40 < 5 ? GB_B : 0) : t % 200 < 150 ? GB_B : t % 200 > 180 && t % 200 < 186 ? GB_A : 0; }
        if (dxg_w != 112 && put_at.y > 5 && turns >= 2 && t % 40 < 6) bot = GB_DOWN;      /* nothing but the way through a thin floor left */
        static int hp0; int bh = px_boss && DXAT(px_boss, 1032, u64) ? *(int *)DXAT(px_boss, 1032, u64) : -1; if (bh != hp0) api->log("dl1: %d Deluxe's Whispy has %d\n", frames, bh); hp0 = bh; }
    gb_buttons = (bot & GB_UP) && by_door() ? bot & ~GB_UP : bot;
#endif
    int fight = dl1_step(&dl, gb_buttons, &dv); { static s16 pcm[2 * 1024]; int n = dl1_audio(&dl, pcm, 1024); if (n > 0) dl1_sound(pcm, n); }
#ifdef TEST_POWER      /* test only: he always has that one */
    if (!led && power_due == DL1_P_NONE && dl1_power(&dl) == DL1_P_NONE && frames % 60 == 0) power_due = TEST_POWER;
#endif
    if (!led) powers(&dl, (void (*)(const char *, ...))api->log, frames);
    if (fight == DL1_F_LOST_OVER && hp > 0) dl1_world_put(&dl, px_of(k.x), px_of(-k.y));
    /* he drops through a floor that carries only from above: Deluxe's own switch for that (Hero.MapColl.setDetectSettingPassThroughLandAlways, 76d908: its map contact +270) lets the unseen one through as well */
    { u64 mc = dxg_peek(h + 368); static int thr; int want = dl.drop && !led; if (mc && (want || thr)) DXAT(mc, 270, u8) = (u8)want; if (want != thr) { static int n; if (n++ < 40) api->log("dl1: %d through the floor: %d (%d)\n", frames, want, mc != 0); } thr = want; }
    /* off the ground the original is alone with the air: Deluxe's own switch (Hero.MapColl.setValid, 76d998: +268, and efe554 when it comes on again) keeps the unseen one from standing on its floor meanwhile */
    { u64 mc = dxg_peek(h + 368); static u64 off; int want = mc && !led && hp > 0 && !dv.konground; if (off && (off != mc || !want)) { if (off == mc) { u64 k0[31]; for (int i = 0; i < 31; i++) k0[i] = c->x[i]; c->x[0] = mc; valid_again(c); for (int i = 0; i < 31; i++) c->x[i] = k0[i]; DXAT(mc, 268, u8) = 1; } off = 0; } if (want && !off) off = mc, DXAT(mc, 268, u8) = 0; }
    /* the unseen one goes along: at his feet, facing his way */
    k.x = dv.kx / 4096.f; k.y = -((dv.ky >> 8) + 8) / 16.f; if (led) ; else if (hp > 0) { pix_hero_put(k); put_at = k; u64 body = px_body(), q = body ? px_peek(body + 5784) : 0; if (q) DXAT(q, 0, u8) = !dv.kfacing; } else put_at = pix_hero_at();
    if (!led && hp > 0) hits(c, h, k);
    want_b = dv.kstate == DL1_KS_INHALE || (full_wait && !full) ? 1 : 0; { static int spit; if (dv.events & DL1_E_STAR) spit = 6; if (spit) spit--, want_b = spit > 2; } {      /* off the ground the unseen one jumps along, else Deluxe holds him to its floor */
      static int was, press; int air = dv.kstate == DL1_KS_JUMP || dv.kstate == DL1_KS_FALL || dv.kstate == DL1_KS_FLY || dv.kstate == DL1_KS_FULLAIR || dv.kstate == DL1_KS_EXHALE; if (air && (!was || (press <= 0 && low))) press = 5; was = air; want_a = press > 0 && press--; want_up = !air; }
    pix_hide_kirby(1); pix_begin(c); if (dv.lcd_on) for (int i = 0; i < dv.ngroup; i++) if (dv.group[i].kind != DL1_K_BOSS) thing(&dv.group[i], k.z + i * .01f); pix_end(c);
    if (dv.kstate != state_ || frames % 120 == 0) { static int n; if (n++ < 600) api->log("dl1: %d state %d at %d %d, feet on ground %d, things %d, health %d (Deluxe %d), mouth %d, faces lost %d, pix %d us\n", frames, dv.kstate, wm(k.x), wm(k.y), dv.konground, dv.ngroup, dv.health, hp, mouth, pix_stats.lost, (int)(pix_stats.ms * 1000)); state_ = dv.kstate; }
}
/* the controller goes to the original; Deluxe gets what the unseen Kirby needs, and everything while no room runs (menus, pause) */
static int idle; /* the controller was read so often since he last moved: a new room is on its way */ static ImportFn orig_pad; static void pad(Ctx *c, void *u) { u64 st = c->x[0]; int who = DXAT(c->x[1], 0, int); (void)u; orig_pad(c); if (who != 0 && who != 32) return;
    static int last; if (seen_at != last) last = seen_at, idle = 0; else if (idle < 1000) idle++; if (led) return; if (!on || idle > 6) { gb_buttons = 0; return; }
    u64 b = DXAT(st, 8, u64); int x = DXAT(st, 16, int), y = DXAT(st, 20, int); if (!b && !x && !y && who == 32) return;
    static int held; int minus = (b & 0x800) != 0; if (minus && !held) { look = (look + 1) % 3; api->log("dl1: look %d\n", look); } held = minus;
    u8 g = 0; if (b & 1) g |= GB_A; if (b & 0xa) g |= GB_B; if ((b & 0x1000) || x < -12000) g |= GB_LEFT; if ((b & 0x4000) || x > 12000) g |= GB_RIGHT; if ((b & 0x2000) || y > 16000) g |= GB_UP; if ((b & 0x8000) || y < -16000) g |= GB_DOWN;
#ifdef WALK_BOT
    g = bot;
#endif
    gb_buttons = (g & GB_UP) && by_door() && (dv.kstate == DL1_KS_STAND || dv.kstate == DL1_KS_WALK) ? g & ~GB_UP : g;
    u64 out = b & 0x400; if (want_a) out |= 1; if (want_b) out |= 2 | 8; if ((g & GB_UP) && want_up) out |= 0x2000; DXAT(st, 8, u64) = out; DXAT(st, 16, int) = 0; DXAT(st, 20, int) = 0; }
/* Dream Land has no copy abilities: what he catches gives none (enemy +68, copied into the mouth by cf47a8). With one, Deluxe's Auto Swallow would gulp it down at once, and the unseen Kirby would strike with it */
static ImportFn orig_catch; static void caught(Ctx *c, void *u) { u64 q = c->x[0], e = on && q ? dxg_peek(q + 40) : 0; (void)u; if (e) { static int n; if (n++ < 40) api->log("dl1: %d the unseen one catches something, its ability was %d\n", frames, (int)dxg_peek(e + 68)); DXAT(e, 68, int) = 0; } orig_catch(c); }
/* the same for what comes in by another way (items, ability stars): the mouth keeps the abilities of what is in it in two lists (their lengths at +4176 and +4388) */
static void no_ability(u64 m) { if (!m) return; int a = DXAT(m, 4176, int), b = DXAT(m, 4388, int); if (a > 0 || b > 0) { static int n; if (n++ < 40) api->log("dl1: %d %d and %d abilities in his mouth taken out\n", frames, a, b); DXAT(m, 4176, int) = DXAT(m, 4388, int) = 0; } }
/* and where every ability in the end comes from, whatever gave it: e18108 (manager, ability) puts it on. The unseen Kirby gets none; the original one gets the power of his own that goes with it, if there is one */
static ImportFn orig_power; static void power(Ctx *c, void *u) { (void)u;
#ifdef HP_WATCH
    { static int n; if (n++ < 200) api->log("watch: %d ability %d for %llx (his %llx, on %d) from %llx, stage begun %d\n", frames, (int)c->x[1], c->x[0], his_powers, on, c->x[30], fresh); }
#endif
    if (on && idle <= 6 && his_powers && c->x[0] == his_powers && (int)c->x[1] && (int)c->x[1] != RIDE) { int p = pickup_power((int)c->x[1]); static int n; if (n++ < 40) api->log("dl1: %d ability %d refused, his own power %d instead\n", frames, (int)c->x[1], p); if (p != DL1_P_NONE) { if (power_resting()) power_keep(p), api->log("dl1: %d the %s is kept for the next fight\n", frames, power_name[p]); else power_due = p; } return; } orig_power(c); }
__declspec(dllexport) void kirby_mod_main(const KirbyModApi *a) {
    api = a; if (env_no("DL1_WORLD", 0) != 1) return; look = env_no("DL1_LOOK", DL1_LOOK) % 3; rom_ok = read_rom() && dl1_start_world(&dl, rom, sizeof rom); a->log("dl1: the original program %s, look %d\n", rom_ok ? "runs" : "was not found or is another version (DL1_ROM)", look); if (!rom_ok) return;
    pix_start(a); pix_frame = walk; { int n = hits_start(a); a->log("dl1: %d of %d ways to strike\n", n, H_N); }
#ifdef HIT_LOG
    a->hook(DXG + 0xafa178, on_rec, 0, &orig_rec);
#endif
    dl1_sound_start(a->log); a->hook(DXG + 0xdd3250, door, 0, &orig_door); a->hook(DXG + 0xefe554, on_valid, 0, &valid_again); a->hook(DXG + 0xcf47a8, caught, 0, &orig_catch); a->hook(DXG + 0xe18108, power, 0, &orig_power); a->log("dl1: controller %d, stage %d\n", a->hook(DXG + 0x110a6a0, pad, 0, &orig_pad), a->hook(DXG + 0x10f0354, stage, 0, &orig_stage)); }
