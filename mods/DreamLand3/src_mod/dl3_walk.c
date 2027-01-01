/* dl3_walk.c - the original Kirby of Kirby's Dream Land 3 (Super NES, 1997) in the 3D world of Kirby's Return to Dream Land Deluxe. Made from dl3_walk.c of the 1995 one and works the same way:
   the original program moves him (src/dl3.c, src/dl3_ground.h, from the player's own copy of the game); the ground under him is Deluxe's (dx_ground.c); he is drawn as a flat picture, a slab or voxels (src_dx/pix.c) in his own colours.
   Deluxe's own Kirby is not seen but goes along at the same place: the camera, doors, items, touches and Deluxe's enemies keep working through him.
     - inhaling: while the original Kirby breathes in, the unseen one does too; what he catches lands in the original's mouth; when that one spits or swallows, so does he.
     - what the caught one carries gives the original the matching one of his own eight abilities when he swallows it, as in his own game; the same with abilities that Deluxe gives in another way (items, the stands of a rest room).
     - a blow the unseen one takes goes through the original's own hurt routine; health is Deluxe's.
     - a door: the original's Kirby is gone from the picture in the step in which he takes it, and that is all it does there.
   Minus switches the look. X beside a friend gets on him and off again, as in the original (dl3_friend.c); without one it lets go of the ability (the original's SELECT), as L and R always do. Env: DL3_WORLD=1, DL3_ROM, DL3_START, DL3_LOOK, DL3_POWER (the ability he carries), DL3_FRIEND (the friend he rides on). Own code; nothing of either game is in this file. */
#include "../src/dl3.h"
#ifdef GOOEY      /* the same for Gooey, the original's second player: he is Deluxe's second one (mask 29). A machine of his own, as the original keeps the two in one picture and Deluxe does not. No friends: they carry only Kirby */
#define PX_WHO 1
#define ONES_PAD(who) ((who) == 1)
#define WORLD_ENV "DL3_GOOEY_WORLD"
static const Dl3With gooey_alone = {0, -1, 2};
#define WITH &gooey_alone
#else
#define ONES_PAD(who) ((who) == 0 || (who) == 32)
#define WORLD_ENV "DL3_WORLD"
#define WITH 0
#endif
#ifndef PIX_C
#define PIX_C "../../DreamLand/src_dx/pix.c"
#endif
#include PIX_C
__declspec(dllimport) u32 GetTickCount(void);
#include "../../DreamLand2/src_mod/dx_ground.c"
#include "../src_world/dl3_snd.c"
#ifndef DL3_LOOK
#define DL3_LOOK 2
#endif
int _fltused; void *memset(void *d, int c, u64 n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; } void *memcpy(void *d, const void *s, u64 n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; } int memcmp(const void *a, const void *b, u64 n) { const u8 *p = a, *q = b; for (; n; n--, p++, q++) if (*p != *q) return *p - *q; return 0; }
__declspec(dllimport) u32 GetFileSize(void *, u32 *); __declspec(dllimport) int WriteFile(void *, const void *, u32, u32 *, void *);
static const KirbyModApi *api; static int wm(f32 v) { return (int)(v * 1000); }
static Dl3 dl, first_ /* as he is right after his start */; static Dl3View dv; static u8 rom[DL3_ROM_SIZE], start_file[1 << 20]; static u32 start_size; static volatile int ready; static int rom_ok, on, look = 2, frames, seen_at; static u16 pad_now; static u64 grid_was; static PixV3 put_at; static int hp_was, mouth_was, want_a, want_b, want_up, want_down, full_wait;
__declspec(dllimport) int SetEnvironmentVariableA(const char *, const char *);
#include "../src/dl3_powers.h"
static int power_due = DL3_P_NONE, power_had = DL3_P_NONE, catch_power = DL3_P_NONE;
#define FEET 12      /* his feet are so many points below his place */
#define HP(h) DXAT(DXAT(h, 592, u64), 0, int)
#define HP_MAX(h) DXAT(DXAT(h, 592, u64), 4, int)
static int dl3_power(void) { return dv.ability > 0 && dv.ability < DL3_POWERS ? dv.ability : DL3_P_NONE; }
#include "dl3_hits.c"
static s32 px_of(f32 v) { v *= 16; return (s32)(v < 0 ? v - .5f : v + .5f); }      /* blocks -> the original's points */
/* the way to the Lor Starcutter: Kirby rides on Landia (Deluxe's "ability" 27). Deluxe leads and the controller is Landia's; the original stands on her back: under his feet, wherever they are, is ground */
#define RIDE 27
static int ride, held; static f32 ride_y;
static void land(void *u, s32 bx, s32 by, Dl3Ground *g) { (void)u; if (ride || held == 2) { s32 v = (s32)(ride_y * 16 + 64.5f) - 64, top = v - (-by - 1) * 16; if (top <= 0) return; g->solid = 1; g->top_l = g->top_r = (s8)(top > 16 ? 16 : top); return; } DxCell c = dxg_cell(bx, -by - 1); if (bx < 0 || (dxg_grid && bx >= dxg_w)) { g->solid = 1; g->top_l = g->top_r = 16; return; }      /* the room's ends */
    g->water = (u8)c.water; if (!c.land) return; g->top_l = (s8)(c.tl * 16 + .5f); g->top_r = (s8)(c.tr * 16 + .5f); g->bot_l = (s8)(c.bl * 16 + .5f); g->bot_r = (s8)(c.br * 16 + .5f); if (c.kind) g->oneway = c.ladder ? 2 : (u8)c.kind; else g->solid = 1; }      /* Dream Land has no ladders: where one leads down through a floor, DOWN drops him through it */
