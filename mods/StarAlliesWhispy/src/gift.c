/* Friend Hearts and the rain of food, in the game: X raises a heart, letting go throws it (AnimScriptThrowHelperBall); the scripts do the rest (heart.c). Only in story mode, as there.
   The two switches of this fight come from the starter: SA_STORY (his story fight instead of The Ultimate Choice's) and SA_FRIEND (player two is a Star Allies character) */
static int option(const char *n) { static u32 (*get)(const char *, char *, u32); if (!get) get = (u32 (*)(const char *, char *, u32))GetProcAddress(LoadLibraryA("kernel32.dll"), "GetEnvironmentVariableA"); char v[8]; v[0] = 0; return get && get(n, v, 8) > 0 && v[0] != '0'; }
static void options(void) { story_want = option("SA_STORY");
#ifdef STORY
    story_want = 1;
#endif
    if (option("SA_FRIEND")) friend_want = 1; }
static Pic gpic[60], hpic[4]; static Obj lifted[4]; static int hold_n[4];
static int may_take(int i) { u64 h = i < nhero ? player_(i) : 0; return h && !down[i].on && !fallen_(h) && heroes[i].hp > 0 && !heroes[i].captor; }
static void feed(int i, f32 part) { u64 h = player_(i); if (!h) return; if (own_(i)) { Obj *o = &heroes[i]; o->hp += (int)(part * o->hp_max + .5f); if (o->hp > o->hp_max) o->hp = o->hp_max; return; } int *hp = &AT(AT(h, 592, u64), 0, int), add = (int)(part * hp[1] + .5f); hp[0] = hp[0] + add > hp[1] ? hp[1] : hp[0] + add; api->log("star: %d player %d eats, health %d of %d\n", frames_, i + 1, hp[0], hp[1]); }
static void pose_item(Obj *o, V3 at, f32 turn, f32 sc) { f32 q = turn * .0174533f, s = m_sin(q), k = m_cos(q); m_set(o->mtx, 0, sizeof o->mtx); o->mtx[0][0] = k; o->mtx[0][2] = s; o->mtx[1][1] = 1; o->mtx[2][0] = -s; o->mtx[2][2] = k; o->mtx[0][3] = at.x; o->mtx[1][3] = at.y; o->mtx[2][3] = at.z; o->pos = at; o->inst = 1; o->mtx_age = o->age; o->mtx_sc = sc; }
static void gift_step(void) {
    static int was; items_step(feed, may_take); farewell_step(); if (W.mode_arena) return;
    for (int i = 0; i < 4; i++) { u64 h = i < nhero ? player_(i) : 0; int x = h && !own_(i) && may_take(i) && (AT(peek(h + 400), 268, u32) & 0x400) != 0, lying = 0; for (int k = 0; k < nhero; k++) lying |= down[k].on; if (lying) { hold_n[i] = 0; continue; }
        Obj *k = &heroes[i]; V3 mid = {k->pos.x, k->pos.y + .5f, 0}, hand = {mid.x, mid.y + .9f, 0};
        if (x) { if (!hold_n[i]) { api->log("star: %d player %d raises a heart\n", frames_, i + 1); ev(EV_SE, 0, 0x10003aa, 0, 0, hand, 1); } hold_n[i]++; }
        else if (hold_n[i] >= 1) { hold_n[i] = 0; int n = 0; for (int q = 0; q < 96; q++) n += pool_o[q].live && has(pool_o[q].type, "Kibidango"); if (n < 4) { Obj *o = heart_throw(i, mid, hand, k->right); if (o) api->log("star: %d player %d throws a heart, speed %d %d\n", frames_, i + 1, m_(o->vel.x), m_(o->vel.y)); } }
        Obj *g = &lifted[i]; if (hold_n[i]) { if (!g->live) { m_set(g, 0, sizeof *g); g->live = 1; g->id = 60000 + i; cp(g->type, "Scn.Step.Item.Held", 96); cp(g->model_path, "Heart", 96); g->visible = 1; g->scale = g->scale_base = g->scale_model = g->scale_state = 1; } g->age++; f32 s = hold_n[i] < 15 ? .2f + .8f * hold_n[i] / 15 : 1; pose_item(g, hand, 0, s * .85f); } else g->live = 0; }
    if (items_made != was) { if (!was || items_made == 50) api->log("star: %d things rained down: %d\n", frames_, items_made); was = items_made; }
}
static void gift_draw(Ctx *c) {
    for (int i = 0; i < 64; i++) { Pic *p = i < 60 ? &gpic[i] : &hpic[i - 60]; Obj *o = i < 60 ? &items[i].o : &lifted[i - 60]; if (p->id && (!o->live || p->id != o->id)) drop(p); if (!o->live) continue; if (!p->id) { p->id = o->id; p->bad = !make(c, p, o); } if (!p->bad) draw(c, p, o); } }
static void gift_reset(void) { items_reset(); m_set(lifted, 0, sizeof lifted); for (int i = 0; i < 4; i++) { hold_n[i] = 0; hpic[i].id = 0; hpic[i].model = hpic[i].loc = 0; hpic[i].bad = 0; } for (int i = 0; i < 60; i++) { gpic[i].id = 0; gpic[i].model = gpic[i].loc = 0; gpic[i].bad = 0; } }
#ifndef TEST_HEART
#define TEST_HEART 0
#endif
#ifdef PAD2      /* test only: once he lies there, player 1 walks to 98, raises a heart and throws it, then walks to and fro */
static void test_gift(u64 st, int id) { if (!TEST_HEART || id != 0 || !running || !whispy || whispy->hp > 0) return; static int n, up; f32 x = heroes[0].pos.x; int dir = 0, press = 0; if (frames_ < 20) n = up = 0;
    if (!n) { dir = x > 98.6f ? -1 : x < 97.4f ? 1 : 0; if (!dir && !heroes[0].right) dir = 1; if (s_eq(whispy->anim_name, "DeathWait") || up) { up++; dir = 0; press = up < 12; if (up == 14) n = 1; } } else { n++; dir = n < 60 ? 0 : (n / 150) & 1 ? -1 : 1; }
    AT(st, 16, int) = dir * 32767; AT(st, 20, int) = 0; AT(st, 8, u64) = press ? 4 : 0; }
#endif
