/* dl1_deluxe.c - Kirby's Dream Land's own boss fights in Deluxe: the half of star_whispy.c that is different when the world comes from dl1_world.c (-DDL1).
   DL1_BOSS=0..7: Whispy Woods, Poppy Bros. Sr., Lololo, Lololo & Lalala, Kabula, Kracko Jr., Kracko, King Dedede (dl1_bosses in src/dl1.c).
   DL1_KIRBY=0: Deluxe's 3D Kirby plays (his moves, breath, copies, damage and bar) and stands where the original looks for its own Kirby.
   DL1_KIRBY=1: the original Kirby plays; Deluxe's is hidden, unhurtable and parked, and only carries the health bar, the win and the loss. */
__declspec(dllimport) void *CreateThread(void *, u64, u32 (*)(void *), void *, u32, u32 *); __declspec(dllimport) void Sleep(u32); __declspec(dllimport) u32 GetEnvironmentVariableA(const char *, char *, u32); 
#define DL1_SND_LIBS
__declspec(dllimport) int SetEnvironmentVariableA(const char *, const char *);
#include "../src/dl1_powers.h"
#include "../src_mod/dl1_snd.c"
#undef lost
#define S16 (1 / 16.f)
#define PICTURE_W 10.f      /* the original's picture in blocks; below its 8 rows comes the place of its panel */
#define PICTURE_H 8.f
#define HIGH (dl_boss == 2 || dl_boss == 3)
#define VIEW_H (HIGH ? 11.f : 9.f)      /* how many rows of blocks the screen shows. Lololo (alone and with Lalala) walks in the topmost row too, where Deluxe has its bar: their whole room goes between the bar and Deluxe's panel */
#define VIEW_UP (HIGH ? 1.45f : 0.f)      /* so much is free above the picture, for the bar */
#define TREE (dl_boss ? PICTURE_W : DL1_TREE_X * S16)
#define HALF .5f            /* Deluxe's Kirby from his middle to his side, also what the original's keeps from its wall */
#define OVER_WAIT 480       /* frames that the beaten Whispy cries before the fight ends by itself; touching the star ends it at once, as in the original */