static int put_when;
/* he stands here, in the room as large as Deluxe has it (blocks of the original's count downwards from the room's lower edge) */
static void stand(PixV3 k) { dl3_world_put(&dl, 0, -dxg_h, dxg_w, dxg_h, px_of(k.x), px_of(-k.y)); }
/* he drops through a floor: DOWN, and he is in the air right after he stood */
static int drops(void) { static int was, t; if (dv.air && was && (pad_now & SN_DOWN)) t = 12; else if (t) t--; was = !dv.air; return t > 0; }
static int env_no(const char *n, int d) { char b[16]; u32 k = GetEnvironmentVariableA(n, b, 16); return k && k < 16 && b[0] >= '0' && b[0] <= '9' ? b[0] - '0' : d; }
static u32 read_file(const char *env, u8 *to, u32 max) { char p[300]; u32 k = GetEnvironmentVariableA(env, p, 300), n = 0; if (!k || k >= 300) return 0; void *f = CreateFileA(p, 0x80000000u, 1, 0, 3, 0, 0); if (f == (void *)-1) return 0; u32 z = GetFileSize(f, 0); if (z > max || !ReadFile(f, to, z, &n, 0)) n = 0; CloseHandle(f); return n == z ? n : 0; }
static int read_rom(void) { return read_file("DL3_ROM", rom, sizeof rom) == sizeof rom && dl3_is_rom(rom, sizeof rom) && (start_size = read_file("DL3_START", start_file, sizeof start_file)) != 0; }

/* the original's sprites of one thing, put together as the console does (the first ones in front), in its own colours */
static void wait_keep(const Dl3Group *g, const u8 *b, const u32 *pal, int w, int h);
static void thing(const Dl3Group *g, f32 z) {
    enum { W = 264, H = 184 }; static u8 b[W * H]; int w = g->maxx - g->minx, h = g->maxy - g->miny, any = 0; if (!g->ncell || w < 1 || h < 1 || w > W || h > H) return; memset(b, 0, (u64)(w * h)); static u16 ord[DL3_MAXCELL]; int n = 0;
    for (int i = g->first, k = 0; k < g->ncell && i < dv.ncell; k++, i = dv.cell[i].next) ord[n++] = (u16)i;
    while (n-- > 0) { const Dl3Cell *q = &dv.cell[ord[n]]; for (int r = 0; r < q->size; r++) { u8 *o = b + (q->y - g->miny + r) * w + q->x - g->minx; const u8 *p = q->px + r * q->size; for (int i = 0; i < q->size; i++) if (p[i]) o[i] = (u8)(q->pal + p[i]), any = 1; } } if (!any) return;
    static u32 pal[256]; for (int i = 0; i < 256; i++) { u32 v = dv.colour[i]; pal[i] = (v & 255) << 16 | (v & 0xff00) | (v >> 16 & 255); } wait_keep(g, b, pal, w, h);
    PixThing t = {0}; t.px = b; t.w = w; t.h = h; t.pal = pal; t.ncol = 256; t.at = (PixV3){(dv.cam_x + (g->minx + g->maxx) * .5f) / 16, -(dv.cam_y + g->maxy) / 16.f, z}; t.scale = 1 / 16.f; t.look = look; t.thick = 4; pix_draw(1 + (g->slot & 63), &t); }

/* a scene of Deluxe's leads its Kirby itself (Hero.BossDemoCtrl, startBossDemoModeNormal 76aae8 to endBossDemoMode 76ab10: the way to a boss, its entrance): then he is let go, and the original walks after him */
/* When he is not the player's to move. The game says it itself: the scene of a boss (Hero.BossDemoCtrl), the controls switched off for him (Hero.Hid +356, Hero.Manager.setHidDisable: scenes, and the fights of Star Allies), and what his
   states tell of themselves (Hero.StateChecker, player +576): isDemo 53 (through a door, into and out of a room, a talk, the clerk), isCannon.. 21 23 24 25, isEaten 77, isWarpStarReady 78, isChallengeDoorWait 80, isVomited 81,
   isUnlockLvMapDoorReady 92, isEnterChallengeDoor 95, isFestivalDance 132. 1: the original walks after him; 2: his ground is switched off too (Hero.MapColl +268, not by us): he is carried or thrown, and the original is where he is, every step */
static int in_star; static u64 map_off; static int thru_on; static int led_by_deluxe(u64 h) {
    static const u8 leads[] = {53, 21, 23, 24, 25, 77, 78, 80, 81, 92, 95, 132}; u64 m = dxg_peek(dxg_peek(h) + 384), q = dxg_peek(h + 400), s = dxg_peek(h + 576), mc = dxg_peek(h + 368); int yes = (m && DXAT(m, 648, u8)) || (q && DXAT(q, 356, u8)); if (s) for (u32 i = 0; i < sizeof leads; i++) yes |= DXAT(s, leads[i], u8) != 0;
    return !yes ? 0 : mc && !DXAT(mc, 268, u8) && map_off != mc ? 2 : 1; }
