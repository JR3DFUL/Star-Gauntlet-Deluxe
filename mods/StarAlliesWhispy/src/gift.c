/* Friend Hearts and the rain of food, in the game: X raises a heart, letting go throws it (AnimScriptThrowHelperBall); the scripts do the rest (heart.c). In story mode as there, and in the arena.
   The two switches of this fight come from the starter: SA_STORY (his story fight instead of The Ultimate Choice's) and SA_FRIEND (player two is a Star Allies character) */
static int option(const char *n) { static u32 (*get)(const char *, char *, u32); if (!get) get = (u32 (*)(const char *, char *, u32))GetProcAddress(LoadLibraryA("kernel32.dll"), "GetEnvironmentVariableA"); char v[8]; v[0] = 0; return get && get(n, v, 8) > 0 && v[0] != '0'; }
static void options(void) { story_want = option("SA_STORY"); { extern int sa_last; sa_last = option("STAR_LAST"); }
#ifndef FRIEND_ON
    friend_want = 0;
#endif
#ifdef STORY
    story_want = 1;
#endif
#ifdef ARENA_ONLY
    story_want = 0;
#endif
    u32 (*get)(const char *, char *, u32) = (u32 (*)(const char *, char *, u32))GetProcAddress(LoadLibraryA("kernel32.dll"), "GetEnvironmentVariableA"); char v[16]; v[0] = 0;
    if (option("SA_FRIEND")) { friend_want = 1; if (get && get("SA_FRIEND", v, 16) < 16) friend_cast = cast_of(v); }
#ifdef FRIEND_CAST      /* test only */
    friend_cast = cast_of(FRIEND_CAST);
#endif
}
__declspec(dllexport) void star_options(void) { options(); api->log("star: story mode %d, Star Allies partner %d\n", story_want, friend_want); }      /* for the boss hub: the settings again, between two fights */
static Pic gpic[60], hpic[4], mpic[4]; static Obj lifted[4], marks[4]; static int hold_n[4];
static int may_take(int i) { u64 h = i < nhero ? player_(i) : 0; return h && !down[i].on && !fallen_(h) && heroes[i].hp > 0 && !heroes[i].captor; }
/* the heart he holds up is his script's work (AnimScriptThrowHelperBall, StateThrowHelperBall): four effects on one place that the state moves; it rises 0.3 over his hand in 15 frames with half a wave on top, turned to
   the front, for the players after the first 0.85 as big. When he throws or is stopped, all four are gone at once (onEnd) */
static int held_[4]; static void heart_up(int i, V3 hand) { FxMove *m = move_of(3 * i + 1); static const f32 front[9] = {0, 0, 1, 0, 1, 0, 1, 0, 0};
    if (!hold_n[i]) { if (held_[i]) for (int k = 0; k < 4; k++) fx_ask(3, 0, 0, hand, 1)->holder = 60 + 4 * i + k; held_[i] = 0; return; }
    f32 r = hold_n[i] > 15 ? 1 : (hold_n[i] - 1) / 15.f, s = i ? .85f : 1; move_put(m, (V3){hand.x, hand.y - .3f + .3f * r * (1 + m_sin(r * 3.14159f)), hand.z}); m_cpy(m->axis, front, 36); m->scale = (V3){s, s, s}; if (held_[i]) return; held_[i] = 1;
    static const struct { int id, tint; } E[4] = {{1253, 3}, {1249, 2}, {1250, 3}, {2153, 0}}; for (int k = 0; k < 4; k++) { FxReq *q = fx_ask(1, 0, E[k].id, hand, 1); q->tr = m; q->holder = 60 + 4 * i + k; q->tint = E[k].tint; m_cpy(q->col[0], body_col[i], 16); m_cpy(q->col[1], body_col[i], 16); } }