/* ---- Whispy: Deluxe's unseen boss gets the original's box, only takes blows, and what they are worth is put together to the original's hits */
static ImportFn f_clear, f_body; static void pass_(Ctx *c, void *u) { (*(ImportFn *)u)(c); }
static void callf(Ctx *c, ImportFn f, int n, const u64 *a) { u64 keep[31]; if (!f) return; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; for (int i = 0; i < n; i++) argb[2 + i] = a[i]; fakef.args = argb + 2; argb[1] = 0; c->x[0] = (u64)&fakep; f(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }
static void body(Ctx *c) {      /* Chara.ObjColl.clearBodyColl, addBodyColl(node, radius, from, to), setBodyCollStateHitOnly. The original's box is 26 x 64 pixels round him; its star's box reaches 13 below its middle, Deluxe's less:
       so that a star spat from the ground meets him as it does there, his body here goes on down to the ground */
    u64 cl = peek(the_boss + 1080); if (!cl) return;
    if (dl_boss) {      /* the others move about, and some of the time nothing can touch them: a body only while the original has one; made anew when it comes back or has another size */
        static int had; static s32 hw, hh; const Dl1Hazard *b = 0; for (int i = 0; i < dl_nhaz; i++) if (dl_haz[i].kind == DL1_K_BOSS && dl_haz[i].slot == dl_boss_at) b = &dl_haz[i]; if (frames_ < 3) { had = -1; if (frames_ < 2) return; }
        if (b && (had != 1 || hw != b->hw || hh != b->hh)) { hw = b->hw; hh = b->hh; int tall = hh > hw; f32 r = (f32)(tall ? hw : hh) / 4096.f, d = (f32)(tall ? hh - hw : hw - hh) / 4096.f; static f32 from[2], to[2]; from[0] = tall ? 0 : -d; to[0] = tall ? 0 : d; from[1] = tall ? d : 0; to[1] = tall ? -d : 0; callf(c, f_clear, 1, (u64[]){cl}); callf(c, f_body, 5, (u64[]){cl, 0, fl(r), P(from), P(to)}); static int n; if (n++ < 60) api->log("dl1: %d his body: %d by %d pixels, he is at %d %d\n", frames_, hw >> 8, hh >> 8, m_(whispy->pos.x - dl_left), m_(whispy->pos.y - W.ground)); had = 1; }
        else if (!b && had) { callf(c, f_clear, 1, (u64[]){cl}); had = 0; } call(c, F_HITONLY, 1, (u64[]){cl}); return; }
    if (frames_ == 2 || frames_ == 120) { const Dl1Hazard *b = 0; for (int i = 0; i < dl_nhaz; i++) if (dl_haz[i].kind == DL1_K_BOSS) b = &dl_haz[i]; if (!b) return;
        f32 r = (f32)b->hw / 4096.f; static f32 from[2], to[2]; from[0] = to[0] = 0; from[1] = (f32)b->hh / 4096.f - r; to[1] = W.ground - whispy->pos.y + r; callf(c, f_clear, 1, (u64[]){cl}); callf(c, f_body, 5, (u64[]){cl, 0, fl(r), P(from), P(to)}); api->log("dl1: %d his body: radius %d, from %d to %d round %d %d\n", frames_, m_(r), m_(from[1]), m_(to[1]), m_(whispy->pos.x), m_(whispy->pos.y)); }
    call(c, F_HITONLY, 1, (u64[]){cl}); }
/* whether a blow was a spat star or thing: his mouth has just been emptied, he carries no ability, and it is a blow of a star's size (52 of 315; a kick or a flame has 6 to 22) */
static int spat, mouth_was_[4]; static int mouth_now(void) { u64 h = hero_(), m = h ? peek(h + 528) : 0; return m ? (int)peek(m + 40) : 0; }
static int ability_now(void) { u64 h = hero_(), a = h ? peek(h + 544) : 0; return a ? (int)peek(a + 48) : 0; }
/* a blow of so many of Deluxe's points on the boss in that slot (0 = the only one), as hits for the original */
static int blow_at, blow_n, blow_hp, blow_sum[3]; static int left_(void) { return dl_boss_at ? dl.gb.wram[0x139A + dl_boss_at] : 0; }      /* his own count of the hits still to come (D39A); the bar goes down with every one, at Kabula with every fifth */
static void blow(int cut, int slot) {
    u32 *h = AT(the_boss, 1032, u32 *); if (!h || cut <= 0) return; if (dv.fight != DL1_F_RUN) { api->log("dl1: %d a blow of %d does not count now (state %d)\n", frames_, cut, dv.fight); return; }
    /* a star of Deluxe's (52 of its points, a weak one 40) is a star of the original's, one hit, whatever health the hub gives him; everything else by the same measure. Kabula is fought with puffs of air in the original, one hit each: there a puff of Deluxe's (12) is one */
    f32 one = THE.flying ? 12 : 52; int star = spat && frames_ - spat < 120 && cut >= 30 && !ability_now(), n; if (star) n = 1, spat = 0; else { dl_part += (f32)cut / one + .0001f; n = (int)dl_part; dl_part -= (f32)n; }
    if (n) { if (!dl1_hit_slot(&dl, slot, n)) blow_sum[1]++; else blow_at = frames_, blow_n = n, blow_hp = left_(); } api->log("dl1: %d %s of %d (one hit is %d): %d hit%s for the original, %d of the next collected, his health %d\n", frames_, star ? "a star" : "a blow", cut, m_(one), n, n == 1 ? "" : "s", m_(dl_part), dv.boss_health); }
/* whether the original took it: some of the time nothing can touch him (5:45B0) */
static void blow_told(void) { if (!blow_n) return; int took = dl_events & (DL1_E_BOSS_HURT | DL1_E_BOSS_DEAD) || left_() != blow_hp; if (!took && frames_ - blow_at < 5) return; blow_sum[took ? 0 : 1]++; blow_sum[2] += took ? blow_n : 0; api->log("dl1: %d that blow of %d %s, health %d -> %d; so far %d took, %d did nothing, %d hits\n", frames_, blow_n, took ? "took" : "does nothing in the original now", blow_hp, left_(), blow_sum[0], blow_sum[1], blow_sum[2]); blow_n = 0; }
/* Deluxe's boss is armoured while he waits (the_boss +984: +20, +28; every blow becomes 0), and that goes on for up to four seconds after his bar is up. The original takes blows as soon as its fight runs; what it lets through then is its own matter (blow) */
static void bare(void) { u64 b = dv.fight == DL1_F_RUN ? AT(the_boss, 984, u64) : 0; if (b) AT(b, 20, u8) = 0, AT(b, 28, u8) = 0; }
static void health(Ctx *c) {
    u32 *h = AT(the_boss, 1032, u32 *); if (!h || !whispy) return; bare(); read_off(); int cut = struck_; struck_ = 0; for (who = 0; who < nhero; who++) { int m = mouth_now(), was = mouth_was_[who]; if (m < was && !ability_now()) { spat = frames_; static int n; if (n++ < 100) api->log("dl1: %d the mouth of player %d is empty again (%d)\n", frames_, who + 1, was); } mouth_was_[who] = m; } who = 0;
    blow(cut, dl_boss ? dl_boss_at : 0); }

/* ---- Kirby */
/* what strikes one player stands where that one is, and Deluxe lets it touch who is beside them too. The original asks for each player by himself: whom it has not touched gets it back at once */
static int beside_(void) { for (int i = 0; i < 4 && nhero > 1; i++) if (i != who && frames_ >= struck_at_[i] && frames_ - struck_at_[i] < 20) { f32 dx = heroes[i].pos.x - heroes[who].pos.x, dy = heroes[i].pos.y - heroes[who].pos.y; if (dx * dx + dy * dy <= 9) return i + 1; } return 0; }
static int spared_(Ctx *c, u64 h, int near) { int *hp = &AT(AT(h, 592, u64), 0, int), was = *hp; if (was <= 0) return 0; *hp += lost_[who]; heroes[who].hp = *hp; bar_(c, h, 1); static int m; if (m++ < 60) api->log("dl1: %d player %d stood beside player %d, who was struck: from %d back to %d\n", frames_, who + 1, near, was, *hp); return 1; }
static int beaten; static int taken_was;
#include "host/near.h"
/* what a touch costs: the original's points, of 6, as a share of the health he has here. Deluxe itself takes its own number first; its flinch and its moment of safety stay */
static void pain(Ctx *c) {
    if (!lost_[who] || dl_kirby) return; u64 h = hero_(); if (!h) return; Obj *k = ME, *by = struck_by && frames_ - struck_at < 20 ? struck_by : 0; struck_by = 0;
    if (!by) { int q = beside_(); if (q && !(by = reaches(k->pos.x, k->pos.y + .5f)) && spared_(c, h, q)) return; }
    if (!by) { api->log("dl1: %d Kirby hurt for %d by nothing of the original\n", frames_, lost_[who]); return; }
    int m = by->atk[0].power, *hp = &AT(AT(h, 592, u64), 0, int), want = (m * k->hp_max + 3) / 6, more = want - lost_[who], slot = slot_of(by); int burst = by->live && (dl_boss ? slot && dl_bursts[slot] : has(by->type, "Apple")) && dl1_take(&dl, slot, 1);      /* an apple bursts on him, a puff flies on: as there */
    api->log("dl1: %d Kirby hurt by %s, %d of 6: %d of %d, %d left%s\n", frames_, by->type + 27, m, want, k->hp_max, *hp - (more > 0 ? more : 0) > 0 ? *hp - (more > 0 ? more : 0) : 0, burst ? ", it bursts" : ""); if (more <= 0 || *hp <= 0) return;
    if (*hp > more) { *hp -= more; k->hp = *hp; bar_(c, h, 0); } else { *hp = 1; call(c, F_HURT, 3, (u64[]){h, 1, 0}); } }
/* King Dedede has swallowed him: the original moves its Kirby by itself until he is spat out, and Deluxe's goes along, unseen while the other is */
static int taken_was, hidden_; static void swallowed(Ctx *c) {
    u64 h = hero_(); if (!h) return; if (dv.taken != taken_was) { taken_was = dv.taken; safe_(c, h, dv.taken); api->log("dl1: %d %s, %d %d\n", frames_, dv.taken ? "he has Kirby" : "Kirby is free again", m_(rx(dv.kx) - dl_left), m_(ry(dv.ky + 8 * 256) - W.ground)); } hidden_ = dv.taken && !dv.kshown;
    if (dv.taken) { f32 *l = &AT(AT(h, 264, u64), 32, f32), x = rx(dv.kx), y = ry(dv.ky + 8 * 256); if (x < dl_left + HALF) x = dl_left + HALF; if (x > dl_left + PICTURE_W - HALF) x = dl_left + PICTURE_W - HALF; if (y < W.ground) y = W.ground; l[0] = x; l[1] = y; }
    if (dv.cost) { int *hp = &AT(AT(h, 592, u64), 0, int), want = (dv.cost * ME->hp_max + 3) / 6; api->log("dl1: %d being swallowed costs %d of %d\n", frames_, want, *hp); if (*hp > want) { *hp -= want; ME->hp = *hp; bar_(c, h, 0); } else if (*hp > 0) { safe_(c, h, 0); taken_was = 0; *hp = 1; call(c, F_HURT, 3, (u64[]){h, 1, 0}); } } }
/* the picture's edges and the tree's trunk. The original's blocks are there for its own Kirby only; a wall in Deluxe's ground would also stop his stars before they reach Whispy */
static f32 far_l, far_r, far_u; static void edges(Ctx *c) {
    (void)c; u64 h = hero_(); if (!h || (beaten && AT(AT(h, 592, u64), 0, int) <= 0)) return; /* also after the win, until the game leaves the room */ f32 *l = &AT(AT(h, 264, u64), 32, f32), a = dl_left + HALF, b = dl_left + TREE - HALF, t = W.ground + 7 - 1; if (l[0] < a) l[0] = a; if (l[0] > b) l[0] = b; if (l[1] > t) l[1] = t; }
#ifndef TEST_ABILITY      /* test only: the ability that the first apple swallowed gives, to have one in this fight; apples have none */
#define SWALLOWED 0
#else
#define SWALLOWED (ability_now() ? 0 : TEST_ABILITY)
#endif
static ImportFn orig_swallow; static void swallow(Ctx *c, void *u) { (void)u; u64 q = c->x[0], e = running && q ? peek(q + 40) : 0;
    if (e) { for (int i = 1; i < 13; i++) if (car[i].id && car[i].made && car[i].e == e) { AT(e, 68, int) = SWALLOWED; car[i].eaten = 1; int ok = dl1_take(&dl, i, 0); static int n; if (n++ < 200) api->log("dl1: %d Kirby swallows %s %d: %d\n", frames_, pool_o[i].type + 27, i, ok); } for (int i = 0; i < 4; i++) if (striker_[i].made && striker_[i].e == e) AT(e, 68, int) = 0; }
    orig_swallow(c); }
static int ability_of(Obj *o) { (void)o; return 0; }
static ImportFn orig_dead; static void dead_check(Ctx *c, void *u) { (void)u; idle++; u64 h = peek(c->x[0]); if (here_() && h && whispy && dv.fight >= DL1_F_WON && dv.fight <= DL1_F_WON_OVER) for (int i = 0; i < 4; i++) if (known[i] == h && AT(AT(h, 592, u64), 0, int) <= 0) AT(AT(h, 592, u64), 0, int) = 1;      /* nobody falls any more once he is beaten */
    orig_dead(c); }
/* A fight that the original Kirby has lost: his death with its tune is over by now, so Deluxe's own is not shown a second time. Its death state (e4d468) counts at +16 and begins to fade out at +2708 of the player's parameters: once it has set itself up (+48) the count goes right before that.
   60 steps after its beginning it would ask for its own tune (efbbf8: BGM_NOLP_DEAD1): it gets "_NO_SOUND", which Deluxe itself has asked for at the beginning. Its own death sound (SE_Hero_Dead, source hero+656, 1304) is left out */
static u64 lost_h; static int lost_now(void) { return lost_h && dl_kirby && here_(); }
static ImportFn orig_dying; static void death_state(Ctx *c, void *u) { (void)u; u64 s = c->x[0], h = s ? peek(s + 8) : 0;
    if (h && lost_now() && h == lost_h && AT(s, 48, u8)) { u64 q = peek(h + 200); int lim = q ? AT(q, 2708, int) : 0, *n = &AT(s, 16, int); if (lim > 1 && *n >= 0 && *n < lim - 1) { api->log("dl1: %d Deluxe's death goes from step %d to its end, %d\n", frames_, *n, lim); *n = lim - 1; } }
    orig_dying(c); }
#include "../src_dx/room_music.h"
static ImportFn orig_tune; static void death_tune(Ctx *c, void *u) { (void)u; u64 from = c->x[0]; int rank = (int)c->x[3]; if (lost_now() && c->x[30] == G + 0xefbbf8) { api->log("dl1: %d Deluxe's own death tune left out\n", frames_); c->x[2] = G + 0x12c22a1; } orig_tune(c); rm_asked(from, rank); }
static int dead_sound(u64 name) { return peek(name) == 0x5f6f7265485f4553ull && (peek(name + 8) & 0xffffffffffull) == 0x64616544; }      /* SE_Hero_Dead */
static ImportFn orig_own; static void own_sound(Ctx *c, void *u) { (void)u; if (lost_now() && dead_sound(c->x[2])) { u64 b = peek(lost_h + 656); if (b && c->x[0] == b + 1304) { api->log("dl1: %d Deluxe's own death sound left out\n", frames_); return; } } orig_own(c); }
/* the original Kirby plays: Deluxe's waits, and his bar shows the other's health */
static int parked, lost_told; static void park(Ctx *c) {
    u64 h = hero_(); if (!h) return; if (!parked) { parked = 1; safe_(c, h, 1); } pix_hero_put((PixV3){dl_left + 2.5f, W.ground, 0});
    int *hp = &AT(AT(h, 592, u64), 0, int), v = (dv.health * hp[1] + 5) / 6; if (v < 1 && dv.fight != DL1_F_LOST_OVER) v = 1; if (dv.fight == DL1_F_LOST_OVER) { if (!lost_told) { lost_told = 1; lost_h = h; safe_(c, h, 0); *hp = 0; bar_(c, h, 0); api->log("dl1: %d the original Kirby has lost, over to the game\n", frames_); } return; }
    if (*hp != v && *hp > 0) { int up = v > *hp; *hp = v; bar_(c, h, up); } }

/* ---- the picture: the original's own pixels, every one where it has it; 16 to a block */
#include "../src/dl_shades.h"
static const u32 DL_SHADES[4][4] = DL_SHADE_ROWS;      /* light to dark: the green screen, grey, pink, blue; the menu's DL1_PALETTE */
static u32 dl_rgb[4]; static int dl_wide;      /* DL1_WIDE: the level goes on beside the original's picture */
static int number(const char *name, int none, int top);
static void colours(void) { const u32 *q = DL_SHADES[number("DL1_PALETTE", 0, 3)]; for (int i = 0; i < 4; i++) dl_rgb[i] = q[i]; dl_wide = number("DL1_WIDE", 0, 1); }
static f32 beside(void) { if (!dl_wide) return 0; f32 a = px_cam.proj[0] > 0 ? px_cam.proj[5] / px_cam.proj[0] : 1.78f; if (!(a > 1 && a < 4)) a = 1.78f; int n = (int)((VIEW_H * a - PICTURE_W) / 2 + .999f); return n < 0 ? 0 : n > 12 ? 12 : (f32)n; }      /* blocks on each side that the screen has room for */
#define WALL_Z -.9f
static u8 lpx[168 * 136], lup[21 * 17]; static int level_made;
static void level(void) {
    static int was; int nx = THE.flying ? 21 : 20, ny = THE.flying ? 17 : 16; if (!level_made || dv.any_cell_changed || was != dv.fight) { was = dv.fight; level_made = 1; for (int cy = 0; cy < ny; cy++) for (int cx = 0; cx < nx; cx++) { int y0 = DL1_ARENA_Y / 8 + cy, any = 0, s = dv.solid[y0][cx]; const u8 *t = dv.tile[dv.cell[y0][cx]]; for (int k = 0; k < 64; k++) lpx[(cy * 8 + k / 8) * nx * 8 + cx * 8 + k % 8] = (u8)(t[k] + 1), any |= t[k];
        lup[cy * nx + cx] = (u8)(THE.flying ? (any ? 4 : 0) : cy >= (DL1_GROUND_Y - DL1_ARENA_Y) / 8 || (dl_boss && (s == 1 || s == 2)) ? 22 : !any ? 0 : 4); } }
    u32 pal[5] = {0}; for (int i = 0; i < 4; i++) pal[i + 1] = dl_rgb[dv.bgp[i]]; PixLevel l = {lpx, lup, nx, ny, pal, 5, 1, {dl_left - (THE.flying ? dv.bg_dx * S16 : 0), W.ground + 7 + (THE.flying ? dv.bg_dy * S16 : 0), WALL_Z}, S16, dl_look, 0}; pix_level(&l); }
/* the level goes on beside the picture: the original's own map where it has more, else its outermost block again and again */
static int side_px(int X, int y) { int Y = y + DL1_ARENA_Y, c = X >> 3, r = Y >> 3, k = c < 0, x = k ? c + DL1_SIDE_C : c - DL1_ROOM_CW; if (r >= DL1_ROOM_CH) return 1; if (!k && c < DL1_ROOM_CW) return dv.tile[dv.cell[r][c]][(Y & 7) * 8 + (X & 7)] + 1;
    if (x >= 0 && x < DL1_SIDE_C && dv.side_there[!k][x]) return dv.tile[dv.side[!k][r][x]][(Y & 7) * 8 + (X & 7)] + 1; return dv.tile[dv.cell[r][k ? c & 1 : 18 + (c & 1)]][(Y & 7) * 8 + (X & 7)] + 1; }
static void sides(void) {
    int n = (int)beside(); if (!n) return; static u8 b[4][96 * 128]; u32 pal[5] = {0}; for (int i = 0; i < 4; i++) pal[i + 1] = dl_rgb[dv.bgp[i]]; static int told; if (told != dl_boss + 1) { told = dl_boss + 1; int l = 0, r = 0; for (int i = 0; i < DL1_SIDE_C; i++) l += dv.side_there[0][i], r += dv.side_there[1][i]; api->log("dl1: %d blocks more on each side; the level has %d columns more on the left, %d on the right\n", n, l, r); }
    for (int s = 0; s < 2; s++) for (int k = 0; k * 6 < n; k++) { u8 *q = b[s * 2 + k]; int w = (n - k * 6 > 6 ? 6 : n - k * 6) * 16, x0 = s ? 160 + k * 96 : -k * 96 - w; for (int y = 0; y < 128; y++) for (int x = 0; x < w; x++) q[y * w + x] = (u8)side_px(x0 + x, y);
        PixThing t = {q, w, 128, pal, 5, 0, {dl_left + (x0 + w * .5f - (THE.flying ? dv.bg_dx : 0)) * S16, W.ground - 1 + (THE.flying ? dv.bg_dy * S16 : 0), WALL_Z - .3f}, S16, 0, PIX_LOOK_SPRITE, 0, 0}; pix_draw(60 + s * 2 + k, &t); } }
#ifdef TEST_DUMP      /* test only: every fourth picture as it should be, 2 bits a pixel, with Kirby's place before it, to be measured against the screen */
__declspec(dllimport) int WriteFile(void *, const void *, u32, u32 *, void *);
static u8 should[160 * 128]; static void paint_begin(void) { for (int i = 0; i < 160 * 128; i++) { int y = i / 160 + DL1_ARENA_Y + dv.bg_dy, x = i % 160 + dv.bg_dx; should[i] = dv.bgp[dv.tile[dv.cell[y >> 3][x >> 3]][(y & 7) * 8 + (x & 7)]]; } }
static void paint(const u8 *b, int w, int h, int x0, int y0) { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { int v = b[y * w + x], X = x0 + x, Y = y0 + y; if (v && X >= 0 && X < 160 && Y >= 0 && Y < 128) should[Y * 160 + X] = dv.obp[(v - 1) / 3][(v - 1) % 3 + 1]; } }
static void paint_end(void) { static void *f; static int last; if (frames_ == last || frames_ % 4) return; last = frames_; if (!f) f = CreateFileA("C:\\Games\\StarAllies\\dev\\out\\should.bin", 0x40000000u, 1, 0, 2, 0, 0); static struct { int frame, look, x, y; u8 p[160 * 32]; } o; PixV3 k = pix_hero_at(); o.frame = frames_; o.look = dl_look; o.x = m_(k.x - dl_left); o.y = m_(k.y - W.ground); m_set(o.p, 0, sizeof o.p); for (int i = 0; i < 160 * 128; i++) o.p[i >> 2] |= (u8)(should[i] << (i & 3) * 2); u32 n; WriteFile(f, &o, sizeof o, &n, 0); }
#else
#define paint_begin()
#define paint(...)
#define paint_end()
#endif
static void thing(const Dl1Group *g, int nth) {
    enum { N = 96 }; static u8 b[N * N]; int w = g->maxx - g->minx, h = g->maxy - g->miny; if (w < 1 || h < 1 || w > N || h > N) return; m_set(b, 0, w * h); int gx = g->x >> 8, gy = g->y >> 8, key[DL1_MAXCELL], ord[DL1_MAXCELL];
    for (int i = 0; i < g->ncell; i++) { int k = (gx + g->cell[i].dx + 8) * 64 + g->cell[i].oam, j = i; while (j && key[j - 1] < k) key[j] = key[j - 1], ord[j] = ord[j - 1], j--; key[j] = k; ord[j] = i; }      /* further left is in front, then the lower number: as the hardware has it */
    for (int n = 0; n < g->ncell; n++) { const Dl1Cell *q = &g->cell[ord[n]]; for (int i = 0; i < 64; i++) { if (!q->px[i]) continue; int x = q->dx + i % 8, y = q->dy + i / 8, X = gx + x, Y = gy + y; if (q->behind && X >= 0 && X < 160 && Y >= 0 && Y < DL1_ROOM_CH * 8 && dv.tile[dv.cell[Y >> 3][X >> 3]][(Y & 7) * 8 + (X & 7)]) continue; b[(y - g->miny) * w + x - g->minx] = (u8)(q->pal * 3 + q->px[i]); } } paint(b, w, h, gx + g->minx, gy + g->miny - DL1_ARENA_Y);
    u32 pal[7] = {0}; for (int p = 0; p < 2; p++) for (int i = 1; i < 4; i++) pal[p * 3 + i] = dl_rgb[dv.obp[p][i]];
    if (dl_wide && (gx + g->maxx < -24 || gx + g->minx > 184)) return;      /* waiting far outside: behind the curtain otherwise */
    PixV3 at = {dl_left + (gx + (g->minx + g->maxx) * .5f) * S16, W.ground + (DL1_GROUND_Y - (gy + g->maxy)) * S16, g->kind == DL1_K_BOSS && !dl_boss ? WALL_Z + 5 * S16 : nth * .01f};
    if (g->slot < 13 && dl_held[g->slot].hold && pool_o[g->slot].live) { at.x = dl_held[g->slot].x + (g->minx + g->maxx) * .5f * S16; at.y = dl_held[g->slot].y - g->maxy * S16; }      /* in Kirby's breath */
    PixThing t = {b, w, h, pal, 7, 0, at, S16, 0, dl_look, 4, 0}; pix_draw(1 + g->slot, &t); }
static void curtains(void) { static u8 one[4 * 11]; static const u32 dark[2] = {0, 0x000000}; if (!one[0]) for (int i = 0; i < 44; i++) one[i] = 1; f32 m = dl_left + PICTURE_W / 2, more = beside(); for (int i = 0; i < 2; i++) { PixThing t = {one, 4, 11, dark, 2, 77, {m + (i ? 1 : -1) * (PICTURE_W / 2 + 2 + more), W.ground - 3, 3}, 1, 0, PIX_LOOK_SPRITE, 0, 0}; pix_draw(40 + i, &t); }
    static u8 low[72]; if (!low[0]) for (int i = 0; i < 72; i++) low[i] = 1; PixThing t = {low, more > 0 ? 36 : 12, 2, dark, 2, 78, {m, W.ground - 3, 3}, 1, 0, PIX_LOOK_SPRITE, 0, 0}; pix_draw(42, &t); }      /* beside and below the original's picture there is nothing */
static int showing; static void show_off(const char *why) { if (!showing) return; showing = 0; pix_ortho(0, 0, 0); pix_view(0, 0, 0); pix_hide_stage(0); pix_hide_boss(0); pix_hide_kirby(0); api->log("dl1: the picture is the game's again (%s)\n", why); }
/* the camera of any other place, and Kirby made anew for another room: the fight's own picture ends with its room, however it is left */
static u32 place_tick; static ImportFn orig_place, orig_new; static void place(Ctx *c, void *u) { (void)u; place_tick = GetTickCount(); if (showing && (!running || peek(c->x[0]) != boss_home)) show_off("another place's camera"); orig_place(c); }
static void new_kirby(Ctx *c, void *u) { u64 m = c->x[0]; (void)u; if (running && (!px_hero || !px_body() || m == px_body())) { running = 0; boss_home = 0; show_off("a new room"); } orig_new(c); }
static void show(Ctx *c) {
    int on = running && the_boss && boss_home && px_comp == boss_home; if (!on) { if (showing) { show_off("no fight here"); pix_begin(c); pix_end(c); } return; }
    if (!showing) { showing = 1; level_made = 0; colours(); api->log("dl1: %d the original's picture is on, look %d, middle %d %d\n", frames_, dl_look, m_(dl_left + PICTURE_W / 2), m_(W.ground + 2.5f)); }
    pix_ortho(1, VIEW_H, 0); pix_view(1, dl_left + PICTURE_W / 2, W.ground + PICTURE_H - 1 + VIEW_UP - VIEW_H / 2); pix_hide_stage(1); pix_hide_boss(1); pix_hide_kirby(dl_kirby || hidden_);
    paint_begin(); pix_begin(c); pix_backdrop(0, -20); if (dv.lcd_on) { level(); sides(); for (int i = 0; i < dv.ngroup; i++) thing(&dv.group[i], i); } curtains(); pix_end(c); paint_end();
    PixV3 k = pix_hero_at(); if (k.x < far_l) far_l = k.x; if (k.x > far_r) far_r = k.x; if (k.y > far_u) far_u = k.y;
#ifndef SHIP
    static int told; if (frames_ > 30 && told != frames_ && frames_ % 300 == 40) { told = frames_; f32 x, y, x2, y2; for (int d = -4; d <= 2; d += 2) if (pix_screen((PixV3){dl_left, W.ground, (f32)d}, &x, &y) && pix_screen((PixV3){dl_left + PICTURE_W, W.ground + 7, (f32)d}, &x2, &y2)) api->log("dl1: %d depth %d: the picture's left %d, right %d, ground %d, top %d of 100000\n", frames_, d, (int)(x * 100000), (int)(x2 * 100000), (int)(y * 100000), (int)(y2 * 100000));
        api->log("dl1: %d Kirby went from %d to %d, up to %d; faces %d, things %d, built %d, lost %d, worst %d us\n", frames_, m_(far_l - dl_left), m_(far_r - dl_left), m_(far_u - W.ground), pix_stats.quads, pix_stats.shown, pix_stats.built, pix_stats.lost, (int)(pix_stats.ms_max * 1000)); pix_stats.ms_max = 0; }
#endif
}

/* ---- the buttons: Minus changes the look; for the original Kirby everything but Plus goes to the original, as long as the fight moves (in the game's menus it is the game's) */
enum { PAD_A = 1, PAD_B = 2, PAD_PLUS = 0x400, PAD_MINUS = 0x800, PAD_LEFT = 0x1000, PAD_UP = 0x2000, PAD_RIGHT = 0x4000, PAD_DOWN = 0x8000 };
#ifdef TEST_BOT
#if TEST_BOT == 9
#include "dl1_play.c"
#else
#include "dl1_bot.c"
#endif
#endif
static ImportFn orig_pads; static int unheard_[2]; static u64 pad_kept;      /* what was held when the fight went on after a pause: not heard before it is let go */
static void pads(Ctx *c, void *u) {
    (void)u; u64 st = c->x[0]; int id = AT(c->x[1], 0, int); orig_pads(c); if (showing && place_tick && (int)(GetTickCount() - place_tick) > 1500) show_off("the room is not drawn any more"); 
#if TEST_BOT == 9      /* test only: the second player's buttons too */
    if (id > 0 && id < 4) { if (running && !beaten && id < nhero && !dl_kirby && GetTickCount() - last_tick < 250) { pw = who = id; play(st); pw = who = 0; } return; }
#endif
    if (id != 0 && id != 32) return; static int still_; int moves = running && !beaten && unheard_[id == 32]++ < 15;      /* a pause: the game asks for the buttons, and the fight makes no step. Not by the clock: a PC that stops for a moment is no pause, what he holds down goes on */
    if (!moves) { still_ = 1; dl_buttons = 0;
#ifdef TEST_PAUSE      /* test only: Plus at that frame, and once more three seconds later */
        static int polls; if (running && !beaten && frames_ >= TEST_PAUSE && frames_ < TEST_PAUSE + 60) { if (++polls == 1) api->log("dl1: %d the fight stands still, the original's Kirby %d\n", frames_, dv.health); if (polls == 90) api->log("dl1: paused: picture frames went on %d, look %d, orthographic %d\n", px_no, dl_look, px_omode); if (polls > 180 && polls < 186) AT(st, 8, u64) = PAD_PLUS; }
#endif
#ifdef TEST_ENTER      /* test only: A now and then once the fight has been left, to walk into the stage again */
        static int left; if (!last_tick) ; else if (GetTickCount() - place_tick < 200 && !running) { left++; if (left % 90 < 6) AT(st, 8, u64) = PAD_UP; } else if (!running | beaten | (GetTickCount() - last_tick > 4000)) { left++; if (left % 90 < 5) AT(st, 8, u64) = PAD_A; }
#endif
        return; }
#ifdef TEST_BOT
#if TEST_BOT == 9
    play(st);
#else
    bot(st);
#endif
#endif
    u64 b = AT(st, 8, u64); static int lx; if (still_) still_ = 0, pad_kept = b; pad_kept &= b; static u64 was; if (b & ~was & PAD_MINUS && !(pad_kept & PAD_MINUS)) { dl_look = (dl_look + 1) % LOOKS; api->log("dl1: %d look %d\n", frames_, dl_look); } was = b; AT(st, 8, u64) = b & ~(u64)PAD_MINUS; if (!dl_kirby) return;
    int x = AT(st, 16, int), y = AT(st, 20, int), g = 0; (void)lx; u64 n = b & ~pad_kept; if (n & PAD_A) g |= GB_A; if (n & PAD_B) g |= GB_B; if (n & PAD_LEFT || x < -16000) g |= GB_LEFT; if (n & PAD_RIGHT || x > 16000) g |= GB_RIGHT; if (n & PAD_UP || y > 16000) g |= GB_UP; if (n & PAD_DOWN || y < -16000) g |= GB_DOWN;
    dl_buttons = g; AT(st, 8, u64) = b & PAD_PLUS; AT(st, 16, u64) = AT(st, 24, u64) = 0; }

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
    if (dv.fight != DL1_F_WON && dv.fight != DL1_F_WON_OVER) return;
    if (!clock_off) { clock_off = 1; won_at = frames_; call(c, F_WON, 1, (u64[]){the_boss}); call(c, F_TIME, 1, (u64[]){arena_()}); api->log("dl1: %d the original's %s has no health left, the clock stops\n", frames_, THE.name); }
    if (beaten) return; int end = dv.fight == DL1_F_WON_OVER; const char *why = "the original's ending is through";
    if (!dl_kirby) { for (int i = 0; i < dv.ngroup && !end; i++) { const Dl1Group *g = &dv.group[i]; if (g->kind != DL1_K_SPARKLE || frames_ - won_at < 60) continue; f32 x = rx(g->x) - heroes[0].pos.x, y = ry(g->y) - heroes[0].pos.y - .5f; if (x * x + y * y < 1) end = 1, why = "Kirby has the star"; } if (frames_ - won_at > OVER_WAIT) end = 1, why = "he has cried long enough"; }
    else if (!end) { static int dance; if (dv.kstate == DL1_KS_DANCE) dance++; else dance = 0; if (dance > 5) end = 1, dance = 0, why = "he has the star, and a boss rush has no dance"; else if (frames_ - won_at > OVER_WAIT) end = 1, dance = 0, why = "the star was left alone"; }      /* the original would dance for ten seconds, and wait for ever for one who does not take Whispy's star */
    if (!end) return; W.nev = 1; W.ev[0].what = EV_CLEAR; beaten = 1; u32 *h = AT(the_boss, 1032, u32 *); h[2] = 0; h[6] = 0; h[0] = 0; if (parked) { parked = 0; u64 k = hero_(); if (k) safe_(c, k, 0); } api->log("dl1: %d he is beaten (%s), over to the game\n", frames_, why); call(c, F_OVER, 2, (u64[]){arena_(), 1}); }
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
static void bar_on(Ctx *c) { if (the_gauge || dv.fight != DL1_F_RUN || !orig_name || !orig_gauge) return; u64 k = peek(the_boss), d = k ? peek(peek(peek(k + 232) + 208) + 10800) : 0; if (!d) return; u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i];
    c->x[0] = d; c->x[1] = 0; orig_name(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; the_gauge = d; gauge_was = -1; api->log("dl1: %d his bar and name are up, %d of %d\n", frames_, dv.boss_health, dv.boss_health_max); }
