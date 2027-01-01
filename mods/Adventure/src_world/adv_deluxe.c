/* adv_deluxe.c - the bosses of Kirby's Adventure (1993) in Deluxe: the half of adv_host.c that is different when the world comes from adv_world.c. Made after dl1_deluxe.c (Kirby's Dream Land).
   ADV_BOSS=0..21: the game's bosses and midbosses in its own order (adv_bosses in src/adv.c). ADV_EXTRA=1: the Extra Game (Kirby has half the health).
   ADV_KIRBY=0: Deluxe's 3D Kirby plays (his moves, breath, copies, damage and bar) and stands where the original looks for its own Kirby.
   ADV_KIRBY=1: the original Kirby plays; Deluxe's is hidden, unhurtable and parked, and only carries the health bar, the win and the loss. */
__declspec(dllimport) void *CreateThread(void *, u64, u32 (*)(void *), void *, u32, u32 *); __declspec(dllimport) void Sleep(u32); __declspec(dllimport) u32 GetEnvironmentVariableA(const char *, char *, u32);
#define ADV_SND_LIBS
#include "adv_snd.c"
#undef lost
#undef held
#define S16 (1 / 16.f)
#define VIEW_UP 1.9f        /* so many blocks are free above the original's picture (11 rows of blocks), for Deluxe's bar; below it comes Deluxe's panel */
#define VIEW_H 14.4f        /* how many rows of blocks the screen shows */
#define SIDE_L 1.f          /* how close to the picture's edges the original lets its Kirby (his middle: 16 and 239 pixels, 23 from the top; measured in every room) */
#define SIDE_R (239 * S16)
#define SIDE_T ((23 + ADV_FEET) * S16)
#define OVER_WAIT 300       /* frames that the beaten boss' own ending is shown before the fight ends by itself; taking what he leaves ends it at once */
#define HBARS (dv.health_max ? dv.health_max : 6)