static Ctx *gift_c; static void feed(int i, f32 part) { u64 h = player_(i); if (!h) return; if (own_(i)) { Obj *o = &heroes[i]; o->hp += (int)(part * o->hp_max + .5f); if (o->hp > o->hp_max) o->hp = o->hp_max; return; } int *hp = &AT(AT(h, 592, u64), 0, int), add = (int)(part * hp[1] + .5f); hp[0] = hp[0] + add > hp[1] ? hp[1] : hp[0] + add; bar_(gift_c, h, 1); api->log("star: %d player %d eats, health %d of %d\n", frames_, i + 1, hp[0], hp[1]); }
static void pose_item(Obj *o, V3 at, f32 turn, f32 sc) { f32 q = turn * .0174533f, s = m_sin(q), k = m_cos(q); m_set(o->mtx, 0, sizeof o->mtx); o->mtx[0][0] = k; o->mtx[0][2] = s; o->mtx[1][1] = 1; o->mtx[2][0] = -s; o->mtx[2][2] = k; o->mtx[0][3] = at.x; o->mtx[1][3] = at.y; o->mtx[2][3] = at.z; o->pos = at; o->inst = 1; o->mtx_age = o->age; o->mtx_sc = sc; }
/* stars from his rain go to Deluxe's own counter (0xf41cb8: it shows them, and at 100 gives a life and says so; then its item handler plays the sound, the 1UP over the player's gauge and an effect, 0xee2660).
   A picture piece has no album here: it counts as the most valuable point star, 30 */
static f32 fv(u64 u) { union { u32 u; f32 f; } q = {(u32)u}; return q.f; }
static void got_points(int i, int n, int kind) {
    Ctx *c = gift_c; u64 h = player_(i), hm = AT(AT(the_boss, 0, u64), 384, u64); if (!hm || !h) return; u64 share = hm + 392, keep[31]; int was = AT(share, 12, int), lives = AT(share, 8, int);
    for (int k = 0; k < 31; k++) keep[k] = c->x[k]; int up = 0; if (fn[F_STARS]) { c->x[0] = share; c->x[1] = (u64)n; fn[F_STARS](c); up = (int)c->x[0] & 1; } for (int k = 0; k < 31; k++) c->x[k] = keep[k];
    api->log("star: %d player %d takes %s, %d points: stars %d to %d, lives %d to %d\n", frames_, i + 1, kind == 7 ? "a piece" : "a star", n, was, AT(share, 12, int), lives, AT(share, 8, int));
    if (!up) return; u64 s = peek(peek(h) + 448); if (s) call(c, F_SENAME, 2, (u64[]){s + 8, P("SE_Hero_Item1up")}); u64 info = peek(peek(peek(h) + 232) + 208); if (info && !own_(i)) { u64 g = peek(info + (u64)AT(h, 148, int) * 4448 + 26256); if (g) plain(c, F_ONEUP, g, 1, 0); }
    u64 fx = peek(h + 320); if (fx) { u64 k_[31]; for (int k = 0; k < 31; k++) k_[k] = c->x[k]; c->x[0] = fx + 2144; c->x[1] = 176; c->x[2] = 2; orig_trail(c); for (int k = 0; k < 31; k++) c->x[k] = k_[k]; }
    api->log("star: %d player %d gets a life\n", frames_, i + 1); }
/* the victory dance. Deluxe's own for Deluxe's players, line by line from its scripts Hero.Common.AnimScript.ClearDancePre (113 twice, then 100 from frame 60; who is not Kirby: 106 from frame 60)
   and ClearDanceLong (one of 97 98 99, any of eight, one of 97 98 99, none twice, then a pose; the voice at frame 65). A Star Allies friend dances by Star Allies' own Hero.Common.AnimScriptClearDance:
   Yeah, 20 and 100 frames, SelectAnimHeady, SelectAnimAll, SelectAnimHeady, DanceAE. Both games let everybody start together and hold the pose; the 50 frames after it and the music (105) are AnimScriptClearDance's.
   His farewell gives the signal and waits for it. No player moves or is hurt meanwhile, and after 15 seconds it is over in any case */
typedef struct { int k, n, kind[8]; } Dance; static Dance dn[4]; static int dance_t, dance_held;
static int pick(int i, const char *fn, int no1, int no2) { Fn *f = vm_fn("Scn.Step.Hero.Common.AnimScriptClearDance", fn); int k = 10; for (int g = 0; f && g < 40; g++) { Reg r[2] = {{.u = 0}, {.p = &heroes[i]}}; k = vm_call(f, 2, r).i; if (k != no1 && k != no2) break; } return k; }
static void dance_stop(Ctx *c, int i) { if (!dn[i].k) return; u64 h = player_(i); dn[i].k = 0; hx_dance[i] = 0; if (h) { u64 m = peek(peek(h + 304) + 24); if (m && !own_(i)) call(c, F_ANIMRATE, 2, (u64[]){m + 4824, fl(1)}); controls(h, 1); safe_(c, h, 0); } }
static void dance_end(Ctx *c) { for (int i = 0; i < nhero; i++) dance_stop(c, i); dance_t = dance_held = look_ask = 0; }
/* the end of DanceAE. No script starts another animation after it: AnimScriptClearDance waits 50 frames and says it is done, StateClearDance holds the last picture and waits for a signal, and StateDemoWait, where
   every signal leads, starts nothing if the dance was his last script (73). What ends it is the dark heart: the first thing its AnimScriptEscape does is to give the players signal 4, and that is LookUpInterest:
   LookUpStart once, then LookUp, turning after the heart at 0.05. A Star Allies friend is in StateDemoWait and does all that by himself (demo.c), once his dance lets go of him; Deluxe's players do what Deluxe's own script does (BossDemo.AnimScript.LookUp:
   966 once, then 967 round and round; it does not turn them) */
