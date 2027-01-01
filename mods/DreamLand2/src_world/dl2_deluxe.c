/* dl2_deluxe.c - Kirby's Dream Land 2's own boss fights in Deluxe: the half of star_whispy.c that is different when the world comes from dl2_world.c (-DDL2).
   DL2_BOSS=0..14: Whispy Woods, Nruff & Nelly, Sweet Stuff, Ice Dragon, Mr. Shine & Mr. Bright, Kracko, King Dedede, Dark Matter, then the mid bosses Efreeti, Jumper Shoot,
   Master Green, Blocky, Mr. Frosty, Waiu, Captain Stitch (dl2_bosses in src/dl2.c).
   DL2_KIRBY=0: Deluxe's 3D Kirby plays (his moves, breath, copies, damage and bar) and stands where the original looks for its own Kirby.
   DL2_KIRBY=1: the original Kirby plays; Deluxe's is hidden, unhurtable and parked, and only carries the health bar, the win and the loss.
   DL2_POWER=0..6 (burning, parasol, stone, cutter, needle, spark, ice), DL2_FRIEND=1..3 (Rick, Kine, Coo): the original Kirby begins the fight with them. */
__declspec(dllimport) void *CreateThread(void *, u64, u32 (*)(void *), void *, u32, u32 *); __declspec(dllimport) void Sleep(u32); __declspec(dllimport) u32 GetEnvironmentVariableA(const char *, char *, u32); 
#define DL2_SND_LIBS
__declspec(dllimport) int SetEnvironmentVariableA(const char *, const char *);
#include "../src/dl2_friends.h"
#include "../src_mod/dl2_snd.c"
#undef lost
#define S16 (1 / 16.f)
#define PICTURE_W 10.f      /* the original's picture in blocks; below its 8 rows comes the place of its panel */
#define PICTURE_H 8.f
#define HIGH 0
#define VIEW_H (HIGH ? 11.f : 9.f)      /* how many rows of blocks the screen shows. Where something can stand in the topmost row, under Deluxe's bar, the whole room goes between the bar and Deluxe's panel */
#define VIEW_UP (HIGH ? 1.45f : 0.f)      /* so much is free above the picture, for the bar */
#define TREE (dl_boss ? PICTURE_W : 7.f)      /* Whispy's trunk begins 7 blocks from the left; blocks there would also stop the stars before they reach him */
#define HALF .5f            /* Deluxe's Kirby from his middle to his side, also what the original's keeps from its wall */
#define OVER_WAIT 480       /* frames that the beaten Whispy cries before the fight ends by itself; touching the star ends it at once, as in the original */

