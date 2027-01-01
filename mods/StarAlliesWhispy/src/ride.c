/* ride.c : the players on the ship of the battle in space. Star Allies' own state (TwinkleShip.HeroStateRide) says where each one sits: a whole placing, turned as the ship is turned
   (Hero.Model.customMtxCtrl). Deluxe's players take the same (Hero.Model.setCustomMtx, 76f378: a switch and twelve numbers in the model), and they sit as they do on their own star (animation 90, WarpStarRide) */
#define VIEW_AT 127472      /* 76f328, 76f354 */
#define CUSTOM_ON 127486
#define CUSTOM_AT 127488
/* Hero.Dead.setForbid (76b130): what suspend and unsuspend are in Star Allies' ride (HeroStateRide): nobody dies by himself on the ship, the ship goes down with all of them */
static void forbid_(u64 h, int on) { u64 d = peek(h + 624); if (d) AT(d, 10, u8) = (u8)on; }
extern int ship_lost; static int riding[4];
/* The moves. The original plays them by a file and a name or by a number of its list (hero_host.c: ride_look); here all are in one file for each player there can be, under the original's names, made at the conversion (tools/ride_moves.py) */
extern const char *mv_name[4]; extern int mv_new[4], mv_kind[4]; extern f32 mv_blend[4]; static int mv_shown[4];
static const char *const RIDE_FILE[4][2] = {{"Step/Chara/StarRideKirby/Motion", "Step/Chara/Kirby/Base/Model"}, {"Step/Chara/StarRideMetaknight/Motion", "Step/Chara/Metaknight/Model"}, {"Step/Chara/StarRideDedede/Motion", "Step/Chara/Dedede/Model"}, {"Step/Chara/StarRideBandanaWaddledee/Motion", "Step/Chara/BandanaWaddledee/Model"}};
static void ride_ahead(Ctx *c) { for (int i = 0; i < 4; i++) { mv_name[i] = 0; mv_shown[i] = 0; mv_new[i] = 0; if (!file_of(c, the_boss, RIDE_FILE[i][0])) api->log("star: not read ahead: %s\n", RIDE_FILE[i][0]); } }
static int ride_of(u64 h) { u64 q = peek(h + 544); int k = q ? (int)peek(q + 48) : 0; return k == 35 ? 1 : k == 36 ? 2 : k == 37 ? 3 : 0; }      /* Deluxe's number of the ability: the three guests are abilities of their own */
static void ride_move(Ctx *c, u64 h, u64 m) { int w = who; mv_kind[w] = ride_of(h); const char *n = mv_name[w]; u64 an = m + 4824; if (!n) { pose(c, h, 90); return; }
    int again = mv_shown[w] == mv_new[w]; if (again && (int)call(c, F_ANIMNOW, 1, (u64[]){an}) == -1) return;      /* -1: one played by its name; anything else: Deluxe's own state has begun one of its own in between */
    static u64 ref[4]; static char name[4][32]; ref[w] = motion_of(c, the_boss, RIDE_FILE[mv_kind[w]][0], RIDE_FILE[mv_kind[w]][1]); if (!ref[w]) { static int t; if (!t++) api->log("star: the moves on the ship are not there: %s\n", RIDE_FILE[mv_kind[w]][0]); pose(c, h, 90); return; }
    cp(name[w], n, 32); if (!again && mv_blend[w] > 0) call(c, F_PLAYB, 4, (u64[]){an, P(&ref[w]), P(name[w]), fl(mv_blend[w])}); else call(c, F_PLAY, 3, (u64[]){an, P(&ref[w]), P(name[w])}); if (again) call(c, F_SETFRAME, 2, (u64[]){an, fl(heroes[w].frame)});
    mv_shown[w] = mv_new[w]; static int t; if (t++ < 60) api->log("star: %d player %d on the ship: %s, %d steps long, blend %d%s\n", frames_, w + 1, n, (int)call(c, F_ANIMALL, 1, (u64[]){an}), (int)mv_blend[w], again ? ", once more" : ""); }
