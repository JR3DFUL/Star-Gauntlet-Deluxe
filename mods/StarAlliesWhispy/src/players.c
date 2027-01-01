static int own_(int i);
/* up to four players. The functions that deal with one of them work on `who`; each() goes through all */
#define ME (&heroes[who])
static void each(void (*f)(Ctx *), Ctx *c) { for (who = 0; who < nhero; who++) f(c); who = 0; }
static void controls(u64 h, int on) {      /* the switch the game itself uses (Hero.Manager.setHidDisable), for one player */
    u64 p = peek(h + 400); if (!p) return; AT(p, 356, u8) = !on; if (!on) { AT(p, 268, u32) = AT(p, 272, u32) = AT(p, 348, u32) = 0; AT(p, 284, u8) = 0; AT(p, 320, u64) = AT(p, 328, u64) = 0; } }
static void pose(Ctx *c, u64 h, int kind) { u64 a = peek(peek(h + 304) + 24); if (a && (int)call(c, F_ANIMNOW, 1, (u64[]){a + 4824}) != kind) call(c, F_ANIMPLAY, 2, (u64[]){a + 4824, (u64)kind}); }
static void safe_(Ctx *c, u64 h, int on) { call(c, on ? F_SAFE : F_UNSAFE, 1, (u64[]){peek(h + 560)}); }
static int fallen_(u64 h) { u64 d = peek(h + 624); return d ? AT(d, 8, u8) : 0; }

/* thrown into the sky as his second phase begins. Star Allies' own state (HeroStateBlowUp) runs in heroes[]; here it is only carried over to the game's player:
   the place it sets, the turning, and for as long as it lasts no controls and no harm. The way down is the game's own fall */
static int thrown[4];
static void throw_(Ctx *c) {
    u64 h = hero_(); Obj *o = ME; if (!h || own_(who)) return; if (frames_ < 5) thrown[who] = 0; int on = o->state[0] != 0;
    if (has(o->state, "TwinkleShip.HeroStateRide")) on = 0;      /* ride.c */
    if (on && (fallen_(h) || o->hp <= 0 || down[who].on)) { o->state[0] = 0; on = 0; }
    if (!on && !thrown[who]) return; u64 m = peek(peek(h + 304) + 24); f32 *l = &AT(AT(h, 264, u64), 32, f32), *r = m ? &AT(m, 5784, f32) : 0;
    if (on && !thrown[who]) { thrown[who] = 1; safe_(c, h, 1); call(c, F_FALL, 1, (u64[]){h}); api->log("star: %d player %d is thrown up, from %d %d\n", frames_, who + 1, m_(o->pos.x), m_(o->pos.y)); }
    if (on) { controls(h, 0); if (o->placed || o->hitstop > 0) { l[0] = o->pos.x - OX; l[1] = o->pos.y - OY; l[2] = o->pos.z; u64 v = peek(h + 280); if (v) { AT(v, 8, u64) = 0; AT(v, 16, f32) = 0; } } o->placed = 0; if (o->pos.y > ground_of(o->pos.y) + .6f || o->hitstop > 0) pose(c, h, 37); }      /* DamageEtc, as there */
    if (r) r[7] = r[8] = on ? o->rv.cur * 57.29578f : 0;
    if (!on) { thrown[who] = 0; l[2] = 0; safe_(c, h, 0); controls(h, 1); call(c, F_FALL, 1, (u64[]){h}); /* lands as he always does */ api->log("star: %d player %d is down again, at %d %d\n", frames_, who + 1, m_(o->pos.x), m_(o->pos.y)); } }

/* a player who falls while another still stands is not lost: he lies there and can be helped up (StateDeadRevivable, StateCureHelper): 12 seconds for Kirby, 20 for
   a friend; whoever holds X within 2 of him brings him back with 1 health. Only when the time is up, or nobody stands, does the game's own end follow */
static ImportFn orig_dead; static int fight_lost;
static int standing(void) { int n = 0; for (int i = 0; i < nhero; i++) { u64 h = player_(i); if (h && !down[i].on && !fallen_(h) && AT(AT(h, 592, u64), 0, int) > 0) n++; } return n; }
/* idle: for how many pictures the fight has not had its turn. The game asks this several times in each picture and for every player, also while everything stands still, so it is counted by the clock (8 ms, as in screen_frame);
   counted by the call, a standstill of 60 pictures alone took the fight for left as soon as two played */