/* ---- Whispy: Deluxe's unseen boss gets the original's box, only takes blows, and what they are worth is put together to the original's hits */
static ImportFn f_clear, f_body, f_ability, f_wear, f_strip, f_named; static void pass_(Ctx *c, void *u) { (*(ImportFn *)u)(c); }
static void callf(Ctx *c, ImportFn f, int n, const u64 *a) { u64 keep[31]; if (!f) return; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; for (int i = 0; i < n; i++) argb[2 + i] = a[i]; fakef.args = argb + 2; argb[1] = 0; c->x[0] = (u64)&fakep; f(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }
static void body(Ctx *c) {      /* Chara.ObjColl.clearBodyColl, addBodyColl(node, radius, from, to), setBodyCollStateHitOnly. The original's box is 26 x 64 pixels round him; its star's box reaches 13 below its middle, Deluxe's less:
       so that a star spat from the ground meets him as it does there, his body here goes on down to the ground */
    u64 cl = peek(the_boss + 1080); if (!cl) return;
    {      /* they move about, and some of the time nothing can touch them: a body only while the original has one; made anew when it comes back or has another size */
        static int had; static s32 hw, hh; const Dl2Hazard *b = 0; for (int i = 0; i < dl_nhaz; i++) if (dl_haz[i].kind == DL2_K_BOSS && dl_haz[i].slot == dl_boss_at) b = &dl_haz[i]; if (frames_ < 3) { had = -1; if (frames_ < 2) return; }
        if (b && (had != 1 || hw != b->hw || hh != b->hh)) { hw = b->hw; hh = b->hh; int tall = hh > hw; f32 r = (f32)(tall ? hw : hh) / 4096.f, d = (f32)(tall ? hh - hw : hw - hh) / 4096.f; static f32 from[2], to[2]; from[0] = tall ? 0 : -d; to[0] = tall ? 0 : d; from[1] = tall ? d : 0; to[1] = tall ? -d : 0; callf(c, f_clear, 1, (u64[]){cl}); callf(c, f_body, 5, (u64[]){cl, 0, fl(r), P(from), P(to)}); static int n; if (n++ < 60) api->log("dl2: %d his body: %d by %d pixels, he is at %d %d\n", frames_, hw >> 8, hh >> 8, m_(whispy->pos.x - dl_left), m_(whispy->pos.y - W.ground)); had = 1; }
        else if (!b && had) { callf(c, f_clear, 1, (u64[]){cl}); had = 0; } call(c, F_HITONLY, 1, (u64[]){cl}); return; }
}
/* whether a blow was a spat star or thing: his mouth has just been emptied, he carries no ability, and it is a blow of a star's size (52 of 315; a kick or a flame has 6 to 22) */
static int spat, mouth_was_[4]; static int mouth_now(void) { u64 h = hero_(), m = h ? peek(h + 528) : 0; return m ? (int)peek(m + 40) : 0; }
static int ability_now(void) { u64 h = hero_(), a = h ? peek(h + 544) : 0; return a ? (int)peek(a + 48) : 0; }
/* a blow of so many of Deluxe's points on the boss in that slot (0 = the only one), as points for the original */
static int blow_at, blow_n, blow_hp, blow_sum[3];
static void blow(int cut, int slot) {
    u32 *h = AT(the_boss, 1032, u32 *); if (!h || cut <= 0) return; if (dv.fight != DL2_F_RUN) { api->log("dl2: %d a blow of %d does not count now (state %d)\n", frames_, cut, dv.fight); return; }
    /* how strong: a star of Deluxe's (52 of its points) is a star of the original's (10), and everything else by the same measure; the bigger star of several things in his mouth is the original's double star (20) */
    int star = spat && frames_ - spat < 120 && cut >= 30 && !ability_now(), n; if (star) n = cut >= 78 ? 20 : 10, spat = 0; else { dl_part += (f32)cut / 5.2f; n = (int)dl_part; dl_part -= (f32)n; }
    if (n) { dl2_hit_points(&dl, slot, n); blow_at = frames_; blow_n = n; blow_hp = dv.boss_health; } api->log("dl2: %d %s of %d: %d points of the original's, his health %d; %d %d from Kirby\n", frames_, star ? "a star" : "a blow", cut, n, dv.boss_health, m_(whispy->pos.x - heroes[0].pos.x), m_(whispy->pos.y - heroes[0].pos.y)); }
/* whether the original took it: while its boss reels from the last one, and in some of his moves, nothing does anything to him (+60, bits 1 and 4) */
static void blow_told(void) { if (!blow_n) return; int took = dl_events & (DL2_E_BOSS_HURT | DL2_E_BOSS_DEAD | DL2_E_PHASE); if (!took && frames_ - blow_at < 5) return; blow_sum[took ? 0 : 1]++; blow_sum[2] += took ? blow_n : 0; api->log("dl2: %d that blow of %d %s, health %d -> %d; so far %d took, %d did nothing, %d points\n", frames_, blow_n, took ? "took" : "does nothing in the original now", blow_hp, dv.boss_health, blow_sum[0], blow_sum[1], blow_sum[2]); blow_n = 0; }
/* Deluxe's boss is armoured while he waits (the_boss +984: +20, +28; every blow becomes 0), and that goes on for up to four seconds after his bar is up. The original takes blows as soon as its fight runs; what it lets through then is its own matter (blow) */
static void bare(void) { u64 b = dv.fight == DL2_F_RUN ? AT(the_boss, 984, u64) : 0; if (b) AT(b, 20, u8) = 0, AT(b, 28, u8) = 0; }
static void health(Ctx *c) {
    u32 *h = AT(the_boss, 1032, u32 *); if (!h || !whispy) return; bare(); read_off(); int cut = struck_; struck_ = 0; for (who = 0; who < nhero; who++) { int m = mouth_now(), was = mouth_was_[who]; if (m < was && !ability_now()) { spat = frames_; static int n; if (n++ < 100) api->log("dl2: %d the mouth of player %d is empty again (%d)\n", frames_, who + 1, was); } mouth_was_[who] = m; } who = 0;
    blow(cut, dl_boss_at); }

/* ---- Kirby */
/* what strikes one player stands where that one is, and Deluxe lets it touch who is beside them too. The original asks for each player by himself: whom it has not touched gets it back at once */
static int beside_(void) { for (int i = 0; i < 4 && nhero > 1; i++) if (i != who && frames_ >= struck_at_[i] && frames_ - struck_at_[i] < 20) { f32 dx = heroes[i].pos.x - heroes[who].pos.x, dy = heroes[i].pos.y - heroes[who].pos.y; if (dx * dx + dy * dy <= 9) return i + 1; } return 0; }
static int spared_(Ctx *c, u64 h, int near) { int *hp = &AT(AT(h, 592, u64), 0, int), was = *hp; if (was <= 0) return 0; *hp += lost_[who]; heroes[who].hp = *hp; bar_(c, h, 1); static int m; if (m++ < 60) api->log("dl2: %d player %d stood beside player %d, who was struck: from %d back to %d\n", frames_, who + 1, near, was, *hp); return 1; }
static int beaten; static int taken_was;
#include "host/near.h"      /* of Dream Land, copied by the setup as the other shared files */
/* what a touch costs: the original's points, of 12, as a share of the health he has here. Deluxe itself takes its own number first; its flinch and its moment of safety stay */
static void pain(Ctx *c) {
    if (!lost_[who] || dl_kirby) return; u64 h = hero_(); if (!h) return; Obj *k = ME, *by = struck_by && frames_ - struck_at < 20 ? struck_by : 0; struck_by = 0;
    if (!by) { int q = beside_(); if (q && !(by = reaches(k->pos.x, k->pos.y + .5f)) && spared_(c, h, q)) return; }
    if (!by) { api->log("dl2: %d Kirby hurt for %d by nothing of the original\n", frames_, lost_[who]); return; }
    int m = by->atk[0].power, *hp = &AT(AT(h, 592, u64), 0, int), want = (m * k->hp_max + 6) / 12, more = want - lost_[who], slot = slot_of(by); int burst = by->live && slot && dl_bursts[slot] && dl2_take(&dl, slot, 1);      /* an apple bursts on him, a puff flies on: as there */
    api->log("dl2: %d Kirby hurt by %s, %d of 12: %d of %d, %d left%s\n", frames_, by->type + 27, m, want, k->hp_max, *hp - (more > 0 ? more : 0) > 0 ? *hp - (more > 0 ? more : 0) : 0, burst ? ", it bursts" : ""); if (more <= 0 || *hp <= 0) return;
    if (*hp > more) { *hp -= more; k->hp = *hp; bar_(c, h, 0); } else { *hp = 1; call(c, F_HURT, 3, (u64[]){h, 1, 0}); } }
/* King Dedede has swallowed him: the original moves its Kirby by itself until he is spat out, and Deluxe's goes along, unseen while the other is */
static int taken_was, hidden_; static void swallowed(Ctx *c) {
    u64 h = hero_(); if (!h) return; if (dv.taken != taken_was) { taken_was = dv.taken; safe_(c, h, dv.taken); api->log("dl2: %d %s, %d %d\n", frames_, dv.taken ? "he has Kirby" : "Kirby is free again", m_(rx(dv.kx) - dl_left), m_(ry(dv.ky + 7 * 256) - W.ground)); } hidden_ = dv.taken && !dv.kshown;
    if (dv.taken) { f32 *l = &AT(AT(h, 264, u64), 32, f32), x = rx(dv.kx), y = ry(dv.ky + 7 * 256); if (x < dl_left + HALF) x = dl_left + HALF; if (x > dl_left + PICTURE_W - HALF) x = dl_left + PICTURE_W - HALF; if (y < W.ground) y = W.ground; l[0] = x; l[1] = y; }
    if (dv.cost) { int *hp = &AT(AT(h, 592, u64), 0, int), want = (dv.cost * ME->hp_max + 6) / 12; api->log("dl2: %d being swallowed costs %d of %d\n", frames_, want, *hp); if (*hp > want) { *hp -= want; ME->hp = *hp; bar_(c, h, 0); } else if (*hp > 0) { safe_(c, h, 0); taken_was = 0; *hp = 1; call(c, F_HURT, 3, (u64[]){h, 1, 0}); } } }
/* the picture's edges and the tree's trunk. The original's blocks are there for its own Kirby only; a wall in Deluxe's ground would also stop his stars before they reach Whispy */
/* Where the room goes on under the picture he goes along with it when it scrolls, as everything in it does. Efreeti's side walls hold him by his place in the room; Sweet Stuff's sea bed has bumps a block high with slopes, which lift him: Deluxe's ground
   knows whole blocks that stay where they are. Dark Matter's sky only passes by. */
static f32 far_l, far_r, far_u; static int block_(f32 x, int row) { int px = (int)((x - dl_left) * 16) + dv.bg_dx, c = px >> 3; return px < 0 || c > 20 ? 0 : dv.solid[DL2_ARENA_Y / 8 + 2 * row][c]; }
static f32 bed(f32 x) { if (block_(x, 6) == 2) return 1; if (block_(x, 6) != 3) return 0; for (int i = 1; i < 17; i++) { if (block_(x + (f32)i * S16, 6) == 2) return 1 - (f32)i * S16; if (block_(x - (f32)i * S16, 6) == 2) return 1 - (f32)i * S16; } return 0; }
static void edges(Ctx *c) {
    (void)c; u64 h = hero_(); if (!h || (beaten && AT(AT(h, 592, u64), 0, int) <= 0)) return; /* also after the win, until the game leaves the room */ f32 *l = &AT(AT(h, 264, u64), 32, f32), a = dl_left + HALF, b = dl_left + TREE - HALF, t = W.ground + 7 - 1; if (!MOVES && dl_boss && dv.solid[DL2_ARENA_Y / 8][8] == 2) t -= .98f;      /* a room with a ceiling */
    /* five of the mid bosses' rooms have a wall a block thick at both sides of the picture, and it is solid here too: without this he was drawn into it from the edge and came out on its other side, where he could neither reach anybody nor be reached */
    if (!MOVES && dl_boss) { int row = DL2_ARENA_Y / 8 + 2 * 5; if (dv.solid[row][0] == 2) a = dl_left + 1 + HALF; if (dv.solid[row][18] == 2) b = dl_left + PICTURE_W - 1 - HALF; }
    if (THE.scrolls & 1 && !beaten) l[0] -= (f32)dv.cam_dx * S16;
    if (dl_boss == DL2_EFREETI) { f32 w = dl_left + (f32)(48 - dv.room_x) * S16 + HALF, e = dl_left + (f32)(208 - dv.room_x) * S16 - HALF; if (w > a) a = w; if (e < b) b = e; }
    if (l[0] < a) l[0] = a; if (l[0] > b) l[0] = b; if (l[1] > t) l[1] = t;
    if (dl_boss == DL2_SWEET) { f32 y = W.ground + bed(l[0]); if (l[1] < y) l[1] = y; } }
/* Sweet Stuff lives in the sea: Deluxe's own water. Before the game lets its Kirby swim, sink slowly and spit water it asks 8c238c (the room's land manager, a point, a layer) whether there is water at that point (bit 11 of the cell in the
   room's grid). In this fight the answer is yes for every point of the original's picture, because there the whole room is under water; the grid itself stays as it is (written into it, the water stayed for the next fight in that room). */
static u64 wet_man; static ImportFn orig_wet; static void wet(Ctx *c, void *u) { u64 man = c->x[0], at = c->x[1]; int lay = (int)c->x[2]; (void)u; f32 x = 0, y = 0; int mine = wet_man && man == wet_man && !lay && at && running && GetTickCount() - last_tick < 1500; if (mine) x = AT(at, 0, f32), y = AT(at, 4, f32); orig_wet(c);
    if (mine && x >= dl_left - 1 && x < dl_left + PICTURE_W + 1 && y >= W.ground - 1 && y < W.ground + 10) { c->x[0] = 1; static int n; if (!n++) api->log("dl2: %d Deluxe asks for water at %d %d: yes\n", frames_, m_(x - dl_left), m_(y - W.ground)); } }
#ifndef TEST_ABILITY      /* test only: the ability that the first apple swallowed gives, to have one in this fight; apples have none */
#define SWALLOWED 0
#define GIVES(i) gives(i)
#else
#define SWALLOWED (ability_now() ? 0 : TEST_ABILITY)
#define GIVES(i) SWALLOWED
#endif
/* what swallowing a thing gives: the original's own number for it (Shine & Bright's stars Burning and Cutter, Mr. Frosty's ice Ice, every beaten mid boss his), as Deluxe's ability of the same kind. The original has no mixing: of several the last counts */
static int gives(int i) { static const u8 own[DL2_POWERS] = {5, 11, 9, 2, 6, 8, 18}; int p = dl_power[i]; return p < 0 || p >= DL2_POWERS ? 0 : own[p]; }
static int last_counts(u64 mouth, int p) { int a = mouth ? AT(mouth, 4176, int) : 0, b = mouth ? AT(mouth, 4388, int) : 0; if (!p || a < 0 || b < 0 || a > 52 || b > 52 || a + b < 1) return p; for (int i = 0; i < a; i++) if (AT(mouth, 3968 + 4 * i, int)) AT(mouth, 3968 + 4 * i, int) = p; for (int i = 0; i < b; i++) if (AT(mouth, 4180 + 4 * i, int)) AT(mouth, 4180 + 4 * i, int) = p; return 0; }
static ImportFn orig_swallow; static void swallow(Ctx *c, void *u) { (void)u; u64 q = c->x[0], e = running && q ? peek(q + 40) : 0;
    if (e) { for (int i = 1; i < 13; i++) if (car[i].id && car[i].made && car[i].e == e) { int p = last_counts(peek(q + 80), GIVES(i)); AT(e, 68, int) = p; car[i].eaten = 1; int ok = dl2_take(&dl, i, 0); dl_held[i].hold = 0; static int n; if (n++ < 200) api->log("dl2: %d Kirby has %s %d in his mouth: %d, it gives %d (%d), %d in there before\n", frames_, dl_beaten[i] ? "the beaten one" : pool_o[i].type + 27, i, ok, GIVES(i), p, mouth_now()); } for (int i = 0; i < 4; i++) if (striker_[i].made && striker_[i].e == e) AT(e, 68, int) = 0; }
    orig_swallow(c); }
static int ability_of(Obj *o) { return gives(slot_of(o)); }
static ImportFn orig_dead; static void dead_check(Ctx *c, void *u) { (void)u; idle++; u64 h = peek(c->x[0]); if (here_() && h && whispy && dv.fight >= DL2_F_WON && dv.fight <= DL2_F_WON_OVER) for (int i = 0; i < 4; i++) if (known[i] == h && AT(AT(h, 592, u64), 0, int) <= 0) AT(AT(h, 592, u64), 0, int) = 1;      /* nobody falls any more once he is beaten */
    orig_dead(c); }
/* A fight that the original Kirby has lost: his death with its tune is over by now, so Deluxe's own is not shown a second time. Its death state (e4d468) counts at +16 and begins to fade out at +2708 of the player's parameters: once it has set itself up (+48) the count goes right before that.
   60 steps after its beginning it would ask for its own tune (efbbf8: BGM_NOLP_DEAD1): it gets "_NO_SOUND", which Deluxe itself has asked for at the beginning. Its own death sound (SE_Hero_Dead, source hero+656, 1304) is left out */
static u64 lost_h; static int lost_now(void) { return lost_h && dl_kirby && here_(); }
static ImportFn orig_dying; static void death_state(Ctx *c, void *u) { (void)u; u64 s = c->x[0], h = s ? peek(s + 8) : 0;
    if (h && lost_now() && h == lost_h && AT(s, 48, u8)) { u64 q = peek(h + 200); int lim = q ? AT(q, 2708, int) : 0, *n = &AT(s, 16, int); if (lim > 1 && *n >= 0 && *n < lim - 1) { api->log("dl2: %d Deluxe's death goes from step %d to its end, %d\n", frames_, *n, lim); *n = lim - 1; } }
    orig_dying(c); }
#include "../src_dx/room_music.h"
static ImportFn orig_tune; static void death_tune(Ctx *c, void *u) { (void)u; u64 from = c->x[0]; int rank = (int)c->x[3]; if (lost_now() && c->x[30] == G + 0xefbbf8) { api->log("dl2: %d Deluxe's own death tune left out\n", frames_); c->x[2] = G + 0x12c22a1; } orig_tune(c); rm_asked(from, rank); }
static int dead_sound(u64 name) { return peek(name) == 0x5f6f7265485f4553ull && (peek(name + 8) & 0xffffffffffull) == 0x64616544; }      /* SE_Hero_Dead */
static ImportFn orig_own; static void own_sound(Ctx *c, void *u) { (void)u; if (lost_now() && dead_sound(c->x[2])) { u64 b = peek(lost_h + 656); if (b && c->x[0] == b + 1304) { api->log("dl2: %d Deluxe's own death sound left out\n", frames_); return; } } orig_own(c); }
/* the original Kirby plays: Deluxe's waits, and his bar shows the other's health */
static int parked, lost_told; static void park(Ctx *c) {
    u64 h = hero_(); if (!h) return; if (!parked) { parked = 1; safe_(c, h, 1); } pix_hero_put((PixV3){dl_left + 2.5f, W.ground, 0});
    int *hp = &AT(AT(h, 592, u64), 0, int), v = (dv.health * hp[1] + 11) / 12; if (v < 1 && dv.fight != DL2_F_LOST_OVER) v = 1; if (dv.fight == DL2_F_LOST_OVER) { if (!lost_told) { lost_told = 1; lost_h = h; safe_(c, h, 0); *hp = 0; bar_(c, h, 0); api->log("dl2: %d the original Kirby has lost, over to the game\n", frames_); } return; }
    if (*hp != v && *hp > 0) { int up = v > *hp; *hp = v; bar_(c, h, up); } }

/* ---- the picture: the original's own pixels, every one where it has it; 16 to a block */
#include "../src/dl_shades.h"
static u32 dl_rgb[4];      /* the shades of the Game Boy's screen, light to dark: green, grey, pink, blue. The menu has one setting for both games, DL1_PALETTE */
static int number(const char *name, int none, int top);
static void colours(void) { static const u32 S[4][4] = DL_SHADE_ROWS; const u32 *q = S[number("DL1_PALETTE", 0, 3)]; for (int i = 0; i < 4; i++) dl_rgb[i] = q[i]; }
#define WALL_Z -.9f
#define LEVEL_BUSY 40
#include "dl2_level.h"
static u8 lpx[168 * 136], lup[21 * 17]; static int level_made;
static void level(void) {
    static int was; int nx = MOVES ? 21 : 20, ny = MOVES ? 17 : 16; if (!level_made || dv.any_cell_changed || was != dv.fight) { was = dv.fight; level_made = 1; for (int cy = 0; cy < ny; cy++) for (int cx = 0; cx < nx; cx++) { int y0 = DL2_ARENA_Y / 8 + cy, any = 0, s = dv.solid[y0][cx]; const u8 *t = dv.tile[dv.cell[y0][cx]]; for (int k = 0; k < 64; k++) lpx[(cy * 8 + k / 8) * nx * 8 + cx * 8 + k % 8] = (u8)(t[k] + 1), any |= t[k];
        (void)any; (void)s; lup[cy * nx + cx] = level_up(&dv, dl_boss, cy, cx); } }
    u32 pal[5] = {0}; for (int i = 0; i < 4; i++) pal[i + 1] = dl_rgb[dv.bgp[i]]; PixLevel l = {lpx, lup, nx, ny, pal, 5, 1, {dl_left - (MOVES ? dv.bg_dx * S16 : 0), W.ground + 7 + (MOVES ? dv.bg_dy * S16 : 0), WALL_Z}, S16, dl_look, 0}; pix_level(&l); }
#ifdef TEST_DUMP      /* test only: every fourth picture as it should be, 2 bits a pixel, with Kirby's place before it, to be measured against the screen */
__declspec(dllimport) int WriteFile(void *, const void *, u32, u32 *, void *);
static u8 should[160 * 128]; static void paint_begin(void) { for (int i = 0; i < 160 * 128; i++) { int y = i / 160 + DL2_ARENA_Y + dv.bg_dy, x = i % 160 + dv.bg_dx; should[i] = dv.bgp[dv.tile[dv.cell[y >> 3][x >> 3]][(y & 7) * 8 + (x & 7)]]; } }
static void paint(const u8 *b, int w, int h, int x0, int y0) { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { int v = b[y * w + x], X = x0 + x, Y = y0 + y; if (v && X >= 0 && X < 160 && Y >= 0 && Y < 128) should[Y * 160 + X] = dv.obp[(v - 1) / 3][(v - 1) % 3 + 1]; } }
static void paint_end(void) { static void *f; static int last; if (frames_ == last || frames_ % 4) return; last = frames_; if (!f) f = CreateFileA("C:\\Games\\StarAllies\\dev\\out\\should.bin", 0x40000000u, 1, 0, 2, 0, 0); static struct { int frame, look, x, y; u8 p[160 * 32]; } o; PixV3 k = pix_hero_at(); o.frame = frames_; o.look = dl_look; o.x = m_(k.x - dl_left); o.y = m_(k.y - W.ground); m_set(o.p, 0, sizeof o.p); for (int i = 0; i < 160 * 128; i++) o.p[i >> 2] |= (u8)(should[i] << (i & 3) * 2); u32 n; WriteFile(f, &o, sizeof o, &n, 0); }
#else
#define paint_begin()
#define paint(...)
#define paint_end()
#endif
static void thing(const Dl2Group *g, int nth) {
    enum { N = 96 }; static u8 b[N * N]; int w = g->maxx - g->minx, h = g->maxy - g->miny; if (w < 1 || h < 1 || w > N || h > N) return; m_set(b, 0, w * h); int gx = g->x >> 8, gy = g->y >> 8, key[DL2_MAXCELL], ord[DL2_MAXCELL];
    for (int i = 0; i < g->ncell; i++) { int k = (gx + g->cell[i].dx + 8) * 64 + g->cell[i].oam, j = i; while (j && key[j - 1] < k) key[j] = key[j - 1], ord[j] = ord[j - 1], j--; key[j] = k; ord[j] = i; }      /* further left is in front, then the lower number: as the hardware has it */
    for (int n = 0; n < g->ncell; n++) { const Dl2Cell *q = &g->cell[ord[n]]; for (int i = 0; i < 64; i++) { if (!q->px[i]) continue; int x = q->dx + i % 8, y = q->dy + i / 8, X = gx + x, Y = gy + y; if (q->behind && X >= 0 && X < 160 && Y >= 0 && Y < DL2_ROOM_CH * 8 && dv.tile[dv.cell[Y >> 3][X >> 3]][(Y & 7) * 8 + (X & 7)]) continue; b[(y - g->miny) * w + x - g->minx] = (u8)(q->pal * 3 + q->px[i]); } } paint(b, w, h, gx + g->minx, gy + g->miny - DL2_ARENA_Y);
    u32 pal[7] = {0}; for (int p = 0; p < 2; p++) for (int i = 1; i < 4; i++) pal[p * 3 + i] = dl_rgb[dv.obp[p][i]];
    PixV3 at = {dl_left + (gx + (g->minx + g->maxx) * .5f) * S16, W.ground + (DL2_GROUND_Y - (gy + g->maxy)) * S16, g->kind == DL2_K_BOSS && !dl_boss ? WALL_Z + 5 * S16 : nth * .01f};
    if (g->slot < 13 && dl_held[g->slot].hold && pool_o[g->slot].live) { at.x = dl_held[g->slot].x + (g->minx + g->maxx) * .5f * S16; at.y = dl_held[g->slot].y - g->maxy * S16; }      /* in Kirby's breath */
    PixThing t = {b, w, h, pal, 7, 0, at, S16, 0, dl_look, 4, 0}; pix_draw(1 + g->slot, &t); }
static void curtains(void) { static u8 one[4 * 11]; static const u32 dark[2] = {0, 0x000000}; if (!one[0]) for (int i = 0; i < 44; i++) one[i] = 1; f32 m = dl_left + PICTURE_W / 2; for (int i = 0; i < 2; i++) { PixThing t = {one, 4, 11, dark, 2, 77, {m + (i ? 1 : -1) * (PICTURE_W / 2 + 2), W.ground - 3, 3}, 1, 0, PIX_LOOK_SPRITE, 0, 0}; pix_draw(40 + i, &t); }
    static u8 low[24]; if (!low[0]) for (int i = 0; i < 24; i++) low[i] = 1; PixThing t = {low, 12, 2, dark, 2, 78, {m, W.ground - 3, 3}, 1, 0, PIX_LOOK_SPRITE, 0, 0}; pix_draw(42, &t); }      /* beside and below the original's picture there is nothing */
static int showing; static void show_off(const char *why) { if (!showing) return; showing = 0; pix_ortho(0, 0, 0); pix_view(0, 0, 0); pix_hide_stage(0); pix_hide_boss(0); pix_hide_kirby(0); api->log("dl2: the picture is the game's again (%s)\n", why); }
/* the camera of any other place, and Kirby made anew for another room: the fight's own picture ends with its room, however it is left */
static u32 place_tick; static ImportFn orig_place, orig_new; static void place(Ctx *c, void *u) { (void)u; place_tick = GetTickCount(); if (showing && (!running || peek(c->x[0]) != boss_home)) show_off("another place's camera"); orig_place(c); }
static void new_kirby(Ctx *c, void *u) { u64 m = c->x[0]; (void)u; if (running && (!px_hero || !px_body() || m == px_body())) { running = 0; boss_home = 0; show_off("a new room"); } orig_new(c); }
static void show(Ctx *c) {
    int on = running && the_boss && boss_home && px_comp == boss_home; if (!on) { if (showing) { show_off("no fight here"); pix_begin(c); pix_end(c); } return; }
    if (!showing) { showing = 1; level_made = 0; colours(); api->log("dl2: %d the original's picture is on, look %d, middle %d %d\n", frames_, dl_look, m_(dl_left + PICTURE_W / 2), m_(W.ground + 2.5f)); }
    pix_ortho(1, VIEW_H, 0); pix_view(1, dl_left + PICTURE_W / 2, W.ground + PICTURE_H - 1 + VIEW_UP - VIEW_H / 2); pix_hide_stage(1); pix_hide_boss(1); pix_hide_kirby(dl_kirby || hidden_);
    paint_begin(); pix_begin(c); pix_backdrop(0, -20); if (dv.lcd_on) { level(); for (int i = 0; i < dv.ngroup; i++) thing(&dv.group[i], i); } curtains(); pix_end(c); paint_end();
    PixV3 k = pix_hero_at(); if (k.x < far_l) far_l = k.x; if (k.x > far_r) far_r = k.x; if (k.y > far_u) far_u = k.y;
#ifndef SHIP
    static int told; if (frames_ > 30 && told != frames_ && frames_ % 300 == 40) { told = frames_; f32 x, y, x2, y2; for (int d = -4; d <= 2; d += 2) if (pix_screen((PixV3){dl_left, W.ground, (f32)d}, &x, &y) && pix_screen((PixV3){dl_left + PICTURE_W, W.ground + 7, (f32)d}, &x2, &y2)) api->log("dl2: %d depth %d: the picture's left %d, right %d, ground %d, top %d of 100000\n", frames_, d, (int)(x * 100000), (int)(x2 * 100000), (int)(y * 100000), (int)(y2 * 100000));
        api->log("dl2: %d Kirby went from %d to %d, up to %d; faces %d, things %d, built %d, lost %d, worst %d us\n", frames_, m_(far_l - dl_left), m_(far_r - dl_left), m_(far_u - W.ground), pix_stats.quads, pix_stats.shown, pix_stats.built, pix_stats.lost, (int)(pix_stats.ms_max * 1000)); pix_stats.ms_max = 0; }
#endif
}

/* ---- the buttons: Minus changes the look; for the original Kirby everything but Plus goes to the original, as long as the fight moves (in the game's menus it is the game's) */
enum { PAD_A = 1, PAD_B = 2, PAD_PLUS = 0x400, PAD_MINUS = 0x800, PAD_LEFT = 0x1000, PAD_UP = 0x2000, PAD_RIGHT = 0x4000, PAD_DOWN = 0x8000 };
#ifdef TEST_BOT
#if TEST_BOT == 9
#include "dl2_play.c"
#else
#include "dl2_bot.c"
#endif
#endif
static ImportFn orig_pads; static int unheard_[2]; static u64 pad_kept;      /* what was held when the fight went on after a pause: not heard before it is let go */
static void pads(Ctx *c, void *u) {
    (void)u; u64 st = c->x[0]; int id = AT(c->x[1], 0, int); orig_pads(c); if (showing && place_tick && (int)(GetTickCount() - place_tick) > 1500) show_off("the room is not drawn any more"); 
#if TEST_BOT == 9      /* test only: the second player's buttons too */
    if (id > 0 && id < 4) { static int n[4]; if (!n[id]++) api->log("play: %d the game asks for controller %d, attached %x\n", frames_, id, AT(st, 32, u32)); if (running && !beaten && id < nhero && !dl_kirby && GetTickCount() - last_tick < 250 && peek(the_boss) == boss_home) { pw = who = id; play(st); pw = who = 0; } return; }
#endif
    if (id != 0 && id != 32) return; static int still_; int moves = running && !beaten && unheard_[id == 32]++ < 15;      /* a pause: the game asks for the buttons, and the fight makes no step. Not by the clock: a PC that stops for a moment is no pause, what he holds down goes on */
    if (!moves) { still_ = 1; dl_buttons = 0;
#ifdef TEST_PAUSE      /* test only: Plus at that frame, and once more three seconds later */
        static int polls; if (running && !beaten && frames_ >= TEST_PAUSE && frames_ < TEST_PAUSE + 60) { if (++polls == 1) api->log("dl2: %d the fight stands still, the original's Kirby %d\n", frames_, dv.health); if (polls == 90) api->log("dl2: paused: picture frames went on %d, look %d, orthographic %d\n", px_no, dl_look, px_omode); if (polls > 180 && polls < 186) AT(st, 8, u64) = PAD_PLUS; }
#endif
#ifdef TEST_ENTER      /* test only: A now and then once the fight has been left, to walk into the stage again */
        static int left; if (!last_tick) ; else if (GetTickCount() - place_tick < 200 && !running) { left++; if (left % 90 < 6) AT(st, 8, u64) = PAD_UP; } else if (!running | beaten | (GetTickCount() - last_tick > 4000)) { left++; if (left % 90 < 5) AT(st, 8, u64) = PAD_A; }
#endif
        return; }
#ifdef TEST_BOT
    if (peek(the_boss) != boss_home) return;      /* a fight the hub ended early: the room is gone already */
#if TEST_BOT == 9
    play(st);
#else
    bot(st);
#endif
#endif
    u64 b = AT(st, 8, u64); static int lx; if (still_) still_ = 0, pad_kept = b; pad_kept &= b; static u64 was; if (b & ~was & PAD_MINUS && !(pad_kept & PAD_MINUS)) { dl_look = (dl_look + 1) % LOOKS; api->log("dl2: %d look %d\n", frames_, dl_look); } was = b; AT(st, 8, u64) = b & ~(u64)PAD_MINUS; if (!dl_kirby) return;
    int x = AT(st, 16, int), y = AT(st, 20, int), g = 0; (void)lx; u64 n = b & ~pad_kept; if (n & PAD_A) g |= GB_A; if (n & PAD_B) g |= GB_B; if (n & PAD_LEFT || x < -16000) g |= GB_LEFT; if (n & PAD_RIGHT || x > 16000) g |= GB_RIGHT; if (n & PAD_UP || y > 16000) g |= GB_UP; if (n & PAD_DOWN || y < -16000) g |= GB_DOWN;
    dl_buttons = g; AT(st, 8, u64) = b & PAD_PLUS; AT(st, 16, u64) = AT(st, 24, u64) = 0; }

/* Dark Matter: there Kirby has the Rainbow Sword from the first step to the last, nothing takes it from him, and he has no breath (his form 0D). Deluxe's Kirby gets Deluxe's Sword for as long as the fight lasts, and afterwards what he had before */
/* an ability needs both of the game's steps, as at a stage's start (ebece0): e18108 makes what steers it, e19330 puts its hat and its weapon on him. Without the second one the sword's own scripts look for the sword in his hand, find none and the game ends (reading 38). None again: e17c50 */
static void ability_on(Ctx *c, u64 a, int n) { u64 h = hero_(), all = peek(peek(peek(h) + 232) + 208), g = all ? peek(all + (u64)AT(h, 148, int) * 4448 + 26256) : 0; if (n) { px_plain(c, f_ability, a, (u64)n); AT(a, 128, int) = 2; AT(a, 140, u8) = 1; px_plain(c, f_wear, a, 0); AT(a, 72, int) = 1; } else px_plain(c, f_strip, a, 0); if (g) px_plain(c, f_named, g, (u64)n); }      /* and its name beside his health (fa8d70) */
static int sword_had[4], sword_left; static void sword(Ctx *c) { u64 h = hero_(), a = h ? peek(h + 544) : 0; if (!a || !f_ability || !f_wear || !f_named || beaten || fallen_(h) || AT(h, 140, int) > 3 || frames_ < 3 || mouth_now()) return; int now = ability_now(); if (sword_had[who] < 0) { sword_had[who] = now; api->log("dl2: %d player %d gets the sword, he had %d\n", frames_, who + 1, now); } if (now == 1 || (now == 0 && sword_left && frames_ - sword_left < 45)) return; if (now != 1) { static int n; if (n++ < 40) api->log("dl2: %d the sword again for player %d, he has %d\n", frames_, who + 1, now); sword_left = frames_; ability_on(c, a, 1); } }
static void sword_back(Ctx *c) { for (who = 0; who < nhero; who++) if (sword_had[who] >= 0) { u64 h = hero_(), a = h ? peek(h + 544) : 0; if (a && f_ability && f_wear && f_strip && !fallen_(h) && ability_now() != sword_had[who]) ability_on(c, a, sword_had[who]); sword_had[who] = -1; } who = 0; }
/* a beaten mid boss lies there for four seconds: his ability for him who takes him in; who walks into him instead bursts him, and it costs nothing (0:27F3) */
static void lying(void) { for (int s = 1; s < 12; s++) { Obj *o = &pool_o[s]; if (!o->live || !dl_beaten[s] || dl_held[s].hold || car[s].pull || car[s].eaten) continue; Box2 b = {{o->atk[0].box[0].lo.x, o->atk[0].box[0].lo.y}, {o->atk[0].box[0].hi.x, o->atk[0].box[0].hi.y}}; for (int i = 0; i < nhero; i++) { f32 x = heroes[i].pos.x - o->pos.x, y = heroes[i].pos.y + .44f - o->pos.y; if (!heroes[i].live || x < b.lo.x || x > b.hi.x || y < b.lo.y || y > b.hi.y) continue; int ok = dl2_take(&dl, s, 1); api->log("dl2: %d player %d walks into the beaten one: he bursts (%d)\n", frames_, i + 1, ok); break; } } }

/* ---- start, every frame, end */
#ifdef TEST_STANDIN      /* test only: where a stand-in keeps its health, and whether a blow reaches it */
static void stand_ins(void) { static int off[24][2], n; static u32 seen[13][24]; static int id[13], logs; for (int i = 1; i < 13; i++) { Carrier *k = &car[i]; if (!k->made || !alive(k)) { id[i] = 0; continue; }
        if (!n) { for (int a = 16; a < 1200 && n < 24; a += 8) { u64 p = peek(k->e + a); if (p < 0x10000 || p & 3 || p >> 47) continue; for (int b = 0; b < 64 && n < 24; b += 4) { u64 v = peek(p + b); u32 x = (u32)v, y = (u32)(v >> 32); if (x == y && x > 0 && x < 1000) { off[n][0] = a; off[n][1] = b; api->log("standin: +%d +%d holds %d of %d\n", a, b, x, y); n++; } } } if (!n) n = -1; }
        int fresh_ = id[i] != k->id; id[i] = k->id; for (int j = 0; j < n; j++) { u32 v = (u32)peek(peek(k->e + off[j][0]) + off[j][1]); if (!fresh_ && v != seen[i][j] && logs++ < 80) api->log("standin: %d slot %d (hit only %d) +%d +%d: %d -> %d, Kirby %d %d from it\n", frames_, i, k->off, off[j][0], off[j][1], seen[i][j], v, m_(heroes[0].pos.x - pool_o[i].pos.x), m_(heroes[0].pos.y - pool_o[i].pos.y)); seen[i][j] = v; } } }
#else
#define stand_ins()
#endif
static u64 arena_(void) { return arena(); }
static int won_at, clock_off;
static void over(Ctx *c) {
    if (dv.fight != DL2_F_WON && dv.fight != DL2_F_WON_OVER) return;
    if (!clock_off) { clock_off = 1; won_at = frames_; call(c, F_WON, 1, (u64[]){the_boss}); call(c, F_TIME, 1, (u64[]){arena_()}); api->log("dl2: %d the original's %s has no health left, the clock stops\n", frames_, THE.name); }
    if (beaten) return; if (!dl_kirby && THE.mid && frames_ - won_at < 1200) for (who = 0; who < nhero; who++) if (mouth_now() > 0) { who = 0; return; } who = 0;      /* he has something in his mouth, perhaps the beaten one with his ability: the fight waits until he has swallowed it or let it go, as the original's room does */
    int end = dv.fight == DL2_F_WON_OVER; const char *why = "the original's ending is through";
    if (!dl_kirby) { for (int i = 0; i < dv.ngroup && !end; i++) { const Dl2Group *g = &dv.group[i]; if (g->kind != DL2_K_SPARKLE || frames_ - won_at < 60) continue; f32 x = rx(g->x) - heroes[0].pos.x, y = ry(g->y) - heroes[0].pos.y - .5f; if (x * x + y * y < 1) end = 1, why = "Kirby has the star"; } if (frames_ - won_at > OVER_WAIT) end = 1, why = "he has cried long enough"; }
    else if (!end) { static int dance; if (dv.kstate == DL2_KS_DANCE) dance++; else dance = 0; if (dance > 5) end = 1, dance = 0, why = "he has the star, and a boss rush has no dance"; else if (frames_ - won_at > 900) end = 1, dance = 0, why = "his ending goes on into the story"; }      /* King Dedede's and Dark Matter's go on into the story's end */
    if (!end) return; if (dl_boss == DL2_DARK && !dl_kirby) sword_back(c); W.nev = 1; W.ev[0].what = EV_CLEAR; beaten = 1; u32 *h = AT(the_boss, 1032, u32 *); h[2] = 0; h[6] = 0; h[0] = 0; if (parked) { parked = 0; u64 k = hero_(); if (k) safe_(c, k, 0); } api->log("dl2: %d he is beaten (%s), over to the game\n", frames_, why); call(c, F_OVER, 2, (u64[]){arena_(), 1}); }
static void planned(void) {
#ifdef TEST_ALIVE      /* test only: kept healthy up to that frame, so that a long fight can be watched */
    for (who = 0; who < nhero; who++) { u64 h = hero_(); if (h && !dl_kirby && frames_ < TEST_ALIVE) { int *hp = &AT(AT(h, 592, u64), 0, int); if (hp[0] > 0 && hp[0] < hp[1] / 2) { static int n; api->log("play: %d help number %d: health %d of %d filled up again\n", frames_, ++n, hp[0], hp[1]); hp[0] = hp[1]; heroes[who].hp = hp[1]; } } } who = 0;
#endif
#ifdef TEST_BLOW      /* test only: small blows of that many points every half second */
    if (frames_ > 200 && frames_ % 30 == 0) { u32 *h = AT(the_boss, 1032, u32 *); h[0] -= TEST_BLOW; }
#endif
}
#ifdef TEST_FX      /* test only: every effect the game starts during a fight: which function, number and caller */
static ImportFn orig_fxs[4]; static void fx_seen(Ctx *c, void *u) { int k = (int)(u64)u; static struct { u32 from, id; int k, n; } t[200]; static int tn; static u32 w0; if (!w0) w0 = GetTickCount(); if (running || GetTickCount() - w0 > 30000) { u32 f = (u32)(c->x[30] - G), id = (u32)c->x[1]; if (id > 100000) id = 0; int i = 0; while (i < tn && (t[i].from != f || t[i].id != id || t[i].k != k)) i++; if (i == tn && tn < 200) { t[tn].k = k; t[tn].from = f; t[tn++].id = id; } if (i < tn && t[i].n++ < 2) api->log("fxs: %d way %d effect %d from %x, beaten %d\n", frames_, k, id, f, beaten); } orig_fxs[k](c); }
#endif
/* Deluxe's bar for his health, with the name: Deluxe's Whispy puts it up in his script, at the end of the entrance that is left out here. It comes when the original's own bar is full and the fight is on */
static ImportFn orig_name; static void name_(Ctx *c, void *u) { (void)u; orig_name(c); }
static void bar_on(Ctx *c) { if (the_gauge || dv.fight != DL2_F_RUN || !orig_name || !orig_gauge) return; u64 k = peek(the_boss), d = k ? peek(peek(peek(k + 232) + 208) + 10800) : 0; if (!d) return; u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i];
    c->x[0] = d; c->x[1] = 0; orig_name(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; the_gauge = d; gauge_was = -1; api->log("dl2: %d his bar and name are up, %d of %d\n", frames_, dv.boss_health, dv.boss_health_max); }
/* what Deluxe's Whispy, who plays his own entrance unseen, starts from his script (Scn.Step.Snd.SeRequestor.Start) is not to be heard */
static int in_boss; static ImportFn orig_se; static void no_se(Ctx *c, void *u) { (void)u; if (in_boss && here_() && !beaten) { static int n; if (n++ < 12) api->log("dl2: %d a sound of Deluxe's Whispy left out\n", frames_); return; } orig_se(c); }
/* nor are his effects to be seen: the falling leaves and dust of his entrance (2163 and 2164). What starts them is a part of himself (at +5496) */
static ImportFn orig_fx0; static void no_fx(Ctx *c, void *u) { (void)u;
    if (running && the_boss && c->x[0] >= the_boss && c->x[0] < the_boss + 0x2000) { static int n; if (n++ < 12) api->log("dl2: %d effect %d of Deluxe's Whispy left out\n", frames_, (int)(u32)c->x[1]); c->x[0] = 0; return; } orig_fx0(c); }
/* the ground, flat as the original's, and its platforms: blocks of 16 pixels = 1; collision number 1 carries from above, 2 is solid. In the sky there is no ground, but nobody falls out of the original's picture either */
static void ground_(int walls) {
    int n1 = 0, n2 = 0; if (!walls) { pix_solid(dl_left - 12, W.ground - 4, dl_left + 22, W.ground - (dl_boss == DL2_DARK ? 1 : 0)); return; } if (MOVES) return;
    for (int y = 0; y < 7; y++) for (int x = 0; x < 10; x++) { int s = dv.solid[DL2_ARENA_Y / 8 + 2 * y][2 * x]; f32 a = dl_left + x, b = W.ground + 6 - y; if (!dl_boss && x >= 7 && y > 2) continue; if (s == 1) pix_shelf(a, b, a + 1, b + 1), n1++; else if (s == 2 || s == 3) pix_solid(a, b, a + 1, b + 1), n2++; } api->log("dl2: ground made, %d solid blocks and %d platforms\n", n2, n1); }
static int power_ready = -1, friend_ready; static int friend_now(void); static int power_kept_(void); static int load(void); static void begin(Ctx *c); static void fresh(void); static void each_frame(Ctx *c, void *u) {
    u64 boss = AT(c->x[0], 8, u64); (void)u; in_boss = boss == the_boss; orig_each(c); in_boss = 0; if (boss != the_boss || !ready || !running) return; idle = 0; unheard_[0] = unheard_[1] = 0; last_tick = GetTickCount(); frames_++; boss_home = AT(the_boss, 0, u64); for (int i = 0; i < 4; i++) known[i] = player_(i); static int solid; if (frames_ == 1) solid = 0;
#ifdef TEST_STALL      /* test only: the PC stops for 0.4 s every so many steps */
    if (frames_ % TEST_STALL == 0) Sleep(400);
#endif
    wet_man = !dl_kirby && dl_boss == DL2_SWEET ? peek(peek(the_boss) + 280) : 0;
    if (!solid && pix_solid_begin()) { solid = 1; ground_(0); } if (solid == 1 && frames_ >= 4) { solid = 2; ground_(1); }      /* the ground, flat as the original's, takes the place of Deluxe's at once, with its tree; walls and platforms only when Kirby is in his place. He comes from Deluxe's own start, 3 blocks left of the picture, and the game leads him to a new place along the way: a wall in between held him outside */
    if (frames_ <= 3) { static f32 x, y; if (frames_ == 1) { x = rx(dl_startx); y = ry(dl_starty); if (y < W.ground) y = W.ground; } far_l = 1e9f; far_r = far_u = -1e9f; pix_hero_put((PixV3){x, y, 0}); if (frames_ == 1) api->log("dl2: Kirby stands where the original's stood, %d %d\n", m_(x - dl_left), m_(y - W.ground)); }
#ifdef TEST_BOT
    { static f32 px, py; if (frames_ < 60 && ((heroes[0].pos.x - px) * (heroes[0].pos.x - px) > .05f || (heroes[0].pos.y - py) * (heroes[0].pos.y - py) > .05f)) api->log("dl2: %d Kirby is suddenly at %d %d\n", frames_, m_(heroes[0].pos.x - dl_left), m_(heroes[0].pos.y - W.ground)); px = heroes[0].pos.x; py = heroes[0].pos.y; }
#endif
    heroes_in(); each(pain, c); planned(); if (!beaten) health(c); int dead = !dl_kirby && all_fallen(); if (!dl_kirby) { Obj *k = first_up(); dl2_outside(&dl, 1, to_x(k->pos.x), to_y(k->pos.y)); if (dl_boss == DL2_DARK) each(sword, c); lying(); }
    if (!dead && dv.fight != DL2_F_WON_OVER && dv.fight != DL2_F_LOST_OVER) { sa_frame(); blow_told(); int n = dl2_audio(&dl, dl_pcm, 1024); dl2_sound(dl_pcm, n); if (dl_events & DL2_E_BOSS_HURT) api->log("dl2: %d the original's %s is hurt, health %d%s\n", frames_, THE.name, dv.boss_health, dl_kirby || frames_ - blow_at < 6 ? "" : " (by one of its own stars)"); if (dl_events & DL2_E_KIRBY_HURT) api->log("dl2: %d the original's Kirby is hurt, health %d\n", frames_, dv.health); if (dl_kirby && 0 && dl_events & (DL2_E_STAR | DL2_E_SWALLOWED)) api->log("dl2: %d the original's Kirby %s\n", frames_, dl_events & DL2_E_STAR ? "spits a star" : "has his mouth full"); }
#ifdef TEST_AGAIN      /* test only: the fight from its start once more, in the same room */
    { static int once; if (frames_ == TEST_AGAIN && !once) { once = 1;
#ifdef TEST_AGAIN_KIRBY
        dl_kirby = TEST_AGAIN_KIRBY;
#endif
        api->log("dl2: %d the fight begins once more, Kirby %d\n", frames_, dl_kirby); fresh(); begin(c); return; } }
#endif
    if (dl_kirby && dl_events & DL2_E_POWER) { char p[2] = {(char)('0' + dv.power), 0}; SetEnvironmentVariableA("DL2_POWER", dv.power < 0 ? 0 : p); api->log("dl2: %d his ability: %d\n", frames_, dv.power); }      /* he keeps it for the next room (src_mod/dl2_walk.c) */
    if (dl_kirby && dv.fight == DL2_F_LOST) friend_keep(0, 0, 0); else if (dl_kirby && dv.fight < DL2_F_LOST) { static int was = -1; int f = dl2_friend(&dl), now = f << 8 | dl2_friend_health(&dl) << 4 | dl2_own_health(&dl); if (f && !dl2_friend_health(&dl)) now = was; if (!f) now = 0; if (now != was || frames_ == 1) was = now, friend_keep(f, dl2_friend_health(&dl), dl2_own_health(&dl)), api->log("dl2: %d with him is %s, health %d; his own %d\n", frames_, friend_name[f], f ? dl2_friend_health(&dl) : 0, dl2_own_health(&dl)); }      /* and the friend */
    { static int f; if (dv.fight != f || frames_ == 1) api->log("dl2: %d the original's fight: state %d, his bar %d, Kirby %d\n", frames_, dv.fight, dv.boss_health, dl_kirby ? dv.health : heroes[0].hp); f = dv.fight; }
    if (!beaten) { bar_on(c); counter(c); rm_keep(c); } over(c); if (beaten) { if (!dl_kirby) each(edges, c); return; } { f32 *l = &AT(AT(boss, 864, u64), 32, f32); l[0] = whispy->pos.x; l[1] = whispy->pos.y; } body(c);
    if (dl_kirby) { park(c); return; } swallowed(c); each(edges, c); carriers(c); stand_ins(); each(strikes, c); near_keep();
#ifndef SHIP
    if (frames_ % 60 == 0) api->log("dl2: %d Kirby at %d %d, health %d, mouth %d, ability %d; the original: %d things, %d boxes, his health %d\n", frames_, m_(heroes[0].pos.x - dl_left), m_(heroes[0].pos.y - W.ground), heroes[0].hp, mouth_now(), ability_now(), dv.ngroup, dl_nhaz, dv.boss_health);
#endif
}
static void begin(Ctx *c) {
    if (dl_kirby && (power_kept_() != power_ready || friend_now() != friend_ready)) load();      /* another ability or friend than the one this start was made with: a quarter of a second, behind the curtain */
    f32 hx = AT(the_boss, 52, f32), hy = AT(the_boss, 56, f32); f32 g = (f32)(int)(hy + .5f); W.ground = g; dl_left = (f32)(int)(hx + .5f) - 8; W.left = dl_left; W.right = dl_left + PICTURE_W; W.view = (Box2){{W.left, g - 1}, {W.right, g + 7}}; m_set(heroes, 0, sizeof heroes);      /* whole blocks: the trunk is where Deluxe has its Whispy */
    boss_home = AT(the_boss, 0, u64); heroes_in(); whispy = dl_begin((V3){dl_left + 122 * S16, g + (DL2_GROUND_Y - 317) * S16, 0}); running = whispy != 0; if (!running) { api->log("dl2: the original does not run\n"); return; } rm_quiet(c);
    u32 *h = AT(the_boss, 1032, u32 *); last_hp = h ? (int)h[0] : 0; unit = h && h[1] ? (f32)whispy->hp_full / (f32)h[1] : 1; pix_boss_still(1); dl2_sound_start(api->log); sa_frame(); { int n = dl2_audio(&dl, dl_pcm, 1024); dl2_sound(dl_pcm, n); }
    int made = 0; if (px_comp == boss_home) { px_c = c; for (int i = 0; i < PX_ONE; i++) made += px_make(c, i); }      /* everything that has to be read is read now, behind the game's curtain; then Redream's fast loading has to run out: half a second (star_whispy.c: ahead) */
    Sleep(540); api->log("dl2: fight on, home %d %d, room x 0 at %d, ground %d, Deluxe gives him %d of %d, Kirby %d of %d, %d carriers, %s Kirby\n", m_(hx), m_(hy), m_(dl_left), m_(g), last_hp, h ? (int)h[1] : 0, heroes[0].hp, heroes[0].hp_max, made, dl_kirby ? "the original" : "Deluxe's"); }
static void fresh(void) {      /* before every fight, the first and all others */
    for (int i = 0; i < 4; i++) struck_at_[i] = -99; near_forget(); boss_home = 0; wet_man = 0; dl_part = 0; running = 0; frames_ = 0; idle = 0; sa_reset(); whispy = 0; lost_h = 0; beaten = clock_off = won_at = parked = lost_told = spat = blow_n = sword_left = taken_was = hidden_ = partner_wait = 0; dl_buttons = 0; for (int i = 0; i < 3; i++) blow_sum[i] = 0; for (int i = 0; i < 4; i++) mouth_was_[i] = 0, sword_had[i] = -1, known[i] = 0, lost_[i] = held_[i] = 0, striker_[i] = (Carrier){0}, struck_by_[i] = 0; for (int i = 0; i < 96; i++) car[i] = (Carrier){0}; }
static void wait_begin(Ctx *c, void *u) {
    struck_ = 0; the_gauge = 0; gauge_was = 1; the_boss = c->x[1]; his_ability = boss_home = 0; (void)u; orig_wait_begin(c); fresh();
#ifdef TEST_KIRBY2      /* test only: who plays the second fight */
    { static int n; if (n++) dl_kirby = TEST_KIRBY2; }
#endif

    u64 par = AT(the_boss, 768, u64); if (par) AT(AT(par, 8, u64), 68, f32) = -1000.0f; }
static void wait_step(Ctx *c, void *u) { (void)u; if (!running && ready) begin(c); orig_wait(c); }
static int number(const char *name, int none, int top) { char b[16]; int v = 0; u32 n = GetEnvironmentVariableA(name, b, 16); if (n < 1 || n > 2) return none; for (u32 i = 0; i < n; i++) { if (b[i] < '0' || b[i] > '9') return none; v = v * 10 + b[i] - '0'; } return v > top ? none : v; }
#ifndef LOOK0
#define LOOK0 2
#endif
#ifndef KIRBY0
#define KIRBY0 0
#endif
#if TEST_BOT == 9      /* test only: the found fights begin without an ability */
static int power_kept_(void) { return -1; }
#else
static int power_kept_(void) { return number("DL2_POWER", -1, DL2_POWERS - 1); }
#endif
static int friend_now(void) { int a, b, f = friend_kept(&a, &b); return f ? f << 8 | a << 4 | b : 0; }      /* who is with him, and both their health */
static int load(void) {
    dl_boss = number("DL2_BOSS", 0, DL2_BOSSES - 1);
#ifdef TEST_NEXT      /* test only: every time the hub asks for another boss, the next one of this game */
    { static int calls; if (calls) dl_boss = (dl_boss + calls) % DL2_BOSSES; calls++; }
#endif
    static char path[600]; u32 n = GetEnvironmentVariableA("DL2_ROM", path, 600); if (!n || n >= 600) cp(path, "C:\\Games\\DreamLand2\\rom\\dl2.gb", 600); static int z; static u8 *b; if (!b) b = slurp(path, &z); if (!b) { api->log("dl2: cannot read %s\n", path); return 0; }
    colours(); dl_look = number("DL2_LOOK", LOOK0, 2); dl_kirby = number("DL2_KIRBY", KIRBY0, 1); u32 t = GetTickCount(); int power = dl_kirby ? power_kept_() : -1, health, own, friend_ = dl_kirby ? friend_kept(&health, &own) : 0; power_ready = power; friend_ready = friend_now(); dl_ok = dl2_start_with(&dl, b, (u32)z, dl_boss, power, friend_); if (friend_) dl2_friend_begin(&dl, health, own), api->log("dl2: with him is %s, health %d of 6, his own %d of 12\n", friend_name[friend_], health, own); api->log("dl2: %s, %d bytes, the original is at %s: %d, after %d ms; look %d, Kirby %d\n", path, z, THE.name, dl_ok, (int)(GetTickCount() - t), dl_look, dl_kirby); return dl_ok; }
#ifdef TEST_FAULT
#include "dl2_fault.h"
#endif
__declspec(dllexport) void star_options(void) { running = 0; ready = load(); }      /* for the boss hub: another boss (DL2_BOSS), between two fights */
__declspec(dllexport) void kirby_mod_main(const KirbyModApi *a) {
    api = a; int bad = 0; pix_start(a);
#ifdef TEST_FAULT
    fault_start();
#endif
    pix_frame = show; for (int i = 0; i < NF; i++) bad += !a->hook(G + fn_at[i], through, (void *)(u64)i, &fn[i]);
    bad += !a->hook(G + 0x7940b4, pass_, &f_clear, &f_clear); bad += !a->hook(G + 0x793f64, pass_, &f_body, &f_body); bad += !a->hook(G + 0xe18108, pass_, &f_ability, &f_ability); bad += !a->hook(G + 0xe19330, pass_, &f_wear, &f_wear); bad += !a->hook(G + 0xe17c50, pass_, &f_strip, &f_strip); bad += !a->hook(G + 0xfa8d70, pass_, &f_named, &f_named);
    bad += !a->hook(G + 0xafecf4, no_trail, 0, &orig_trail); bad += !a->hook(G + 0x10fcd98, no_spin, 0, &orig_spin); bad += !a->hook(G + 0xd06b10, no_crash, 0, &orig_crash); bad += !a->hook(G + 0x7844a4, no_sweep, 0, &orig_sweep); bad += !a->hook(G + 0xc7dc8c, show_enemies, 0, &orig_show);
    bad += !near_hook(a); bad += !a->hook(G + 0xe721e0, dead_check, 0, &orig_dead); bad += !a->hook(G + 0xe4d468, death_state, 0, &orig_dying); bad += !a->hook(G + 0x10f9a90, death_tune, 0, &orig_tune); bad += !a->hook(G + 0x10fcd98, own_sound, 0, &orig_own); bad += !a->hook(G + 0xf9873c, gauge, 0, &orig_gauge); bad += !a->hook(G + 0xf97ffc, name_, 0, &orig_name); bad += !a->hook(G + 0xafecf4, no_fx, 0, &orig_fx0);
#ifdef TEST_FX
    a->hook(G + 0xafecf4, fx_seen, (void *)0, &orig_fxs[0]); a->hook(G + 0x87d504, fx_seen, (void *)1, &orig_fxs[1]); a->hook(G + 0x8491a8, fx_seen, (void *)2, &orig_fxs[2]);
#endif
    bad += 0; bad += !a->hook(G + 0xcf47a8, swallow, 0, &orig_swallow); bad += !a->hook(G + 0x8c238c, wet, 0, &orig_wet); bad += !a->hook(G + 0x110a6a0, pads, 0, &orig_pads);
    bad += !a->hook(G + 0xb26764, place, 0, &orig_place); bad += !a->hook(G + 0xf0f5b8, new_kirby, 0, &orig_new); bad += !a->hook(G + 0x764edc, no_se, 0, &orig_se); bad += !a->hook(G + 0xab6260, wait_begin, 0, &orig_wait_begin); bad += !a->hook(G + 0xab649c, wait_step, 0, &orig_wait); bad += !a->hook(G + 0xab2c20, each_frame, 0, &orig_each); bad += !a->hook(G + 0x10f9944, pass_, &rm_stop, &rm_stop);
    ready = load(); a->log("dl2: ready %d, %d of the game's functions not found\n", ready, bad); }