static int last_fight, dying /* Deluxe's health is at 0: the original dies its own death, wherever Deluxe takes its own Kirby meanwhile */; static int led, gone /* he is through it, and Deluxe has not changed the room yet: he is not to be seen */, door_up = -100 /* when Up went to a door */;
static int open_door(void) { u64 h = pix_hero(), a = h ? dxg_peek(h + 1120) : 0, d = h ? dxg_peek(dxg_peek(h) + 152) : 0; return a && DXAT(a, 8, u8) && d && (DXAT(d, 16, u8) & 1); }      /* a door to walk through, no challenge and no level */
static int at_door(void) { u64 h = pix_hero(), a = h ? dxg_peek(h + 1120) : 0, d = h ? dxg_peek(dxg_peek(h) + 152) : 0; return a && ((DXAT(a, 8, u8) && d && (DXAT(d, 16, u8) & 1)) || DXAT(a, 33, u8) || DXAT(a, 64, u8) || (DXAT(a, 96, u8) && !DXAT(a, 97, u8))); }
/* the title screen is a small room with a Kirby too: nothing is touched before a stage begins (10f0354; the title does not go through it) */
static ImportFn orig_stage; static int wait_due /* a room has begun: whose turn is it to wait there */; static int begun, fresh /* a stage has begun: he starts where Deluxe puts him, however near that is to where he was */; static void stage(Ctx *c, void *u) { (void)u; begun = 1; fresh = 1; wait_due = 1; SetEnvironmentVariableA("STAR_FLOOR", 0); orig_stage(c); }
/* What Up means where he stands. Before each step the game looks what is there (e807a0, player +1120): a door +8 (open: component +152 -> +16), one of a challenge +33, of a level +64, of a side room +96 (not +97); while its Kirby stands, also
   Magolor +8 and the mask clerk +9 (player +1136, the signs above them). These are its own answers, no places of ours. Then Up is Deluxe's alone; otherwise it is the original's alone */
static int up_taken(void) { u64 h = pix_hero(), a = h ? dxg_peek(h + 1120) : 0, b = h ? dxg_peek(h + 1136) : 0, d = h ? dxg_peek(dxg_peek(h) + 152) : 0; return (a && ((DXAT(a, 8, u8) && d && (DXAT(d, 16, u8) & 1)) || DXAT(a, 33, u8) || DXAT(a, 64, u8) || (DXAT(a, 96, u8) && !DXAT(a, 97, u8)))) || (b && (DXAT(b, 8, u8) || DXAT(b, 9, u8))); }
static ImportFn orig_door; static f32 door_x, door_y; static int door_at = -100; static void door(Ctx *c, void *u) { (void)u; u64 d = c->x[0]; orig_door(c); if (!on || !d) return;      /* only for the log: where the next door is */
    for (int i = 376; i <= 384; i += 8) { u64 q = dxg_peek(d + i), v = q ? dxg_peek(q + 88) : 0; union { u32 u; f32 f; } x = {(u32)v}, y = {(u32)(v >> 32)}; f32 a = x.f - put_at.x, b = y.f - put_at.y; if (v && a > -1 && a < 1 && b > -1 && b < 1) door_x = a, door_y = b, door_at = frames; } }
static int on_ground(void) { return !dv.air; }
static int by_door(void) { return up_taken() && (at_door() ? dl3_world_at_door(&dl) : on_ground()); }      /* at a door the original's own state says whether he would take it, standing, falling or puffed up; talks are Deluxe's and need him on the ground */
static ImportFn valid_again; static void on_valid(Ctx *c, void *u) { (void)u; valid_again(c); }
static void no_ability(u64 m); static u64 his_powers, his_mouth;      /* the unseen Kirby's ability manager and what he has in his mouth */
/* what the last step has left to be drawn: 0 nothing new, 1 him, 2 only that nothing of him is there. The picture comes once, however many steps the game has made since the last one */
static int draw_due; static u64 draw_hero; static PixV3 draw_at; static void walk(Ctx *c);
static int wait_new /* he is not yet at his place */;
#ifndef GOOEY
#include "dl3_friend.c"
#else
static int wait_slot; static void wait_keep(const Dl3Group *g, const u8 *b, const u32 *pal, int w, int h) { (void)g; (void)b; (void)pal; (void)w; (void)h; } static int waits_cut(const Dl3Group *g) { (void)g; return 0; } static void wait_draw(f32 z) { (void)z; } static void wait_step(u64 h) { (void)h; } static void friend_step(Ctx *c, u64 h) { (void)c; (void)h; }
static const Dl3 *friend_first(void) { return &first_; } static u16 friend_key(int down) { return down ? SN_SELECT : 0; } static int friend_start(const KirbyModApi *a) { (void)a; return 0; }
#endif
static u64 scene_now, scene_drawn; static int walked;      /* the stage whose steps are being made, the one last drawn (before its first picture nobody in it is known), and his steps since the last picture */
static void draw(Ctx *c) {
    u64 h = pix_hero(); if (!walked && (h != draw_hero || scene_now != scene_drawn)) walk(c); walked = 0; scene_drawn = scene_now;      /* the first picture of a room, where he is found: his first step is made here */
    if (!draw_due || h != draw_hero) return; if (draw_due == 2) { pix_hide_kirby(0); pix_begin(c); pix_end(c); draw_due = 0; return; }
    PixV3 k = draw_at; pix_hide_kirby(1); pix_begin(c); if (!(dying && last_fight == DL3_F_LOST_OVER) && !dv.dark && !(held && !DXAT(h, 159, u8) /* the game hides him (Hero.setVisibility) */)) for (int i = 0; i < dv.ngroup; i++) if (!gone && !waits_cut(&dv.group[i])) thing(&dv.group[i], k.z + i * .01f); wait_draw(k.z); pix_end(c); }