/* what Deluxe's Whispy, who plays his own entrance unseen, starts from his script (Scn.Step.Snd.SeRequestor.Start) is not to be heard */
static int in_boss; static ImportFn orig_se; static void no_se(Ctx *c, void *u) { (void)u; if (in_boss && here_() && !beaten) { static int n; if (n++ < 12) api->log("dl1: %d a sound of Deluxe's Whispy left out\n", frames_); return; } orig_se(c); }
/* nor are his effects to be seen: the falling leaves and dust of his entrance (2163 and 2164). What starts them is a part of himself (at +5496) */
static ImportFn orig_fx0; static void no_fx(Ctx *c, void *u) { (void)u;
    if (running && the_boss && c->x[0] >= the_boss && c->x[0] < the_boss + 0x2000) { static int n; if (n++ < 12) api->log("dl1: %d effect %d of Deluxe's Whispy left out\n", frames_, (int)(u32)c->x[1]); c->x[0] = 0; return; } orig_fx0(c); }
/* the ground, flat as the original's, and its platforms: blocks of 16 pixels = 1; collision number 1 carries from above, 2 is solid. In the sky there is no ground, but nobody falls out of the original's picture either */
static void ground_(int walls) {
    int n1 = 0, n2 = 0; if (!walls) { pix_solid(dl_left - 12, W.ground - 4, dl_left + 22, W.ground - (THE.flying ? 1 : 0)); return; } if (THE.flying || !dl_boss) return;
    for (int y = 0; y < 7; y++) for (int x = 0; x < 10; x++) { int s = dv.solid[DL1_ARENA_Y / 8 + 2 * y][2 * x]; f32 a = dl_left + x, b = W.ground + 6 - y; if (s == 1) pix_shelf(a, b, a + 1, b + 1), n1++; else if (s == 2) pix_solid(a, b, a + 1, b + 1), n2++; } api->log("dl1: ground made, %d solid blocks and %d platforms\n", n2, n1); }
