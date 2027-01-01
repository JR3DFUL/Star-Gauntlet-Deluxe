/* dl2_walk.c - the original Kirby of Kirby's Dream Land 2 (Game Boy, 1995) in the 3D world of Kirby's Return to Dream Land Deluxe. Made from dl1_walk.c of the 1992 one and works the same way:
   the original program moves him (src/dl2.c, src/dl2_ground.c, from the player's own copy of the game); the ground under him is Deluxe's (dx_ground.c); he is drawn as a flat picture, a slab or voxels (src_dx/pix.c).
   Deluxe's own Kirby is not seen but goes along at the same place: the camera, doors, items, touches and Deluxe's enemies keep working through him.
     - inhaling: while the original Kirby breathes in, the unseen one does too; what he catches lands in the original's mouth; when that one spits or swallows, so does he.
     - what the caught one carries gives the original the matching one of his own seven abilities when he swallows it, as in his own game; the same with abilities that Deluxe gives in another way (items, the stands of a rest room).
     - in a rest room one of his friends waits (dl2_friend.c): Rick, Kine or Coo.
     - a blow the unseen one takes goes through the original's own hurt routine; health is Deluxe's.
   Minus switches the look, X lets go of the ability (the original's SELECT). Env: DL2_WORLD=1, DL2_ROM, DL2_LOOK, DL2_POWER (the ability he carries). Own code; nothing of either game is in this file. */
#include "../src/dl2.h"
#ifndef PIX_C
#define PIX_C "../src_dx/pix.c"
#endif
#include PIX_C
#include "dx_ground.c"
#include "dl2_snd.c"
#ifndef DL2_LOOK
#define DL2_LOOK 2
#endif
int _fltused; void *memset(void *d, int c, u64 n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; } void *memcpy(void *d, const void *s, u64 n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }
__declspec(dllimport) u32 GetFileSize(void *, u32 *); __declspec(dllimport) int WriteFile(void *, const void *, u32, u32 *, void *);
static const KirbyModApi *api; static int wm(f32 v) { return (int)(v * 1000); }
static Dl2 dl; static Dl2View dv; static u8 rom[524288]; static int rom_ok, on, look = 2, frames, seen_at; static u8 gb_buttons; static u64 grid_was; static PixV3 put_at; static int hp_was, mouth_was, want_a, want_b, want_up, want_down, full_wait;
__declspec(dllimport) int SetEnvironmentVariableA(const char *, const char *);
#include "../src/dl2_powers.h"
#include "../src/dl_shades.h"
static int power_due = DL2_P_NONE, power_had = DL2_P_NONE, catch_power = DL2_P_NONE;
#define HP(h) DXAT(DXAT(h, 592, u64), 0, int)
#define HP_MAX(h) DXAT(DXAT(h, 592, u64), 4, int)
#include "dl2_hits.c"
static s32 px_of(f32 v) { return (s32)(v * 4096.f); }      /* blocks -> 1/256 pixel */
/* the way to the Lor Starcutter: Kirby rides on Landia (Deluxe's "ability" 27). Deluxe leads and the controller is Landia's; the original stands on her back: under his feet, wherever they are, is ground */
#define RIDE 27
static int ride, held; static f32 ride_y;
static void land(void *u, s32 bx, s32 by, Dl2Ground *g) { (void)u; if (ride || held == 2) { s32 v = (s32)(ride_y * 16 + 64.5f) - 64, top = v - (-by - 1) * 16; if (top <= 0) return; g->solid = 1; g->top_l = g->top_r = (s8)(top > 16 ? 16 : top); return; } DxCell c = dxg_cell(bx, -by - 1); if (bx < 0 || (dxg_grid && bx >= dxg_w)) { g->solid = 1; g->top_l = g->top_r = 16; return; }      /* the room's ends */
    g->water = (u8)c.water; if (!c.land) return; g->top_l = (s8)(c.tl * 16 + .5f); g->top_r = (s8)(c.tr * 16 + .5f); g->bot_l = (s8)(c.bl * 16 + .5f); g->bot_r = (s8)(c.br * 16 + .5f); if (c.kind) g->oneway = c.ladder ? 2 : (u8)c.kind; else g->solid = 1; }      /* Dream Land has no ladders: where one leads down through a floor, DOWN drops him through it */
static int env_no(const char *n, int d) { char b[16]; u32 k = GetEnvironmentVariableA(n, b, 16); return k && k < 16 && b[0] >= '0' && b[0] <= '9' ? b[0] - '0' : d; }
static int read_rom(void) { char p[300]; u32 k = GetEnvironmentVariableA("DL2_ROM", p, 300), n = 0; if (!k || k >= 300) return 0; void *f = CreateFileA(p, 0x80000000u, 1, 0, 3, 0, 0); if (f == (void *)-1) return 0; int ok = GetFileSize(f, 0) == sizeof rom && ReadFile(f, rom, sizeof rom, &n, 0) && n == sizeof rom; CloseHandle(f); return ok; }