static void idle_count(void) { static u64 rate, last; u64 now; static int (*clock)(u64 *); if (!rate) { void *k = LoadLibraryA("kernel32.dll"); clock = (int (*)(u64 *))GetProcAddress(k, "QueryPerformanceCounter"); ((int (*)(u64 *))GetProcAddress(k, "QueryPerformanceFrequency"))(&rate); } clock(&now); if ((now - last) * 125 < rate) return; last = now; idle++;
#ifdef CULL_LOG
    { static int most; if (running && !room_gone && idle > most) { most = idle; if (most % 10 == 0) api->log("star: %d the fight has had no turn for %d pictures\n", frames_, most); } }
#endif
}
/* Is he beaten for good? No health left is not enough: when Kracko splits, nothing is left for a moment and the original goes on fighting (StateDeadToSplit: whoever belongs to a master only calls Utility.ReqBossDeadStagingGeneral).
   All the real ends, and only they, make the player safe (SetMainHeroImmortal: BossDeadWithoutObjStopNonstopBGM, Kracko.StateDead) */
static int won_(void) { extern int sa_safe; if (!whispy || boss_hp(whispy) > 0) return sa_safe = 0; return sa_safe || beaten; }
static void dead_check(Ctx *c, void *u) { (void)u; idle_count(); u64 d = c->x[0], h = peek(d); int i = -1; if (here_() && !beaten && h) for (int k = 0; k < nhero; k++) if (known[k] == h) i = k;      /* the list from the last frame of the fight: the real one is gone once he is left */
    if (i == 0 && down[0].over && !fight_lost && whispy && !won_()) { fight_lost = 1; lost_fight(); }      /* nobody helped player 1 up in time: that ends it too */
    if (i >= 0 && own_(i)) AT(d, 10, u8) = 0;      /* Deluxe's own 'nobody dies now' (set for its hidden player by its own phase change, and left on): for a Star Allies hero his own script says so, see cannot_die */
#ifdef PAD2
    if (i >= 0 && !down[i].on && AT(AT(h, 592, u64), 0, int) <= 0) { static int n; if (n++ < 12) api->log("star: %d player %d has nothing left: flags %d %d, over %d, cannot %d, standing %d\n", frames_, i + 1, AT(d, 8, u8), AT(d, 10, u8), down[i].over, cannot_die(i), standing()); }
#endif
    if (i < 0 || AT(d, 8, u8) || AT(d, 10, u8) || AT(AT(h, 592, u64), 0, int) > 0 || down[i].over) { orig_dead(c); return; }
    if (won_()) { AT(AT(h, 592, u64), 0, int) = 1; return; }      /* nobody falls any more once he is beaten */
    if (cannot_die(i)) return;      /* nor while he is in his mouth or on the way out */
    if (!standing() && !fight_lost) { fight_lost = 1; lost_fight(); }
    if (!down[i].on) { if (!standing()) { orig_dead(c); return; } down[i].on = 1; down[i].left = i ? 1200 : 720; down[i].charge = 0; down[i].fresh = 1; api->log("star: %d player %d falls, %d others stand\n", frames_, i + 1, standing()); } }