/* a step of the game and its end (its stage's own functions for that): his step belongs to it. In a pause the game may end steps it has not made: then he makes none either */
static int made; static ImportFn orig_make; static void make(Ctx *c, void *u) { (void)u; made = 1; orig_make(c); }
static ImportFn orig_step; static void step(Ctx *c, void *u) { int yes = made; (void)u; made = 0; scene_now = c->x[0]; orig_step(c); if (!yes || !pix_hero() || scene_now != scene_drawn) return; u64 k0[31]; for (int i = 0; i < 31; i++) k0[i] = c->x[i]; walk(c); walked++; for (int i = 0; i < 31; i++) c->x[i] = k0[i]; }
#ifdef GOOEY
#define TEST_WITH "Gooey"
#else
#define TEST_WITH friend_name(friend_now)
#endif
#ifdef TEST_WALK      /* test only: he plays by himself. In a rest room to the friend, X, then under the door and up to it; in a fight there and back again with B, a jump now and then, another ability in every fight, and his health comes back */
static int test_f, test_n, test_has; static void test_walk(u64 h) {
    static int room, t, x0; if (room != px_rooms) room = px_rooms, t = 0, test_has = 0; t++; if (led || ride || !on || HP(h) <= 0) { t -= t > 1; return; }
#ifndef GOOEY
    if (rest_room()) { pad_now = 0; if (t < 90 || wait_new) return; if (!test_has && wait_slot && friend_now < 0) { int d = wait_x - dv.kx; pad_now = d > 6 ? SN_RIGHT : d < -6 ? SN_LEFT : t % 60 < 4 ? SN_X : 0; return; } test_has = 1; int d = 216 - dv.kx; pad_now = d > 6 ? SN_RIGHT : d < -6 ? SN_LEFT : 0; if (d < 40 && d > -40 && put_at.y < 7.9f && t % 48 < 30) pad_now |= SN_B; return; }
#endif
    if (dxg_w > 100 || dxg_w < 12) return; if (t == 60) { test_n++; power_due = test_n % 8 + 1; api->log("dl3: %d test: fight %d, he gets %s, with him %s\n", frames, test_n, power_name[power_due], TEST_WITH); x0 = dv.kx; } if (t < 120) return; { static int die = -1, done; if (die < 0) die = env_no("DL3_DIE", 0); if (die && !done && test_n == die && t > 600) { if (HP(h) > 1) api->log("dl3: %d test: one point of health, the next blow is his last\n", frames), HP(h) = hp_was = 1; done = dying; } else if (HP(h) < HP_MAX(h) / 2 && t % 60 == 0) HP(h) = hp_was = HP_MAX(h); }
    int q = t % 420; pad_now = (q < 210) == (t / 420 % 2 == 0) ? SN_RIGHT : SN_LEFT; if (t % 40 < 24) pad_now |= SN_Y; if (t % 200 > 150 && t % 200 < 175) pad_now |= SN_B; if (t % 600 > 560) pad_now = t % 600 == 561 ? SN_X : 0; if (t == 1500) power_due = (test_n + 3) % 8 + 1; (void)x0; }