/* the original's sprites of one thing, put together as the hardware does: further left is in front, then the lower number */
static void thing(const Dl2Group *g, f32 z) {
    enum { N = 96 }; static u8 b[N * N]; int w = g->maxx - g->minx, h = g->maxy - g->miny, key[DL2_MAXCELL], ord[DL2_MAXCELL]; if (w < 1 || h < 1 || w > N || h > N) return; memset(b, 0, (u64)(w * h));
    for (int i = 0; i < g->ncell; i++) { int k = (g->cell[i].dx + 256) * 64 + g->cell[i].oam, j = i; while (j && key[j - 1] < k) key[j] = key[j - 1], ord[j] = ord[j - 1], j--; key[j] = k; ord[j] = i; }
    for (int n = 0; n < g->ncell; n++) { const Dl2Cell *q = &g->cell[ord[n]]; for (int i = 0; i < 64; i++) if (q->px[i]) b[(q->dy + i / 8 - g->miny) * w + q->dx + i % 8 - g->minx] = (u8)(q->pal * 3 + q->px[i]); }
    static const u32 SHADES[4][4] = DL_SHADE_ROWS; static int pal_n, pal_t; if (pal_t++ % 60 == 0) pal_n = env_no("DL1_PALETTE", 0) & 3; const u32 *SHADE = SHADES[pal_n]; u32 pal[7] = {0}; for (int p = 0; p < 2; p++) for (int i = 1; i < 4; i++) pal[p * 3 + i] = SHADE[dv.obp[p][i] & 3];
    PixThing t = {0}; t.px = b; t.w = w; t.h = h; t.pal = pal; t.ncol = 7; t.at = (PixV3){(g->x / 256.f + (g->minx + g->maxx) * .5f) / 16, -((g->y >> 8) + g->maxy) / 16.f, z};      /* heights in whole pixels, as the original shows them */ t.scale = 1 / 16.f; t.look = look; t.thick = 4; pix_draw(1 + g->slot, &t);
#ifdef WALK_DUMP      /* test only: where he should be on the screen and what he should look like, for a script that measures the pictures */
    if (g->kind == DL2_K_KIRBY && w <= 32 && h <= 32 && frames % 4 == 0) { static struct { int frame, x, y, x2, y2, w, h, look; u8 shade[1024]; } o; static void *f; f32 x, y, x2, y2; u32 n; PixV3 a = {t.at.x - w / 32.f, t.at.y + h / 16.f, z}, e = {t.at.x + w / 32.f, t.at.y, z}; if (!f) f = CreateFileA("C:\\Games\\StarAllies\\dev\\out\\walk.bin", 0x40000000u, 1, 0, 2, 0, 0);
        if (pix_screen(a, &x, &y) && pix_screen(e, &x2, &y2)) { o.frame = frames; o.x = wm(x); o.y = wm(y); o.x2 = wm(x2); o.y2 = wm(y2); o.w = w; o.h = h; o.look = look; for (int i = 0; i < w * h; i++) o.shade[i] = b[i] ? (u8)(1 + (dv.obp[(b[i] - 1) / 3][(b[i] - 1) % 3 + 1] & 3)) : 0; WriteFile(f, &o, sizeof o, &n, 0); } }
#endif
}

/* a scene of Deluxe's leads its Kirby itself (Hero.BossDemoCtrl, startBossDemoModeNormal 76aae8 to endBossDemoMode 76ab10: the way to a boss, its entrance): then he is let go, and the original walks after him */
/* When he is not the player's to move. The game says it itself: the scene of a boss (Hero.BossDemoCtrl), the controls switched off for him (Hero.Hid +356, Hero.Manager.setHidDisable: scenes, and the fights of Star Allies), and what his
   states tell of themselves (Hero.StateChecker, player +576): isDemo 53 (through a door, into and out of a room, a talk, the clerk), isCannon.. 21 23 24 25, isEaten 77, isWarpStarReady 78, isChallengeDoorWait 80, isVomited 81,
   isUnlockLvMapDoorReady 92, isEnterChallengeDoor 95, isFestivalDance 132. 1: the original walks after him; 2: his ground is switched off too (Hero.MapColl +268, not by us): he is carried or thrown, and the original is where he is, every step */
static int in_star; static u64 map_off; static int thru_on; static int led_by_deluxe(u64 h) {
    static const u8 leads[] = {53, 21, 23, 24, 25, 77, 78, 80, 81, 92, 95, 132}; u64 m = dxg_peek(dxg_peek(h) + 384), q = dxg_peek(h + 400), s = dxg_peek(h + 576), mc = dxg_peek(h + 368); int yes = (m && DXAT(m, 648, u8)) || (q && DXAT(q, 356, u8)); if (s) for (u32 i = 0; i < sizeof leads; i++) yes |= DXAT(s, leads[i], u8) != 0;
    return !yes ? 0 : mc && !DXAT(mc, 268, u8) && map_off != mc ? 2 : 1; }
static int last_fight, dying /* Deluxe's health is at 0: the original dies its own death, wherever Deluxe takes its own Kirby meanwhile */; static int led, leaving /* he goes through a door, and the original does what it does there */, gone /* he is through it, and Deluxe has not changed the room yet: he is not to be seen */, door_up = -100 /* when Up went to a door */, spat_due /* the original has spat at a door; the unseen one still has it in his mouth */;
static int open_door(void) { u64 h = pix_hero(), a = h ? dxg_peek(h + 1120) : 0, d = h ? dxg_peek(dxg_peek(h) + 152) : 0; return a && DXAT(a, 8, u8) && d && (DXAT(d, 16, u8) & 1); }      /* a door to walk through, no challenge and no level */
static int at_door(void) { u64 h = pix_hero(), a = h ? dxg_peek(h + 1120) : 0, d = h ? dxg_peek(dxg_peek(h) + 152) : 0; return a && ((DXAT(a, 8, u8) && d && (DXAT(d, 16, u8) & 1)) || DXAT(a, 33, u8) || DXAT(a, 64, u8) || (DXAT(a, 96, u8) && !DXAT(a, 97, u8))); }
/* the title screen is a small room with a Kirby too: nothing is touched before a stage begins (10f0354; the title does not go through it) */
static ImportFn orig_stage; static int wait_due /* a room has begun: whose turn is it to wait there */; static int begun, fresh /* a stage has begun: he starts where Deluxe puts him, however near that is to where he was */; static void stage(Ctx *c, void *u) { (void)u; begun = 1; fresh = 1; wait_due = 1; SetEnvironmentVariableA("STAR_FLOOR", 0); orig_stage(c); }
/* What Up means where he stands. Before each step the game looks what is there (e807a0, player +1120): a door +8 (open: component +152 -> +16), one of a challenge +33, of a level +64, of a side room +96 (not +97); while its Kirby stands, also
   Magolor +8 and the mask clerk +9 (player +1136, the signs above them). These are its own answers, no places of ours. Then Up is Deluxe's alone; otherwise it is the original's alone */
