/* dl3_deluxe.c - the bosses of Kirby's Dream Land 3 (1997) in Deluxe: the half of dl3_host.c that is different when the world comes from dl3_world.c. Made after adv_deluxe.c (Kirby's Adventure) and dl2_deluxe.c (several players, water).
   DL3_BOSS=0..11: Whispy Woods, Acro, Pon & Con, Ado with her paintings, King Dedede, Dark Matter and Zero; Captain Stitch, Yuki, Blocky, Jumper Shoot, Boboo, Haboki (dl3_bosses in src/dl3.c).
   DL3_KIRBY=0: the players of Deluxe play, one to four, with their own moves, breath, copies, damage and bars; the original's program tries each of them where it would try its own Kirby.
   DL3_KIRBY=1: the original Kirby plays; Deluxe's is hidden, unhurtable and parked, and only carries the health bar, the win and the loss. DL3_POWER=1..8, DL3_FRIEND=0..5, DL3_GOOEY=1: what he begins the fight with.
   DL3_ROM = the player's own game, DL3_START = the state made from it when the mod was made (dl3_prepare). */
__declspec(dllimport) u32 GetEnvironmentVariableA(const char *, char *, u32); __declspec(dllimport) int SetEnvironmentVariableA(const char *, const char *); __declspec(dllimport) void *CreateThread(void *, u64, u32 (*)(void *), void *, u32, u32 *);
#define DL3_SND_LIBS
__declspec(dllimport) void *LoadLibraryA(const char *); __declspec(dllimport) void *GetProcAddress(void *, const char *);
#include "dl3_snd.c"
#undef lost
#undef held
#define S16 (1 / 16.f)
#define VIEW_UP 1.9f        /* so many blocks are free above the original's picture (10.5 rows of blocks), for Deluxe's bar; below it comes Deluxe's panel. As in Kirby's Adventure */
#define VIEW_H 14.4f        /* how many rows of blocks the screen shows */
#define SIDE_L (12 * S16)   /* how close to the picture's edges the original lets its Kirby: his middle 12 to 244, 8 from the top (tools/edges.c); its walls and floors are the ground's own */
#define SIDE_R (244 * S16)
#define SIDE_T ((8 + FEET) * S16)
#define OVER_WAIT (DL3_END_MOST + 200)       /* frames that the beaten boss' own ending is shown at most */
#define HBARS 10            /* the original's health */
#define STAR 32             /* what a star, or a blow of an ability, takes there */
static f32 *place_of(u64 h) { return &AT(AT(h, 264, u64), 32, f32); }
static int hp_of(u64 h) { return AT(AT(h, 592, u64), 0, int); }

