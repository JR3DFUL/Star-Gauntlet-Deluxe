/* player two as a Star Allies character (Parasol Waddle Dee). His own scripts run in hero_host.c; here he gets the second pad, takes the place of the game's
   second player (which goes with him unseen: camera, name, health bar), is drawn, hits and is hit */
#define FRIEND 1
#ifdef FRIEND_ON
int friend_want = 1;
#else
int friend_want;
#endif
static struct { u64 b; int x, y, seen; } pads[8]; static ImportFn orig_pads;
static void pad_seen(u64 st, int id) { if (id < 0 || id > 7) return; pads[id].b = AT(st, 8, u64); pads[id].x = AT(st, 16, int); pads[id].y = AT(st, 20, int); pads[id].seen = 1; }
#ifndef PAD2
static void pads_(Ctx *c, void *u) { (void)u; u64 st = c->x[0]; int id = AT(c->x[1], 0, int); orig_pads(c); pad_seen(st, id); }
#endif
/* HIDConvDataInit, the usual layout: A jump, B attack, X help, Y put away, L R ZL ZR guard; the stick by its angle (60, 35 and 45 degrees to each side) */
static u64 friend_buttons(int id) {
    u64 b = pads[id].b, m = 0; f32 x = pads[id].x / 32767.f, y = pads[id].y / 32767.f, l = x * x + y * y; if (b & 1) m |= 1 << 4; if (b & 2) m |= 1 << 5; if (b & 4) m |= 1 << 11; if (b & 8) m |= 1 << 7 | 1 << 12 | 1 << 14 | 1 << 9; if (b & 0x3c0) m |= 1 << 6;
    if (b & 0x1000) m |= 1 | 1 << 16 | 1 << 20; if (b & 0x4000) m |= 2 | 1 << 17 | 1 << 21; if (b & 0x8000) m |= 4 | 1 << 18 | 1 << 22; if (b & 0x2000) m |= 8 | 1 << 19 | 1 << 23;
    if (l > .04f) { f32 k = 1 / sq(l); x *= k; y *= k; l = 1 / k; f32 v[4] = {-x, x, -y, y}; for (int i = 0; i < 4; i++) { if (v[i] >= .5f) m |= 1ull << i; if (l > .6f && v[i] >= .7071f) m |= 1ull << (20 + i); if (l > .95f && v[i] >= .8192f) m |= 1ull << (16 + i); } }
    return m; }
static Pic fpic[2]; static int friend_hp; static f32 friend_part;
static void friend_struck(int w, Obj *t, int power, int elem, V3 at) {
    if (t != whispy) { sa_damage(t, power, at); static int n; if (n++ < 60) api->log("star: %d the friend hits %s for %d\n", frames_, t->type + 27, power); return; }
    if (whispy->hp <= 0 || whispy->invincible > 0) return; u32 *h = AT(the_boss, 1032, u32 *); friend_part += power / unit; int d = (int)friend_part; friend_part -= d; int now = (int)h[0] - d; h[0] = now < 1 ? 1 : now; last_hp = (int)h[0];
    sa_hitter = w; sa_element = elem & 4 ? 4 : 1; sa_pause = 8; api->log("star: %d the friend (%s) hits him for %d, %d left\n", frames_, heroes[w].anim_name, power, whispy->hp - power); sa_damage(whispy, power, (V3){heroes[w].pos.x, heroes[w].pos.y + .5f, 0}); }
static int own_(int i) { return hxs[i].on; }
/* before the scripts of this frame run */
static void friend_in(Ctx *c) {
    u64 h = player_(1); if (!friend_want || nhero < 2 || !h) { hxs[1].on = 0; return; }
    if (!hxs[1].on) { if (frames_ < 3) return; V3 p = heroes[1].pos; int r = heroes[1].right; hero_on(1, "Scn.Step.Hero.ParasolWaddledee", 0); heroes[1].pos = p; heroes[1].right = r; heroes[1].vel = (V3){0, 0, 0}; heroes[1].center = (V3){0, .5f, 0}; heroes[1].hp = heroes[1].hp_max = 45; heroes[1].live = 1; heroes[1].id = 2; hx_struck = friend_struck; hxs[1].gear[1].id = 1002; heroes[1].sub_slots = 1; friend_part = 0; safe_(c, h, 1); api->log("star: %d player 2 is Star Allies' Parasol Waddle Dee, at %d %d\n", frames_, m_(p.x), m_(p.y)); }
    controls(h, 0); u64 b = friend_buttons(1); buttons(&hxs[1], down[1].on || heroes[1].hp <= 0 ? 0 : b); static u64 last; if (b != last) { static int n; if (n++ < 60) api->log("star: %d his buttons %llx (pad %llx %d %d)\n", frames_, b, pads[1].b, pads[1].x, pads[1].y); last = b; } }