static int up_taken(void) { u64 h = pix_hero(), a = h ? dxg_peek(h + 1120) : 0, b = h ? dxg_peek(h + 1136) : 0, d = h ? dxg_peek(dxg_peek(h) + 152) : 0; return (a && ((DXAT(a, 8, u8) && d && (DXAT(d, 16, u8) & 1)) || DXAT(a, 33, u8) || DXAT(a, 64, u8) || (DXAT(a, 96, u8) && !DXAT(a, 97, u8)))) || (b && (DXAT(b, 8, u8) || DXAT(b, 9, u8))); }
static ImportFn orig_door; static f32 door_x, door_y; static int door_at = -100; static void door(Ctx *c, void *u) { (void)u; u64 d = c->x[0]; orig_door(c); if (!on || !d) return;      /* only for the log: where the next door is */
    for (int i = 376; i <= 384; i += 8) { u64 q = dxg_peek(d + i), v = q ? dxg_peek(q + 88) : 0; union { u32 u; f32 f; } x = {(u32)v}, y = {(u32)(v >> 32)}; f32 a = x.f - put_at.x, b = y.f - put_at.y; if (v && a > -1 && a < 1 && b > -1 && b < 1) door_x = a, door_y = b, door_at = frames; } }
static u8 bot; static int by_door(void) { return up_taken() && (at_door() ? dl.asks : dv.konground); }      /* at a door the original's own state says whether he would take it, standing, falling or puffed up; talks are Deluxe's and need him on the ground */
static ImportFn valid_again; static void on_valid(Ctx *c, void *u) { (void)u; valid_again(c); }
static void no_ability(u64 m); static u64 his_powers, his_mouth;      /* the unseen Kirby's ability manager and what he has in his mouth */
#ifdef HP_WATCH
#include "hp_watch.h"
#endif
/* what the last step has left to be drawn: 0 nothing new, 1 him, 2 only that nothing of him is there. The picture comes once, however many steps the game has made since the last one */
static int draw_due; static u64 draw_hero; static PixV3 draw_at; static void walk(Ctx *c);
#include "../src/dl2_friends.h"
#include "dl2_friend.c"
static u64 scene_now, scene_drawn; static int walked;      /* the stage whose steps are being made, the one last drawn (before its first picture nobody in it is known), and his steps since the last picture */
static void draw(Ctx *c) {
    u64 h = pix_hero(); if (!walked && (h != draw_hero || scene_now != scene_drawn)) walk(c); walked = 0; scene_drawn = scene_now;      /* the first picture of a room, where he is found: his first step is made here */
    if (!draw_due || h != draw_hero) return; if (draw_due == 2) { pix_hide_kirby(0); pix_begin(c); pix_end(c); draw_due = 0; return; }
    PixV3 k = draw_at; pix_hide_kirby(1); pix_begin(c); if (!(dying && last_fight == DL2_F_LOST_OVER) && dv.lcd_on && !(held && !DXAT(h, 159, u8) /* the game hides him (Hero.setVisibility) */)) for (int i = 0; i < dv.ngroup; i++) if (dv.group[i].kind != DL2_K_BOSS && !(dv.group[i].kind == DL2_K_KIRBY && (gone || (leaving && !dl.leave && dl.whole)))) thing(&dv.group[i], k.z + i * .01f); wait_draw(k.z); pix_end(c); }