static int number(const char *name, int none, int top);
#ifdef TEST_BOT
#include "dl3_bot_sums.h"
#else
#define MARK(p) ((void)0)
#endif
/* ---- the boss: Deluxe's unseen boss gets the original's box, only takes blows, and what they are worth goes to the original's program */
static ImportFn f_clear, f_body; static void pass_(Ctx *c, void *u) { (*(ImportFn *)u)(c); }
static void callf(Ctx *c, ImportFn f, int n, const u64 *a) { u64 keep[31]; if (!f) return; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; for (int i = 0; i < n; i++) argb[2 + i] = a[i]; fakef.args = argb + 2; argb[1] = 0; c->x[0] = (u64)&fakep; f(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }
static void body(Ctx *c) {      /* Chara.ObjColl.clearBodyColl, addBodyColl(node, radius, from, to), setBodyCollStateHitOnly: a body only while the original can be hit; made anew when it comes back or has another size */
    u64 cl = peek(the_boss + 1080); if (!cl) return; static int had, hw, hh; const Dl3Open *b = dv.fight <= DL3_F_RUN ? the_part() : 0; if (frames_ < 3) { had = -1; if (frames_ < 2) return; }
    if (b && (had != 1 || hw != b->hw || hh != b->hh)) { hw = b->hw; hh = b->hh; int tall = hh > hw; f32 r = (f32)(tall ? hw : hh) * S16, d = (f32)(tall ? hh - hw : hw - hh) * S16; static f32 from[2], to[2]; from[0] = tall ? 0 : -d; to[0] = tall ? 0 : d; from[1] = tall ? d : 0; to[1] = tall ? -d : 0; callf(c, f_clear, 1, (u64[]){cl}); callf(c, f_body, 5, (u64[]){cl, 0, fl(r), P(from), P(to)});
        static int n; if (n++ < 60) api->log("dl3: %d his body: %d by %d points, he is at %d %d of the picture\n", frames_, hw, hh, b->x - dv.cam_x, b->y - dv.cam_y); had = 1; }
    else if (!b && had) { callf(c, f_clear, 1, (u64[]){cl}); had = 0; } call(c, F_HITONLY, 1, (u64[]){cl}); }
/* whether a blow was a spat star or thing: the mouth of the one who struck has just been emptied, he carries no ability, and it is a blow of a star's size (52; a kick or a flame has 6 to 22) */
static int spat_[4], mouth_was_[4]; static int mouth_now(void) { u64 h = hero_(), m = h ? peek(h + 528) : 0; return m ? (int)peek(m + 40) : 0; }
static int ability_now(void) { u64 h = hero_(), a = h ? peek(h + 544) : 0; return a ? (int)peek(a + 48) : 0; }
/* Deluxe's ability -> the original's kind of blow (1 burning 2 stone 3 ice 4 needle 5 broom 6 parasol 7 spark 8 cutter, 0 none of them): it is what the mid bosses are weak against */
static const u8 kind_of_blow[33] = {[2] = 8, [5] = 1, [6] = 4, [7] = 7, [8] = 7, [9] = 2, [11] = 6, [18] = 3};
static int element_now(void) { int a = ability_now(); return a > 0 && a < 33 ? kind_of_blow[a] : 0; }
static f32 dl_part[4];      /* what a player's blows were worth beyond whole points */
static int star_on(int slot) { int keep = who; who = hitter(); int e = element_now(), ok = dl3_blow(&dl, who, slot, STAR, e); who = keep; return ok; }
/* a blow of so many of Deluxe's points on the part in that slot: a star of Deluxe's (52) is a star of the original's (32), and everything else by the same measure. What the original does with it (its boss reels from the last one, a weak spot, nothing) is told after its step */
static void blow(int cut, int slot) {
    if (cut <= 0) return;
#ifdef TEST_BOT
    if (dv.fight == DL3_F_INTRO) sm.early++; else if (dv.fight != DL3_F_RUN) sm.out++; else sm.given++;
#endif
    if (dv.fight != DL3_F_RUN) { api->log("dl3: %d a blow of %d does not count now (state %d)\n", frames_, cut, dv.fight); return; } int keep = who; who = hitter(); if (who >= dl.nplayer) who = 0; int star = spat_[who] && frames_ - spat_[who] < 120 && cut >= 30 && !ability_now(), e = star ? 0 : element_now(), n;
    if (star) spat_[who] = 0; dl_part[who] += (f32)cut * STAR / 52.f; n = (int)dl_part[who]; dl_part[who] -= (f32)n;
#ifdef TEST_BOT
    sm.points += n;
#endif
    int ok = n && dl3_blow(&dl, who, slot ? slot : dl_boss_at, n, e);
    static int k; if (k++ < 400) api->log("dl3: %d player %d: %s of %d, ability %d: %d points of the original's, kind %d, %s, his health %d of %d\n", frames_, who + 1, star ? "a star" : "a blow", cut, ability_now(), n, e, ok ? "given" : "kept", dv.boss_health, dv.boss_health_max); who = keep; }
static void told_(void) { static int n; for (int i = 0; i < dl.ntold; i++) { const Dl3Told *t = &dl.told[i]; if (n++ < 600) api->log("dl3: %d the blow of player %d on %d: %s, %d points, his health %d\n", frames_, t->player + 1, t->slot, (const char *[]){"missed", "does nothing in the original now", "hurt", "beaten"}[t->what & 3], t->points, dv.boss_health); } }
/* Deluxe's boss is armoured until it reels for the first time (two switches of its damage reactor): every blow would be worth nothing */
static void bare(void) { u64 b = dv.fight <= DL3_F_RUN ? AT(the_boss, 984, u64) : 0; if (b) AT(b, 20, u8) = 0, AT(b, 28, u8) = 0; }
static void health(Ctx *c) { (void)c;
    u32 *h = AT(the_boss, 1032, u32 *); if (!h || !whispy) return; bare(); read_off(); int cut = struck_; struck_ = 0; for (who = 0; who < nhero; who++) { int m = mouth_now(); if (m < mouth_was_[who] && !ability_now()) spat_[who] = frames_; mouth_was_[who] = m; } who = 0; blow(cut, 0); }

/* ---- the players */
static void loses(Ctx *c, u64 h) { safe_(c, h, 0); AT(AT(h, 592, u64), 0, int) = 1; call(c, F_HURT, 3, (u64[]){h, 1, 0}); }
/* what strikes one player stands where that one is, and Deluxe lets it touch who is beside them too. The original asks for each player by himself: whom it has not touched gets it back at once */
static int beside_(void) { for (int i = 0; i < 4 && nhero > 1; i++) if (i != who && frames_ >= struck_at_[i] && frames_ - struck_at_[i] < 20) { f32 dx = heroes[i].pos.x - heroes[who].pos.x, dy = heroes[i].pos.y - heroes[who].pos.y; if (dx * dx + dy * dy <= 9) return i + 1; } return 0; }
static int spared_(Ctx *c, u64 h, int near) { int *hp = &AT(AT(h, 592, u64), 0, int), was = *hp; if (was <= 0) return 0; *hp += lost_[who]; heroes[who].hp = *hp; bar_(c, h, 1); static int m; if (m++ < 60) api->log("dl3: %d player %d stood beside player %d, who was struck: from %d back to %d\n", frames_, who + 1, near, was, *hp); return 1; }
static int beaten;
#include "../../DreamLand/src_world/host/near.h"
/* what a touch costs: the original's points, of 10, as a share of the health he has here. Deluxe itself takes its own number first; its flinch and its moment of safety stay */
static void pain(Ctx *c) {
    if (!lost_[who] || dl_kirby) return; u64 h = hero_(); if (!h) return; if (!struck_by || frames_ - struck_at >= 20) struck_by = 0; if (!struck_by && !hurt_[who].on) { int q = beside_(); if (q && spared_(c, h, q)) return; api->log("dl3: %d player %d hurt for %d by nothing of the original\n", frames_, who + 1, lost_[who]); return; }
    Obj *k = ME; int m = hurt_[who].points, *hp = &AT(AT(h, 592, u64), 0, int), want = (m * k->hp_max + HBARS - 1) / HBARS, more = want - lost_[who]; hurt_[who].on = 0;
    api->log("dl3: %d player %d hurt by %s, %d of %d: %d of %d, %d left\n", frames_, who + 1, struck_by ? struck_by->type + 27 : "the original", m, HBARS, want, k->hp_max, *hp - (more > 0 ? more : 0) > 0 ? *hp - (more > 0 ? more : 0) : 0); struck_by = 0; if (more <= 0 || *hp <= 0) return;
    if (*hp > more) { *hp -= more; k->hp = *hp; bar_(c, h, 0); } else loses(c, h); }
static int is_kirby(u64 h) { return h && AT(h, 140, int) < 4; }
static int looks_right(void) { u64 h = hero_(); if (!who) return pix_hero_right(); u64 m = is_kirby(h) ? peek(peek(h + 304) + 24) : 0, q = m ? peek(m + 5784) : 0; return q ? (int)(peek(q) & 255) : ME->right; }
/* before each step the original is told where everybody is; it tries all of them, and its bosses look for the first who is up */
static f32 stay_[4][2]; static int bare_, open_;
static void outside(void) {
    static Dl3Player p[4]; int n = nhero < 1 ? 1 : nhero > 4 ? 4 : nhero; for (who = 0; who < n; who++) { u64 h = hero_(); Obj *k = ME; int down = !h || !k->live || fallen_(h) || k->hp < 1; if (down) { p[who].up = 0; continue; }
        if (open_ <= 0 || frames_ <= 16 || !p[who].hw) p[who].x = (s16)to_x(k->pos.x), p[who].y = (s16)(to_y(k->pos.y) - FEET);      /* right after the room has been moved the game may show him at his old place for a moment */
        p[who].hw = p[who].hh = 5; p[who].dy = 3; p[who].facing = looks_right() ? 1 : -1; p[who].up = 1; p[who].safe = (u8)(is_safe(h) || hurt_[who].on || k->captor != 0); }
    who = 0; dl3_outside(&dl, n, p); }
static void pains(void) { for (int i = 0; i < dl.npain; i++) { const Dl3Told *t = &dl.pain[i]; if (t->player > 3 || hurt_[t->player].on) continue; hurt_[t->player].on = 1; hurt_[t->player].slot = t->slot; hurt_[t->player].points = t->points; hurt_[t->player].till = frames_ + 20;
#ifdef TEST_BOT
        sm.hurts[t->player]++;
#endif
        static int n; if (n++ < 300) api->log("dl3: %d the original's %d touches player %d, %d of %d points\n", frames_, t->slot, t->player + 1, t->points, HBARS); } }

/* ---- the ground: the original's blocks are 16 points = 1 of Deluxe's; read from its own map in every step, as it changes (the floor under Acro breaks). Slanted ceilings are taken as whole; slanted floors stand open here and lift him in edges() */
static u32 ground_was; static int ground_ok;
/* Whispy's trunk is a wall there: his box begins 6 points before it. Here a wall would stop the stars first, so there is none, and edges() keeps the players out */
static int trunk(int bx, int by) { return dl_boss == DL3_WHISPY && bx >= 15 && by < 10; }
static int block_at(f32 x, f32 y) { int bx = to_x(x) >> 4, by = (to_y(y) - 1) >> 4; return trunk(bx, by) ? 0 : dl3_ground(&dl, bx, by); }
static void ground_(void) {
    if (dl_kirby) return; enum { NX = 19, NY = 14 }; static u8 g[NY][NX]; f32 feet = 1e9f; int bx = (dv.cam_x >> 4) - 1, by = (dv.cam_y >> 4) - 1; if (open_ > 0) { u64 k = hero_(); open_--; if (k) feet = place_of(k)[1] + .1f; } u32 h = 2166136261u ^ (u32)(open_ > 0) ^ (u32)(org_x * 77 + org_y) ^ (u32)bx << 8 ^ (u32)by << 20;
    for (int y = 0; y < NY; y++) for (int x = 0; x < NX; x++) { int q = trunk(bx + x, by + y) ? 0 : dl3_ground(&dl, bx + x, by + y) & DL3_G_KIND; g[y][x] = (u8)(q == DL3_G_CEILING ? DL3_G_SOLID : q == DL3_G_SLOPE ? 0 : q); h = (h ^ g[y][x]) * 16777619u; }
    if (dv.dark || (ground_ok && h == ground_was) || !pix_solid_begin() || bare_) return; int n1 = 0, n2 = 0;
    for (int y = 0; y < NY; y++) for (int x = 0; x < NX; x++) { if (!g[y][x]) continue; f32 a = rx((f32)((bx + x) * 16)), b = ry((f32)((by + y + 1) * 16)); if (feet < 1e8f && b + 1 > feet) continue; if (g[y][x] == DL3_G_SHELF) pix_shelf(a, b, a + 1, b + 1), n1++; else pix_solid(a, b, a + 1, b + 1), n2++; }
    ground_ok = 1; ground_was = h; static int n; if (n++ < 60) api->log("dl3: %d ground made, %d solid blocks and %d platforms\n", frames_, n2, n1); }
/* water: before the game lets a player swim it asks 8c238c (the room's land manager, a point, a layer) whether there is water at that point. In the original's picture the original's map answers (Acro's second half, below Captain Stitch) */
static u64 wet_man; static ImportFn orig_wet; static void wet(Ctx *c, void *u) { u64 man = c->x[0], at = c->x[1]; int lay = (int)c->x[2]; (void)u; f32 x = 0, y = 0; int mine = wet_man && man == wet_man && !lay && at && running && GetTickCount() - last_tick < 1500; if (mine) x = AT(at, 0, f32), y = AT(at, 4, f32); orig_wet(c);
    if (mine && x > pic_l() - 1 && x < pic_l() + 17 && y > pic_b() - 1 && y < pic_t() + 1) c->x[0] = (u64)((dl3_ground(&dl, to_x(x) >> 4, (to_y(y) - 1) >> 4) & DL3_G_WATER) != 0); }

/* ---- where a player may be. The last fights have no ground: everybody flies by himself, as against Nightmare in Kirby's Adventure (adv_deluxe.c), and has a lowest place. Who is lost stays where he was for 60 frames and then falls out of the picture; after the win nobody sinks */
#define LOST_STILL 60
#define LOWEST (2 * S16)
static int flies(void) { return dv.flying && dl_boss == DL3_DARK; }
static f32 aloft_[4], edge_[4]; static int won_air[4], lost_air[4];
static int in_air(u64 h, f32 *l) {
    int gone = hp_of(h) <= 0 || fallen_(h); f32 y = l[1] - (won_air[who] ? edge_[who] : pic_b()); edge_[who] = pic_b(); if (!won_air[who] && !lost_air[who]) aloft_[who] = y;
    if (gone && !won_air[who]) { if (lost_air[who]++ < LOST_STILL) l[1] = pic_b() + aloft_[who]; return 1; } lost_air[who] = 0;
    if (dv.fight != DL3_F_WON && dv.fight != DL3_F_WON_OVER) return 0; if (aloft_[who] < LOWEST) aloft_[who] = LOWEST; won_air[who]++; if (y > aloft_[who]) aloft_[who] = y; l[1] = pic_b() + aloft_[who]; return 0; }
/* the lowest place of a fight in the air, for a walk module beside this one (its original Kirby falls by himself): STAR_FLOOR, in thousandths of a block; the walk takes it away when a stage begins */
static void tell_floor(f32 y) { char t[12]; int v = (int)(y * 1000), n = 0, k = 1; if (v < 1) return; while (k * 10 <= v) k *= 10; for (; k; k /= 10) t[n++] = (char)('0' + v / k % 10); t[n] = 0; SetEnvironmentVariableA("STAR_FLOOR", t); }
/* the picture's edges. Where the picture moves by itself (Acro's second half) the original does not carry its Kirby along: he stays in his place of the room until the edge comes to him, and then the edge pushes him. So here, for everybody: nobody is ever out of it, at the sides, above or below */
/* after the win the players can still run about until the game leaves the room: nobody runs off the ground then (Deluxe's own floor is gone here, and a fall would lose the won run) */
static void edges(Ctx *c) {
    (void)c; u64 h = hero_(); if (!h) return; f32 *l = place_of(h); if (flies() ? in_air(h, l) : fallen_(h) || (beaten && (dl_kirby || hp_of(h) <= 0))) return; f32 a = pic_l() + SIDE_L, b = pic_l() + SIDE_R, t = pic_t() - SIDE_T; if (dl_boss == DL3_WHISPY && (dl3_ground(&dl, 15, 8) & DL3_G_KIND) == DL3_G_SOLID && b > rx(232)) b = rx(232);      /* his trunk, as long as he stands there */
    if ((block_at(a - .3f, l[1] + .5f) & DL3_G_KIND) == DL3_G_SOLID) a = rx((f32)(((to_x(a - .3f) >> 4) + 1) * 16)) + .5f; if (dl_boss != DL3_WHISPY && (block_at(b + .3f, l[1] + .5f) & DL3_G_KIND) == DL3_G_SOLID) b = rx((f32)((to_x(b + .3f) >> 4) * 16)) - .5f;      /* a wall stands at the edge or in the picture: half his width from it */
    if (l[0] < a) l[0] = a; if (l[0] > b) l[0] = b; if (l[1] > t) l[1] = t;
    if (flies()) { f32 u = pic_b() + LOWEST; if (l[1] < u) l[1] = u; if (!who) tell_floor(u); return; }
    int x = to_x(l[0]), y = to_y(l[1]) - 1, k = dl3_ground(&dl, x >> 4, y >> 4); if ((k & DL3_G_KIND) == DL3_G_SLOPE) { f32 up = ry((f32)(((y >> 4) + 1) * 16 - dl3_height(&dl, x, y))); if (l[1] < up) l[1] = up; }
    if (l[1] < pic_b() - .02f) { int by = (dv.cam_y + PIC_H - 1) >> 4; while (by > dv.cam_y >> 4 && (dl3_ground(&dl, x >> 4, by) & DL3_G_KIND) == DL3_G_SOLID) by--; f32 up = ry((f32)((by + 1) * 16)); l[1] = up > pic_b() ? up : pic_b(); static int n; if (n++ < 40) api->log("dl3: %d player %d was below the picture, put to %d\n", frames_, who + 1, m_(l[1] - pic_b())); } }
static ImportFn orig_swallow; static void swallow(Ctx *c, void *u) { (void)u; u64 q = c->x[0], e = running && q ? peek(q + 40) : 0;
    if (e) { for (int i = 20; i < SLOTS; i++) if (car[i].id && car[i].made && car[i].e == e) { AT(e, 68, int) = 0; car[i].eaten = 1; int ok = dl3_take(&dl, i); static int n; if (n++ < 200) api->log("dl3: %d somebody swallows %s %d: %d\n", frames_, pool_o[i].type + 27, i, ok); } for (int i = 0; i < 4; i++) if (striker_[i].made && striker_[i].e == e) AT(e, 68, int) = 0; }
    orig_swallow(c); }
static int ability_of(Obj *o) { (void)o; return 0; }
static ImportFn orig_dead; static void dead_check(Ctx *c, void *u) { (void)u; idle++; u64 h = peek(c->x[0]); if (here_() && h && whispy && dv.fight >= DL3_F_WON && dv.fight <= DL3_F_WON_OVER) for (int i = 0; i < 4; i++) if (known[i] == h && hp_of(h) <= 0) AT(AT(h, 592, u64), 0, int) = 1;      /* nobody falls any more once he is beaten */
    orig_dead(c); }
/* A fight that the original Kirby has lost: his death with its tune is over by now, so Deluxe's own is not shown a second time. Its death state (e4d468) counts at +16 and begins to fade out at +2708 of the player's parameters: once it has set itself up (+48) the count goes right before that.
   60 steps after its beginning it would ask for its own tune (efbbf8: BGM_NOLP_DEAD1): it gets "_NO_SOUND", which Deluxe itself has asked for at the beginning. Its own death sound (SE_Hero_Dead, source hero+656, 1304) is left out */
static u64 lost_h; static int lost_now(void) { return lost_h && dl_kirby && here_(); }
static ImportFn orig_dying; static void death_state(Ctx *c, void *u) { (void)u; u64 s = c->x[0], h = s ? peek(s + 8) : 0;
    if (h && lost_now() && h == lost_h && AT(s, 48, u8)) { u64 q = peek(h + 200); int lim = q ? AT(q, 2708, int) : 0, *n = &AT(s, 16, int); if (lim > 1 && *n >= 0 && *n < lim - 1) { api->log("dl3: %d Deluxe's death goes from step %d to its end, %d\n", frames_, *n, lim); *n = lim - 1; } }
    orig_dying(c); }
#include "../../DreamLand/src_dx/room_music.h"
static ImportFn orig_tune; static void death_tune(Ctx *c, void *u) { (void)u; u64 from = c->x[0]; int rank = (int)c->x[3]; if (lost_now() && c->x[30] == G + 0xefbbf8) { api->log("dl3: %d Deluxe's own death tune left out\n", frames_); c->x[2] = G + 0x12c22a1; } orig_tune(c); rm_asked(from, rank); }
static int dead_sound(u64 name) { return peek(name) == 0x5f6f7265485f4553ull && (peek(name + 8) & 0xffffffffffull) == 0x64616544; }      /* SE_Hero_Dead */
static ImportFn orig_own; static void own_sound(Ctx *c, void *u) { (void)u; if (lost_now() && dead_sound(c->x[2])) { u64 b = peek(lost_h + 656); if (b && c->x[0] == b + 1304) { api->log("dl3: %d Deluxe's own death sound left out\n", frames_); return; } } orig_own(c); }
/* the original Kirby plays: Deluxe's waits, and his bar shows the other's health */
/* Gooey is player two: Deluxe's second one waits as well, unseen, and his bar shows Gooey's health, of 8. When Gooey is beaten he is away until Kirby calls him, as in the original: Deluxe's own does not fall */
static int parked2; static void park2(Ctx *c) { { static int was = -1; if (dl_with.gooey && dv.gooey_in != was) was = dv.gooey_in, api->log("dl3: %d Gooey %s, health %d, Kirby's %d\n", frames_, was ? "is there" : "is away", dv.gooey, dv.health); } u64 h = player_(1); px_hidden2 = 0; if (!dl_with.gooey || nhero < 2 || !h) return; u64 m = peek(h + 304); px_hidden2 = m ? peek(m + 24) : 0; if (!parked2) { parked2 = 1; safe_(c, h, 1); api->log("dl3: %d Gooey is player two\n", frames_); }
    u64 l = peek(h + 264), v = peek(h + 280); if (l) AT(l, 32, f32) = pic_l() + 8, AT(l, 36, f32) = pic_b() + 2, AT(l, 40, f32) = 0; if (v) AT(v, 8, u64) = 0, AT(v, 16, f32) = 0; int *hp = &AT(AT(h, 592, u64), 0, int), now = dv.gooey_in ? dv.gooey : 0, q = (now * hp[1] + 7) / 8; if (q < 1) q = 1; if (*hp != q && *hp > 0) { int up = q > *hp; *hp = q; bar_(c, h, up); } }
static void brings_keep(void), gooey_keeps(void); static int parked, lost_told; static void park(Ctx *c) {
    park2(c);
    u64 h = hero_(); if (!h) return; if (!parked) { parked = 1; safe_(c, h, 1); } pix_hero_put((PixV3){pic_l() + 8, pic_b() + 2, 0});
    int *hp = &AT(AT(h, 592, u64), 0, int), v = (dv.health * hp[1] + HBARS - 1) / HBARS; if (v < 1 && dv.fight != DL3_F_LOST_OVER) v = 1; if (dv.fight == DL3_F_LOST_OVER) { if (!lost_told) { lost_told = 1; lost_h = h; safe_(c, h, 0); *hp = 0; bar_(c, h, 0); api->log("dl3: %d the original Kirby has lost, over to the game\n", frames_); } return; }
    if (*hp != v && *hp > 0) { int up = v > *hp; *hp = v; bar_(c, h, up); } }

/* ---- the picture: the original's own points in the console's own colours, 16 to a block (src_dx/dl3_look.c, pix_sheets.c) */
static f32 far_l, far_r, far_u;
static void things(f32 *top) {
    static LkFig fig[LK_MAX]; static u8 b[LK_MAXW * LK_MAXH]; f32 thick[LK_MAX], at[LK_MAX], z[4] = {0}; const u32 (*px[4])[256]; int n = lk_list(&dv, fig), on = lk_layers(&dv, px), kirby = dv.flying ? 3 : 2;
    for (int i = 0; i < n; i++) { const Dl3Group *g = &dv.group[fig[i].group]; int w = g->maxx - g->minx, h = g->maxy - g->miny, m = w < h ? w : h; thick[i] = (dl_look == PIX_LOOK_SPRITE ? 1 : dl_look == PIX_LOOK_EXTRUDED || fig[i].depth > kirby ? 5 : (f32)(m / 2 + 2)) * S16; }
    *top = lk_places(&dv, on, fig, n, thick, z, at); PixSheet s[4]; int m = 0; for (int l = 0; l < 4; l++) if (on >> l & 1) s[m++] = (PixSheet){&px[l][0][0], PIC_W, lk_h(&dv), PIC_W, z[l]}; pix_sheets(s, m, (PixV3){pic_l(), pic_t(), 0}, S16);
    u64 used = 0; for (int i = 0; i < n; i++) { const Dl3Group *g = &dv.group[fig[i].group]; int x, y, w, h, nc; u32 pal[256]; if (!lk_thing(&dv, fig[i], &x, &y, b, &w, &h, pal, &nc)) continue; int id = g->slot & 63; while (used >> id & 1) id = (id + 1) & 63; used |= 1ull << id;
        PixV3 p = {pic_l() + ((f32)x + (f32)w * .5f) * S16, pic_t() - (f32)(y + h) * S16, at[i]}; if (g->slot < SLOTS && dl_held[g->slot].hold && pool_o[g->slot].live) p.z = 1;      /* in a player's breath: the original has it where Deluxe's inhale carries it (sa_frame) */
        PixThing t = {b, w, h, pal, nc, 0, p, S16, 0, fig[i].depth > kirby && dl_look == PIX_LOOK_VOXEL ? PIX_LOOK_EXTRUDED : dl_look, 4, 0}; pix_draw(200 + id, &t); } }
static void curtains(f32 z) {      /* round the original's picture there is nothing; what its things have beyond its edges is not seen there either */
    static u8 one[8 * 20]; static const u32 dark[2] = {0, 0x000000}; if (!one[0]) for (int i = 0; i < 160; i++) one[i] = 1; f32 l = pic_l(), r = l + 16, b = pic_t() - (f32)lk_h(&dv) * S16; if (dv.play_h < 1) b = pic_b();
    PixThing t = {one, 8, 20, dark, 2, 77, {l - 4, b - 4, z}, 1, 0, PIX_LOOK_SPRITE, 0, 0}; pix_draw(140, &t); t.at.x = r + 4; pix_draw(141, &t); PixThing d = {one, 32, 4, dark, 2, 78, {l + 8, b - 4, z}, 1, 0, PIX_LOOK_SPRITE, 0, 0}; pix_draw(142, &d); }
static int showing; static void show_off(const char *why) { if (!showing) return; showing = 0; pix_ortho(0, 0, 0); pix_view(0, 0, 0); pix_hide_stage(0); pix_hide_boss(0); pix_hide_kirby(0); api->log("dl3: the picture is the game's again (%s)\n", why); }
/* the camera of any other place, and Kirby made anew for another room: the fight's own picture ends with its room, however it is left */
static u32 place_tick; static ImportFn orig_place, orig_new; static void place(Ctx *c, void *u) { (void)u; place_tick = GetTickCount(); if (showing && (!running || peek(c->x[0]) != boss_home)) show_off("another place's camera"); orig_place(c); }
static void new_kirby(Ctx *c, void *u) { u64 m = c->x[0]; (void)u; if (running && (!px_hero || !px_body() || m == px_body())) { running = 0; boss_home = 0; show_off("a new room"); } orig_new(c); }
static void show(Ctx *c) {
    int on = running && the_boss && boss_home && px_comp == boss_home; if (!on) { if (showing) { show_off("no fight here"); pix_begin(c); pix_end(c); } return; }
    if (!showing) { showing = 1; api->log("dl3: %d the original's picture is on, look %d\n", frames_, dl_look); }
    f32 top = 0; pix_ortho(1, VIEW_H, 0); pix_view(1, pic_l() + PIC_W * .5f * S16, pic_t() + VIEW_UP - VIEW_H / 2); pix_hide_stage(1); pix_hide_boss(1); pix_hide_kirby(dl_kirby);
    MARK(SL_GO); pix_begin(c); pix_backdrop(0, -20); if (!dv.dark && dv.play_h > 0) things(&top); curtains(top < 2.5f ? 3 : top + .5f); pix_end(c); MARK(SL_DRAW);
    PixV3 k = pix_hero_at(); k.x -= pic_l(); k.y = pic_t() - k.y; if (k.x < far_l) far_l = k.x; if (k.x > far_r) far_r = k.x; if (k.y < far_u) far_u = k.y;
#ifndef SHIP
    static int told; if (frames_ > 30 && told != frames_ && frames_ % 300 == 40) { told = frames_; f32 x, y, x2, y2; for (int d = -6; d <= 2; d += 4) if (pix_screen((PixV3){pic_l(), pic_t(), (f32)d}, &x, &y) && pix_screen((PixV3){pic_l() + 16, pic_b(), (f32)d}, &x2, &y2)) api->log("dl3: %d depth %d: the picture's left %d, right %d, top %d, bottom %d of 100000\n", frames_, d, (int)(x * 100000), (int)(x2 * 100000), (int)(y * 100000), (int)(y2 * 100000));
        api->log("dl3: %d Kirby went from %d to %d, up to %d; faces %d, things %d, built %d, lost %d %d, colours without place %d, front at %d, worst %d us\n", frames_, m_(far_l), m_(far_r), m_(far_u), pix_stats.quads, pix_stats.shown, pix_stats.built, pix_stats.lost, lk_stats.lost, lk_stats.short_, m_(top), (int)(pix_stats.ms_max * 1000)); pix_stats.ms_max = 0; }
#endif
}

/* ---- the buttons: Minus changes the look. In the last fights the attack button is every player's own heart shot: the original makes, moves, draws and counts it, Deluxe's players do nothing else with that button.
   For the original Kirby everything but Plus goes to the original, by the button's place on the pad, as long as the fight moves (in the game's menus it is the game's); L is his Select: he throws his ability away */
enum { PAD_A = 1, PAD_B = 2, PAD_X = 4, PAD_Y = 8, PAD_L = 0x40, PAD_R = 0x80, PAD_ZL = 0x100, PAD_ZR = 0x200, PAD_PLUS = 0x400, PAD_MINUS = 0x800, PAD_LEFT = 0x1000, PAD_UP = 0x2000, PAD_RIGHT = 0x4000, PAD_DOWN = 0x8000 };
#ifdef TEST_BOT
#include "dl3_bot.c"
#endif
/* X: on a friend or beside one it is the original's X (off, on), else its SELECT, which lets go of the ability. What it is, is decided when it is pressed */
static int friend_button(int down) { static int is; s32 x, y; if (!down) return is = 0; if (!is) is = dl3_world_rides(&dl) >= 0 || (dl3_world_waits(&dl, &x, &y) && x - dv.kx > -20 && x - dv.kx < 20 && y - dv.ky > -14 && y - dv.ky < 14) ? SN_X : SN_SELECT; return is; }
static ImportFn orig_pads; static int unheard_[5] /* asked so often since the fight's last step; the console's own pad counts for itself */, still_[4], fire_[4]; static u64 pad_kept[4] /* what was held when the fight went on after a pause: not heard before it is let go */, pad_was[4];
static void pads(Ctx *c, void *u) {
    (void)u; u64 st = c->x[0]; int id = AT(c->x[1], 0, int); orig_pads(c); if (showing && place_tick && (int)(GetTickCount() - place_tick) > 1500) show_off("the room is not drawn any more"); int i = id == 32 ? 0 : id; if (i < 0 || i > 3) return;
#ifdef TEST_BOT
    if (running && !beaten && i < nhero && !dl_kirby && peek(the_boss) == boss_home && GetTickCount() - last_tick < 250) { static int n[4]; if (!n[i]++) api->log("dl3: bot: %d the game asks for controller %d, attached %x\n", frames_, id, AT(st, 32, u32)); bot(i, st); }
#endif
    int moves = running && !beaten && unheard_[id == 32 ? 4 : id]++ < 15;      /* a pause: the game asks for the buttons, and the fight makes no step. Not by the clock: a PC that stops for a moment is no pause */
    if (!moves) { still_[i] = 1; if (!i) dl_buttons = 0; else if (i == 1) dl.pad2 = 0; return; } if (peek(the_boss) != boss_home) return;      /* a fight the hub ended early: the room is gone already */
    if (i && ((dl_kirby && (i > 1 || !dl_with.gooey)) || i >= nhero)) return; u64 b = AT(st, 8, u64); if (still_[i]) still_[i] = 0, pad_kept[i] = b; pad_kept[i] &= b; u64 fresh_ = b & ~pad_was[i] & ~pad_kept[i]; pad_was[i] = b;
    if (!i) { if (fresh_ & PAD_MINUS) { dl_look = (dl_look + 1) % LOOKS; api->log("dl3: %d look %d\n", frames_, dl_look); } AT(st, 8, u64) = b & ~(u64)PAD_MINUS; }
    if (!dl_kirby) { if (flies() && dv.fight <= DL3_F_WON) { if (fresh_ & (PAD_B | PAD_Y)) fire_[i] = 1; AT(st, 8, u64) &= ~(u64)(PAD_B | PAD_Y); } return; }
    int x = AT(st, 16, int), y = AT(st, 20, int), g = 0; u64 n = b & ~pad_kept[i]; if (n & PAD_A) g |= SN_B; if (n & (PAD_B | PAD_Y)) g |= SN_Y; if (n & (PAD_L | PAD_R)) g |= SN_SELECT; if (i) { if (n & PAD_X) g |= SN_SELECT; } else { g |= friend_button((n & PAD_X) != 0); if (dl_with.gooey && n & (PAD_ZL | PAD_ZR)) g |= SN_A; }      /* as in all other rooms (dl3_walk.c); ZL or ZR is the original's A: Kirby calls Gooey back, for two points of his health */ if (n & PAD_LEFT || x < -16000) g |= SN_LEFT; if (n & PAD_RIGHT || x > 16000) g |= SN_RIGHT; if (n & PAD_UP || y > 16000) g |= SN_UP; if (n & PAD_DOWN || y < -16000) g |= SN_DOWN;
#ifdef TEST_WALK      /* a player for tests: to the boss and at him; without an ability he breathes in, spits, now and then the friend's button */
    if (i) { static int n; n++; g = (n % 40 < 20 ? SN_Y : 0) | (n % 300 < 150 ? SN_RIGHT : SN_LEFT) | (n % 100 > 80 ? SN_B : 0); } else if (running && !beaten && dv.fight == DL3_F_RUN) { static int n; int d = dv.nboss ? dv.boss[0].x - dv.kx : 100, up = dv.nboss ? dv.ky - dv.boss[0].y : 0; n++; if (dv.ability > 0) g = (n % 30 < 14 ? SN_Y : 0) | (d > 20 ? SN_RIGHT : d < -20 ? SN_LEFT : 0) | (up > 24 && n % 50 < 20 ? SN_B : 0); else g = (n % 90 < 60 || (n % 90 > 66 && n % 90 < 70) ? SN_Y : 0) | (d > 60 ? SN_RIGHT : d < -60 ? SN_LEFT : 0); if (n % 900 > 880) g = friend_button(1); else if (n % 900 == 880) friend_button(0); }
#endif
    if (i) dl.pad2 = (u16)g; else dl_buttons = g; AT(st, 8, u64) = b & PAD_PLUS; AT(st, 16, u64) = AT(st, 24, u64) = 0; }
static void shots(void) { for (int i = 0; i < 4; i++) { if (!fire_[i]) continue; fire_[i] = 0; if (i >= nhero || !flies()) continue; int ok = dl3_heart(&dl, i); static int n; if (n++ < 200) api->log("dl3: %d player %d fires: %d\n", frames_, i + 1, ok); } }

/* ---- start, every frame, end */
static u64 arena_(void) { return arena(); }
static int won_at, clock_off, zero_at /* the frame in which his health came to 0 */;
static void over(Ctx *c) {
    if (dv.fight != DL3_F_WON && dv.fight != DL3_F_WON_OVER) return;
    if (!clock_off) { clock_off = 1; won_at = frames_; call(c, F_WON, 1, (u64[]){the_boss}); call(c, F_TIME, 1, (u64[]){arena_()}); api->log("dl3: %d the original's %s has no health left (0 since frame %d%s), the clock stops\n", frames_, THE.name, zero_at, THE.mid ? "" : "; his end is over, the original asks for its next room"); }
    if (beaten) return; int end = dv.fight == DL3_F_WON_OVER; const char *why = !THE.mid ? "health 0, the original's own end seen" : dl.end_for > DL3_END_MOST ? "health 0, THE LIMIT CUT HIS END" : "health 0, the original's own end seen"; if (frames_ - won_at > OVER_WAIT) end = 1, why = "health 0, THE LIMIT CUT HIS END";
    if (!end) return; W.nev = 1; W.ev[0].what = EV_CLEAR; beaten = 1;
    u32 *h = AT(the_boss, 1032, u32 *); h[2] = 0; h[6] = 0; h[0] = 0; { u64 k = hero_(); if (k && parked) safe_(c, k, 0); parked = 0; } api->log("dl3: %d he is beaten (%s; from health 0 to his end %d frames), over to the game\n", frames_, why, (THE.mid ? frames_ : won_at) - zero_at); call(c, F_OVER, 2, (u64[]){arena_(), 1});
#ifdef TEST_BOT
    sm_end(why);
#endif
}
/* Deluxe's bar for his health, with the name: Deluxe's Whispy puts it up in his script, at the end of the entrance that is left out here. It comes when the fight is on */
static ImportFn orig_name; static void name_(Ctx *c, void *u) { (void)u; orig_name(c); }
static void bar_on(Ctx *c) { if (the_gauge || dv.fight != DL3_F_RUN || !orig_name || !orig_gauge) return; u64 k = peek(the_boss), d = k ? peek(peek(peek(k + 232) + 208) + 10800) : 0; if (!d) return; u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i];
    c->x[0] = d; c->x[1] = 0; orig_name(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; the_gauge = d; gauge_was = -1; api->log("dl3: %d his bar and name are up, %d of %d\n", frames_, dv.boss_health, dv.boss_health_max); }
/* what Deluxe's Whispy, who plays his own entrance unseen, starts from his script is not to be heard, nor are his effects to be seen. The original's Kirby fights: Deluxe's own goes along unseen, his sources stay silent */
static int unseen_sound(u64 r) { if (!dl_kirby || !running || beaten || !px_hero) return 0; u64 b = peek(px_hero + 656); return b && r >= b + 8 && r < b + 1304; }
static int in_boss; static ImportFn orig_se; static void no_se(Ctx *c, void *u) { (void)u; if (in_boss && here_() && !beaten) return; orig_se(c); }
static ImportFn orig_fx0; static void no_fx(Ctx *c, void *u) { (void)u; if (running && the_boss && c->x[0] >= the_boss && c->x[0] < the_boss + 0x2000) { c->x[0] = 0; return; } orig_fx0(c); }
/* after the whole room has been moved by many blocks (adv_deluxe.c): Deluxe takes its players to their new places in one sweep, and the ground there would stop them on the way. For that step there is no ground, and they are put again, ten times at most */
static void stay(void) {
    if (!bare_) return; int far = 0; for (int i = 0; i < 4; i++) { u64 h = player_(i); if (!h || (i && !known[i])) continue; f32 *l = place_of(h), dx = l[0] - stay_[i][0], dy = l[1] - stay_[i][1]; if (dx * dx + dy * dy < 1) { if (dy < 0) l[1] = stay_[i][1]; continue; } far = 1; l[0] = l[3] = stay_[i][0]; l[1] = l[4] = stay_[i][1]; }
    ground_ok = 0; if (far && --bare_) open_ = 3; else bare_ = 0, open_ = 2; }
static void sound(void) { int n = dl3_audio(&dl, dl_pcm, 1200); dl3_sound(dl_pcm, n); }
/* one step of the original, and everything that hangs on where its picture is */
static void step(void) { if (!dl_kirby) shots(); MARK(SL_ROOM); sa_frame(); MARK(SL_MACHINE); sound(); MARK(SL_SOUND); told_(); if (!dl_kirby) pains(); int mx, my; if (!dv.dark && rebase(0, &mx, &my)) { static int n; if (n++ < 60) api->log("dl3: %d the picture comes to the edge of Deluxe's room: all moves by %d %d blocks\n", frames_, mx, my); open_ = 3; ground_ok = 0; bare_ = 10; for (int i = 0; i < 4; i++) { u64 h = player_(i); if (!h) continue; f32 *l = place_of(h); l[0] += (f32)mx; l[1] += (f32)my; edge_[i] += (f32)my; l[3] += (f32)mx; l[4] += (f32)my; heroes[i].pos.x += (f32)mx; heroes[i].pos.y += (f32)my; stay_[i][0] = l[0]; stay_[i][1] = l[1]; } for (int i = 0; i < SLOTS; i++) dl_held[i].x += (f32)mx, dl_held[i].y += (f32)my; ground_(); }
    W.left = pic_l(); W.right = pic_l() + 16; W.view = (Box2){{W.left, pic_b()}, {W.right, pic_t()}}; dl_objects(); }
static int start_x, start_y;      /* where the original's own Kirby stands when the room begins */
/* everybody begins where the original's Kirby does, the others a little behind him; the game itself still sets them to its own places in the first frames */
static void put_all(void) { pix_hero_put((PixV3){rx((f32)start_x), ry((f32)(start_y + FEET)), 0}); for (int i = 1; i < 4; i++) { u64 h = player_(i); if (!h) continue; f32 *l = place_of(h), x = rx((f32)start_x) - .8f * (f32)i; if (x < pic_l() + SIDE_L) x = pic_l() + SIDE_L; while (x < rx((f32)start_x) && (block_at(x, ry((f32)start_y)) & DL3_G_KIND) == DL3_G_SOLID) x += .5f; l[0] = x; l[1] = ry((f32)(start_y + FEET)); } }
static void begin(Ctx *c); static void fresh(void); static void each_frame(Ctx *c, void *u) {
#ifdef TEST_BOT
    u64 q_, a_ = px_clock(&q_); sl_new();
#endif
    u64 boss = AT(c->x[0], 8, u64); (void)u; in_boss = boss == the_boss; orig_each(c); in_boss = 0; if (boss != the_boss || !ready || !running) return; MARK(SL_GAME); idle = 0; for (int i = 0; i < 5; i++) unheard_[i] = 0; last_tick = GetTickCount(); frames_++; boss_home = AT(the_boss, 0, u64); wet_man = dl_kirby ? 0 : peek(boss_home + 280); for (int i = 0; i < 4; i++) known[i] = player_(i);
    if (frames_ == 1) ground_ok = 0, open_ = 14, bare_ = 0, far_l = far_u = 1e9f, far_r = -1e9f; if (frames_ <= 12 && !dl_kirby) put_all(); if (frames_ == 1) api->log("dl3: Kirby stands where the original's stood, %d %d of the picture; %d players\n", start_x - dv.cam_x, start_y - dv.cam_y, nhero);
    stay(); ground_(); heroes_in(); each(pain, c); if (!beaten) health(c); int dead = !dl_kirby && all_fallen(); if (!dl_kirby && !dv.dark) outside();
    if (!dead && dv.fight != DL3_F_WON_OVER && dv.fight != DL3_F_LOST_OVER) { MARK(SL_ROOM); step(); MARK(SL_AFTER);
#ifdef TEST_BOT
        sm_told();
#endif
        if (!dl.ok) { static int n; if (!n++) api->log("dl3: %d THE ORIGINAL HAS LOST ITS WAY: this fight cannot go on\n", frames_); } }
    if (dv.boss_health > 0) zero_at = 0; if (dv.fight >= DL3_F_RUN && dv.fight <= DL3_F_WON && dv.boss_health <= 0 && !zero_at) zero_at = frames_;
    { static int f; if (dv.fight != f || frames_ == 1) api->log("dl3: %d the original's fight: state %d, his health %d of %d, Kirby %d\n", frames_, dv.fight, dv.boss_health, dv.boss_health_max, dl_kirby ? dv.health : heroes[0].hp); f = dv.fight; }
#ifdef TEST_BOT
    sm_frame(a_, px_clock(&q_), q_); { static int d; if (dead && !d) sm_end("ALL LOST"); d = dead; }
#endif
    if (!beaten) { bar_on(c); counter(c); rm_keep(c); } over(c); if (beaten) { each(edges, c); return; } { f32 *l = &AT(AT(boss, 864, u64), 32, f32); l[0] = whispy->pos.x; l[1] = whispy->pos.y; } body(c);
    if (dl_kirby) { brings_keep(); gooey_keeps(); park(c); return; } each(edges, c); carriers(c); if (dv.fight == DL3_F_RUN) each(strikes, c); near_keep();
#ifndef SHIP
    if (frames_ % 120 == 0) for (int i = 0; i < nhero; i++) { who = i; api->log("dl3: %d player %d in the picture at %d %d, health %d, mouth %d, ability %d, safe %d; the original: %d figures, %d things to touch, his health %d, picture %d %d\n", frames_, i + 1, to_x(heroes[i].pos.x) - dv.cam_x, to_y(heroes[i].pos.y) - dv.cam_y, heroes[i].hp, mouth_now(), ability_now(), is_safe(hero_()), dv.ngroup, dl.nopen, dv.boss_health, dv.cam_x, dv.cam_y); } who = 0;
#endif
}
static int load(void), brings_other(void); static void begin(Ctx *c) {
    if (brings_other()) load();      /* another ability or friend than this start was made with: a fifth of a second, behind the curtain */
    f32 hx = AT(the_boss, 52, f32), hy = AT(the_boss, 56, f32); W.ground = (f32)(int)(hy + .5f); OX0 = (f32)(int)(hx + .5f) - 12; OY0 = W.ground; m_set(heroes, 0, sizeof heroes);
    boss_home = AT(the_boss, 0, u64); heroes_in(); whispy = dl_begin(); running = whispy != 0; if (!running) { api->log("dl3: the original does not run\n"); return; } rm_quiet(c);
    u32 *h = AT(the_boss, 1032, u32 *); last_hp = h ? (int)h[0] : 0; unit = h && h[1] ? (f32)whispy->hp_full / (f32)h[1] : 1; pix_boss_still(1); dl3_sound_start(api->log); { int a, b; for (int i = 0; i < 120 && (!i || dv.dark); i++) sa_frame(), sound(); if (dl_kirby) { u64 h = hero_(); int *hp = h ? &AT(AT(h, 592, u64), 0, int) : 0; if (hp && hp[0] > 0 && hp[1] > 0) dl3_world_health(&dl, (hp[0] * HBARS + hp[1] - 1) / hp[1]); h = dl_with.gooey ? player_(1) : 0; hp = h ? &AT(AT(h, 592, u64), 0, int) : 0; if (hp && hp[0] > 0 && hp[1] > 0) dl3_world_gooey(&dl, (hp[0] * 8 + hp[1] - 1) / hp[1]); } start_x = dv.kx; start_y = dv.ky; rebase(1, &a, &b); dl_objects(); }
    whispy->pos = (V3){pic_l() + 12, pic_b() + 4, 0};
    int made = 0; if (px_comp == boss_home) { px_c = c; for (int i = 0; i <= PX_ONE; i++) made += px_make(c, i); }      /* the flat ones, and the lit one behind the picture (a file of its own). Everything that has to be read is read now, behind the game's curtain; then Redream's fast loading has to run out: half a second */
    Sleep(540); api->log("dl3: fight on, home %d %d, picture's left %d, top %d, Deluxe gives him %d of %d, Kirby %d of %d, %d carriers, %s Kirby\n", m_(hx), m_(hy), m_(pic_l()), m_(pic_t()), last_hp, h ? (int)h[1] : 0, heroes[0].hp, heroes[0].hp_max, made, dl_kirby ? "the original" : "Deluxe's"); }
static void fresh(void) {      /* before every fight, the first and all others */
    for (int i = 0; i < 4; i++) struck_at_[i] = -99; near_forget(); boss_home = 0; wet_man = 0; running = 0; frames_ = 0; idle = 0; sa_reset(); whispy = 0; lost_h = 0; beaten = clock_off = won_at = parked = parked2 = lost_told = partner_wait = 0; dl_buttons = 0; for (int i = 0; i < 4; i++) known[i] = won_air[i] = lost_air[i] = 0, lost_[i] = held_[i] = 0, striker_[i] = (Carrier){0}, struck_by_[i] = 0, hurt_[i].on = 0, idle_[i] = wait_[i] = 0, spat_[i] = mouth_was_[i] = fire_[i] = 0, dl_part[i] = 0; for (int i = 0; i < 96; i++) car[i] = (Carrier){0}; }
static void wait_begin(Ctx *c, void *u) {
    struck_ = 0; the_gauge = 0; gauge_was = 1; the_boss = c->x[1]; his_ability = boss_home = 0; (void)u; orig_wait_begin(c); fresh(); u64 par = AT(the_boss, 768, u64); if (par) AT(AT(par, 8, u64), 68, f32) = -1000.0f; }
static void wait_step(Ctx *c, void *u) { (void)u; if (!running && ready) begin(c); orig_wait(c); }
static int number(const char *name, int none, int top) { char b[16]; u32 n = GetEnvironmentVariableA(name, b, 16); int v = 0; if (n < 1 || n > 2) return none; for (u32 i = 0; i < n; i++) { if (b[i] < '0' || b[i] > '9') return none; v = v * 10 + b[i] - '0'; } return v > top ? none : v; }
#ifndef KIRBY0
#define KIRBY0 0
#endif
static u8 *file_named(const char *name, int *n) { static char path[600]; u32 k = GetEnvironmentVariableA(name, path, 600); if (!k || k >= 600) { api->log("dl3: %s is not set\n", name); return 0; } u8 *b = slurp(path, n); if (!b) api->log("dl3: cannot read the file of %s\n", name); return b; }
/* What the original Kirby brings along: his ability and the friend he rides on, kept from room to room by the walking module and by this one (dl3_powers.h, dl3_friends.h) */
#include "../src/dl3_powers.h"
#include "../src/dl3_friends.h"
static int brings_other(void) { return dl_kirby && (power_kept() != dl_with.ability || friend_kept() != dl_with.friend_ || (dl_with.gooey && gooey_kept() != dl_with.ability2)); }
static void brings_keep(void) { static int was = -99; if (!dl_kirby || dv.dark || dv.flying /* the stick of hearts is that fight's alone */ || dv.fight != DL3_F_RUN || beaten || dv.health < 1) return; int f = dv.rides ? dv.friend_ : -1, now = dv.ability * 16 + f; if (now == was) return; was = now; api->log("dl3: %d the original Kirby: ability %s, rides on %s, health %d\n", frames_, power_name[dv.ability >= 0 && dv.ability < DL3_POWERS ? dv.ability : 0], f >= 0 && f < 6 ? friend_name(f) : "nobody", dv.health); if (dv.ability != power_kept()) power_keep(dv.ability); if (f != friend_kept()) friend_keep(f); }
static void gooey_keeps(void) { if (dl_with.gooey && !dv.dark && !dv.flying && dv.fight == DL3_F_RUN && !beaten && dv.gooey_in && dv.gooey > 0 && dv.ability2 != gooey_kept()) { api->log("dl3: %d Gooey's ability: %s\n", frames_, power_name[dv.ability2 >= 0 && dv.ability2 < DL3_POWERS ? dv.ability2 : 0]); gooey_keep(dv.ability2); } }
static int load(void) {
    dl_boss = number("DL3_BOSS", 0, DL3_BOSSES - 1); if (!dl_rom) dl_rom = file_named("DL3_ROM", &dl_rom_n); if (dl_rom && !dl_start) dl_start = file_named("DL3_START", &dl_start_n); if (!dl_rom || !dl_start) return 0; dl_look = number("DL3_LOOK", 2, 2); dl_kirby = number("DL3_KIRBY", KIRBY0, 1); u32 t = GetTickCount();
    dl_with = (Dl3With){dl_kirby ? power_kept() : 0, dl_kirby ? friend_kept() : -1, dl_kirby ? number("DL3_GOOEY", 0, 1) : 0, dl_kirby ? gooey_kept() : 0}; int ok = dl_fight(); api->log("dl3: %d and %d bytes, the original is at %s: %d, after %d ms; look %d, Kirby %d, ability %d, friend %d, Gooey %d\n", dl_rom_n, dl_start_n, THE.name, ok, (int)(GetTickCount() - t), dl_look, dl_kirby, dl_with.ability, dl_with.friend_, dl_with.gooey); return ok; }
__declspec(dllexport) void star_options(void) { running = 0; ready = load(); }      /* for the boss hub: another boss (DL3_BOSS), between two fights */
__declspec(dllexport) void kirby_mod_main(const KirbyModApi *a) {
    api = a; int bad = 0; pix_start(a); pix_frame = show; for (int i = 0; i < NF; i++) bad += !a->hook(G + fn_at[i], through, (void *)(u64)i, &fn[i]);
    bad += !a->hook(G + 0x7940b4, pass_, &f_clear, &f_clear); bad += !a->hook(G + 0x793f64, pass_, &f_body, &f_body);
    bad += !a->hook(G + 0xafecf4, no_trail, 0, &orig_trail); bad += !a->hook(G + 0x10fcd98, no_spin, 0, &orig_spin); bad += !a->hook(G + 0xd06b10, no_crash, 0, &orig_crash); bad += !a->hook(G + 0x7844a4, no_sweep, 0, &orig_sweep); bad += !a->hook(G + 0xc7dc8c, show_enemies, 0, &orig_show);
    bad += !near_hook(a); bad += !a->hook(G + 0xe721e0, dead_check, 0, &orig_dead); bad += !a->hook(G + 0xe4d468, death_state, 0, &orig_dying); bad += !a->hook(G + 0x10f9a90, death_tune, 0, &orig_tune); bad += !a->hook(G + 0x10fcd98, own_sound, 0, &orig_own); bad += !a->hook(G + 0xf9873c, gauge, 0, &orig_gauge); bad += !a->hook(G + 0xf97ffc, name_, 0, &orig_name); bad += !a->hook(G + 0xafecf4, no_fx, 0, &orig_fx0);
    bad += !a->hook(G + 0xcf47a8, swallow, 0, &orig_swallow); bad += !a->hook(G + 0x8c238c, wet, 0, &orig_wet); bad += !a->hook(G + 0x110a6a0, pads, 0, &orig_pads);
    bad += !a->hook(G + 0xb26764, place, 0, &orig_place); bad += !a->hook(G + 0xf0f5b8, new_kirby, 0, &orig_new); bad += !a->hook(G + 0x764edc, no_se, 0, &orig_se); bad += !a->hook(G + 0xab6260, wait_begin, 0, &orig_wait_begin); bad += !a->hook(G + 0xab649c, wait_step, 0, &orig_wait); bad += !a->hook(G + 0xab2c20, each_frame, 0, &orig_each); bad += !a->hook(G + 0x10f9944, pass_, &rm_stop, &rm_stop);
    ready = load(); a->log("dl3: ready %d, %d of the game's functions not found\n", ready, bad); }