static void look_step(Ctx *c) {
    if (!look_ask) return; for (int i = 0; i < nhero; i++) { Dance *d = &dn[i]; u64 h = player_(i); if (!d->k || !h) continue; if (own_(i)) { if (look_ask == 1) hx_dance[i] = 0; continue; }
        u64 m = peek(peek(h + 304) + 24), an = m + 4824; if (!m) continue; int now = (int)call(c, F_ANIMNOW, 1, (u64[]){an});
        if (look_ask == 1) { call(c, F_ANIMRATE, 2, (u64[]){an, fl(1)}); call(c, F_ANIMBL, 3, (u64[]){an, 966, fl(4)}); api->log("star: %d player %d looks after the heart\n", frames_, i + 1); }
        else if (now != 967 && (now != 966 || fv(call(c, F_ANIMAT, 1, (u64[]){an})) >= (f32)(int)call(c, F_ANIMALL, 1, (u64[]){an}) - 1.5f)) call(c, F_ANIMBL, 3, (u64[]){an, 967, fl(2)}); }
    look_ask++; }
static void dance_plan(Ctx *c, int i) {
    static const int all[] = {97, 98, 99, 103, 104, 105, 107, 108}; Dance *d = &dn[i]; int *q = d->kind; d->k = 1; d->n = 0; hold_n[i] = 0; safe_(c, player_(i), 1);
    if (own_(i)) { q[1] = q[2] = q[3] = 128; q[4] = pick(i, "SelectAnimHeady(Scn.Step.Hero.Obj)", -1, -1); q[5] = pick(i, "SelectAnimAll(Scn.Step.Hero.Obj)", q[4], -1); q[6] = pick(i, "SelectAnimHeady(Scn.Step.Hero.Obj)", q[4], q[5]); q[7] = 13; d->k = 3; }
    else { q[1] = q[2] = 113; q[3] = i ? 106 : 100; if (i) d->k = 3; q[4] = all[rnd() % 3]; do q[5] = all[rnd() % 8]; while (q[5] == q[4]); do q[6] = all[rnd() % 3]; while (q[6] == q[4] || q[6] == q[5]);
        if (!i) { int r = (int)(rnd() % 64); q[7] = !r ? 111 : r < 16 ? 106 : r < 32 ? 112 : 100; } else if (!(rnd() % 2)) q[7] = heroes[0].pos.x > heroes[i].pos.x ? 102 : 101; else q[7] = rnd() % 4 ? 100 : 106; }
    api->log("star: %d player %d dances: %d %d %d %d\n", frames_, i + 1, q[4], q[5], q[6], q[7]); }