/* a step of the game and its end (its stage's own functions for that): his step belongs to it. In a pause the game may end steps it has not made: then he makes none either */
static int made; static ImportFn orig_make; static void make(Ctx *c, void *u) { (void)u; made = 1; orig_make(c); }
static ImportFn orig_step; static void step(Ctx *c, void *u) { int yes = made; (void)u; made = 0; scene_now = c->x[0]; orig_step(c); if (!yes || !pix_hero() || scene_now != scene_drawn) return; u64 k0[31]; for (int i = 0; i < 31; i++) k0[i] = c->x[i]; walk(c); walked++; for (int i = 0; i < 31; i++) c->x[i] = k0[i]; }
static void walk(Ctx *c) { draw_due = 0;
    static u8 state_; seen_at++; frames++; u64 h = pix_hero(); int ground_ok = dxg_frame(h ? dxg_peek(h) : 0); { static int was = -1, now; now = (h != 0) | ground_ok << 1; if (now != was) { u64 ctx = h ? dxg_peek(h) : 0, man = dxg_peek(ctx + 280); api->log("dl2: frame %d, Kirby %s, ground %s (%d x %d; %d%d%d)\n", seen_at, h ? "there" : "not there", ground_ok ? "there" : "not there", dxg_w, dxg_h, ctx != 0, man != 0, dxg_peek(man + 16) != 0); was = now; } }
#ifdef WALK_SPY      /* test only: what Deluxe does with its own Kirby */
    if (h && begun) { PixV3 q = pix_hero_at(); u64 m = dxg_peek(dxg_peek(h) + 384); static PixV3 l; if (frames % 60 == 0 || q.x - l.x > .5f || q.x - l.x < -.5f) api->log("spy: %d Kirby %d %d %d, health %d, demo %x, boss %d health %d, grid %p\n", frames, wm(q.x), wm(q.y), wm(q.z), HP(h), m ? DXAT(m, 648, u32) : 0, px_boss != 0, px_boss ? DXAT(px_boss, 1032, u64) ? *(int *)DXAT(px_boss, 1032, u64) : -1 : -1, (void *)dxg_grid); l = q; } on = 0; return;
#endif
    { static u64 who; if (h && who && h != who) fresh = 1; if (h) who = h; }
    if (!rom_ok || !h || !begun) return; if (fresh && ground_ok) fresh = on = 0; { int d = on && !ride && grid_was == dxg_grid && HP(h) <= 0 && (dying || hp_was > 0); if (d != dying) api->log("dl2: %d %s\n", frames, d ? "he dies the original's own death" : "his death is over, he starts anew"); if (dying && !d) on = 0; dying = d; if (d) leaving = 0; } PixV3 k = pix_hero_at(); int low = on && put_at.y - k.y > .15f; if (!ground_ok) { on = 0; draw_due = 2; draw_hero = h; return; }
    if (on && frames % 10 == 0 && (k.y - put_at.y > .1f || put_at.y - k.y > .1f)) { static int n; if (n++ < 60) api->log("dl2: %d the unseen one is at %d %d instead of %d %d\n", frames, wm(k.x), wm(k.y), wm(put_at.x), wm(put_at.y)); }
    { int was = led; { u64 q = dxg_peek(h + 544); int r = q && (int)dxg_peek(q + 48) == RIDE; if (r != ride) api->log("dl2: %d %s\n", frames, r ? "up onto Landia" : "down from Landia"), on = 0; ride = r; ride_y = k.y; } { int now = dying ? 0 : led_by_deluxe(h); { if (now && !held && on && frames - door_up < 30 && at_door() && (dl.whole = open_door(), dl2_world_door(&dl))) leaving = 1, spat_due = dv.kstate == DL2_KS_FULL || dv.kstate == DL2_KS_FULLAIR, api->log("dl2: %d through a door, state %d: the original's own door action\n", frames, dv.kstate); if (leaving && (!dl.leave || !now)) leaving = 0, gone = now && dl.whole, api->log("dl2: %d the door action is over, state %d\n", frames, dv.kstate); if (!now) gone = 0; if (leaving) now = 1; } f32 ax = k.x - dv.kx / 4096.f, ay = k.y + (dv.ky / 256.f + 8) / 16; if (!leaving && !dying && now != held && (now == 2 || held == 2 || (now ? !dv.konground : ax > .3f || ax < -.3f || ay > .3f || ay < -.3f))) on = 0;      /* carried, let go, or led away out of the air: he starts anew where the other one is */ if (now != held && now == 2) api->log("dl2: %d he is carried, at %d %d\n", frames, wm(k.x), wm(k.y)); held = now; } led = held || ride; if (frames % 64 == 1) in_star = env_no("OLD_HELD", 0) == 1; if (led != was) api->log("dl2: %d Deluxe %s, Kirby at %d %d\n", frames, led ? "leads Kirby itself" : "lets Kirby go again", wm(k.x), wm(k.y)); if (led || was) put_at = k; }
    if (ride || held == 2) { gb_buttons = 0; if (on && HP(h) > 0) dl2_world_put(&dl, px_of(k.x), px_of(-k.y)); put_at = k; }
    else if (led) { f32 a = k.x - dv.kx / 4096.f, b = k.y + (dv.ky / 256.f + 7) / 16; if (leaving) { int s = (int)(a * 16 + (a < 0 ? -.5f : .5f)); if (s) dl2_world_shift(&dl, s, 0); /* the game draws him to the middle of the door meanwhile */ } gb_buttons = leaving || gone ? 0 : a > .2f ? GB_RIGHT : a < -.2f ? GB_LEFT : 0; if (a > 2 || a < -2 || b > 2 || b < -2) on = 0; }
    if (dying) gb_buttons = 0; if (on && !led && !ride && !dying) {      /* walls and ceilings that are not in the ground (Deluxe's edges of an arena): it holds the unseen one there, so the original stands there too */
        static int wx, wy; f32 a = k.x - put_at.x, b = k.y - put_at.y; int px = 0, py = 0; wx = (a > .06f || a < -.06f) && a < 1.5f && a > -1.5f ? wx + 1 : 0; wy = b < -.06f && b > -1.5f && !dv.konground && !dxg_cell((int)k.x, (int)(k.y - .1f)).land ? wy + 1 : 0;
        if (wx > 1) px = (int)(a * 16 + (a < 0 ? -.5f : .5f)), put_at.x = k.x; if (wy > 5) py = (int)(-b * 16 + .5f), put_at.y = k.y; if (px || py) { dl2_world_shift(&dl, px, py); static int n; if (n++ < 40) api->log("dl2: %d Deluxe holds him back by %d %d\n", frames, px, py); } }
    f32 dx = k.x - put_at.x, dy = k.y - put_at.y; int moved = !dying && (dx > 1.5f || dx < -1.5f || dy > 1.5f || dy < -1.5f);
    if (on && moved && grid_was == dxg_grid && hp_was > 0 && HP(h) > 0) { api->log("dl2: %d moved with the room, by %d %d to %d %d\n", frames, wm(dx), wm(dy), wm(k.x), wm(k.y)); dl2_world_shift(&dl, (s32)(dx * 16 + (dx < 0 ? -.5f : .5f)), -(s32)(dy * 16 + (dy < 0 ? -.5f : .5f))); put_at = k; moved = 0; }
    if (!on || grid_was != dxg_grid || moved) {      /* a new room, a door, a new life: Deluxe has put him somewhere */
        api->log("dl2: %d Kirby stands at %d %d (room %d x %d, %s)\n", frames, wm(k.x), wm(k.y), dxg_w, dxg_h, !on ? "start" : moved ? "carried there" : "new room"); dl2_world(&dl, land, 0); { int kept = power_kept(); dl2_world_put(&dl, px_of(k.x), px_of(-k.y)); power_due = DL2_P_NONE; if (kept != power_had) power_had = dl2_power(&dl); } friend_enter(h); if (power_kept() != DL2_P_NONE && power_kept() != dl2_power(&dl)) power_due = power_kept(); on = 1; grid_was = dxg_grid; put_at = k; hp_was = HP(h); mouth_was = 0; }
#ifdef HP_WATCH
    hw_look(c, DXAT(h, 592, u64));
#endif
    friend_guard(h); int hp = HP(h), top = HP_MAX(h), blow = 0 /* his own blow takes this much in the next step: it comes on top of his share, else it would be taken twice and he could die before Deluxe's does */; static int took = -9; if (hp < hp_was && hp > 0 && (unsigned)(frames - took) > 2 /* the rest of a blow he has just taken: the fights take it a step after Deluxe's own part */ && dl2_world_guard(&dl)) { static int n; if (n++ < 40) api->log("dl2: %d the blow does nothing to him now (%d to %d)\n", frames, hp_was, hp); HP(h) = hp = hp_was; }      /* the original's rule for Burning and Stone */ if (hp < hp_was && hp > 0) { int r = dl2_world_hurt(&dl, 2, pix_hero_right()); if (r) blow = 2, took = friend_hit = frames; api->log("dl2: %d hurt by Deluxe, %d to %d: %d\n", frames, hp_was, hp, r); } if (hp <= 0 && hp_was > 0) dl.hurt_right = pix_hero_right(), dl2_world_health(&dl, 0), api->log("dl2: %d no health left\n", frames);
    if (friend_down) dl2_friend_lose(&dl, pix_hero_right()); else if (hp > 0 && top > 0 && !friend_soon) { int n = (hp * 12 + top - 1) / top + blow; if (dv.health != n && dv.health) dl2_world_health(&dl, n < 1 ? 1 : n); } hp_was = hp;
    /* his mouth: what the unseen Kirby has caught */
    u64 m = his_mouth = dxg_peek(h + 528); int mouth = m ? (int)dxg_peek(m + 40) : 0; int full = dv.kstate == DL2_KS_FULL || dv.kstate == DL2_KS_FULLAIR;
    { u64 q = his_powers = dxg_peek(h + 544); static int had; int now = q ? (int)dxg_peek(q + 48) : 0; if (now != had) api->log("dl2: %d the unseen one's ability: %d\n", frames, now); if (now && now != RIDE && !led && !DXAT(q, 52, u8) && !DXAT(q, 112, u8)) { int p = pickup_power(now); if (p >= 0 && p != DL2_P_NONE) power_due = p; DXAT(q, 112, u8) = 1; DXAT(q, 116, int) = 0; DXAT(q, 120, u8) = 0; } /* Hero.AbilityManager.clearAbility 76a9c4 */ had = now; }
    no_ability(m); if (mouth != mouth_was) api->log("dl2: %d his mouth: %d\n", frames, mouth);
    if (mouth && !mouth_was) full_wait = 40, api->log("dl2: %d Deluxe's Kirby has something in his mouth (%d)\n", frames, mouth); if (!mouth) full_wait = spat_due = 0; if (spat_due) full_wait = 0; mouth_was = mouth;
    if (full_wait && !full) { full_wait--; s32 side = dv.kfacing ? -10 * 256 : 10 * 256; int r = dl2_world_offer(&dl, 1, dv.kx + side, dv.ky, 4 * 256, 4 * 256, catch_power); if (r == 2) full_wait = 0; }
    if (dv.events & DL2_E_INHALE) api->log("dl2: %d the original's mouth is full, what is in it gives %s\n", frames, catch_power < 0 ? "nothing" : power_name[catch_power]), catch_power = DL2_P_NONE; if (!mouth && !full && !full_wait && !dl2_world_breath(&dl)) catch_power = DL2_P_NONE;
#ifndef BOT_AT
#define BOT_AT 24.5f
#endif
#ifdef WALK_BOT      /* test only: through the ship's door by his place, not by time; then up to the boss, breathe in, spit, again */
    if (!led) { static int t, near; f32 x = dv.kx / 4096.f, go = dxg_w == 112 ? 42.45f : BOT_AT; t++; if (dxg_w != 112 && t % 900 > 700) go = 22.5f;
        static int dir = 1, still, turns; static f32 best, low_y; if (dxg_w != 112 && put_at.y > 5) { if ((put_at.x - best) * dir > .3f) best = put_at.x, still = 0; else still++; if (still > 50) dir = -dir, still = 0, best = put_at.x, turns++; if (put_at.y < low_y - .5f || put_at.y > low_y + 6) low_y = put_at.y, turns = 0; go = x + 5 * dir; }      /* the way down to him, from wall to wall */ f32 d = go - x; int fullm = dv.kstate == DL2_KS_FULL || dv.kstate == DL2_KS_FULLAIR; bot = 0;
        if (d > .25f) bot = GB_RIGHT, near = 0; else if (d < -.25f) bot = GB_LEFT, near = 0; else { near++; if (dxg_w == 112) bot = near > 30 && near % 90 < 8 ? GB_UP : 0; else if (dv.kfacing) bot = GB_RIGHT; else bot = fullm ? (t % 40 < 5 ? GB_B : 0) : t % 200 < 150 ? GB_B : t % 200 > 180 && t % 200 < 186 ? GB_A : 0; }
        if (dxg_w != 112 && put_at.y > 5 && turns >= 2 && t % 40 < 6) bot = GB_DOWN;      /* nothing but the way through a thin floor left */
        static int hp0; int bh = px_boss && DXAT(px_boss, 1032, u64) ? *(int *)DXAT(px_boss, 1032, u64) : -1; if (bh != hp0) api->log("dl2: %d Deluxe's Whispy has %d\n", frames, bh); hp0 = bh; }
    gb_buttons = (bot & GB_UP) && by_door() ? bot & ~GB_UP : bot;
#endif
    wait_step(h); int fight = last_fight = dl2_step(&dl, gb_buttons, &dv); friend_step(c, h); hp = hp_was = HP(h); { static s16 pcm[2 * 1024]; int n = dl2_audio(&dl, pcm, 1024); if (n > 0) dl2_sound(pcm, n);
#ifdef SND_LOG
        static int k, bytes, sf; bytes += n; sf += dv.nsfx; for (int i = 0; i < dv.nsfx; i++) { static int m; if (m++ < 200) api->log("snd: %d the original starts sound %d, he is in state %d\n", frames, dv.sfx[i], dv.kstate); } if (++k % 300 == 0) { api->log("snd: %d in 300 steps %d samples, loudest %d of 32768, ran dry %d times, too many %d, %d sounds started\n", frames, bytes, ds_peak, ds_gaps, ds_over, sf); bytes = sf = 0; ds_peak = 0; }
#endif
        }
#ifdef TEST_POWER      /* test only: another one every so many frames */
    if (!led && frames % TEST_POWER == 0) power_due = frames / TEST_POWER % DL2_POWERS;
#endif
    if (!led && power_due != DL2_P_NONE) dl2_give(&dl, power_due), power_due = DL2_P_NONE;      /* he takes it as soon as he stands with an empty mouth */
    { int now = dl2_power(&dl); if (now != power_had) { api->log("dl2: %d his ability: %s\n", frames, now < 0 ? "none" : power_name[now]); power_keep(now); power_had = now; } }
    if (fight == DL2_F_LOST_OVER && hp > 0) dl2_world_put(&dl, px_of(k.x), px_of(-k.y));
    /* he drops through a floor that carries only from above: Deluxe's own switch for that (Hero.MapColl.setDetectSettingPassThroughLandAlways, 76d908: its map contact +270) lets the unseen one through as well */
    { u64 mc = dxg_peek(h + 368); int want = dl.thru && !led && !dying; if (mc && (want || thru_on)) DXAT(mc, 270, u8) = (u8)want; if (want != thru_on) { static int n; if (n++ < 40) api->log("dl2: %d through the floor: %d (%d)\n", frames, want, mc != 0); } thru_on = want; }
    /* off the ground the original is alone with the air: Deluxe's own switch (Hero.MapColl.setValid, 76d998: +268, and efe554 when it comes on again) keeps the unseen one from standing on its floor meanwhile */
    /* a fight in the air has a lowest place (STAR_FLOOR, told by the fight's module): no ground, he only gets no lower, as in the original of such a fight */
    if (!led && hp > 0) { char t[12]; u32 n = GetEnvironmentVariableA("STAR_FLOOR", t, 12); if (n && n < 12) { int v = 0, u; for (u32 i = 0; i < n; i++) v = v * 10 + t[i] - '0'; u = (int)((v * .001f + ((dv.ky >> 8) + 7) / 16.f) * 16 + .9f); if (u > 0 && u < 400) { dl2_world_shift(&dl, 0, -u); dv.ky -= u * 256; for (int i = 0; i < dv.ngroup; i++) if (dv.group[i].kind == DL2_K_KIRBY) dv.group[i].y -= u * 256; } } }
    { u64 mc = dxg_peek(h + 368); int want = mc && !led && hp > 0 && !dv.konground; if (map_off && (map_off != mc || !want)) { if (map_off == mc) { u64 k0[31]; for (int i = 0; i < 31; i++) k0[i] = c->x[i]; c->x[0] = mc; valid_again(c); for (int i = 0; i < 31; i++) c->x[i] = k0[i]; DXAT(mc, 268, u8) = 1; } map_off = 0; } if (want && !map_off) map_off = mc, DXAT(mc, 268, u8) = 0; }
    /* the unseen one goes along: at his feet, facing his way */
    k.x = dv.kx / 4096.f; k.y = -((dv.ky >> 8) + 7) / 16.f; if (led) ; else if (hp > 0) { put_at = k; if (dv.konground) put_at.y = dxg_height(k.x, k.y, 1); pix_hero_put(put_at); u64 body = px_body(), q = body ? px_peek(body + 5784) : 0; if (q) DXAT(q, 0, u8) = !dv.kfacing; } else put_at = pix_hero_at();
    /* in the fights of Star Allies who ducks or slides is small, and blows go over him: told by Deluxe's own mark for ducking (Hero.StateChecker.isSquat, +20), since the unseen one only stands */
    if (in_star) { u64 sc = dxg_peek(h + 576); if (sc) DXAT(sc, 20, u8) = led || hp <= 0 ? 0 : dv.kstate == DL2_KS_DUCK; }
    if (dv.events & DL2_E_STAR) star_with = mouth > 0; if (!led && hp > 0) hits(c, h, k);
    want_b = dl2_world_breath(&dl) || (full_wait && !full) ? 1 : 0; if (dv.events & DL2_E_SWALLOWED) want_down = 6, api->log("dl2: %d he has swallowed it\n", frames); else if (want_down) want_down--; { static int spit; if (dv.events & DL2_E_STAR) spit = 6; if (spat_due && !led && !spit && frames % 20 == 0) spit = 6; if (spit) spit--, want_b = spit > 2; } {      /* off the ground the unseen one jumps along, else Deluxe holds him to its floor */
      static int was, press; int air = !dv.konground; if (air && (!was || (press <= 0 && low))) press = 5; was = air; want_a = press > 0 && press--; want_up = !air; }
    draw_due = 1; draw_hero = h; draw_at = k;
    if (dv.kstate != state_ || frames % 120 == 0) { static int n; if (n++ < 600) api->log("dl2: %d state %d at %d %d, feet on ground %d, things %d, health %d (Deluxe %d), mouth %d, faces lost %d, pix %d us\n", frames, dv.kstate, wm(k.x), wm(k.y), dv.konground, dv.ngroup, dv.health, hp, mouth, pix_stats.lost, (int)(pix_stats.ms * 1000)); state_ = dv.kstate; }
}
/* the controller goes to the original; Deluxe gets what the unseen Kirby needs, and everything while no room runs (menus, pause) */
/* Who gets Up. Between two steps the game reads the controller twice; its own Kirby goes by the first read, the original by the last. So it is decided once a step, at the first read, and kept for the others: else one press could reach both, the original flies off and the door begins as well.
   Up that comes at a later read belongs to the next step, also when it is let go again before. For each controller; to: 0 nobody, 1 the original, 2 the game.
   A short press at a door may be over before Deluxe's Kirby, who lands behind the original, can take it: it lasts up to 20 steps, as long as the original stands there and nothing else is pressed. In the original one press is enough */