/* and after: the game's player goes along */
static void friend_out(Ctx *c) {
    u64 h = player_(1); Obj *o = &heroes[1]; if (!hxs[1].on || !h) return; f32 *l = &AT(AT(h, 264, u64), 32, f32); l[0] = o->pos.x - OX; l[1] = o->pos.y - OY; l[2] = 0; u64 v = peek(h + 280); if (v) { AT(v, 8, u64) = 0; AT(v, 16, f32) = 0; }
    int *hp = &AT(AT(h, 592, u64), 0, int), max = hp[1], want = o->hp <= 0 ? 0 : (o->hp * max + o->hp_max - 1) / o->hp_max; if (*hp != want && !fallen_(h)) *hp = want; call(c, F_KSHOW, 2, (u64[]){h, 0});
    static char was[128]; if (!s_eq(was, o->state)) { cp(was, o->state, 128); static int n; if (n++ < 300) api->log("star: %d friend: %s, %s, at %d %d, health %d\n", frames_, o->state + 14, o->anim_name, m_(o->pos.x), m_(o->pos.y), o->hp); } }
/* what reaches him: every box of theirs against his body */
static void friend_strikes(void) {
    Obj *k = &heroes[1]; if (!hxs[1].on || k->hp <= 0 || k->captor || down[1].on || (whispy && whispy->hp <= 0)) return; if (W.stop > 0 || (k->has_next && has(k->next, "Damage."))) return;      /* everything stands still for a few frames after a hit, and one hit counts once */
    f32 x = k->pos.x, y = k->pos.y + .5f;
    for (int i = 0; i < 96; i++) { Obj *o = &pool_o[i]; if (!o->live || o->dying || car[i].pull || has(o->type, "Kibidango")) continue; for (int b = 0; b < 9; b++) { Branch *t = b < 8 ? &o->atk[b] : &o->root; if (t->is_hit || !t->active || t->power <= 0 || t->power >= 999 || (b == 8 && !o->body_attacks)) continue;
        int round = b == 8 && !t->n && o->radius > 0; if (round) { f32 dx = o->pos.x + o->center.x - x, dy = o->pos.y + o->center.y - y, d = o->radius + .4f; if (dx * dx + dy * dy < d * d && hx_hurt(1, o, t, (V3){o->pos.x, o->pos.y + .5f, 0})) { api->log("star: %d the friend runs into %s, strength %d, %d left\n", frames_, o->type + 27, t->power, k->hp); return; } }
        for (int q = 0; q < t->n && q < 8; q++) { f32 cx = o->pos.x + o->center.x, cy = o->pos.y + o->center.y, dx = x < cx + t->box[q].lo.x ? cx + t->box[q].lo.x - x : x > cx + t->box[q].hi.x ? x - cx - t->box[q].hi.x : 0, dy = y < cy + t->box[q].lo.y ? cy + t->box[q].lo.y - y : y > cy + t->box[q].hi.y ? y - cy - t->box[q].hi.y : 0; if (dx * dx + dy * dy >= .16f) continue;
            if (hx_hurt(1, o, t, (V3){cx, cy, 0})) { api->log("star: %d the friend is hit by %s, strength %d, %d left\n", frames_, o->type + 27, t->power, k->hp); sa_attacked(o); } else { static int n; if (n++ < 40) api->log("star: %d the friend shrugs off %s, strength %d (%s, unhurtable %d)\n", frames_, o->type + 27, t->power, k->state + 14, k->invincible); } return; } } } }