/* half his health, as StateCureHelper gives it */
static void helped(Ctx *c, u64 h, struct Down *q) { int n = (AT(AT(h, 592, u64), 4, int) + 1) / 2; if (own_(who)) { ME->hp = (ME->hp_max + 1) / 2; hx_run(who, "Scn.Step.Hero.Damage.StateReviveHelper2", "ChangeState(Scn.Step.Hero.Obj)"); } else ME->hp = n; AT(AT(h, 592, u64), 0, int) = n; bar_(c, h, 1); hx_down[who] = hx_up[who] = 0; if (own_(who)) { q->on = 0; return; } q->on = 0; safe_(c, h, 0); call(c, F_SHIELD, 2, (u64[]){peek(h + 560), 120}); controls(h, 1); }
static void fallen(Ctx *c) {
    u64 h = hero_(); if (frames_ < 5) { down[who] = (struct Down){0}; return; } struct Down *q = &down[who]; if (!q->on || !h) return; Obj *o = ME;
    if (q->fresh) { q->fresh = 0; safe_(c, h, 1); hx_down[who] = 1; hx_up[who] = 0; if (own_(who)) hx_run(who, "Scn.Step.Hero.DeadCheck", "ChangeStateDeadRevivable(Scn.Step.Hero.Obj)"); }
    if (fallen_(h)) { q->on = q->over = 0; return; }
    if (won_()) { if (!q->over) { helped(c, h, q); api->log("star: %d player %d gets up, the boss is beaten\n", frames_, who + 1); } return; }
    if (q->over) return; controls(h, 0); if (!own_(who)) pose(c, h, 116);      /* Faint */
    int by = -1; for (int i = 0; i < nhero; i++) { u64 f = player_(i); if (i == who || !f || down[i].on || heroes[i].captor || heroes[i].air || heroes[i].hp <= 0) continue; f32 x = heroes[i].pos.x - o->pos.x, y = heroes[i].pos.y - o->pos.y, far = q->charge ? 3 : 2; if (x * x + y * y < far * far && (own_(i) ? has(heroes[i].state, "StateCureHelper") : (AT(peek(f + 400), 268, u32) & 0x400) != 0)) by = i; }
#ifdef CURE_LOG
    { static int n; Obj *f = &heroes[!who]; if (n < 400 && nhero > 1) { n++; api->log("cure: %d fallen %d at %d %d %d, other at %d %d %d %s air %d, charge %d left %d\n", frames_, who + 1, m_(o->pos.x), m_(o->pos.y), m_(o->pos.z), m_(f->pos.x), m_(f->pos.y), m_(f->pos.z), f->state + 15, f->air, q->charge, q->left); } }
#endif
    if (by >= 0) { if (q->left < 240) q->left = 240; q->charge++; } else { q->charge = 0; q->left--; } hxs[who].charge[7].max = REVIVE; if (!own_(who) || by < 0 || !own_(by)) hxs[who].charge[7].v = q->charge;
    if (hx_up[who] || (q->charge >= REVIVE && !own_(by))) { helped(c, h, q); api->log("star: %d player %d is helped up by %d\n", frames_, who + 1, by + 1); return; }
    if (q->left <= 0 || !standing()) { q->over = 1; hx_down[who] = 0; safe_(c, h, 0); controls(h, 1); api->log("star: %d player %d is lost%s\n", frames_, who + 1, q->left <= 0 ? ", time is up" : ", nobody stands"); } }
/* How big is his body for blows (body_box)? Deluxe's players duck and slide by Deluxe's own word: its states give them a smaller shape then (Hero.MintObjColl.SetBodyCollSquat, dx 76ed94: ducking, sliding, the sweep with the foot,
   the charge before a high jump; radius .2 instead of .4 or .5), kept in the player's shapes (+448: how many at +312, the first at +320, its radius at +28). A Kirby of an older game says it with Deluxe's mark for ducking
   (Hero.StateChecker, +576, +20; *_walk.c: 1 he ducks, 2 he slides), for the one under him only stands */
static int shape_low(u64 h) { u64 oc = peek(h + 448), s = oc && (int)(peek(oc + 312) & 0xffffffff) == 1 ? peek(oc + 320) : 0; union { u32 u; f32 f; } r = {s ? (u32)peek(s + 28) : 0}; return r.f > .19f && r.f < .21f; }
static int old_low(u64 h) { u64 sc = peek(h + 576); return sc ? (int)(peek(sc + 20) & 255) : 0; }
static int hero_body(int i) { if (own_(i)) return hxs[i].body; u64 h = player_(i); return h && (old_low(h) || shape_low(h)); }
/* does he duck? For who would grab him: the original makes that box small in Hero.Common.StateSquat alone (CaptureReceiver.setSizeKind), not while he slides. Deluxe ducks with its animations 17 and 18 (the number: dx 7782ac) */
static int hero_low(int i) { if (own_(i)) return has(heroes[i].state, "StateSquat") != 0; u64 h = player_(i), a = h ? peek(peek(h + 304) + 24) : 0; int k = a ? (int)(peek(a + 4880) & 0xffffffff) : 0; return h && (shape_low(h) ? k == 17 || k == 18 : old_low(h) == 1); }