typedef struct { int step, had, pend, fresh, to, till, at; } UpKey; static UpKey up_key[2];
static int up_for(UpKey *k, int down, int other) {
    if (k->step == seen_at) { if (!down) k->had = 0; else if (!k->had) k->pend = 1; k->fresh = 0; return k->to; }
    int door = by_door(); k->step = seen_at; down |= k->pend; k->pend = 0; k->fresh = down && !k->had; k->had = down; if (k->fresh) k->at = up_taken() ? frames : -9; if (door && frames - k->at < 3) k->till = frames + 20, k->at = -9;      /* in some falls he answers a door only in the step after Up: the press counts as it does there */ if (other) k->till = 0;
    return k->to = door && (down || frames < k->till) ? 2 : down ? 1 : 0; }
static int idle; /* the controller was read so often since he last moved: a new room is on its way */ static ImportFn orig_pad; static void pad(Ctx *c, void *u) { u64 st = c->x[0]; int who = DXAT(c->x[1], 0, int); (void)u; orig_pad(c); if (who != 0 && who != 32) return;
    static int last; if (seen_at != last) last = seen_at, idle = 0; else if (idle < 1000) idle++; static u8 still[2]; UpKey *k = &up_key[who == 32]; if (led || !on || idle > 6) still[who == 32] = GB_A | GB_B | GB_UP, k->step = -1, k->pend = k->to = k->till = 0; if (led || dying) return; if (!on || idle > 6) { gb_buttons = 0; return; }
    u64 b = DXAT(st, 8, u64); int x = DXAT(st, 16, int), y = DXAT(st, 20, int); if (!b && !x && !y && who == 32 && !k->had && !k->pend && !k->to) return;
    static int held; int minus = (b & 0x800) != 0; if (minus && !held) { look = (look + 1) % 3; api->log("dl2: look %d\n", look); } held = minus;
    u8 g = 0; if (b & 1) g |= GB_A; 
#ifndef TEST_POWER
    if (b & (in_star ? 0xc0 : 4)) g |= GB_SELECT;      /* lets go of the ability */
#endif
    if (b & 0xa) g |= GB_B; if ((b & 0x1000) || x < -12000) g |= GB_LEFT; if ((b & 0x4000) || x > 12000) g |= GB_RIGHT; if ((b & 0x2000) || y > 16000) g |= GB_UP; if ((b & 0x8000) || y < -16000) g |= GB_DOWN;
#ifdef WALK_BOT
    g = bot;
#endif
    /* a button still down from a time when the buttons were another's (a talk, a menu, a door) is none for him until it is let go */
    { u8 *q = &still[who == 32]; *q &= g; g &= ~*q; }
    int up = up_for(k, (g & GB_UP) != 0, (g & (GB_LEFT | GB_RIGHT | GB_DOWN | GB_A | GB_B)) != 0) == 2;
    { if (k->fresh && dv.konground && frames - door_at < 3) { u64 h = pix_hero(), a = h ? dxg_peek(h + 1120) : 0, d = h ? dxg_peek(dxg_peek(h) + 152) : 0; api->log("dl2: %d Up on the ground, the door %d %d from him: door here %d, open %d; Up goes to %s\n", frames, wm(door_x), wm(door_y), a ? DXAT(a, 8, u8) : -1, d ? DXAT(d, 16, u8) & 1 : -1, up ? "the game" : "the original"); } }
    gb_buttons = (g & ~GB_UP) | (k->to == 1 ? GB_UP : 0);
    u64 out = b & 0x400; if (in_star) out |= b & 4; /* X: the friend heart of Star Allies (gift.c) */ if (want_a) out |= 1; if (want_b) out |= 2 | 8; if (up) { out |= 0x2000; if (at_door()) door_up = frames; } if (want_down) out |= 0x8000; DXAT(st, 8, u64) = out; DXAT(st, 16, int) = 0; DXAT(st, 20, int) = want_down ? -32767 : 0; }