static void begin(Ctx *c); static void fresh(void); static void each_frame(Ctx *c, void *u) {
    u64 boss = AT(c->x[0], 8, u64); (void)u; in_boss = boss == the_boss; orig_each(c); in_boss = 0; if (boss != the_boss || !ready || !running) return; idle = 0; unheard_[0] = unheard_[1] = 0; last_tick = GetTickCount(); frames_++; boss_home = AT(the_boss, 0, u64); for (int i = 0; i < 4; i++) known[i] = player_(i); static int solid; if (frames_ == 1) solid = 0;
#ifdef TEST_STALL      /* test only: the PC stops for 0.4 s every so many steps */
    if (frames_ % TEST_STALL == 0) Sleep(400);
#endif
    if (!solid && pix_solid_begin()) { solid = 1; ground_(0); } if (solid == 1 && frames_ >= 4) { solid = 2; ground_(1); }      /* the ground, flat as the original's, takes the place of Deluxe's at once; blocks and platforms only when Kirby is in his place: he comes from Deluxe's own start, left of the picture */
    if (frames_ <= 3) { static f32 x, y; if (frames_ == 1) { x = rx(dl_startx); y = ry(dl_starty); if (y < W.ground) y = W.ground; } far_l = 1e9f; far_r = far_u = -1e9f; pix_hero_put((PixV3){x, y, 0}); if (frames_ == 1) api->log("dl1: Kirby stands where the original's stood, %d %d\n", m_(x - dl_left), m_(y - W.ground)); }
    heroes_in(); each(pain, c); planned(); if (!beaten) health(c); int dead = !dl_kirby && all_fallen(); if (!dl_kirby) { Obj *k = first_up(); dl1_outside(&dl, 1, to_x(k->pos.x), to_y(k->pos.y)); }
    if (!dead && dv.fight != DL1_F_WON_OVER && dv.fight != DL1_F_LOST_OVER) { sa_frame(); blow_told(); int n = dl1_audio(&dl, dl_pcm, 1024); dl1_sound(dl_pcm, n); if (dl_events & DL1_E_BOSS_HURT) api->log("dl1: %d the original's %s is hurt, health %d\n", frames_, THE.name, dv.boss_health); if (dl_events & DL1_E_KIRBY_HURT) api->log("dl1: %d the original's Kirby is hurt, health %d\n", frames_, dv.health); if (dl_kirby && dl_events & (DL1_E_STAR | DL1_E_SWALLOWED)) api->log("dl1: %d the original's Kirby %s\n", frames_, dl_events & DL1_E_STAR ? "spits a star" : "has his mouth full"); }
#ifdef TEST_AGAIN      /* test only: the fight from its start once more, in the same room */
    { static int once; if (frames_ == TEST_AGAIN && !once) { once = 1;
#ifdef TEST_AGAIN_KIRBY
        dl_kirby = TEST_AGAIN_KIRBY;
#endif
        api->log("dl1: %d the fight begins once more, Kirby %d\n", frames_, dl_kirby); fresh(); begin(c); return; } }
#endif
    if (dl_kirby) { if (frames_ == 1) power_had = DL1_P_NONE, power_due = power_kept(); if (dv.fight == DL1_F_RUN) powers(&dl, (void (*)(const char *, ...))api->log, frames_); }
    { static int f; if (dv.fight != f || frames_ == 1) api->log("dl1: %d the original's fight: state %d, his bar %d, Kirby %d\n", frames_, dv.fight, dv.boss_health, dl_kirby ? dv.health : heroes[0].hp); f = dv.fight; }
    if (!beaten) { bar_on(c); counter(c); rm_keep(c); } over(c); if (beaten) { if (!dl_kirby) each(edges, c); return; } { f32 *l = &AT(AT(boss, 864, u64), 32, f32); l[0] = whispy->pos.x; l[1] = whispy->pos.y; } body(c);
    if (dl_kirby) { park(c); return; } swallowed(c); each(edges, c); carriers(c); stand_ins(); each(strikes, c); near_keep();
#ifndef SHIP
    if (frames_ % 60 == 0) api->log("dl1: %d Kirby at %d %d, health %d, mouth %d, ability %d; the original: %d things, %d boxes, his health %d\n", frames_, m_(heroes[0].pos.x - dl_left), m_(heroes[0].pos.y - W.ground), heroes[0].hp, mouth_now(), ability_now(), dv.ngroup, dl_nhaz, dv.boss_health);
#endif
}
static void begin(Ctx *c) {
    f32 hx = AT(the_boss, 52, f32), hy = AT(the_boss, 56, f32); f32 g = (f32)(int)(hy + .5f); W.ground = g; dl_left = (f32)(int)(hx + .5f) - 8; W.left = dl_left; W.right = dl_left + PICTURE_W; W.view = (Box2){{W.left, g - 1}, {W.right, g + 7}}; m_set(heroes, 0, sizeof heroes);      /* whole blocks: the trunk is where Deluxe has its Whispy */
    boss_home = AT(the_boss, 0, u64); heroes_in(); whispy = dl_begin((V3){dl_left + 122 * S16, g + (DL1_GROUND_Y - 317) * S16, 0}); running = whispy != 0; if (!running) { api->log("dl1: the original does not run\n"); return; } rm_quiet(c);
    u32 *h = AT(the_boss, 1032, u32 *); last_hp = h ? (int)h[0] : 0; unit = h && h[1] ? (f32)whispy->hp_full / (f32)h[1] : 1; pix_boss_still(1); dl1_sound_start(api->log); sa_frame(); { int n = dl1_audio(&dl, dl_pcm, 1024); dl1_sound(dl_pcm, n); }
    int made = 0; if (px_comp == boss_home) { px_c = c; for (int i = 0; i < PX_ONE; i++) made += px_make(c, i); }      /* everything that has to be read is read now, behind the game's curtain; then Redream's fast loading has to run out: half a second (star_whispy.c: ahead) */
    Sleep(540); api->log("dl1: fight on, home %d %d, room x 0 at %d, ground %d, Deluxe gives him %d of %d, Kirby %d of %d, %d carriers, %s Kirby\n", m_(hx), m_(hy), m_(dl_left), m_(g), last_hp, h ? (int)h[1] : 0, heroes[0].hp, heroes[0].hp_max, made, dl_kirby ? "the original" : "Deluxe's"); }