#endif
static void walk(Ctx *c) { draw_due = 0;
    static u8 state_; seen_at++; frames++; u64 h = pix_hero(); int ground_ok = dxg_frame(h ? dxg_peek(h) : 0); { static int was = -1, now; now = (h != 0) | ground_ok << 1; if (now != was) { u64 ctx = h ? dxg_peek(h) : 0, man = dxg_peek(ctx + 280); api->log("dl3: frame %d, Kirby %s, ground %s (%d x %d; %d%d%d)\n", seen_at, h ? "there" : "not there", ground_ok ? "there" : "not there", dxg_w, dxg_h, ctx != 0, man != 0, dxg_peek(man + 16) != 0); was = now; } }
    { static u64 who; if (h && who && h != who) fresh = 1; if (h) who = h; }
    if (!ready || !h || !begun) return; if (fresh && ground_ok) fresh = on = 0; { int d = on && !ride && grid_was == dxg_grid && HP(h) <= 0 && (dying || hp_was > 0); if (d != dying) api->log("dl3: %d %s\n", frames, d ? "he dies the original's own death" : "his death is over, he starts anew"); if (dying && !d) on = 0; dying = d; } PixV3 k = pix_hero_at(); int low = on && put_at.y - k.y > .15f; if (!ground_ok) { on = 0; draw_due = 2; draw_hero = h; return; }
    if (on && frames % 10 == 0 && (k.y - put_at.y > .1f || put_at.y - k.y > .1f)) { static int n; if (n++ < 60) api->log("dl3: %d the unseen one is at %d %d instead of %d %d\n", frames, wm(k.x), wm(k.y), wm(put_at.x), wm(put_at.y)); }
    { int was = led; { u64 q = dxg_peek(h + 544); int r = q && (int)dxg_peek(q + 48) == RIDE; if (r != ride) api->log("dl3: %d %s\n", frames, r ? "up onto Landia" : "down from Landia"), on = 0; ride = r; ride_y = k.y; } { int now = dying ? 0 : led_by_deluxe(h); if (now && !held && on && frames - door_up < 30 && at_door()) gone = 1, api->log("dl3: %d through a door, state %d: he is gone from the picture, as in the original\n", frames, dv.kstate); if (!now) gone = 0; f32 ax = k.x - dv.kx / 16.f, ay = k.y + (dv.ky + FEET) / 16.f; if (!dying && now != held && (now == 2 || held == 2 || (now ? !on_ground() : ax > .3f || ax < -.3f || ay > .3f || ay < -.3f))) on = 0;      /* carried, let go, or led away out of the air: he starts anew where the other one is */ if (now != held && now == 2) api->log("dl3: %d he is carried, at %d %d\n", frames, wm(k.x), wm(k.y)); held = now; } led = held || ride; if (frames % 64 == 1) in_star = env_no("OLD_HELD", 0) == 1; if (led != was) api->log("dl3: %d Deluxe %s, Kirby at %d %d\n", frames, led ? "leads Kirby itself" : "lets Kirby go again", wm(k.x), wm(k.y)); if (led || was) put_at = k; }
    if (ride || held == 2) { pad_now = 0; if (on && HP(h) > 0) stand(k); put_at = k; }
    else if (led) { f32 a = k.x - dv.kx / 16.f, b = k.y + (dv.ky + FEET) / 16.f; pad_now = gone ? 0 : a > .2f ? SN_RIGHT : a < -.2f ? SN_LEFT : 0; if (a > 2 || a < -2 || b > 2 || b < -2) on = 0; }
    if (dying) pad_now = 0; if (on && !led && !ride && !dying) {      /* walls and ceilings that are not in the ground (Deluxe's edges of an arena): it holds the unseen one there, so the original stands there too */
        static int wx, wy; f32 a = k.x - put_at.x, b = k.y - put_at.y; int px = 0, py = 0; wx = (a > .06f || a < -.06f) && a < 1.5f && a > -1.5f ? wx + 1 : 0; wy = b < -.06f && b > -1.5f && !on_ground() && !dxg_cell((int)k.x, (int)(k.y - .1f)).land ? wy + 1 : 0;
        if (wx > 1) px = (int)(a * 16 + (a < 0 ? -.5f : .5f)), put_at.x = k.x; if (wy > 5) py = (int)(-b * 16 + .5f), put_at.y = k.y; if (px || py) { dl3_world_shift(&dl, px, py); static int n; if (n++ < 40) api->log("dl3: %d Deluxe holds him back by %d %d\n", frames, px, py); } }
    f32 dx = k.x - put_at.x, dy = k.y - put_at.y; int moved = !dying && (dx > 1.5f || dx < -1.5f || dy > 1.5f || dy < -1.5f);
    if (on && moved && grid_was == dxg_grid && hp_was > 0 && HP(h) > 0) { api->log("dl3: %d moved with the room, by %d %d to %d %d\n", frames, wm(dx), wm(dy), wm(k.x), wm(k.y)); dl3_world_shift(&dl, (s32)(dx * 16 + (dx < 0 ? -.5f : .5f)), -(s32)(dy * 16 + (dy < 0 ? -.5f : .5f))); put_at = k; moved = 0; }
    if (!on || grid_was != dxg_grid || moved) {      /* a new room, a door, a new life: Deluxe has put him somewhere */
        api->log("dl3: %d Kirby stands at %d %d (room %d x %d, %s)\n", frames, wm(k.x), wm(k.y), dxg_w, dxg_h, !on ? "start" : moved ? "carried there" : "new room"); power_had = power_kept(); dl3_world_again(&dl, friend_first()); wait_slot = wait_new = 0; stand(k); if (power_had != dl3_power()) dl3_world_give(&dl, power_had, 1); power_due = DL3_P_NONE; put_when = frames; on = 1; grid_was = dxg_grid; put_at = k; hp_was = HP(h); mouth_was = 0; }
    int hp = HP(h), top = HP_MAX(h), blow = 0 /* his own blow takes this much in the next step: it comes on top of his share, else it would be taken twice and he could die before Deluxe's does */; static int took = -9; if (hp < hp_was && hp > 0 && (unsigned)(frames - took) > 2 /* the rest of a blow he has just taken: the fights take it a step after Deluxe's own part */ && dl3_world_guard(&dl)) { static int n; if (n++ < 40) api->log("dl3: %d the blow does nothing to him now (%d to %d)\n", frames, hp_was, hp); HP(h) = hp = hp_was; }      /* the original's rule for Burning and Stone */ if (hp < hp_was && hp > 0) { int r = dl3_world_hurt(&dl, 2, pix_hero_right()); if (r) blow = 2, took = frames; api->log("dl3: %d hurt by Deluxe, %d to %d: %d\n", frames, hp_was, hp, r); } if (hp <= 0 && hp_was > 0) { dl3_world_health(&dl, 1); int r = dl3_world_hurt(&dl, 2, pix_hero_right()); if (!r) dl3_world_health(&dl, 0); api->log("dl3: %d no health left: the last blow %d\n", frames, r); }
    blow = dl.hurt;      /* until he has taken it, which is not always in the next step */
    if (hp > 0 && top > 0) { int n = (hp * dl3_world_health_full(&dl) + top - 1) / top + blow; if (dv.health != n && dv.health) dl3_world_health(&dl, n < 1 ? 1 : n); } hp_was = hp;
    /* his mouth: what the unseen Kirby has caught */
    u64 m = his_mouth = dxg_peek(h + 528); int mouth = m ? (int)dxg_peek(m + 40) : 0; int full = dl3_world_full(&dl);
    { u64 q = his_powers = dxg_peek(h + 544); static int had; int now = q ? (int)dxg_peek(q + 48) : 0; if (now != had) api->log("dl3: %d the unseen one's ability: %d\n", frames, now); if (now && now != RIDE && !led && !DXAT(q, 52, u8) && !DXAT(q, 112, u8)) { int p = pickup_power(now); if (p != DL3_P_NONE) power_due = p; DXAT(q, 112, u8) = 1; DXAT(q, 116, int) = 0; DXAT(q, 120, u8) = 0; } /* Hero.AbilityManager.clearAbility 76a9c4 */ had = now; }
    no_ability(m); if (mouth != mouth_was) api->log("dl3: %d his mouth: %d\n", frames, mouth);
    if (mouth && !mouth_was) full_wait = 40, api->log("dl3: %d Deluxe's Kirby has something in his mouth (%d)\n", frames, mouth); if (!mouth) full_wait = 0; mouth_was = mouth;
    if (full_wait && !full) { full_wait--; int r = dl3_world_offer(&dl, 1, dv.kx + (dv.kfacing ? -14 : 14), dv.ky, 6, 6, catch_power); if (r == 2) full_wait = 0; }
    if (dv.events & DL3_E_INHALED) api->log("dl3: %d the original's mouth is full, what is in it gives %s\n", frames, power_name[catch_power]), catch_power = DL3_P_NONE; if (!mouth && !full && !full_wait && !dl3_world_breath(&dl)) catch_power = DL3_P_NONE;
    wait_step(h);
#ifdef TEST_WALK
    test_walk(h);
#endif
    int fight = last_fight = dl3_step(&dl, pad_now, &dv); friend_step(c, h); hp = hp_was = HP(h); { static s16 pcm[2 * 2048]; int n = dl3_audio(&dl, pcm, 2048); if (n > 0) dl3_sound(pcm, n);
        }
    if (!led && power_due != DL3_P_NONE) dl3_world_give(&dl, power_due, 0), power_due = DL3_P_NONE;      /* he takes it as soon as he stands with an empty mouth */
    { int now = dl3_power(); if (now != power_had && !dl.give && frames - put_when > 6) { api->log("dl3: %d his ability: %s\n", frames, power_name[now]); power_keep(now); power_had = now; } }
    if (fight == DL3_F_LOST_OVER && hp > 0) on = 0;
    /* he drops through a floor that carries only from above: Deluxe's own switch for that (Hero.MapColl.setDetectSettingPassThroughLandAlways, 76d908: its map contact +270) lets the unseen one through as well */
    { u64 mc = dxg_peek(h + 368); int want = !led && !dying && drops(); if (mc && (want || thru_on)) DXAT(mc, 270, u8) = (u8)want; if (want != thru_on) { static int n; if (n++ < 40) api->log("dl3: %d through the floor: %d (%d)\n", frames, want, mc != 0); } thru_on = want; }
    /* off the ground the original is alone with the air: Deluxe's own switch (Hero.MapColl.setValid, 76d998: +268, and efe554 when it comes on again) keeps the unseen one from standing on its floor meanwhile */
    /* a fight in the air has a lowest place (STAR_FLOOR, told by the fight's module): no ground, he only gets no lower, as in the original of such a fight */
    if (!led && hp > 0) { char t[12]; u32 n = GetEnvironmentVariableA("STAR_FLOOR", t, 12); if (n && n < 12) { int v = 0, u; for (u32 i = 0; i < n; i++) v = v * 10 + t[i] - '0'; u = (int)((v * .001f + (dv.ky + FEET) / 16.f) * 16 + .9f); if (u > 0 && u < 400) { dl3_world_shift(&dl, 0, -u); dv.ky -= (s16)u; dv.cam_y -= (s16)u; } } }
    { u64 mc = dxg_peek(h + 368); int want = mc && !led && hp > 0 && !on_ground(); if (map_off && (map_off != mc || !want)) { if (map_off == mc) { u64 k0[31]; for (int i = 0; i < 31; i++) k0[i] = c->x[i]; c->x[0] = mc; valid_again(c); for (int i = 0; i < 31; i++) c->x[i] = k0[i]; DXAT(mc, 268, u8) = 1; } map_off = 0; } if (want && !map_off) map_off = mc, DXAT(mc, 268, u8) = 0; }
    /* the unseen one goes along: at his feet, facing his way */
    k.x = dv.kx / 16.f; k.y = -(dv.ky + FEET) / 16.f;
    { static f32 lift; f32 to = led || !on_ground() ? 0 : dxg_height(k.x, k.y, 0) - k.y; lift = on_ground() ? to : lift > .1f ? lift - .1f : lift < -.1f ? lift + .1f : 0; k.y += lift; }      /* the original has only whole blocks and its own slopes: on land of any height (the rooms of Kirby 64) he is shown at the land's own height */
    if (led) ; else if (hp > 0) { put_at = k; if (on_ground()) put_at.y = dxg_height(k.x, k.y, 1); pix_hero_put(put_at); u64 body = px_body(), q = body ? px_peek(body + 5784) : 0; if (q) DXAT(q, 0, u8) = !dv.kfacing; } else put_at = pix_hero_at();
    /* in the fights of Star Allies who ducks or slides is small, and blows go over him: told by Deluxe's own mark for ducking (Hero.StateChecker.isSquat, +20), since the unseen one only stands */
    if (in_star) { static u8 low; u64 sc = dxg_peek(h + 576); low = led || hp <= 0 ? 0 : dv.kstate == 6 ? 1 : dv.kstate == 7 && low ? 2 : 0; if (sc) DXAT(sc, 20, u8) = low; }      /* 6 he ducks, 7 he slides, out of ducking */
    if (dv.events & DL3_E_STAR) star_with = mouth > 0; if (!led && hp > 0) hits(c, h, k);
    want_b = dl3_world_breath(&dl) || (full_wait && !full) ? 1 : 0; if (dv.events & DL3_E_SWALLOWED) want_down = 6, api->log("dl3: %d he has swallowed it\n", frames); else if (want_down) want_down--; { static int spit; if (dv.events & DL3_E_STAR) spit = 6; if (spit) spit--, want_b = spit > 2; } {      /* off the ground the unseen one jumps along, else Deluxe holds him to its floor */
      static int was, press; int air = !on_ground(); if (air && (!was || (press <= 0 && low))) press = 5; was = air; want_a = press > 0 && press--; want_up = !air; }
    draw_due = 1; draw_hero = h; draw_at = k;
    if (dv.kstate != state_ || frames % 120 == 0) { static int n; if (n++ < 600) api->log("dl3: %d state %d at %d %d, feet on ground %d, things %d, health %d (Deluxe %d), mouth %d, faces lost %d, pix %d us\n", frames, dv.kstate, wm(k.x), wm(k.y), on_ground(), dv.ngroup, dv.health, hp, mouth, pix_stats.lost, (int)(pix_stats.ms * 1000)); state_ = dv.kstate; }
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
static int idle; /* the controller was read so often since he last moved: a new room is on its way */ static ImportFn orig_pad; static void pad(Ctx *c, void *u) { u64 st = c->x[0]; int who = DXAT(c->x[1], 0, int); (void)u; orig_pad(c); if (!ONES_PAD(who)) return;
    static int last; if (seen_at != last) last = seen_at, idle = 0; else if (idle < 1000) idle++; static u16 still[2]; UpKey *k = &up_key[who == 32]; if (led || !on || idle > 6) still[who == 32] = SN_B | SN_Y | SN_UP, k->step = -1, k->pend = k->to = k->till = 0; if (led || dying) return; if (!on || idle > 6) { pad_now = 0; return; }
    u64 b = DXAT(st, 8, u64); int x = DXAT(st, 16, int), y = DXAT(st, 20, int); if (!b && !x && !y && who == 32 && !k->had && !k->pend && !k->to) return;
    static int held; int minus = (b & 0x800) != 0; if (minus && !held) { look = (look + 1) % 3; api->log("dl3: look %d\n", look); } held = minus;
    u16 g = 0; if (b & 1) g |= SN_B;
    if (b & (in_star ? 0x80 : 0xc0)) g |= SN_SELECT; g |= friend_key((b & (in_star ? 0x40 : 4)) != 0);      /* X is the friend's (on, off) or, without one, lets go of the ability, as L and R do. In Star Allies X is Deluxe's: there L does what X does elsewhere, R lets go of the ability */
    if (b & 0xa) g |= SN_Y; if ((b & 0x1000) || x < -12000) g |= SN_LEFT; if ((b & 0x4000) || x > 12000) g |= SN_RIGHT; if ((b & 0x2000) || y > 16000) g |= SN_UP; if ((b & 0x8000) || y < -16000) g |= SN_DOWN;
    /* a button still down from a time when the buttons were another's (a talk, a menu, a door) is none for him until it is let go */
    { u16 *q = &still[who == 32]; *q &= g; g &= ~*q; }
    int up = up_for(k, (g & SN_UP) != 0, (g & (SN_LEFT | SN_RIGHT | SN_DOWN | SN_B | SN_Y)) != 0) == 2;
    { if (k->fresh && on_ground() && frames - door_at < 3) { u64 h = pix_hero(), a = h ? dxg_peek(h + 1120) : 0, d = h ? dxg_peek(dxg_peek(h) + 152) : 0; api->log("dl3: %d Up on the ground, the door %d %d from him: door here %d, open %d; Up goes to %s\n", frames, wm(door_x), wm(door_y), a ? DXAT(a, 8, u8) : -1, d ? DXAT(d, 16, u8) & 1 : -1, up ? "the game" : "the original"); } }
    pad_now = (g & ~SN_UP) | (k->to == 1 ? SN_UP : 0);
    u64 out = b & 0x400; if (in_star) out |= b & 4; /* X: the friend heart of Star Allies (gift.c) */ if (want_a) out |= 1; if (want_b) out |= 2 | 8; if (up) { out |= 0x2000; if (at_door()) door_up = frames; } if (want_down) out |= 0x8000; DXAT(st, 8, u64) = out; DXAT(st, 16, int) = 0; DXAT(st, 20, int) = want_down ? -32767 : 0; }
/* what he catches: Deluxe gets no ability of it (enemy +68, copied into the mouth by cf47a8; with one, its Auto Swallow would gulp it down at once and the unseen Kirby would strike with it). The original gets the matching one of his own when he swallows */
static ImportFn orig_catch; static void caught(Ctx *c, void *u) { u64 q = c->x[0], e = on && q && his_mouth && dxg_peek(q + 80) == his_mouth /* not another player's */ ? dxg_peek(q + 40) : 0; (void)u; if (e) { int a = (int)dxg_peek(e + 68), p = pickup_power(a); if (p != DL3_P_NONE) catch_power = p; static int n; if (n++ < 40) api->log("dl3: %d the unseen one catches something with ability %d, for him %s\n", frames, a, power_name[p]); DXAT(e, 68, int) = 0; } orig_catch(c); }
/* the same for what comes in by another way (items, ability stars): the mouth keeps the abilities of what is in it in two lists (their lengths at +4176 and +4388, before each length its list of numbers) */
static void no_ability(u64 m) { if (!m) return; int a = DXAT(m, 4176, int), b = DXAT(m, 4388, int); if (a > 0 || b > 0) { static int n; int v = b > 0 && b < 53 ? DXAT(m, 4180, int) : 0; if (pickup_power(v) != DL3_P_NONE) catch_power = pickup_power(v); if (n++ < 40) api->log("dl3: %d %d and %d abilities in his mouth taken out (%d)\n", frames, a, b, v);
    DXAT(m, 4176, int) = DXAT(m, 4388, int) = 0; } }
/* and where every ability in the end comes from, whatever gave it: e18108 (manager, ability) puts it on. The unseen Kirby gets none; the original one gets the power of his own that goes with it, if there is one */
static ImportFn orig_power; static void power(Ctx *c, void *u) { (void)u;
    if (on && idle <= 6 && his_powers && c->x[0] == his_powers && (int)c->x[1] && (int)c->x[1] != RIDE) { int p = pickup_power((int)c->x[1]); static int n; if (n++ < 40) api->log("dl3: %d ability %d refused, his own %s instead\n", frames, (int)c->x[1], power_name[p]); if (p != DL3_P_NONE && p != dl3_power()) power_due = p; return; } orig_power(c); }
/* His death. Deluxe asks 10f9a90 for no tune at once and 60 steps later for its own (return address efbbf8): that one gets "no sound" too, only the original's is heard. Its death state (e4d468) counts at +16: at +2708 of the player's
   parameters it begins to fade out; it waits right before that until the original is done (its tune ends about 195 steps after the last blow, Gooey's sound after 240) */
#ifndef GOOEY      /* player two's death has no tune, and nothing else waits for it: then it is another's */
static ImportFn orig_tune; static void death_tune(Ctx *c, void *u) { (void)u; if (dying && c->x[30] == DXG + 0xefbbf8) c->x[2] = DXG + 0x12c22a1; orig_tune(c); }
#endif
static ImportFn orig_dying; static void death_state(Ctx *c, void *u) { (void)u; static int waits; u64 s = c->x[0], h = dxg_peek(s + 8);
    if (h && h == px_hero && dying && last_fight == DL3_F_LOST) { u64 q = dxg_peek(h + 200); u32 lim = q ? (u32)dxg_peek(q + 2708) : 0, *n = &DXAT(s, 16, u32); if (lim > 2 && *n + 1 >= lim && *n < lim && waits < 400) { if (!waits) api->log("dl3: %d Deluxe waits at %d for the end of his death\n", frames, (int)*n); waits++; *n = lim - 2; } }
    else if (!dying) waits = 0; else if (waits) api->log("dl3: %d his death is over, Deluxe has waited %d steps\n", frames, waits), waits = 0;
    orig_dying(c); }
static int dead_sound(u64 name) { return dxg_peek(name) == 0x5f6f7265485f4553ull && (dxg_peek(name + 8) & 0xffffffffffull) == 0x64616544; }      /* SE_Hero_Dead */
/* the sounds of Deluxe's Kirby: he goes along unseen and would jump, breathe in and land a second time to the ear. All his sources lie in one piece (hero+656; 8 to 1304: his own ones, from 1304 on those of the game, which stay), every start goes through 10fcd98, which itself returns without a sound when its source is off */
static ImportFn orig_se; static void his_sound(Ctx *c, void *u) { (void)u; u64 h = px_hero, b = h ? dxg_peek(h + 656) : 0, r = c->x[0]; int his = b && ((r >= b + 8 && r < b + 1304) || (r == b + 1304 && dead_sound(c->x[2]))) /* his death's sound is one of the game's sources */, no = his && on && !ride && idle <= 6;      /* on Landia: Deluxe's, the original has nothing of that */
    if (no && r == b + 1304) api->log("dl3: %d Deluxe's own death sound left out\n", frames);
    if (!no) orig_se(c); }
/* the hub, behind all modules, asks for every model that goes on a list: is it the Kirby who is not to be seen */
__declspec(dllexport) int star_hides(u64 g) { px_pass = 1; if (!g || pix_hero_shown) return 0; u64 m = px_body(); return m && g >= m && g < m + 0x20000; }
/* the hub calls this inside the game's own step, before another Kirby is chosen in the middle of a room (c = 0: between two rooms, nothing of the old one is there any more): Deluxe's gets back what was changed about him. When the module comes on again the original starts where that one stands (on = 0) */
__declspec(dllexport) void star_leave(Ctx *c) {
    u64 h = c ? pix_hero() : 0, mc = h ? dxg_peek(h + 368) : 0, o = h ? hit_body(h) : 0; u64 k0[31]; if (c) for (int i = 0; i < 31; i++) k0[i] = c->x[i];
    for (u32 p = 0; p < sizeof hit_part_on / sizeof *hit_part_on; p++) { if (hit_part_on[p] && o) hcall(c, H_CLEAR, 2, (u64[]){o, (u64)p}); hit_part_on[p] = 0; }
    if (mc && map_off == mc) { c->x[0] = mc; valid_again(c); DXAT(mc, 268, u8) = 1; } if (mc && thru_on) DXAT(mc, 270, u8) = 0; if (c) for (int i = 0; i < 31; i++) c->x[i] = k0[i];
    api->log("dl3: %d he leaves, at %d %d\n", frames, h ? wm(pix_hero_at().x) : 0, h ? wm(pix_hero_at().y) : 0); map_off = 0; thru_on = on = led = held = ride = gone = want_a = want_b = want_up = full_wait = mouth_was = wait_slot = wait_new = 0; if (!c) wait_due = 1; pad_now = 0; pix_hide_kirby(0); px_hero = 0; }
static u32 begin_(void *u) { (void)u; if (dl3_start_world(&first_, rom, sizeof rom, start_file, start_size, WITH, land, 0)) dl3_world_again(&dl, &first_), ready = 1; api->log("dl3: the original program %s, look %d\n", ready ? "runs" : "did not start", look); return 0; }
__declspec(dllexport) void kirby_mod_main(const KirbyModApi *a) {
    api = a; if (env_no(WORLD_ENV, 0) != 1) return; look = env_no("DL3_LOOK", DL3_LOOK) % 3; rom_ok = read_rom(); if (!rom_ok) { a->log("dl3: the game (DL3_ROM) or its beginning (DL3_START) was not found or is another version\n"); return; } CreateThread(0, 0, begin_, 0, 0, 0);      /* a fifth of a second; until then Deluxe's own Kirby is seen */
    pix_start(a); pix_frame = draw; a->log("dl3: goes by the game's steps %d %d\n", a->hook(DXG + 0x10255ac, make, 0, &orig_make) != 0, a->hook(DXG + 0x1025604, step, 0, &orig_step) != 0); { int n = hits_start(a); a->log("dl3: %d of %d ways to strike\n", n, H_N); }
    a->log("dl3: friends %d\n", friend_start(a)); dl3_sound_start(a->log); a->hook(DXG + 0xdd3250, door, 0, &orig_door); a->hook(DXG + 0xefe554, on_valid, 0, &valid_again); a->hook(DXG + 0xcf47a8, caught, 0, &orig_catch); a->hook(DXG + 0xe18108, power, 0, &orig_power);
#ifndef GOOEY
    a->hook(DXG + 0x10f9a90, death_tune, 0, &orig_tune);
#endif
    a->hook(DXG + 0xe4d468, death_state, 0, &orig_dying); a->log("dl3: his sounds %d\n", a->hook(DXG + 0x10fcd98, his_sound, 0, &orig_se)); a->log("dl3: controller %d, stage %d\n", a->hook(DXG + 0x110a6a0, pad, 0, &orig_pad), a->hook(DXG + 0x10f0354, stage, 0, &orig_stage)); }