/* what he catches: Deluxe gets no ability of it (enemy +68, copied into the mouth by cf47a8; with one, its Auto Swallow would gulp it down at once and the unseen Kirby would strike with it). The original gets the matching one of his own when he swallows */
static ImportFn orig_catch; static void caught(Ctx *c, void *u) { u64 q = c->x[0], e = on && q && his_mouth && dxg_peek(q + 80) == his_mouth /* not another player's */ ? dxg_peek(q + 40) : 0; (void)u; if (e) { int a = (int)dxg_peek(e + 68), p = pickup_power(a); if (p != DL2_P_NONE) catch_power = p; static int n; if (n++ < 40) api->log("dl2: %d the unseen one catches something with ability %d, for him %s\n", frames, a, p < 0 ? "nothing" : power_name[p]); DXAT(e, 68, int) = 0; } orig_catch(c); }
/* the same for what comes in by another way (items, ability stars): the mouth keeps the abilities of what is in it in two lists (their lengths at +4176 and +4388, before each length its list of numbers) */
static void no_ability(u64 m) { if (!m) return; int a = DXAT(m, 4176, int), b = DXAT(m, 4388, int); if (a > 0 || b > 0) { static int n; int v = b > 0 && b < 53 ? DXAT(m, 4180, int) : 0; if (pickup_power(v) != DL2_P_NONE) catch_power = pickup_power(v); if (n++ < 40) api->log("dl2: %d %d and %d abilities in his mouth taken out (%d)\n", frames, a, b, v);
#ifdef MOUTH_LOG
    if (n < 6) { for (int i = 3960; i < 4400; i += 4) if (DXAT(m, i, int)) api->log(" +%d:%x", i, DXAT(m, i, int)); api->log("\n"); }
#endif
    DXAT(m, 4176, int) = DXAT(m, 4388, int) = 0; } }