static void fresh(void) {      /* before every fight, the first and all others */
    for (int i = 0; i < 4; i++) struck_at_[i] = -99; near_forget(); boss_home = 0; dl_part = 0; running = 0; frames_ = 0; idle = 0; sa_reset(); whispy = 0; lost_h = 0; beaten = clock_off = won_at = parked = lost_told = spat = blow_n = taken_was = hidden_ = partner_wait = 0; dl_buttons = 0; for (int i = 0; i < 4; i++) mouth_was_[i] = 0, known[i] = 0, lost_[i] = held_[i] = 0, striker_[i] = (Carrier){0}, struck_by_[i] = 0; for (int i = 0; i < 96; i++) car[i] = (Carrier){0}; }
static void wait_begin(Ctx *c, void *u) {
    struck_ = 0; the_gauge = 0; gauge_was = 1; the_boss = c->x[1]; his_ability = boss_home = 0; (void)u; orig_wait_begin(c); fresh();
#ifdef TEST_KIRBY2      /* test only: who plays the second fight */
    { static int n; if (n++) dl_kirby = TEST_KIRBY2; }
#endif

    u64 par = AT(the_boss, 768, u64); if (par) AT(AT(par, 8, u64), 68, f32) = -1000.0f; }
static void wait_step(Ctx *c, void *u) { (void)u; if (!running && ready) begin(c); orig_wait(c); }
static int number(const char *name, int none, int top) { char b[16]; u32 n = GetEnvironmentVariableA(name, b, 16); return n != 1 || b[0] < '0' || b[0] > '0' + top ? none : b[0] - '0'; }
#ifndef LOOK0
#define LOOK0 2
#endif
#ifndef KIRBY0
#define KIRBY0 0
#endif
static int load(void) {
    dl_boss = number("DL1_BOSS", 0, DL1_BOSSES - 1);
    static char path[600]; u32 n = GetEnvironmentVariableA("DL1_ROM", path, 600); if (!n || n >= 600) cp(path, "C:\\Games\\DreamLand1\\rom\\dl1.gb", 600); static int z; static u8 *b; if (!b) b = slurp(path, &z); if (!b) { api->log("dl1: cannot read %s\n", path); return 0; }
    colours(); dl_look = number("DL1_LOOK", LOOK0, 2); dl_kirby = number("DL1_KIRBY", KIRBY0, 1); u32 t = GetTickCount(); int extra = number("DL1_EXTRA", 0, 1); dl_ok = dl1_start_boss(&dl, b, (u32)z, dl_boss, extra); api->log("dl1: %s, %d bytes, the original is at %s%s: %d, after %d ms; look %d, Kirby %d\n", path, z, THE.name, extra ? " (Extra Game)" : "", dl_ok, (int)(GetTickCount() - t), dl_look, dl_kirby); return dl_ok; }