/* ---- the boss: Deluxe's unseen boss gets the original's box, only takes blows, and what they are worth is put together to the original's points */
static ImportFn f_clear, f_body; static void pass_(Ctx *c, void *u) { (*(ImportFn *)u)(c); }
static void callf(Ctx *c, ImportFn f, int n, const u64 *a) { u64 keep[31]; if (!f) return; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; for (int i = 0; i < n; i++) argb[2 + i] = a[i]; fakef.args = argb + 2; argb[1] = 0; c->x[0] = (u64)&fakep; f(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }
static void body(Ctx *c) {      /* Chara.ObjColl.clearBodyColl, addBodyColl(node, radius, from, to), setBodyCollStateHitOnly: a body only while the original can be hit; made anew when it comes back or has another size */
    u64 cl = peek(the_boss + 1080); if (!cl) return; static int had; static s32 hw, hh; const AdvHazard *b = 0; if (dv.fight <= ADV_F_RUN) for (int i = 0; i < dl_nhaz; i++) if (dl_haz[i].kind == ADV_K_BOSS && dl_haz[i].slot == dl_boss_at) b = &dl_haz[i]; if (frames_ < 3) { had = -1; if (frames_ < 2) return; }
    if (b && (had != 1 || hw != b->hw || hh != b->hh)) { hw = b->hw; hh = b->hh; int tall = hh > hw; f32 r = (f32)(tall ? hw : hh) / 4096.f, d = (f32)(tall ? hh - hw : hw - hh) / 4096.f; static f32 from[2], to[2]; from[0] = tall ? 0 : -d; to[0] = tall ? 0 : d; from[1] = tall ? d : 0; to[1] = tall ? -d : 0; callf(c, f_clear, 1, (u64[]){cl}); callf(c, f_body, 5, (u64[]){cl, 0, fl(r), P(from), P(to)});
        static int n; if (n++ < 60) api->log("adv: %d his body: %d by %d pixels, he is at %d %d of the picture\n", frames_, hw >> 8, hh >> 8, (b->x - dv.cam_x) >> 8, (b->y - dv.cam_y) >> 8); had = 1; }
    else if (!b && had) { callf(c, f_clear, 1, (u64[]){cl}); had = 0; } call(c, F_HITONLY, 1, (u64[]){cl}); }
/* whether a blow was a spat star or thing: his mouth has just been emptied, he carries no ability, and it is a blow of a star's size (52 of 315; a kick or a flame has 6 to 22) */
static int spat, mouth_was; static int mouth_now(void) { u64 h = hero_(), m = h ? peek(h + 528) : 0; return m ? (int)peek(m + 40) : 0; }
static int ability_now(void) { u64 h = hero_(), a = h ? peek(h + 544) : 0; return a ? (int)peek(a + 48) : 0; }
/* what one hit of the original's own weapons takes (measured in the original: a hit counts once, then he has his pause). Deluxe's ability number -> the same weapon's points: Sword 5, Cutter 4, Fire 5, Needle 8, Beam 3, Spark 8,
   Stone 10, Parasol 6, Hi-Jump 8, Tornado 6, Hammer 10, Ice 4, Mike 10. The weakest hits there are, a puff of air and a slide, take 2, and so does here what the original has no like of */
static const u8 like[33] = {[1] = 5, [2] = 4, [5] = 5, [6] = 8, [7] = 3, [8] = 8, [9] = 10, [11] = 6, [13] = 8, [14] = 6, [17] = 10, [18] = 4, [25] = 10}; enum { ROD_GAP = 20 };
/* a blow of so many of Deluxe's points on the boss in that slot (0 = the first), as the original's points: a star is worth its 10; everything else what the original's like weapon takes, or the same share of the whole health as in
   Deluxe if that is more. A blow in the original's pause after a hit, or while he cannot be hit, is lost as it is there */
static void blow(int cut, int slot) {
    u32 *h = AT(the_boss, 1032, u32 *); if (!h || cut <= 0) return; if (dv.fight != ADV_F_RUN || dv.boss_health_max < 1) { api->log("adv: %d a blow of %d does not count now (state %d)\n", frames_, cut, dv.fight); return; }
    int at = slot ? slot : dl_boss_at, can = adv_can_hit(&dl, at), a = ability_now(), points = (int)((f32)cut * dv.boss_health_max / (f32)h[1] + .5f), least = a > 0 && a < 33 && like[a] ? like[a] : 2; if (points < least) points = least;
    int star = spat && frames_ - spat < 120 && (slot || cut * 9 >= (int)h[1]) && !a; if (star) spat = 0, points = ADV_STAR;
    if (dl_boss == ADV_ORB) { static int last; points = 1; if (frames_ >= last && frames_ - last < ROD_GAP) can = 0; else if (can) last = frames_; }      /* the Orb has no pause of its own: there every shot takes 1 and the next can follow after 20 frames */
    if (can) can = adv_hit_points(&dl, at, points);
    static int n; if (n++ < 400) api->log("adv: %d %s of %d, ability %d: %d points for the original, %s, his health %d of %d\n", frames_, star ? "a star" : "a blow", cut, a, points, can ? "taken" : "lost", dv.boss_health, dv.boss_health_max); }
/* Deluxe's boss is armoured while he waits (the_boss +984: +20, +28; every blow becomes 0), and that goes on for up to four seconds after his bar is up. The original takes blows as soon as its fight runs; what it lets through then is its own matter (blow) */
static void bare(void) { u64 b = dv.fight == ADV_F_RUN ? AT(the_boss, 984, u64) : 0; if (b) AT(b, 20, u8) = 0, AT(b, 28, u8) = 0; }
static void health(Ctx *c) {
    u32 *h = AT(the_boss, 1032, u32 *); if (!h || !whispy) return; bare(); read_off(); int cut = struck_, m = mouth_now(); struck_ = 0; if (m < mouth_was && !ability_now()) spat = frames_; mouth_was = m; blow(cut, 0); }

/* ---- Kirby */
static f32 *place_of(u64 h) { return &AT(AT(h, 264, u64), 32, f32); }
static void loses(Ctx *c, u64 h) { safe_(c, h, 0); *(&AT(AT(h, 592, u64), 0, int)) = 1; call(c, F_HURT, 3, (u64[]){h, 1, 0}); }
/* what strikes one player stands where that one is, and Deluxe lets it touch who is beside them too. The original asks for each player by himself: whom it has not touched gets it back at once */
static int beside_(void) { for (int i = 0; i < 4 && nhero > 1; i++) if (i != who && frames_ >= struck_at_[i] && frames_ - struck_at_[i] < 20) { f32 dx = heroes[i].pos.x - heroes[who].pos.x, dy = heroes[i].pos.y - heroes[who].pos.y; if (dx * dx + dy * dy <= 9) return i + 1; } return 0; }
static int spared_(Ctx *c, u64 h, int near) { int *hp = &AT(AT(h, 592, u64), 0, int), was = *hp; if (was <= 0) return 0; *hp += lost_[who]; heroes[who].hp = *hp; bar_(c, h, 1); static int m; if (m++ < 60) api->log("adv: %d player %d stood beside player %d, who was struck: from %d back to %d\n", frames_, who + 1, near, was, *hp); return 1; }
static int beaten; static int held_was;
#include "../../DreamLand/src_world/host/near.h"
/* what a touch costs: the original's bars, of 6 (3 in the Extra Game), as a share of the health he has here. Deluxe itself takes its own number first; its flinch and its moment of safety stay */
static void pain(Ctx *c) {
    if (!lost_[who] || dl_kirby) return; u64 h = hero_(); if (!h) return; Obj *k = ME, *by = struck_by && frames_ - struck_at < 20 ? struck_by : 0; struck_by = 0; if (!by) { int q = beside_(); if (q && !(by = reaches(k->pos.x, k->pos.y + .5f)) && spared_(c, h, q)) return; } if (!by) { api->log("adv: %d Kirby hurt for %d by nothing of the original\n", frames_, lost_[who]); return; }
    int m = by->atk[0].power, *hp = &AT(AT(h, 592, u64), 0, int), want = (m * k->hp_max + HBARS - 1) / HBARS, more = want - lost_[who], slot = slot_of(by); int burst = by->live && slot && dl_bursts[slot] && adv_take(&dl, slot, 1);      /* small things end when they touch him, as there */
    api->log("adv: %d Kirby hurt by %s (kind %d), %d of %d: %d of %d, %d left%s\n", frames_, by->type + 27, slot ? dl.n.wram[0x128 + slot] : -1, m, HBARS, want, k->hp_max, *hp - (more > 0 ? more : 0) > 0 ? *hp - (more > 0 ? more : 0) : 0, burst ? ", it bursts" : ""); if (more <= 0 || *hp <= 0) return;
    if (*hp > more) { *hp -= more; k->hp = *hp; bar_(c, h, 0); } else loses(c, h); }
/* the original has hold of its Kirby (swallowed, thrown, a scene): Deluxe's goes along, unseen while the other is */
static int held_was, hidden_, lost_told; static void taken(Ctx *c) {
    u64 h = hero_(); if (!h) return; if (dv.held != held_was) { held_was = dv.held; safe_(c, h, dv.held); static int n; if (n++ < 100) api->log("adv: %d %s, picture %d %d\n", frames_, dv.held ? "the original has hold of Kirby" : "Kirby is free again", (dv.kx - dv.cam_x) >> 8, (dv.ky - dv.cam_y) >> 8); } hidden_ = dv.held && !dv.kshown;
    if (dv.held) pix_hero_put((PixV3){rx(dv.kx), ry(dv.ky + (ADV_FEET << 8)), 0});
    if (dv.cost) { int *hp = &AT(AT(h, 592, u64), 0, int), want = (dv.cost * ME->hp_max + HBARS - 1) / HBARS; api->log("adv: %d the original's grip costs %d of %d\n", frames_, want, *hp); if (*hp > want) { *hp -= want; ME->hp = *hp; bar_(c, h, 0); } else if (*hp > 0) { held_was = 0; loses(c, h); } }
    if (dv.fight >= ADV_F_LOST && !lost_told) { lost_told = 1; api->log("adv: %d the original's Kirby is lost (crushed, fallen or out of time): so is Deluxe's\n", frames_); loses(c, h); } }
/* the ground: the original's blocks are 16 pixels = 1 of Deluxe's. What each number does to the original's Kirby was measured (work/t16.c); 0x16 and 0x17 are slanted ceilings, taken as whole */
static int kind_of(int s) { return s == 0x0D || (s >= 0x16 && s <= 0x21) || (s >= 0x25 && s <= 0x29) || (s >= 0x55 && s <= 0x62) ? 2 : s == 0x0E || s == 0x0F || s == 0x22 ? 1 : 0; }
/* the picture's edges, and what Deluxe's ground of whole blocks cannot be: Whispy's trunk (a wall would stop the stars before they reach him) and the two slanted blocks in the corners of the Grand Wheelie's room */
static f32 far_l, far_r, far_u; static int block_at(f32 x, f32 y) { return adv_solid(&dl, to_x(x) >> 12, to_y(y) >> 12); }
/* nothing to stand on, all four players. Once he is beaten the original's Kirby stays at his height in the picture, also while the picture still moves (measured: work/t50.c; in the other 21 fights he stands on the ground until the room ends): he may rise, he does not sink.
   A player who is lost stays 60 frames where he was and then falls out of the picture (work/t51.c). This goes on after the fight has been handed over, until the room is gone */
#define LOST_STILL 60
static f32 aloft_[4], edge_[4] /* the picture's lower edge a frame ago: that it goes down is no rising of his */; static int won_air[4], lost_air[4]; static int in_air(u64 h, f32 *l) {
    int gone = AT(AT(h, 592, u64), 0, int) <= 0 || fallen_(h); f32 y = l[1] - (won_air[who] ? edge_[who] : pic_b()); edge_[who] = pic_b(); if (!won_air[who] && !lost_air[who]) aloft_[who] = y;
#ifndef SHIP
    if (gone && !won_air[who] && lost_air[who] % 10 == 0) api->log("adv: %d player %d is lost for %d frames, %d above the picture's edge\n", frames_, who + 1, lost_air[who], m_(y));
#endif
    if (gone && !won_air[who]) { if (lost_air[who]++ < LOST_STILL) l[1] = pic_b() + aloft_[who]; return 1; } lost_air[who] = 0;
    if (dv.fight != ADV_F_WON && dv.fight != ADV_F_WON_OVER) return 0; if (aloft_[who] < 2 * S16 && !dl_kirby) aloft_[who] = 2 * S16; if (!won_air[who]++) api->log("adv: %d player %d stays in the air, %d above the picture's edge\n", frames_, who + 1, m_(aloft_[who])); if (y > aloft_[who]) aloft_[who] = y; l[1] = pic_b() + aloft_[who]; return 0; }
/* the lowest place of a fight in the air, for a walk module beside this one (its original Kirby falls by himself): STAR_FLOOR, in thousandths of a block; the walk takes it away when a stage begins */
__declspec(dllimport) int SetEnvironmentVariableA(const char *, const char *);
static void tell_floor(f32 y) { char t[12]; int v = (int)(y * 1000), n = 0, k = 1; if (v < 1) return; while (k * 10 <= v) k *= 10; for (; k; k /= 10) t[n++] = (char)('0' + v / k % 10); t[n] = 0; SetEnvironmentVariableA("STAR_FLOOR", t); }
/* after the win the players can still run about until the game leaves the room: nobody runs off the ground then (Deluxe's own floor is gone here, and a fall would lose the won run) */
static void edges(Ctx *c) {
    (void)c; u64 h = hero_(); if (!h || (dv.held && !beaten)) return; f32 *l = place_of(h); if (THE.flying ? in_air(h, l) : beaten && (dl_kirby || AT(AT(h, 592, u64), 0, int) <= 0)) return; f32 a = pic_l() + SIDE_L, b = pic_l() + SIDE_R, t = pic_t() - SIDE_T, u = pic_b() - 1; if (dl_boss == ADV_WHISPY) b = pic_l() + 169 * S16; if (kind_of(block_at(a - .3f, l[1] + .5f)) == 2) a += .5f; if (kind_of(block_at(b + .3f, l[1] + .5f)) == 2) b = pic_l() + 14.5f; /* beside a wall: half his width from it */
    if (l[0] < a) l[0] = a; if (l[0] > b) l[0] = b; if (l[1] > t) l[1] = t; if (THE.flying && l[1] < u + 1 + 2 * S16) l[1] = u + 1 + 2 * S16; if (THE.flying && !who) tell_floor(u + 1 + 2 * S16); /* the original's own lowest place: feet 173 of 175 */
    int s = block_at(l[0] - .45f, l[1] + .02f); if (s == 0x11) { f32 x = l[0] - .45f, fx = x - (f32)px_floor(x), fy = l[1] - (f32)px_floor(l[1] + .001f); if (fy < 1 - fx) l[0] += 1 - fx - fy; } s = block_at(l[0] + .45f, l[1] + .02f); if (s == 0x10) { f32 x = l[0] + .45f, fx = x - (f32)px_floor(x), fy = l[1] - (f32)px_floor(l[1] + .001f); if (fy < fx) l[0] -= fx - fy; } }
static ImportFn orig_swallow; static void swallow(Ctx *c, void *u) { (void)u; u64 q = c->x[0], e = running && q ? peek(q + 40) : 0;
    if (e) { for (int i = 6; i < SLOTS; i++) if (car[i].id && car[i].made && car[i].e == e) { AT(e, 68, int) = 0; car[i].eaten = 1; int ok = adv_take(&dl, i, 0); static int n; if (n++ < 200) api->log("adv: %d Kirby swallows %s %d: %d\n", frames_, pool_o[i].type + 27, i, ok); } for (int i = 0; i < 4; i++) if (striker_[i].made && striker_[i].e == e) AT(e, 68, int) = 0; }
    orig_swallow(c); }
static int ability_of(Obj *o) { (void)o; return 0; }
static ImportFn orig_dead; static void dead_check(Ctx *c, void *u) { (void)u; idle++; u64 h = peek(c->x[0]); if (here_() && h && whispy && dv.fight >= ADV_F_WON && dv.fight <= ADV_F_WON_OVER) for (int i = 0; i < 4; i++) if (known[i] == h && AT(AT(h, 592, u64), 0, int) <= 0) AT(AT(h, 592, u64), 0, int) = 1;      /* nobody falls any more once he is beaten */
    orig_dead(c); }
/* A fight that the original Kirby has lost: his death with its tune is over by now, so Deluxe's own is not shown a second time. Its death state (e4d468) counts at +16 and begins to fade out at +2708 of the player's parameters: once it has set itself up (+48) the count goes right before that.
   60 steps after its beginning it would ask for its own tune (efbbf8: BGM_NOLP_DEAD1): it gets "_NO_SOUND", which Deluxe itself has asked for at the beginning. Its own death sound (SE_Hero_Dead, source hero+656, 1304) is left out */
static u64 lost_h; static int lost_now(void) { return lost_h && dl_kirby && here_(); }
static ImportFn orig_dying; static void death_state(Ctx *c, void *u) { (void)u; u64 s = c->x[0], h = s ? peek(s + 8) : 0;
    if (h && lost_now() && h == lost_h && AT(s, 48, u8)) { u64 q = peek(h + 200); int lim = q ? AT(q, 2708, int) : 0, *n = &AT(s, 16, int); if (lim > 1 && *n >= 0 && *n < lim - 1) { api->log("adv: %d Deluxe's death goes from step %d to its end, %d\n", frames_, *n, lim); *n = lim - 1; } }
    orig_dying(c); }
#include "../../DreamLand/src_dx/room_music.h"
static ImportFn orig_tune; static void death_tune(Ctx *c, void *u) { (void)u; u64 from = c->x[0]; int rank = (int)c->x[3]; if (lost_now() && c->x[30] == G + 0xefbbf8) { api->log("adv: %d Deluxe's own death tune left out\n", frames_); c->x[2] = G + 0x12c22a1; } orig_tune(c); rm_asked(from, rank); }
static int dead_sound(u64 name) { return peek(name) == 0x5f6f7265485f4553ull && (peek(name + 8) & 0xffffffffffull) == 0x64616544; }      /* SE_Hero_Dead */
static ImportFn orig_own; static void own_sound(Ctx *c, void *u) { (void)u; if (lost_now() && dead_sound(c->x[2])) { u64 b = peek(lost_h + 656); if (b && c->x[0] == b + 1304) { api->log("adv: %d Deluxe's own death sound left out\n", frames_); return; } } orig_own(c); }
/* the original Kirby plays: Deluxe's waits, and his bar shows the other's health */
static int parked; static void park(Ctx *c) {
    u64 h = hero_(); if (!h) return; if (!parked) { parked = 1; safe_(c, h, 1); } pix_hero_put((PixV3){pic_l() + 8, pic_b() + 2, 0});
    int *hp = &AT(AT(h, 592, u64), 0, int), v = (dv.health * hp[1] + HBARS - 1) / HBARS; if (v < 1 && dv.fight != ADV_F_LOST_OVER) v = 1; if (dv.fight == ADV_F_LOST_OVER) { if (!lost_told) { lost_told = 1; lost_h = h; safe_(c, h, 0); *hp = 0; bar_(c, h, 0); api->log("adv: %d the original Kirby has lost, over to the game\n", frames_); } return; }
    if (*hp != v && *hp > 0 && dv.health_max) { int up = v > *hp; *hp = v; bar_(c, h, up); } }

/* ---- the picture: the original's own pixels in the console's own colours, 16 to a block. Without perspective, so everything can stand well apart in depth: whatever the original draws in front is in front */
static u32 sky_rgb[129]; static void colours(void) { for (int i = 0; i < 64; i++) sky_rgb[1 + i] = sky_rgb[65 + i] = nes_rgb[i]; }
static u8 lpx[ADV_PIC_W * ADV_PIC_H]; static int level_made; static f32 wall_z;
static void level(void) {
    static const u8 flat[(ADV_PIC_W / 8) * (ADV_PIC_H / 8)]; if (!level_made || dv.bg_changed) { level_made = 1; for (int y = 0; y < ADV_PIC_H; y++) { const u8 *q = dv.bg[y < ADV_SPR_H ? y : ADV_SPR_H - 1]; for (int x = 0; x < ADV_PIC_W; x++) lpx[y * ADV_PIC_W + x] = (u8)((q[x] & 63) + (q[x] & 64 ? 1 : 65)); } }
    PixLevel l = {lpx, flat, ADV_PIC_W / 8, ADV_PIC_H / 8, sky_rgb, 129, 65, {pic_l(), pic_t(), wall_z}, S16, PIX_LOOK_SPRITE, 0}; pix_level(&l); }
#ifdef TEST_DUMP      /* test only: every fourth picture as it should be, a byte (the console's colour) a pixel, to be measured against the screen */
__declspec(dllimport) int WriteFile(void *, const void *, u32, u32 *, void *);
static u8 should[ADV_PIC_W * ADV_PIC_H]; static void paint_begin(void) { for (int i = 0; i < ADV_PIC_W * ADV_PIC_H; i++) should[i] = dv.bg[i / ADV_PIC_W][i % ADV_PIC_W] & 63; }
static void paint(const u8 *b, int w, int h, int x0, int y0) { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { int v = b[y * w + x], X = x0 + x, Y = y0 + y; if (v && X >= 0 && X < ADV_PIC_W && Y >= 0 && Y < ADV_PIC_H) should[Y * ADV_PIC_W + X] = dv.obj[(v - 1) / 3][(v - 1) % 3 + 1] & 63; } }
static void paint_end(void) { static void *f; static int last; if (frames_ == last || frames_ % 4) return; last = frames_; if (!f) { char p[300]; u32 k = GetEnvironmentVariableA("ADV_DUMP", p, 300); if (!k || k >= 300) return; f = CreateFileA(p, 0x40000000u, 1, 0, 2, 0, 0); } static struct { int frame, look, x, y; u8 p[ADV_PIC_W * ADV_PIC_H]; } o; PixV3 k = pix_hero_at(); o.frame = frames_; o.look = dl_look; o.x = m_(k.x - pic_l()); o.y = m_(pic_t() - k.y); for (int i = 0; i < ADV_PIC_W * ADV_PIC_H; i++) o.p[i] = should[i]; u32 n; WriteFile(f, &o, sizeof o, &n, 0); }
#else
#define paint_begin()
#define paint(...)
#define paint_end()
#endif
static f32 deep(const AdvGroup *g) { int w = g->maxx - g->minx, h = g->maxy - g->miny, m = w < h ? w : h; return dl_look == PIX_LOOK_VOXEL ? (f32)(m / 2 + 2) * S16 : dl_look == PIX_LOOK_EXTRUDED ? 5 * S16 : S16; }      /* how far it stands out to the front and the back */
static void thing(const AdvGroup *g, int id, f32 z) {
    enum { N = 176 }; static u8 b[N * N]; int w = g->maxx - g->minx, h = g->maxy - g->miny, ord[ADV_MAXCELL]; if (w < 1 || h < 1 || w > N || h > N) return; m_set(b, 0, w * h); int gx = (g->x >> 8) - (dv.cam_x >> 8), gy = (g->y >> 8) - (dv.cam_y >> 8);
    for (int i = 0; i < g->ncell; i++) { int j = i; while (j && g->cell[ord[j - 1]].oam < g->cell[i].oam) ord[j] = ord[j - 1], j--; ord[j] = i; }      /* the lower number is in front: painted last */
    for (int n = 0; n < g->ncell; n++) { const AdvCell *q = &g->cell[ord[n]]; for (int i = 0; i < 128; i++) { if (!q->px[i]) continue; int x = q->dx + i % 8, y = q->dy + i / 8, X = gx + x, Y = gy + y; if (q->behind && X >= 0 && X < ADV_PIC_W && Y >= 0 && Y < ADV_PIC_H && dv.bg[Y][X] & 64) continue; b[(y - g->miny) * w + x - g->minx] = (u8)(q->pal * 3 + q->px[i]); } } paint(b, w, h, gx + g->minx, gy + g->miny);
    u32 pal[13] = {0}; for (int p = 0; p < 4; p++) for (int i = 1; i < 4; i++) pal[p * 3 + i] = nes_rgb[dv.obj[p][i] & 63];
    PixV3 at = {pic_l() + (gx + (g->minx + g->maxx) * .5f) * S16, pic_t() - (gy + g->maxy) * S16, z}; if (g->slot < SLOTS && dl_held[g->slot].hold && pool_o[g->slot].live) at.z = 1;      /* in Kirby's breath: the original has it where Deluxe's inhale carries it (sa_frame) */
    PixThing t = {b, w, h, pal, 13, 0, at, S16, 0, dl_look, 4, 0}; pix_draw(id, &t); }
static void things(void) {      /* the last is in front; all of them behind Deluxe's Kirby */
    f32 z[ADV_MAXGROUP], at = dl_kirby ? 0 : -.6f; for (int i = dv.ngroup; i-- > 0;) { at -= deep(&dv.group[i]); z[i] = at; } wall_z = at - .1f;
    u64 used[2] = {0}; for (int i = 0; i < dv.ngroup; i++) { const AdvGroup *g = &dv.group[i]; int id = 1 + (g->slot < 31 ? g->slot : 30) + (g->back ? 32 : 0); while (used[id >> 6 & 1] >> (id & 63) & 1 && id < 127) id++; used[id >> 6 & 1] |= 1ull << (id & 63); thing(g, id, z[i]); } }
static void curtains(void) {      /* round the original's picture there is nothing; what its things have beyond its edges is not seen there either */
    static u8 one[8 * 20]; static const u32 dark[2] = {0, 0x000000}; if (!one[0]) for (int i = 0; i < 160; i++) one[i] = 1; f32 l = pic_l() + dv.x0 * S16, r = pic_l() + 16, b = pic_t() - ADV_SPR_H * S16, z = 3;
    PixThing t = {one, 8, 20, dark, 2, 77, {l - 4, b - 4, z}, 1, 0, PIX_LOOK_SPRITE, 0, 0}; pix_draw(140, &t); t.at.x = r + 4; pix_draw(141, &t); PixThing d = {one, 32, 4, dark, 2, 78, {pic_l() + 8, b - 4, z}, 1, 0, PIX_LOOK_SPRITE, 0, 0}; pix_draw(142, &d); }
static int showing; static void show_off(const char *why) { if (!showing) return; showing = 0; pix_ortho(0, 0, 0); pix_view(0, 0, 0); pix_hide_stage(0); pix_hide_boss(0); pix_hide_kirby(0); api->log("adv: the picture is the game's again (%s)\n", why); }
/* the camera of any other place, and Kirby made anew for another room: the fight's own picture ends with its room, however it is left */
static u32 place_tick; static ImportFn orig_place, orig_new; static void place(Ctx *c, void *u) { (void)u; place_tick = GetTickCount(); if (showing && (!running || peek(c->x[0]) != boss_home)) show_off("another place's camera"); orig_place(c); }
static void new_kirby(Ctx *c, void *u) { u64 m = c->x[0]; (void)u; if (running && (!px_hero || !px_body() || m == px_body())) { running = 0; boss_home = 0; show_off("a new room"); } orig_new(c); }
static void show(Ctx *c) {
    int on = running && the_boss && boss_home && px_comp == boss_home; if (!on) { if (showing) { show_off("no fight here"); pix_begin(c); pix_end(c); } return; }
    if (!showing) { showing = 1; level_made = 0; colours(); api->log("adv: %d the original's picture is on, look %d\n", frames_, dl_look); }
    f32 mx = pic_l() + (dv.x0 + ADV_PIC_W) * .5f * S16, my = pic_t() + VIEW_UP - VIEW_H / 2; pix_ortho(1, VIEW_H, 0); pix_view(1, mx, my); pix_hide_stage(1); pix_hide_boss(1); pix_hide_kirby(dl_kirby || hidden_);
    paint_begin(); pix_begin(c); pix_backdrop(0, -20); if (dv.shown) { things(); level(); } curtains(); pix_end(c); if (dv.shown) paint_end();
    PixV3 k = pix_hero_at(); k.x -= pic_l(); k.y = pic_t() - k.y; if (k.x < far_l) far_l = k.x; if (k.x > far_r) far_r = k.x; if (k.y < far_u) far_u = k.y;
#ifndef SHIP
    static int told; if (frames_ > 30 && told != frames_ && frames_ % 300 == 40) { told = frames_; f32 x, y, x2, y2; for (int d = -6; d <= 2; d += 4) if (pix_screen((PixV3){pic_l(), pic_t(), (f32)d}, &x, &y) && pix_screen((PixV3){pic_l() + 16, pic_b(), (f32)d}, &x2, &y2)) api->log("adv: %d depth %d: the picture's left %d, right %d, top %d, bottom %d of 100000\n", frames_, d, (int)(x * 100000), (int)(x2 * 100000), (int)(y * 100000), (int)(y2 * 100000));
        api->log("adv: %d Kirby went from %d to %d, up to %d; faces %d, things %d, built %d, lost %d, wall at %d, worst %d us\n", frames_, m_(far_l), m_(far_r), m_(far_u), pix_stats.quads, pix_stats.shown, pix_stats.built, pix_stats.lost, m_(wall_z), (int)(pix_stats.ms_max * 1000)); pix_stats.ms_max = 0; }
#endif
}

/* ---- the buttons: Minus changes the look; for the original Kirby everything but Plus goes to the original, as long as the fight moves (in the game's menus it is the game's). X is its Select: he throws his ability away */
enum { PAD_A = 1, PAD_B = 2, PAD_X = 4, PAD_Y = 8, PAD_PLUS = 0x400, PAD_MINUS = 0x800, PAD_LEFT = 0x1000, PAD_UP = 0x2000, PAD_RIGHT = 0x4000, PAD_DOWN = 0x8000 };
#ifdef TEST_BOT
#include "adv_bot.c"
#endif
/* what the original gives its Kirby for a fight is Deluxe's Kirby's too. Against Nightmare the Star Rod: it stays the original's own (its shots, their strength, speed and size); Deluxe's Kirby only says when, and does nothing else with that button.
   Against Meta Knight the sword: Deluxe's Sword, given the way the game itself does it when he has swallowed something: the ability (e18108), then what he wears and holds (e19330), its name (fa8d70). The original's Kirby cannot lose it there, so it comes back after a hit */
static int is_kirby(u64 h) { return h && AT(h, 140, int) < 4; }
static int rod(void) { return dv.ability == 0x18 && dl_boss >= ADV_ORB && dv.fight <= ADV_F_WON && is_kirby(hero_()); }
static int fire_held;      /* player 1's attack button is down */
static void give(Ctx *c, u64 h, u64 a, int which) { int old = ability_now(); plain(c, F_POWER, a, (u64)which, 0); AT(a, 128, int) = 2; AT(a, 140, u8) = 1; plain(c, F_POWER_ON, a, 0, 0); AT(a, 72, int) = 1; u64 all = peek(peek(peek(h) + 232) + 208), g = all ? peek(all + (u64)AT(h, 148, int) * 4448 + 26256) : 0;
    if (g) plain(c, F_POWER_NAME, g, (u64)which, 0); api->log("adv: %d ability %d for Kirby, he had %d and now has %d\n", frames_, which, old, ability_now()); }
static void sword(Ctx *c) {
    static int without, had; u64 h = hero_(), a = is_kirby(h) ? peek(h + 544) : 0; if (frames_ < 3) had = without = 0; if (dl_boss != ADV_META || dv.ability != 3 || dv.held || dv.fight > ADV_F_RUN || !a || frames_ < 3) return; if (ability_now() == 1) { had = 1; without = 0; return; }
    if (without++ < (had ? 45 : 0) || mouth_now() || fire_held || fallen_(h) || heroes[0].hp < 1) return; without = 0; give(c, h, a, 1); }
static ImportFn orig_pads; static int unheard_[2]; static u64 pad_kept;      /* what was held when the fight went on after a pause: not heard before it is let go */
static void pads(Ctx *c, void *u) {
    (void)u; u64 st = c->x[0]; int id = AT(c->x[1], 0, int); orig_pads(c); if (showing && place_tick && (int)(GetTickCount() - place_tick) > 1500) show_off("the room is not drawn any more"); if (id != 0 && id != 32) return; static int still_; int moves = running && !beaten && unheard_[id == 32]++ < 15;      /* a pause: the game asks for the buttons, and the fight makes no step. Not by the clock: a PC that stops for a moment is no pause, what he holds down goes on */
    if (!moves) { still_ = 1; dl_buttons = 0; return; }
#ifdef TEST_BOT
    bot(st);
#endif
    u64 b = AT(st, 8, u64); if (still_) still_ = 0, pad_kept = b; pad_kept &= b; static u64 was; if (b & ~was & PAD_MINUS && !(pad_kept & PAD_MINUS)) { dl_look = (dl_look + 1) % LOOKS; api->log("adv: %d look %d\n", frames_, dl_look); } was = b; AT(st, 8, u64) = b & ~(u64)PAD_MINUS;
    if (!dl_kirby) { dl_buttons = 0; fire_held = (b & (PAD_B | PAD_Y)) != 0; if (rod()) { if (b & ~pad_kept & (PAD_B | PAD_Y)) dl_buttons = NES_B; AT(st, 8, u64) &= ~(u64)(PAD_B | PAD_Y); adv_outside_side(&dl, !pix_hero_right()); } return; }
    int x = AT(st, 16, int), y = AT(st, 20, int), g = 0; u64 n = b & ~pad_kept; if (n & PAD_A) g |= NES_A; if (n & PAD_B) g |= NES_B; if (n & PAD_X) g |= NES_SELECT; if (n & PAD_LEFT || x < -16000) g |= NES_LEFT; if (n & PAD_RIGHT || x > 16000) g |= NES_RIGHT; if (n & PAD_UP || y > 16000) g |= NES_UP; if (n & PAD_DOWN || y < -16000) g |= NES_DOWN;
    dl_buttons = g; AT(st, 8, u64) = b & PAD_PLUS; AT(st, 16, u64) = AT(st, 24, u64) = 0; }

/* ---- start, every frame, end */
static u64 arena_(void) { return arena(); }
#ifdef TEST_ROUND      /* test only: after every win the next of the 22, the hub's bot goes in again and again */
static int round_ = -1, round_due; static int load(void);
#endif
static int won_at, clock_off;
static void over(Ctx *c) {
    if (dv.fight != ADV_F_WON && dv.fight != ADV_F_WON_OVER) return;
    if (!clock_off) { clock_off = 1; won_at = frames_; call(c, F_WON, 1, (u64[]){the_boss}); call(c, F_TIME, 1, (u64[]){arena_()}); api->log("adv: %d the original's %s has no health left, the clock stops\n", frames_, THE.name); }
    if (beaten) return; static int pulled; if (dl_kirby && dv.fight == ADV_F_WON) { if (dv.kbreath) for (int i = 0; i < dv.ngroup; i++) if (dv.group[i].kind == ADV_K_BOSS) pulled = frames_; if (pulled > won_at && frames_ - pulled < 30 && frames_ - won_at < 1200) return; if (dv.kmouth && frames_ - won_at < 1200) return; }      /* a beaten mid boss lies there for 5 to 6 seconds and gives his ability: the fight waits while the original Kirby pulls him in or has him in his mouth, as the original's room does */
    int end = dv.fight == ADV_F_WON_OVER; const char *why = "the original's ending is through"; f32 kx = dl_kirby ? rx(dv.kx) : heroes[0].pos.x, ky = dl_kirby ? ry(dv.ky) : heroes[0].pos.y + .5f;
    if (frames_ - won_at > 60) for (int i = 0; i < dv.ngroup && !end; i++) { const AdvGroup *g = &dv.group[i]; if (g->kind != ADV_K_ITEM) continue; f32 x = rx(g->x) - kx, y = ry(g->y) - ky; if (x * x + y * y < 1) end = 1, why = "Kirby has what he left"; } if (frames_ - won_at > OVER_WAIT) end = 1, why = "his ending was long enough";
    if (!end) return; W.nev = 1; W.ev[0].what = EV_CLEAR; beaten = 1;
#ifdef TEST_ROUND
    round_due = 1;
#endif
    u32 *h = AT(the_boss, 1032, u32 *); h[2] = 0; h[6] = 0; h[0] = 0; { u64 k = hero_(); if (k && (parked || held_was)) safe_(c, k, 0); parked = held_was = hidden_ = 0; } api->log("adv: %d he is beaten (%s), over to the game\n", frames_, why); call(c, F_OVER, 2, (u64[]){arena_(), 1}); }
static void planned(void) {
#ifdef TEST_ALIVE      /* test only: kept healthy up to that frame, so that a long fight can be watched */
    { u64 h = hero_(); if (h && !dl_kirby && frames_ < TEST_ALIVE) { int *hp = &AT(AT(h, 592, u64), 0, int); if (hp[0] > 0 && hp[0] < hp[1] / 2) { hp[0] = hp[1]; heroes[0].hp = hp[1]; } } if (dl_kirby && frames_ < TEST_ALIVE) dl.n.ram[0x597] = dl.n.ram[0x596]; }
#endif
#ifdef TEST_BLOW      /* test only: small blows of that many points every half second */
    if (frames_ > 200 && frames_ % 30 == 0 && dv.fight == ADV_F_RUN) { if (dl_kirby) adv_hit_boss(&dl, 1); else { u32 *h = AT(the_boss, 1032, u32 *); h[0] -= TEST_BLOW; } }
#endif
}
/* Deluxe's bar for his health, with the name: Deluxe's Whispy puts it up in his script, at the end of the entrance that is left out here. It comes when the original's own bar is full and the fight is on */
static ImportFn orig_name; static void name_(Ctx *c, void *u) { (void)u; orig_name(c); }
static void bar_on(Ctx *c) { if (the_gauge || dv.fight != ADV_F_RUN || !orig_name || !orig_gauge) return; u64 k = peek(the_boss), d = k ? peek(peek(peek(k + 232) + 208) + 10800) : 0; if (!d) return; u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i];
    c->x[0] = d; c->x[1] = 0; orig_name(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; the_gauge = d; gauge_was = -1; api->log("adv: %d his bar and name are up, %d of %d\n", frames_, dv.boss_health, dv.boss_health_max); }
/* what Deluxe's Whispy, who plays his own entrance unseen, starts from his script (Scn.Step.Snd.SeRequestor.Start) is not to be heard, nor are his effects to be seen (falling leaves and dust, 2163 and 2164; what starts them is a part of himself, at +5496) */
/* the original's Kirby fights: Deluxe's own goes along unseen, his sources (8 to 1304 of the piece at hero+656) stay silent; those of the game, from 1304 on, sound */
static int unseen_sound(u64 r) { if (!dl_kirby || !running || beaten || !px_hero) return 0; u64 b = peek(px_hero + 656); return b && r >= b + 8 && r < b + 1304; }
static int in_boss; static ImportFn orig_se; static void no_se(Ctx *c, void *u) { (void)u; if (in_boss && here_() && !beaten) { static int n; if (n++ < 3) api->log("adv: %d a sound of Deluxe's Whispy left out\n", frames_); return; } orig_se(c); }
static ImportFn orig_fx0; static void no_fx(Ctx *c, void *u) { (void)u; if (running && the_boss && c->x[0] >= the_boss && c->x[0] < the_boss + 0x2000) { static int n; if (n++ < 3) api->log("adv: %d effect %d of Deluxe's Whispy left out\n", frames_, (int)(u32)c->x[1]); c->x[0] = 0; return; } orig_fx0(c); }
static f32 stay_[4][2]; static int bare_;
static u32 ground_was; static int ground_ok, open_;      /* open_: so many frames without walls. Deluxe moves its Kirby from where he was to where he is put, and a wall between the two would stop him */
/* after the whole room has been moved by many blocks: Deluxe takes its Kirby to his new place in one sweep, and the ground there would stop him on the way (Heavy Mole, 22 blocks up through the ground below the tunnel: 9 too low, and
   the original called him lost). So for that step there is no ground, and he is put to his place again, ten times at most, should something else have stopped him; until then the original has him where he was */
static void stay(void) {
    if (!bare_) return; int far = 0; for (int i = 0; i < 4; i++) { u64 h = player_(i); if (!h || (i && !known[i])) continue; f32 *l = place_of(h), dx = l[0] - stay_[i][0], dy = l[1] - stay_[i][1]; if (dx * dx + dy * dy < 1) { if (dy < 0) l[1] = stay_[i][1]; continue; } far = 1; l[0] = l[3] = stay_[i][0]; l[1] = l[4] = stay_[i][1];
        static int n; if (n++ < 60) api->log("adv: %d player %d was stopped on the way to his new place, %d %d short: put there again\n", frames_, i + 1, m_(dx), m_(dy)); }
    ground_ok = 0; if (far && --bare_) open_ = 3; else bare_ = 0, open_ = 2; }
static void ground_(void) {
    if (dl_kirby) return; f32 feet = 1e9f; if (open_ > 0) { u64 k = hero_(); open_--; if (k) feet = place_of(k)[1] + .1f; } u32 h = 2166136261u ^ (open_ > 0) ^ (u32)(org_x * 77 + org_y) ^ (u32)(dv.cam_x >> 12) << 8 ^ (u32)(dv.cam_y >> 12) << 20; for (int i = 0; i < ADV_BH * ADV_BW; i++) h = (h ^ dv.solid[i / ADV_BW][i % ADV_BW]) * 16777619u; if (!dv.shown || (ground_ok && h == ground_was)) return; if (!pix_solid_begin()) return; if (bare_) return;
    int n1 = 0, n2 = 0, bx = dv.cam_x >> 12, by = dv.cam_y >> 12; for (int y = 0; y < ADV_BH; y++) for (int x = 0; x < ADV_BW; x++) { if (dl_boss == ADV_WHISPY && y < 10) continue; int s = kind_of(dv.solid[y][x]); if (!s) continue; f32 a = rx((bx + x) << 12), b = ry((by + y + 1) << 12); if (feet < 1e8f && b + 1 > feet) continue; if (s == 1) pix_shelf(a, b, a + 1, b + 1), n1++; else pix_solid(a, b, a + 1, b + 1), n2++; }
    ground_ok = 1; ground_was = h; static int n; if (n++ < 60) api->log("adv: %d ground made, %d solid blocks and %d platforms\n", frames_, n2, n1); }
static void sound(void) { int n = adv_audio(&dl, dl_pcm, 1024); adv_sound(dl_pcm, n); }
/* one step of the original, and everything that hangs on where its picture is */
__declspec(dllimport) int SetEnvironmentVariableA(const char *, const char *);
static int power_ready = -1; static int power_kept_(void);
static void power_told(void) {      /* the ability he has now is his in the next room too (src_mod/adv_walk.c); the Star Rod stays in the original's last fights */
    static int was = -2; if (frames_ < 3) { was = power_kept_(); return; } if (!dl_kirby || (dv.fight != ADV_F_RUN && dv.fight != ADV_F_WON) || dv.ability == was) return; was = dv.ability; int p = was > 23 ? -1 : was; char b[3] = {(char)('0' + (p > 9 ? p / 10 : p)), (char)(p > 9 ? '0' + p % 10 : 0), 0}; SetEnvironmentVariableA("ADV_POWER", p < 0 ? 0 : b); api->log("adv: %d his ability: %d\n", frames_, dv.ability); }
static void step(void) { sa_frame(); sound(); power_told(); int mx, my; if (dv.shown && rebase(0, &mx, &my)) { static int n; if (n++ < 60) api->log("adv: %d the picture comes to the edge of Deluxe's room: all moves by %d %d blocks\n", frames_, mx, my); open_ = 3; ground_ok = 0; bare_ = 10; for (int i = 0; i < 4; i++) { u64 h = player_(i); if (!h) continue; f32 *l = place_of(h); l[0] += mx; l[1] += my; edge_[i] += my; l[3] += mx; l[4] += my; heroes[i].pos.x += mx; heroes[i].pos.y += my; stay_[i][0] = l[0]; stay_[i][1] = l[1]; } for (int i = 0; i < SLOTS; i++) dl_held[i].x += mx, dl_held[i].y += my; ground_(); }
    W.left = pic_l(); W.right = pic_l() + 16; W.view = (Box2){{W.left, pic_b()}, {W.right, pic_t()}}; dl_objects(); }
static void begin(Ctx *c); static void fresh(void); static void each_frame(Ctx *c, void *u) {
    u64 boss = AT(c->x[0], 8, u64); (void)u; in_boss = boss == the_boss; orig_each(c); in_boss = 0; if (boss != the_boss || !ready || !running) return; idle = 0; unheard_[0] = unheard_[1] = 0; last_tick = GetTickCount(); frames_++; boss_home = AT(the_boss, 0, u64); for (int i = 0; i < 4; i++) known[i] = player_(i); if (frames_ == 1) ground_ok = 0, open_ = 14, bare_ = 0;
    if (frames_ > 1 && frames_ <= 12 && !dl_kirby) pix_hero_put((PixV3){rx(dv.kx), ry(dv.ky + (ADV_FEET << 8)), 0});      /* the game itself still sets him to its own place in the first frames */
    if (frames_ == 1) { far_l = far_u = 1e9f; far_r = -1e9f; pix_hero_put((PixV3){rx(dv.kx), ry(dv.ky + (ADV_FEET << 8)), 0}); api->log("adv: Kirby stands where the original's stood, %d %d of the picture\n", (dv.kx - dv.cam_x) >> 8, (dv.ky - dv.cam_y) >> 8); }
    stay(); ground_(); heroes_in(); each(pain, c); planned(); if (!beaten) health(c); int dead = !dl_kirby && fallen_(hero_()); if (!dl_kirby && !dv.held && dv.shown) { static s32 x, y; if (open_ <= 0 || frames_ <= 16) x = to_x(heroes[0].pos.x), y = to_y(heroes[0].pos.y); /* right after the room has been moved the game may show him at his old place for a moment: the original would call him lost */ s32 low = dv.cam_y + (173 << 8); if (THE.flying && y > low) y = low; adv_outside(&dl, 1, x, y); }
    if (!dead && dv.fight != ADV_F_WON_OVER && dv.fight != ADV_F_LOST_OVER) { step(); static int n; if (dl_events & ADV_E_BOSS_HURT && n++ < 400) api->log("adv: %d the original's %s is hurt, health %d\n", frames_, THE.name, dv.boss_health); if (dl_events & ADV_E_KIRBY_HURT) api->log("adv: %d the original's Kirby is hurt, health %d\n", frames_, dv.health); if (dl_events & ADV_E_ABILITY) api->log("adv: %d the original's Kirby has ability %d\n", frames_, dv.ability); }
#ifdef TEST_AGAIN      /* test only: the fight from its start once more, in the same room */
    { static int once; if (frames_ == TEST_AGAIN && !once) { once = 1; api->log("adv: %d the fight begins once more\n", frames_); fresh(); begin(c); return; } }
#endif
    { static int f; if (dv.fight != f || frames_ == 1) api->log("adv: %d the original's fight: state %d, his health %d of %d, Kirby %d\n", frames_, dv.fight, dv.boss_health, dv.boss_health_max, dl_kirby ? dv.health : heroes[0].hp); f = dv.fight; }
    if (!beaten) { bar_on(c); counter(c); rm_keep(c); } over(c); if (beaten) { each(edges, c);
#ifndef SHIP
    if (THE.flying && frames_ % 15 == 0) api->log("adv: %d after the win: Kirby in the picture at %d %d, health %d\n", frames_, (to_x(heroes[0].pos.x) - dv.cam_x) >> 8, (to_y(heroes[0].pos.y) - dv.cam_y) >> 8, heroes[0].hp);
#endif
        return; } { f32 *l = &AT(AT(boss, 864, u64), 32, f32); l[0] = whispy->pos.x; l[1] = whispy->pos.y; } body(c);

#ifdef TEST_REAL      /* test only: any ability, HUB_ABILITY = Deluxe's number */
    { static int p = -1; if (p < 0) { char b[8]; u32 n = GetEnvironmentVariableA("HUB_ABILITY", b, 8); p = n == 1 ? b[0] - '0' : n == 2 ? (b[0] - '0') * 10 + b[1] - '0' : 0; } u64 k = hero_(); if (p > 0 && dl_boss != ADV_META && k && frames_ > 60 && frames_ % 90 == 0 && !dv.held && !mouth_now() && !fire_held && !ability_now()) give(c, k, peek(k + 544), p); }
#endif
#ifdef TEST_WEAK      /* test only: the next hit after that frame is his last */
    if (frames_ >= TEST_WEAK) { u64 k = hero_(); int *hp = k ? &AT(AT(k, 592, u64), 0, int) : 0; if (hp && *hp > 1) *hp = 1, heroes[0].hp = 1; }
#endif
#ifdef TEST_LEDGE      /* test only: from frame 700 on he is dropped from a height of 26.3 in one column after the other: does anything of the room stop him? */
    if (frames_ >= 700 && frames_ < 700 + 60 * 32) { u64 k = hero_(); f32 *l = k ? place_of(k) : 0; int q = (frames_ - 700) % 60, col = (frames_ - 700) / 60; static f32 low; if (l) { if (!q) l[0] = l[3] = pic_l() + .75f + (f32)col * .5f, l[1] = l[4] = 26.3f, low = 99; if (l[1] < low) low = l[1]; if (q == 50) api->log("adv: %d ledge: column %d, now %d %d, lowest %d, the picture's edge %d\n", frames_, m_(pic_l() + .75f + (f32)col * .5f), m_(l[0]), m_(l[1]), m_(low), m_(pic_b())); } }
#endif
#ifdef TEST_FOLLOW
    if (frames_ >= TEST_FOLLOW && frames_ < TEST_FOLLOW + 200) { u64 k = hero_(); f32 *l = k ? place_of(k) : 0; if (l) api->log("adv: %d follow: place %d %d, seen %d %d, picture %d %d, original %d %d, top %d, open %d\n", frames_, m_(l[0]), m_(l[1]), m_(heroes[0].pos.x), m_(heroes[0].pos.y), (to_x(l[0]) - dv.cam_x) >> 8, (to_y(l[1]) - dv.cam_y) >> 8, (dv.kx - dv.cam_x) >> 8, (dv.ky - dv.cam_y) >> 8, dv.cam_y >> 8, open_); }
#endif
        if (dl_kirby) { park(c); return; } sword(c); if (!dead) taken(c); each(edges, c); carriers(c); if (!dv.held && dv.fight == ADV_F_RUN) each(strikes, c); near_keep();
#ifndef SHIP
    if (frames_ % 120 == 0 || (frames_ < 60 && frames_ % 3 == 0)) api->log("adv: %d Kirby in the picture at %d %d, health %d, mouth %d, ability %d; the original: %d things, %d boxes, his health %d\n", frames_, (to_x(heroes[0].pos.x) - dv.cam_x) >> 8, (to_y(heroes[0].pos.y) - dv.cam_y) >> 8, heroes[0].hp, mouth_now(), ability_now(), dv.ngroup, dl_nhaz, dv.boss_health);
#endif
}
static int load(void); static void begin(Ctx *c) {
    if (dl_kirby && power_kept_() != power_ready) load();      /* another ability than the one this start was made with: half a second, behind the curtain */
    f32 hx = AT(the_boss, 52, f32), hy = AT(the_boss, 56, f32); W.ground = (f32)(int)(hy + .5f); OX0 = (f32)(int)(hx + .5f) - 12; OY0 = W.ground; m_set(heroes, 0, sizeof heroes);
    boss_home = AT(the_boss, 0, u64); heroes_in(); whispy = dl_begin(); running = whispy != 0; if (!running) { api->log("adv: the original does not run\n"); return; } rm_quiet(c);
    u32 *h = AT(the_boss, 1032, u32 *); last_hp = h ? (int)h[0] : 0; unit = h && h[1] ? (f32)whispy->hp_full / (f32)h[1] : 1; pix_boss_still(1); adv_sound_start(api->log); { int a, b; for (int i = 0; i < 120 && (!i || !dv.shown); i++) { if (i) adv_outside(&dl, !dl_kirby, dv.kx, dv.ky + (ADV_FEET << 8)); sa_frame(); sound(); } rebase(1, &a, &b); dl_objects(); }
    whispy->pos = (V3){pic_l() + 12, pic_b() + 4, 0};
    int made = 0; if (px_comp == boss_home) { px_c = c; for (int i = 0; i < PX_ONE; i++) made += px_make(c, i); }      /* everything that has to be read is read now, behind the game's curtain; then Redream's fast loading has to run out: half a second */
    Sleep(540); api->log("adv: fight on, home %d %d, picture's left %d, top %d, Deluxe gives him %d of %d, Kirby %d of %d, %d carriers, %s Kirby\n", m_(hx), m_(hy), m_(pic_l()), m_(pic_t()), last_hp, h ? (int)h[1] : 0, heroes[0].hp, heroes[0].hp_max, made, dl_kirby ? "the original" : "Deluxe's"); }
static void fresh(void) {      /* before every fight, the first and all others */
#ifdef TEST_ROUND
    if (round_due) { round_due = 0; round_ = (dl_boss + 1) % ADV_BOSSES; ready = load(); }
#endif
    for (int i = 0; i < 4; i++) struck_at_[i] = -99; near_forget(); boss_home = 0; running = 0; frames_ = 0; idle = 0; sa_reset(); whispy = 0; lost_h = 0; beaten = clock_off = won_at = parked = lost_told = spat = mouth_was = held_was = hidden_ = partner_wait = 0; dl_buttons = 0; for (int i = 0; i < 4; i++) known[i] = won_air[i] = lost_air[i] = 0, lost_[i] = held_[i] = 0, striker_[i] = (Carrier){0}, struck_by_[i] = 0, idle_[i] = wait_[i] = 0; for (int i = 0; i < 96; i++) car[i] = (Carrier){0}; }
static void wait_begin(Ctx *c, void *u) {
    struck_ = 0; the_gauge = 0; gauge_was = 1; the_boss = c->x[1]; his_ability = boss_home = 0; (void)u; orig_wait_begin(c); fresh(); u64 par = AT(the_boss, 768, u64); if (par) AT(AT(par, 8, u64), 68, f32) = -1000.0f; }
static void wait_step(Ctx *c, void *u) { (void)u; if (!running && ready) begin(c); orig_wait(c); }
static int number(const char *name, int none, int top) { char b[16]; u32 n = GetEnvironmentVariableA(name, b, 16); int v = 0; if (n < 1 || n > 2) return none; for (u32 i = 0; i < n; i++) { if (b[i] < '0' || b[i] > '9') return none; v = v * 10 + b[i] - '0'; } return v > top ? none : v; }
#ifndef KIRBY0
#define KIRBY0 0
#endif
static int power_kept_(void) { return number("ADV_POWER", -1, 23); }
static int load(void) {
    dl_boss = number("ADV_BOSS", 0, ADV_BOSSES - 1);
#ifdef TEST_ROUND
    if (round_ >= 0) dl_boss = round_;
#endif
    static char path[600]; u32 n = GetEnvironmentVariableA("ADV_ROM", path, 600); if (!n || n >= 600) { api->log("adv: ADV_ROM is not set\n"); return 0; } static int z; static u8 *b; if (!b) b = slurp(path, &z); if (!b) { api->log("adv: cannot read the player's game file\n"); return 0; }
    colours(); dl_look = number("ADV_LOOK", 2, 2); dl_kirby = number("ADV_KIRBY", KIRBY0, 1); u32 t = GetTickCount(); int extra = number("ADV_EXTRA", 0, 1); power_ready = dl_kirby ? power_kept_() : -1; dl_ok = adv_start_boss(&dl, b, (u32)z, dl_boss, extra + 256 * (power_ready + 1)); api->log("adv: %d bytes, the original is at %s%s: %d, after %d ms; look %d, Kirby %d, ability %d\n", z, THE.name, extra ? " (Extra Game)" : "", dl_ok, (int)(GetTickCount() - t), dl_look, dl_kirby, power_ready); return dl_ok; }
__declspec(dllexport) void star_options(void) { running = 0; ready = load(); }      /* for the boss hub: another boss (ADV_BOSS, ADV_EXTRA), between two fights */
__declspec(dllexport) void kirby_mod_main(const KirbyModApi *a) {
    api = a; int bad = 0; pix_start(a); pix_frame = show; for (int i = 0; i < NF; i++) bad += !a->hook(G + fn_at[i], through, (void *)(u64)i, &fn[i]);
    bad += !a->hook(G + 0x7940b4, pass_, &f_clear, &f_clear); bad += !a->hook(G + 0x793f64, pass_, &f_body, &f_body);
    bad += !a->hook(G + 0xafecf4, no_trail, 0, &orig_trail); bad += !a->hook(G + 0x10fcd98, no_spin, 0, &orig_spin); bad += !a->hook(G + 0xd06b10, no_crash, 0, &orig_crash); bad += !a->hook(G + 0x7844a4, no_sweep, 0, &orig_sweep); bad += !a->hook(G + 0xc7dc8c, show_enemies, 0, &orig_show);
    bad += !near_hook(a); bad += !a->hook(G + 0xe721e0, dead_check, 0, &orig_dead); bad += !a->hook(G + 0xe4d468, death_state, 0, &orig_dying); bad += !a->hook(G + 0x10f9a90, death_tune, 0, &orig_tune); bad += !a->hook(G + 0x10fcd98, own_sound, 0, &orig_own); bad += !a->hook(G + 0xf9873c, gauge, 0, &orig_gauge); bad += !a->hook(G + 0xf97ffc, name_, 0, &orig_name); bad += !a->hook(G + 0xafecf4, no_fx, 0, &orig_fx0);
    bad += !a->hook(G + 0xcf47a8, swallow, 0, &orig_swallow); bad += !a->hook(G + 0x110a6a0, pads, 0, &orig_pads);
    bad += !a->hook(G + 0xb26764, place, 0, &orig_place); bad += !a->hook(G + 0xf0f5b8, new_kirby, 0, &orig_new); bad += !a->hook(G + 0x764edc, no_se, 0, &orig_se); bad += !a->hook(G + 0xab6260, wait_begin, 0, &orig_wait_begin); bad += !a->hook(G + 0xab649c, wait_step, 0, &orig_wait); bad += !a->hook(G + 0xab2c20, each_frame, 0, &orig_each); bad += !a->hook(G + 0x10f9944, pass_, &rm_stop, &rm_stop);
    ready = load(); a->log("adv: ready %d, %d of the game's functions not found\n", ready, bad); }