/* and where every ability in the end comes from, whatever gave it: e18108 (manager, ability) puts it on. The unseen Kirby gets none; the original one gets the power of his own that goes with it, if there is one */
static ImportFn orig_power; static void power(Ctx *c, void *u) { (void)u;
#ifdef HP_WATCH
    { static int n; if (n++ < 200) api->log("watch: %d ability %d for %llx (his %llx, on %d) from %llx, stage begun %d\n", frames, (int)c->x[1], c->x[0], his_powers, on, c->x[30], fresh); }
#endif
    if (on && idle <= 6 && his_powers && c->x[0] == his_powers && (int)c->x[1] && (int)c->x[1] != RIDE) { int p = pickup_power((int)c->x[1]); static int n; if (n++ < 40) api->log("dl2: %d ability %d refused, his own %s instead\n", frames, (int)c->x[1], p < 0 ? "nothing" : power_name[p]); if (p != DL2_P_NONE && p != dl2_power(&dl)) power_due = p; return; } orig_power(c); }
/* the sounds of Deluxe's Kirby: he goes along unseen and would jump, breathe in and land a second time to the ear. All his sources lie in one piece (hero+656; 8 to 1304: his own ones, from 1304 on those of the game, which stay), every start goes through 10fcd98, which itself returns without a sound when its source is off */
/* His death. Deluxe silences the room at once (e4d9cc: "_NO_SOUND" on the room's music) and 60 steps later asks the same place for its own tune (efbb90: BGM_NOLP_DEAD1). The original brings its own tune,
   so the second question is the first one again: the room stays silent the way Deluxe does it.
   Its death state (e4d468) counts at +16: at +2708 of the player's parameters it begins to fade out, at +2716 the stage is over. That is 40 steps and more before the original of 1993 and 1995 has fallen out of the picture (287, 288 steps), so the count waits right before the fade until it has */