static int sits_(int w) { return w >= 0 && w < 4 && heroes[w].live && seats[w].on && has(heroes[w].state, "TwinkleShip.HeroStateRide"); }
/* what he holds in his right hand is not seen on the ship (HeroStateRide: gearSet().rightHand().setIsVisible(4, 0), and 1 when he leaves). Deluxe: Model.gearRHand (76f684) and Gear.setVisibility (76b904) */
static void hand_seen(u64 m, int on) { u64 g = m + 27904; int n = AT(g, 10952, int); for (int i = 0; i < n && i < 8; i++) { u64 p = peek(peek(g + 10960 + 8 * (u64)i)); if (!p || AT(p, 5424, u8)) continue; u64 q = peek(p); if (q) AT(q, 932, u8) = (u8)on; return; } }
/* the number over his head goes while he sits there (HeroStateRide.onStart: playerNumberCtrl().disappearForce, onEnd: resetDisappearForce). Deluxe keeps a mask of reasons for its own number too (L_PlayerNumber of the
   player's part of the info: +3464, its pane +3448 and +3456, seen while the mask is 0: fa7100, fa7520): one reason of ours is put in and taken out again */
#define NO_NUMBER 0x100
static int number_out[4]; static void number_seen(int w, int on) {
    if (on && !number_out[w]) return; u64 info = home_ ? peek(peek(home_ + 232) + 208) : 0, k = info ? peek(info + 26256 + 4448 * (u64)w) : 0; if (!k || !peek(k + 3448) || !peek(k + 3456)) return;
    u32 *m = &AT(k, 3464, u32); if (on) *m &= ~NO_NUMBER; else *m |= NO_NUMBER; u8 *f = &AT(peek(k + 3456), 88, u8); *f = (u8)((*f & 0xfe) | (*m == 0)); if (number_out[w] == !on) return; number_out[w] = !on; api->log("star: %d the number over player %d %s\n", frames_, w + 1, on ? "may be seen again" : "goes"); }
static void numbers_(int end) { for (int w = 0; w < 4; w++) number_seen(w, end || !sits_(w) || ship_lost); }
/* the ship is struck: its script takes that from the first player's health (strength for a Kirby with 45, spared already) and asks at once whether anything is left. Here it is a player of Deluxe: the same share of the health they have there, parts of one
   are kept; ride_ tells Deluxe */
static f32 share_x(f32 strength, int max);
static void ship_blow(Obj *o, f32 k) { static f32 part[4]; int i = (int)(o - heroes); part[i] += share_x(k, o->hp_max); int n = (int)part[i]; part[i] -= n; o->hp = o->hp > n ? o->hp - n : 0; if (!o->hp) part[i] = 0; vm_logf("the ship is struck, player %d loses %d, %d left", i + 1, n, o->hp); }
static void ride_(Ctx *c) {
    u64 h = hero_(), m = h ? peek(peek(h + 304) + 24) : 0; if (!h || !m || own_(who)) return; if (frames_ < 5) riding[who] = 0; int on = sits_(who) && !fallen_(h) && !ship_lost; if (!on && !riding[who]) return; f32 *l = &AT(AT(h, 264, u64), 32, f32);
    if (on && !riding[who]) { riding[who] = 1; safe_(c, h, 1); api->log("star: %d player %d sits on the ship\n", frames_, who + 1); }
    int *hp_ = &AT(AT(h, 592, u64), 0, int); if (on && heroes[who].hp < *hp_) { *hp_ = heroes[who].hp; bar_(c, h, 0); }
    if (!on && ship_lost) *hp_ = heroes[who].hp = 0;      /* it went down with all of them */
    if (!on) { riding[who] = 0; forbid_(h, 0); AT(m, CUSTOM_ON, u8) = 0; AT(m, VIEW_AT, V3) = (V3){0, 0, 0}; hand_seen(m, 1); l[2] = 0; safe_(c, h, 0); controls(h, 1); call(c, F_FALL, 1, (u64[]){h}); api->log("star: %d player %d leaves the ship\n", frames_, who + 1); return; }
    forbid_(h, 1); controls(h, 0); const M34 *s = &seats[who].m; f32 *q = &AT(m, CUSTOM_AT, f32); m_cpy(q, s, 48); q[3] -= OX; q[7] -= OY; l[0] = q[3]; l[1] = q[7]; l[2] = q[11]; u64 v = peek(h + 280); if (v) { AT(v, 8, u64) = 0; AT(v, 16, f32) = 0; } AT(m, CUSTOM_ON, u8) = 1; AT(m, VIEW_AT, V3) = heroes[who].view_perm; hand_seen(m, 0); ride_move(c, h, m); }
/* which draw group his model goes into there (HeroStateRide: CharaFront). x: a model of Deluxe's on its way into group g (his own begins at 72: 76f480) */
static u64 ride_group(u64 x, u64 g) { for (int w = 0; w < 4; w++) if (riding[w]) { u64 h = player_(w), m = h ? peek(peek(h + 304) + 24) : 0; if (m && x == m + 72) return group_for(g, gfx_of(&heroes[w])); } return g; }