static void dance_step(Ctx *c) {
    dance_here = 1; if (dance != 1 && !dance_t) return; if (!dance_t++) for (int i = 0; i < nhero; i++) { dn[i].k = 0; if (may_take(i)) dance_plan(c, i); }
    int busy = 0, ready = 1; for (int i = 0; i < nhero; i++) if (dn[i].k && player_(i)) { ready &= dn[i].k == 100 || dn[i].k > 3; busy |= dn[i].k < 8 || dn[i].k == 100; }
    if (ready && busy) for (int i = 0; i < nhero; i++) if (dn[i].k == 100) { dn[i].k = 4; dn[i].n = 0; want_pos = want_in = want_wait = 0; want_out = 30; want_music = 105; }
    for (int i = 0; i < nhero; i++) { Dance *d = &dn[i]; u64 h = player_(i); if (!d->k || !h) continue; controls(h, 0); if (d->k > 7) continue; if (d->n == 0 && d->k <= 3 && heroes[i].air && dance_t < 90) continue;      /* he lands first */
        int kind = d->kind[d->k], end; d->n++;
        if (own_(i)) { hx_dance[i] = kind + 1; end = d->n > 1 && heroes[i].anim == kind && heroes[i].anim_end; if (end && d->k == 3 && d->n < (int)heroes[i].anim_len + 120) end = 0; }
        else { u64 m = peek(peek(h + 304) + 24), an = m + 4824; if (!m) continue; f32 *r = &AT(m, 5784, f32); r[4] = 0; if (d->k > 3) r[3] = 0;      /* ClearDancePre turns him to the camera, ClearDanceLong starts so */
            if (d->n == 1) { call(c, F_ANIMRATE, 2, (u64[]){an, fl(1)}); call(c, F_ANIMBL, 3, (u64[]){an, (u64)kind, fl(d->k == 1 || d->k == 3 ? 12 : 0)}); if (d->k == 3) call(c, F_SETFRAME, 2, (u64[]){an, fl(60)}); }
            if (d->k == 7 && d->n == 65 && !i) { u64 s = peek(h + 656); if (s) call(c, F_SEID, 2, (u64[]){s + 8, 16779686}); }
            if (d->k == 1 && d->n > 1 && d->n < 11 && dance_t < 120 && (int)call(c, F_ANIMNOW, 1, (u64[]){an}) != kind) { d->n = 0; continue; }      /* his standing still came in between: ClearDancePre plays it whole */
            end = d->n > 2 && ((int)call(c, F_ANIMNOW, 1, (u64[]){an}) != kind || fv(call(c, F_ANIMAT, 1, (u64[]){an})) >= (f32)(int)call(c, F_ANIMALL, 1, (u64[]){an}) - 1.5f);
            if (end && (d->k == 7 || d->k == 3)) call(c, F_ANIMRATE, 2, (u64[]){an, fl(0)}); }      /* held one picture before its end, where his state would take over */
        if (end || d->n > 300) { api->log("star: %d player %d: %d of the dance took %d\n", frames_, i + 1, kind, d->n); d->k = d->k == 3 ? 100 : d->k + 1; d->n = 0; } }
    busy = 0; for (int i = 0; i < nhero; i++) busy |= dn[i].k && player_(i) && (dn[i].k < 8 || dn[i].k == 100);
    if (dance == 1 && ((!busy && ++dance_held > 50) || dance_t > 900)) { dance = 2; api->log("star: %d the dance is over after %d\n", frames_, dance_t); }
}
static void gift_step(Ctx *c) {
    static int was, since; gift_c = c; items_step(feed, may_take, got_points); farewell_step(); dance_step(c); look_step(c); if (staged) return;
#ifdef RB_ALT
    { extern int rb_pic; (void)rb_pic; static int hit; if (frames_ < 5) hit = 0; if (!hit) for (int i = 0; i < 96; i++) if (pool_o[i].live && has(pool_o[i].type, "Kibidango") && pool_o[i].age == 9) { hit = 1; V3 z = {0}; ev(EV_STOP, 0, 60, 0, 0, z, 1); api->log("star: %d test: the heart stands still at %d %d\n", frames_, m_(pool_o[i].pos.x), m_(pool_o[i].pos.y)); } }
#endif
    /* whatever happens, the arena goes on 45 seconds after his fall */
    if (boss_hp(whispy) > 0 || !W.mode_arena) since = 0; else if (++since == 2700 && !beaten) { farewell = -1; if (dance == 1) dance = 2; ev(EV_CLEAR, 0, 0, 0, 0, (V3){0, 0, 0}, 1); api->log("star: %d the farewell takes too long\n", frames_); }
    if (dance_t) return;
    for (int i = 0; i < 4; i++) { u64 h = i < nhero ? player_(i) : 0; int x = h && !own_(i) && may_take(i) && (AT(peek(h + 400), 268, u32) & 0x400) != 0, lying = 0; for (int k = 0; k < nhero; k++) lying |= down[k].on; if (lying) { hold_n[i] = 0; heart_up(i, (V3){0, 0, 0}); continue; }
        Obj *k = &heroes[i]; V3 mid = {k->pos.x, k->pos.y + .5f, 0}, hand = {mid.x, mid.y + .9f, 0};
        if (x) { if (!hold_n[i]) { api->log("star: %d player %d raises a heart\n", frames_, i + 1); ev(EV_SE, 0, 0x10003aa, 0, 0, hand, 1); mark_ask(1); } hold_n[i]++; }
        else if (hold_n[i] >= 1) { hold_n[i] = 0; mark_ask(0); int n = 0; for (int q = 0; q < 96; q++) n += pool_o[q].live && has(pool_o[q].type, "Kibidango"); if (n < 4) { Obj *o = heart_throw(i, mid, hand, k->right); if (o) api->log("star: %d player %d throws a heart, speed %d %d\n", frames_, i + 1, m_(o->vel.x), m_(o->vel.y)); } }
        heart_up(i, hand); Obj *g = &lifted[i]; if (hold_n[i] && !fx_has(2153)) { if (!g->live) { m_set(g, 0, sizeof *g); g->live = 1; g->id = 60000 + i; cp(g->type, "Scn.Step.Item.Held", 96); cp(g->model_path, "Heart", 96); g->visible = 1; g->scale = g->scale_base = g->scale_model = g->scale_state = 1; } g->age++; f32 s = hold_n[i] < 15 ? .2f + .8f * hold_n[i] / 15 : 1; pose_item(g, hand, 0, s * .85f); } else g->live = 0; }
    mark_step(); int nm = 0; for (int i = 0; i < 96 && nm < 4; i++) { Heart *h = &hearts[i]; if (!pool_o[i].live || !h->mk) continue; Obj *g = &marks[nm++]; if (!g->live) { m_set(g, 0, sizeof *g); g->live = 1; g->id = 60010 + nm; cp(g->type, "Scn.Step.Item.Mark", 96); cp(g->model_path, "HeartMark", 96); g->visible = 1; g->scale = g->scale_base = g->scale_model = g->scale_state = 1; api->log("star: %d a heart shows over %s at %d %d\n", frames_, h->o->type + 15, m_(h->o->pos.x + h->moff.x), m_(h->o->pos.y + h->moff.y)); }
        g->age++; pose_item(g, (V3){h->o->pos.x + h->moff.x, h->o->pos.y + h->moff.y, h->o->pos.z + h->moff.z}, 0, h->msc > .001f ? h->msc : .001f); } for (; nm < 4; nm++) marks[nm].live = 0;
    if (items_made != was) { if (!was || items_made == 50) api->log("star: %d things rained down: %d\n", frames_, items_made); was = items_made; }
}
static void gift_draw(Ctx *c) {
    for (int i = 0; i < 68; i++) { Pic *p = i < 60 ? &gpic[i] : i < 64 ? &hpic[i - 60] : &mpic[i - 64]; Obj *o = i < 60 ? &items[i].o : i < 64 ? &lifted[i - 60] : &marks[i - 64]; if (p->id && (!o->live || p->id != o->id)) drop(p); if (!o->live) continue; if (!p->id) { p->id = o->id; p->bad = !make(c, p, o); } if (!p->bad) draw(c, p, o); } }