static ImportFn orig_tune; static void death_tune(Ctx *c, void *u) { (void)u; if (dying && c->x[30] == DXG + 0xefbbf8) c->x[2] = DXG + 0x12c22a1; orig_tune(c); }
static ImportFn orig_dying; static void death_state(Ctx *c, void *u) { (void)u; static int waits; u64 s = c->x[0], h = dxg_peek(s + 8);
    if (h && h == px_hero && dying && last_fight == DL2_F_LOST) { u64 q = dxg_peek(h + 200); u32 lim = q ? (u32)dxg_peek(q + 2708) : 0, *n = &DXAT(s, 16, u32); if (lim > 2 && *n + 1 >= lim && *n < lim && waits < 400) { if (!waits) api->log("dl2: %d Deluxe waits at %d for the end of his death\n", frames, (int)*n); waits++; *n = lim - 2; } }
    else if (!dying) waits = 0; else if (waits) api->log("dl2: %d his death is over, Deluxe has waited %d steps\n", frames, waits), waits = 0;
    orig_dying(c); }
static int dead_sound(u64 name) { return dxg_peek(name) == 0x5f6f7265485f4553ull && (dxg_peek(name + 8) & 0xffffffffffull) == 0x64616544; }      /* SE_Hero_Dead */
static ImportFn orig_se; static void his_sound(Ctx *c, void *u) { (void)u; u64 h = px_hero, b = h ? dxg_peek(h + 656) : 0, r = c->x[0]; int his = b && ((r >= b + 8 && r < b + 1304) || (r == b + 1304 && dead_sound(c->x[2]))) /* his death's sound is one of the game's sources */, no = his && on && !ride && idle <= 6;      /* on Landia: Deluxe's, the original has nothing of that */
#ifdef SND_LOG
    static int n; if (n++ < 600) api->log("se: %d %s source %d, asked from %x, the original's own Kirby %s, state %d: %s\n", frames, his ? "KIRBY'S" : "another's", b && r >= b && r < b + 2000 ? (int)(r - b) : -1, (u32)(c->x[30] - DXG), on ? "walks" : "is off", dv.kstate, no ? "silent" : "heard");
#endif
    if (no && r == b + 1304) api->log("dl2: %d Deluxe's own death sound left out\n", frames);
    if (!no) orig_se(c); }
/* the hub, behind all modules, asks for every model that goes on a list: is it the Kirby who is not to be seen */
__declspec(dllexport) int star_hides(u64 g) { px_pass = 1; if (!g || pix_hero_shown) return 0; u64 m = px_body(); return m && g >= m && g < m + 0x20000; }
/* the hub calls this inside the game's own step, before another Kirby is chosen in the middle of a room (c = 0: between two rooms, nothing of the old one is there any more): Deluxe's gets back what was changed about him. When the module comes on again the original starts where that one stands (on = 0) */
__declspec(dllexport) void star_leave(Ctx *c) {
    u64 h = c ? pix_hero() : 0, mc = h ? dxg_peek(h + 368) : 0, o = h ? hit_body(h) : 0; u64 k0[31]; if (c) for (int i = 0; i < 31; i++) k0[i] = c->x[i];
    for (u32 p = 0; p < sizeof hit_part_on / sizeof *hit_part_on; p++) { if (hit_part_on[p] && o) hcall(c, H_CLEAR, 2, (u64[]){o, (u64)p}); hit_part_on[p] = 0; }
    if (mc && map_off == mc) { c->x[0] = mc; valid_again(c); DXAT(mc, 268, u8) = 1; } if (mc && thru_on) DXAT(mc, 270, u8) = 0; if (c) for (int i = 0; i < 31; i++) c->x[i] = k0[i];
    api->log("dl2: %d he leaves, at %d %d\n", frames, h ? wm(pix_hero_at().x) : 0, h ? wm(pix_hero_at().y) : 0); map_off = 0; thru_on = on = led = held = ride = leaving = gone = spat_due = want_a = want_b = want_up = full_wait = mouth_was = waiting = friend_down = friend_soon = 0; if (!c) wait_due = 1; gb_buttons = 0; pix_hide_kirby(0); px_hero = 0; }
__declspec(dllexport) void kirby_mod_main(const KirbyModApi *a) {
    api = a; if (env_no("DL2_WORLD", 0) != 1) return; look = env_no("DL2_LOOK", DL2_LOOK) % 3; rom_ok = read_rom() && dl2_start_world(&dl, rom, sizeof rom); a->log("dl2: the original program %s, look %d\n", rom_ok ? "runs" : "was not found or is another version (DL2_ROM)", look); if (!rom_ok) return;
    pix_start(a); pix_frame = draw; a->log("dl2: goes by the game's steps %d %d\n", a->hook(DXG + 0x10255ac, make, 0, &orig_make) != 0, a->hook(DXG + 0x1025604, step, 0, &orig_step) != 0); { int n = hits_start(a); a->log("dl2: %d of %d ways to strike\n", n, H_N); }
#ifdef HIT_LOG
    a->hook(DXG + 0xafa178, on_rec, 0, &orig_rec);
#endif
    a->log("dl2: friends %d\n", friend_start(a)); dl2_sound_start(a->log); a->hook(DXG + 0xdd3250, door, 0, &orig_door); a->hook(DXG + 0xefe554, on_valid, 0, &valid_again); a->hook(DXG + 0xcf47a8, caught, 0, &orig_catch); a->hook(DXG + 0xe18108, power, 0, &orig_power); a->hook(DXG + 0x10f9a90, death_tune, 0, &orig_tune); a->hook(DXG + 0xe4d468, death_state, 0, &orig_dying); a->log("dl2: his sounds %d\n", a->hook(DXG + 0x10fcd98, his_sound, 0, &orig_se)); a->log("dl2: controller %d, stage %d\n", a->hook(DXG + 0x110a6a0, pad, 0, &orig_pad), a->hook(DXG + 0x10f0354, stage, 0, &orig_stage)); }