__declspec(dllexport) void star_options(void) { running = 0; ready = load(); }      /* for the boss hub: another boss (DL1_BOSS, DL1_EXTRA), between two fights */
__declspec(dllexport) void kirby_mod_main(const KirbyModApi *a) {
    api = a; int bad = 0; pix_start(a); pix_frame = show; for (int i = 0; i < NF; i++) bad += !a->hook(G + fn_at[i], through, (void *)(u64)i, &fn[i]);
    bad += !a->hook(G + 0x7940b4, pass_, &f_clear, &f_clear); bad += !a->hook(G + 0x793f64, pass_, &f_body, &f_body);
    bad += !a->hook(G + 0xafecf4, no_trail, 0, &orig_trail); bad += !a->hook(G + 0x10fcd98, no_spin, 0, &orig_spin); bad += !a->hook(G + 0xd06b10, no_crash, 0, &orig_crash); bad += !a->hook(G + 0x7844a4, no_sweep, 0, &orig_sweep); bad += !a->hook(G + 0xc7dc8c, show_enemies, 0, &orig_show);
    bad += !near_hook(a); bad += !a->hook(G + 0xe721e0, dead_check, 0, &orig_dead); bad += !a->hook(G + 0xe4d468, death_state, 0, &orig_dying); bad += !a->hook(G + 0x10f9a90, death_tune, 0, &orig_tune); bad += !a->hook(G + 0x10fcd98, own_sound, 0, &orig_own); bad += !a->hook(G + 0xf9873c, gauge, 0, &orig_gauge); bad += !a->hook(G + 0xf97ffc, name_, 0, &orig_name); bad += !a->hook(G + 0xafecf4, no_fx, 0, &orig_fx0);
#ifdef TEST_FX
    a->hook(G + 0xafecf4, fx_seen, (void *)0, &orig_fxs[0]); a->hook(G + 0x87d504, fx_seen, (void *)1, &orig_fxs[1]); a->hook(G + 0x8491a8, fx_seen, (void *)2, &orig_fxs[2]);
#endif
    bad += 0; bad += !a->hook(G + 0xcf47a8, swallow, 0, &orig_swallow); bad += !a->hook(G + 0x110a6a0, pads, 0, &orig_pads);
    bad += !a->hook(G + 0xb26764, place, 0, &orig_place); bad += !a->hook(G + 0xf0f5b8, new_kirby, 0, &orig_new); bad += !a->hook(G + 0x764edc, no_se, 0, &orig_se); bad += !a->hook(G + 0xab6260, wait_begin, 0, &orig_wait_begin); bad += !a->hook(G + 0xab649c, wait_step, 0, &orig_wait); bad += !a->hook(G + 0xab2c20, each_frame, 0, &orig_each); bad += !a->hook(G + 0x10f9944, pass_, &rm_stop, &rm_stop);
    ready = load(); a->log("dl1: ready %d, %d of the game's functions not found\n", ready, bad); }