static void gift_reset(void) { items_reset(); for (int i = 0; i < 4; i++) dn[i].k = hx_dance[i] = 0; dance_t = dance_held = look_ask = 0; m_set(lifted, 0, sizeof lifted); m_set(held_, 0, sizeof held_); m_set(marks, 0, sizeof marks); mark_ask(0); for (int i = 0; i < 4; i++) { mpic[i].id = 0; mpic[i].model = mpic[i].loc = 0; mpic[i].bad = 0; hold_n[i] = 0; hpic[i].id = 0; hpic[i].model = hpic[i].loc = 0; hpic[i].bad = 0; } for (int i = 0; i < 60; i++) { gpic[i].id = 0; gpic[i].model = gpic[i].loc = 0; gpic[i].bad = 0; } }
#ifndef TEST_HEART
#define TEST_HEART 0
#endif
#ifdef PAD2      /* test only: once he lies there, player 1 walks to 98, raises a heart and throws it, then walks to and fro */
static void test_gift(u64 st, int id) { if (!TEST_HEART || id != 0 || !running || !whispy || whispy->hp > 0) return; static int n, up; f32 x = heroes[0].pos.x; int dir = 0, press = 0; if (frames_ < 20) n = up = 0; { static int set; if (!set) { set = 1; u64 hm = AT(AT(the_boss, 0, u64), 384, u64); if (hm) AT(hm, 404, int) = 95; } }      /* a life is near */
    if (!n) { dir = x > 98.6f ? -1 : x < 97.4f ? 1 : 0; if (!dir && !heroes[0].right) dir = 1; if (s_eq(whispy->anim_name, "DeathWait") || up) { up++; dir = 0; press = up < 12; if (up == 14) n = 1; } } else { n++; dir = n < 60 ? 0 : (n / 150) & 1 ? -1 : 1; }
    AT(st, 16, int) = dir * 32767; AT(st, 20, int) = 0; AT(st, 8, u64) = press ? 4 : 0; }
#endif