/* in his mouth and out again: his own state for it (StateReleasedWhispywoods), AttackPower.Vomit */
static void friend_mouth(void) { static int in; Obj *o = &heroes[1]; if (!hxs[1].on) { in = 0; return; } if (o->captor) { if (!in) api->log("star: %d the friend is in his mouth\n", frames_); in = 1; } else if (in) { in = 0; o->visible = 1; o->hp -= 3; if (o->hp < 0) o->hp = 0; if (whispy) o->right = !whispy->right; hx_run(1, "Scn.Step.Hero.Damage.StateReleasedWhispywoods", "ChangeState(Scn.Step.Hero.Obj)"); api->log("star: %d the friend is spat out, %d left\n", frames_, o->hp); } }
/* ---- his picture: the body, and the parasol in his hand */
static const char *const dee_bone[] = {"TopL", "BodyM", "FaceM", "ScaleL", "ControlL", "Rot1L", "C_HipJ", "C_BodyJ", "C_FaceJ", "HatRootL", "HatL", "FloaterL", "L_ShoulderJ", "L_ArmJ", "L_HandJ", "LHaveL", "PiggybackL", "R_ShoulderJ", "R_ArmJ", "R_HandJ", "RHaveL", "L_FootJ", "L_ToeJ", "R_FootJ", "R_ToeJ", 0};
static const char *const parasol_bone[] = {"TopL", "ControlL", "HandControl_P", "AllL", "AllJ", "StickJ", "CotrolL_P", "Parasol1J", "Parasol2J", "group1", "ThrowL", "MeshG", "ParasolM", "ParasolSpM", "StickM", 0};
static int bone_no(const char *const *l, const char *n) { for (int i = 0; n && l[i]; i++) if (s_eq(l[i], n)) return i; return -1; }
static int bone_at(Pic *p, int b, f32 *m) { u64 mt = p->id && p->model && !p->bad ? peek(peek(p->model + 48 + 248) + 32) : 0, got = 0; return b >= 0 && mt && ReadProcessMemory((void *)-1, (void *)(mt + 64 * (u64)b), m, 64, &got) && got == 64; }
static int friend_node(Obj *o, const char *name, V3 *out) { if (!hxs[1].on) return 0; int g = o == &hxs[1].gear[1]; if (!g && o != &heroes[1]) return 0; f32 m[16]; int b = bone_no(g ? parasol_bone : dee_bone, name); if (b < 0 || !bone_at(&fpic[g], b, m)) { *out = (V3){heroes[1].pos.x, heroes[1].pos.y + .5f, 0}; return 1; } *out = (V3){m[12] + OX, m[13] + OY, m[14]}; return 1; }
static void friend_draw(Ctx *c) {
    HX *h = &hxs[1]; Obj *o[2] = {&heroes[1], &h->gear[1]}; for (int i = 0; i < 2; i++) { Pic *p = &fpic[i]; if (p->id && (!h->on || p->id != o[i]->id)) drop(p); if (!h->on) continue; if (!p->id) { p->id = o[i]->id; p->bad = !make(c, p, o[i]); if (p->bad) api->log("star: the friend has no picture %d\n", i); } if (p->bad) continue;
        if (!i) { int on = h->sub[2] == 5 ? 1 + (o[0]->right != 0) : 0; static int was; if (on != p->eye || was != p->id) { was = p->id; p->eye = on; if (!on) call(c, F_SUBCLEAR, 2, (u64[]){p->anim, 0}); else { static u64 ref; ref = p->motion; call(c, F_SUB, 5, (u64[]){p->anim, 1, P(&ref), P("SA_HaveWait"), P(on == 2 ? "R_ShoulderJ" : "L_ShoulderJ")}); } } if (on) call(c, F_SUBFRAME, 3, (u64[]){p->anim, 0, fl((f32)(h->life % 60))}); }
        else { f32 m[16]; const char *n = h->node[h->gear[1].sub[0] < 20 ? h->gear[1].sub[0] : 0]; int b = bone_no(dee_bone, n); Obj *g = o[1]; if (bone_at(&fpic[0], b, m)) { g->inst = 1; g->mtx_age = g->age; g->mtx_sc = 1; for (int q = 0; q < 3; q++) { f32 k = 0; for (int r = 0; r < 3; r++) k += m[4 * q + r] * m[4 * q + r]; k = k > 1e-8f ? 1 / sq(k) : 0; for (int r = 0; r < 3; r++) g->mtx[r][q] = m[4 * q + r] * k; } g->mtx[0][3] = m[12] + OX; g->mtx[1][3] = m[13] + OY; g->mtx[2][3] = m[14]; } }
        draw(c, p, o[i]); } }
static int friend_shown(int i) { return hxs[1].on && fpic[i].id && fpic[i].model && !fpic[i].bad && heroes[1].visible && (!i || (hxs[1].gear[1].live && hxs[1].gear[1].visible)); }
static void friend_reset(void) { hxs[1].on = 0; for (int i = 0; i < 2; i++) { fpic[i].id = 0; fpic[i].model = fpic[i].loc = 0; fpic[i].bad = 0; } for (int i = 0; i < 4; i++) hx_down[i] = hx_up[i] = 0; }
#ifndef TEST_FALL
#define TEST_FALL 0
#endif
#ifdef PAD2      /* test only: the friend falls at frame 1200, player 1 goes to him and holds X */
static void test_p1(u64 st, int id) { if (id != 0 || !running || !hxs[1].on) return; static int done; if (TEST_FALL && frames_ == 1200 && !done) { done = 1; heroes[1].hp = 0; api->log("star: %d test: the friend has no health\n", frames_); }
    if (frames_ < 1230 || !hx_down[1]) return; f32 d = heroes[1].pos.x - heroes[0].pos.x; AT(st, 16, int) = d > 1 ? 32767 : d < -1 ? -32767 : 0; AT(st, 20, int) = 0; AT(st, 8, u64) = d > -1.2f && d < 1.2f ? 4 : 0; }
#endif
