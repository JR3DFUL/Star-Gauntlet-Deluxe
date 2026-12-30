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
static void pads_(Ctx *c, void *u) { (void)u; u64 st = c->x[0]; int id = AT(c->x[1], 0, int); orig_pads(c); pad_seen(st, id); run_pad(st, id); }
#endif
/* HIDConvDataInit, the usual layout: A jump, B attack, X help, Y put away, L R ZL ZR guard; the stick by its angle (60, 35 and 45 degrees to each side) */
/* only for test runs (-DTEST_GRAB=1): he goes to the nearest thing he can grab, grabs it, throws it at the boss, walks into the vacuum, and helps player 1 up. Buttons only; the rest is his own scripts */
#ifndef TEST_GRAB
#define TEST_GRAB 0
#endif
static u64 test_grab(void) {
    enum { LEFT = 1 | 1 << 16 | 1 << 20, RIGHT = 2 | 1 << 17 | 1 << 21, HIT = 1 << 5 }; Obj *o = &heroes[1], *e = 0; f32 best = 99; int press = frames_ % 24 < 4;
    if (!whispy) return 0; if (has(whispy->state, "StateVacuum")) return RIGHT;
    if (down[0].on) { f32 d = heroes[0].pos.x - o->pos.x, far = has(o->state, "StateCureHelper") ? 2.5f : .6f; return d > far ? RIGHT : d < -far ? LEFT : 1 << 11; }      /* player 1 lies there: over to them, and hold the help button */
    if (gr_held(1)) return press ? RIGHT | HIT : 0;
    for (int i = 1; i < 96; i++) { Obj *t = &pool_o[i]; f32 d = t->pos.x - o->pos.x, h = t->pos.y - o->pos.y; if (!t->live || t->dying || t->owner || !t->can_capture || t->team == 8 || h > 1 || h < -1) continue; if (d < 0) d = -d; if (d < best) best = d, e = t; }
    if (!e) return 0; u64 way = e->pos.x < o->pos.x ? LEFT : RIGHT; return best > 1.1f ? way : press ? way | HIT : 0; }
static u64 friend_buttons(int id) {
    u64 b = pads[id].b, m = 0; f32 x = pads[id].x / 32767.f, y = pads[id].y / 32767.f, l = x * x + y * y; if (b & 1) m |= 1 << 4; if (b & 2) m |= 1 << 5; if (b & 4) m |= 1 << 11; if (b & 8) m |= 1 << 7 | 1 << 12 | 1 << 14 | 1 << 9; if (b & 0x3c0) m |= 1 << 6;
    if (b & 0x1000) m |= 1 | 1 << 16 | 1 << 20; if (b & 0x4000) m |= 2 | 1 << 17 | 1 << 21; if (b & 0x8000) m |= 4 | 1 << 18 | 1 << 22; if (b & 0x2000) m |= 8 | 1 << 19 | 1 << 23;
    if (l > .04f) { f32 k = 1 / sq(l); x *= k; y *= k; l = 1 / k; f32 v[4] = {-x, x, -y, y}; for (int i = 0; i < 4; i++) { if (v[i] >= .5f) m |= 1ull << i; if (l > .6f && v[i] >= .7071f) m |= 1ull << (20 + i); if (l > .95f && v[i] >= .8192f) m |= 1ull << (16 + i); } }
    return m; }
static Pic fpic[2]; static int friend_hp; static f32 friend_part;
static void friend_struck(int w, Obj *t, int power, int elem, V3 at, const Branch *q) {
    if (t != whispy) { sa_element = elem ? elem : 1; sa_hit(t, power, at, mid(&heroes[w]) /* CenterSpot: the thrower's, also for what is thrown (setIsIgnoringRoot is for the fruit's last fire) */, q, w); static int n; if (n++ < 60) api->log("star: %d the friend hits %s for %d\n", frames_, t->type + 27, power); return; }
    if (whispy->hp <= 0 || whispy->invincible > sa_break) return; 
    sa_hitter = w; sa_element = elem & 4 ? 4 : 1; sa_pause = 8; api->log("star: %d the friend (%s) hits him for %d, %d left\n", frames_, heroes[w].anim_name, power, whispy->hp - power); sa_damage(whispy, power, (V3){heroes[w].pos.x, heroes[w].pos.y + .5f, 0}); }
static int own_(int i) { return hxs[i].on; }
/* before the scripts of this frame run */
static void friend_in(Ctx *c) {
    u64 h = player_(1); if (!friend_want || nhero < 2 || !h) { hxs[1].on = 0; return; }
    if (!hxs[1].on) { if (frames_ < 3) return; V3 p = heroes[1].pos; int r = heroes[1].right; heroes[1].hp_max = 0; hero_on(1, cast[friend_cast].type, 0); heroes[1].pos = p; heroes[1].right = r; heroes[1].vel = (V3){0, 0, 0}; heroes[1].center = (V3){0, .5f, 0}; if (heroes[1].hp_max <= 0) heroes[1].hp = heroes[1].hp_max = 45; /* else what his own setting says: Hero.SettingUtil.SetMaxHP */ heroes[1].live = 1; heroes[1].id = 2; hx_struck = friend_struck; hxs[1].gear[1].id = 1002; heroes[1].sub_slots = cast[friend_cast].sub_slots; friend_part = 0; safe_(c, h, 1);
        api->log("star: %d player 2 is Star Allies' %s, at %d %d, health %d\n", frames_, cast[friend_cast].title, m_(p.x), m_(p.y), heroes[1].hp_max); }
#ifdef TEST_HIGH      /* test: dropped from high up, to see him go down head first (Common.StatePlancha) */
    if (frames_ == 400) heroes[1].pos.y += TEST_HIGH, heroes[1].air = 1;
#endif
    controls(h, 0); u64 b = friend_buttons(1); if (TEST_GRAB && running && frames_ >= TEST_GRAB) b = test_grab();      /* from that frame on */
   
#ifdef TEST_PINCH      /* test: he stands still but for a few steps, with little health, then with less, then with all of it; later player 1 is nearly out of it */
    { int at = frames_ - TEST_PINCH, m = heroes[1].hp_max; if (at >= 0 && at < 500) b = at % 200 >= 20 && at % 200 < 40 ? 2 | 1 << 17 | 1 << 21 : 0; if (at == 0) heroes[1].hp = m * 3 / 10; if (at == 200) heroes[1].hp = m / 10; if (at == 400) heroes[1].hp = m; u64 k = player_(0); if (at == 520 && k) AT(AT(k, 592, u64), 0, int) = 1; }
#endif
    buttons(&hxs[1], staged || down[1].on || heroes[1].hp <= 0 ? 0 : b); static u64 last; if (b != last) { static int n; if (n++ < 60) api->log("star: %d his buttons %llx (pad %llx %d %d)\n", frames_, b, pads[1].b, pads[1].x, pads[1].y); last = b; } }
/* and after: the game's player goes along */
static void friend_out(Ctx *c) {
    u64 h = player_(1); Obj *o = &heroes[1]; if (!hxs[1].on || !h) return; f32 *l = &AT(AT(h, 264, u64), 32, f32); l[0] = o->pos.x - OX; l[1] = o->pos.y - OY; l[2] = 0; u64 v = peek(h + 280); if (v) { AT(v, 8, u64) = 0; AT(v, 16, f32) = 0; }
#ifdef TEST_FRAIL      /* test only: from this frame on the next hit takes everything */
    if (frames_ >= TEST_FRAIL && o->hp > 4 && !down[1].on) o->hp = 4;
#endif
    int *hp = &AT(AT(h, 592, u64), 0, int), max = hp[1], want = o->hp <= 0 ? 0 : (o->hp * max + o->hp_max - 1) / o->hp_max; if (*hp != want && !fallen_(h)) { int up = want > *hp; *hp = want; bar_(c, h, up); } call(c, F_KSHOW, 2, (u64[]){h, 0});
    static char was[128]; if (!s_eq(was, o->state)) { cp(was, o->state, 128); static int n; if (n++ < 300) api->log("star: %d friend: %s, %s, at %d %d, health %d\n", frames_, o->state + 14, o->anim_name, m_(o->pos.x), m_(o->pos.y), o->hp); } }
/* what reaches him: every box of theirs against his body */
static void friend_strikes(void) {
    Obj *k = &heroes[1]; if (!hxs[1].on || k->hp <= 0 || k->captor || down[1].on || (whispy && boss_hp(whispy) <= 0)) return; if (W.stop > 0 || (k->has_next && has(k->next, "Damage."))) return;      /* everything stands still for a few frames after a hit, and one hit counts once */
    f32 x = k->pos.x, y = k->pos.y + .5f;
    for (int i = 0; i < 96; i++) { Obj *o = &pool_o[i]; if (!o->live || o->dying || o->owner || car[i].pull || has(o->type, "Kibidango")) continue; for (int b = 0; b < 9; b++) { Branch *t = b < 8 ? &o->atk[b] : &o->root; if (t->is_hit || !t->active || t->power <= 0 || t->power >= 999 || (b == 8 && !o->body_attacks)) continue;
        int round = b == 8 && !t->n && o->radius > 0; if (round) { f32 dx = o->pos.x + o->center.x - x, dy = o->pos.y + o->center.y - y, d = o->radius + .4f; if (dx * dx + dy * dy < d * d && hx_hurt(1, o, t, (V3){o->pos.x, o->pos.y + .5f, 0})) { api->log("star: %d the friend runs into %s, strength %d, %d left\n", frames_, o->type + 27, t->power, k->hp); return; } }
        for (int q = 0; q < t->n && q < 8; q++) { f32 cx = o->pos.x + o->center.x, cy = o->pos.y + o->center.y, dx = x < cx + t->box[q].lo.x ? cx + t->box[q].lo.x - x : x > cx + t->box[q].hi.x ? x - cx - t->box[q].hi.x : 0, dy = y < cy + t->box[q].lo.y ? cy + t->box[q].lo.y - y : y > cy + t->box[q].hi.y ? y - cy - t->box[q].hi.y : 0; if (dx * dx + dy * dy >= .16f) continue;
            if (hx_hurt(1, o, t, (V3){cx, cy, 0})) { api->log("star: %d the friend is hit by %s, strength %d, %d left\n", frames_, o->type + 27, t->power, k->hp); sa_attacked(o); } else { static int n; if (n++ < 40) api->log("star: %d the friend shrugs off %s, strength %d (%s, unhurtable %d)\n", frames_, o->type + 27, t->power, k->state + 14, k->invincible); } return; } } } }
/* in his mouth and out again: his own states do it (StateWhispywoodsVacuum, StateReleasedWhispywoods, ...Bound, StateFaint) */
static void friend_mouth(void) { static char was[128]; if (!hxs[1].on) return; Obj *o = &heroes[1]; if (!s_eq(was, o->state) && (has(o->state, "Whispywoods") || has(was, "Whispywoods"))) api->log("star: %d the friend: %s, %d left\n", frames_, o->state + 14, o->hp); cp(was, o->state, 128); }
/* ---- his picture: the body, and the parasol in his hand */
static int bone_no(const char *const *l, const char *n) { for (int i = 0; n && l && l[i]; i++) if (s_eq(l[i], n)) return i; return -1; }
static int bone_at(Pic *p, int b, f32 *m) { u64 mt = p->id && p->model && !p->bad ? peek(peek(p->model + 48 + 248) + 32) : 0, got = 0; return b >= 0 && mt && ReadProcessMemory((void *)-1, (void *)(mt + 64 * (u64)b), m, 64, &got) && got == 64; }
static int friend_node(Obj *o, const char *name, V3 *out) { if (!hxs[1].on) return 0; int g = o == &hxs[1].gear[1]; if (!g && o != &heroes[1]) return 0; f32 m[16]; int b = bone_no(g ? cast[friend_cast].gear_bone : cast[friend_cast].bone, name); if (b < 0 || !bone_at(&fpic[g], b, m)) { *out = (V3){heroes[1].pos.x, heroes[1].pos.y + .5f, 0}; return 1; } *out = (V3){m[12] + OX, m[13] + OY, m[14]}; return 1; }
/* the same as a matrix in the fight's own places; the bone before a bone */
static M34 bone_m34(const f32 *m) { M34 r; for (int q = 0; q < 3; q++) for (int k = 0; k < 3; k++) r.m[k][q] = m[4 * q + k]; r.m[0][3] = m[12] + OX; r.m[1][3] = m[13] + OY; r.m[2][3] = m[14]; return r; }
static int friend_bone(Obj *o, const char *name, int *g) { if (!hxs[1].on) return -1; *g = o == &hxs[1].gear[1]; if (!*g && o != &heroes[1]) return -1; return bone_no(*g ? cast[friend_cast].gear_bone : cast[friend_cast].bone, name); }
static int friend_world(Obj *o, const char *name, M34 *out) { int g = 0, b = friend_bone(o, name, &g); f32 m[16]; if (b < 0 || !bone_at(&fpic[g], b, m)) return 0; *out = bone_m34(m); return 1; }
static const char *friend_before(Obj *o, const char *name) { int g = 0, b = friend_bone(o, name, &g); const signed char *up = g ? cast[friend_cast].gear_up : cast[friend_cast].up; return b < 0 || !up || up[b] < 0 ? 0 : (g ? cast[friend_cast].gear_bone : cast[friend_cast].bone)[(int)up[b]]; }
/* a bone and everything behind it, moved by d */
static void bones_move(Pic *p, const char *const *l, const signed char *up, int b, M34 d) { u64 mt = peek(peek(p->model + 48 + 248) + 32); f32 m[16]; if (!mt) return; u64 in = 1ull << b; for (int i = b; l[i] && i < 64; i++) { if (i > b && !(in >> up[i] & 1)) continue; in |= 1ull << i; if (!bone_at(p, i, m)) return;
        M34 q = m34_mul(d, bone_m34(m)); for (int c = 0; c < 3; c++) for (int k = 0; k < 3; k++) m[4 * c + k] = q.m[k][c]; m[12] = q.m[0][3] - OX; m[13] = q.m[1][3] - OY; m[14] = q.m[2][3]; m_cpy((void *)(mt + 64 * (u64)i), m, 64); } }
/* his upper body looks at the place of a scene (Hero.ModelUpperBodyRotCtrl, sa 21b69c, once a frame after the animation): the way from the bone to the place, flatter (y by 0.3) and more to the front (z 0.4 more), at most 60
   degrees away from where the bone before it faces; the bone takes that direction instead of its animation's. When it is over it goes back in 20 frames */
static f32 ang(V3 p, V3 q) { f32 d = p.x * q.x + p.y * q.y + p.z * q.z; return (PI / 2 - m_asin(d)) * 57.29578f; }
static V3 v_unit(V3 v) { f32 l = sq(v.x * v.x + v.y * v.y + v.z * v.z); return l > 0 ? (V3){v.x / l, v.y / l, v.z / l} : v; }
static V3 slerp(V3 p, V3 q, f32 t) { f32 d = p.x * q.x + p.y * q.y + p.z * q.z, u = 1 - t, v = t; if (1 + d <= 1e-4f) { V3 r = {-p.y, p.x, 0}; if (t < .5f) q = r, v = 2 * t; else p = r, v = 2 * t - 1; u = m_sin((1 - v) * PI / 2); v = m_sin(v * PI / 2); }      /* 76b84; opposite: by way of one across */
    else if (1 - d > 1e-4f) { f32 w = PI / 2 - m_asin(d), s = m_sin(w); u = m_sin(u * w) / s; v = m_sin(v * w) / s; } return v_unit((V3){p.x * u + q.x * v, p.y * u + q.y * v, p.z * u + q.z * v}); }
static void body_look(Pic *p, HX *h) {
    const char *const *l = cast[friend_cast].bone; const signed char *up = cast[friend_cast].up; if (!h->look || !h->look_up || !up) return; int b = bone_no(l, h->node[1]), step = h->look_life != h->life; f32 m[16]; if (b < 1 || !bone_at(p, up[b], m)) return; h->look_life = h->life;
    V3 front = v_unit((V3){m[8], m[9], m[10]}), d; if (!bone_at(p, b, m)) return; M34 was = bone_m34(m), now = was;
    if (h->look == 1) { V3 at = DM.p[1].at; d = (V3){at.x - was.m[0][3], at.y - was.m[1][3], at.z - was.m[2][3]}; if (ab(d.x) < 1e-4f && ab(d.y) < 1e-4f && ab(d.z) < 1e-4f) return; d = v_unit(d); d.y *= .3f; d.z += .4f; d = v_unit(d); }
    else { if (step) h->look_n++; if (h->look_n >= 20) { h->look = 0; h->look_d = (V3){0, 0, 0}; api->log("star: %d the friend's upper body is back\n", frames_); return; } if (h->look_d.x == 0 && h->look_d.y == 0 && h->look_d.z == 0) return; d = slerp(h->look_d, front, h->look_n / 20.f); }
    f32 k = ang(d, front); if (k > 60) d = slerp(front, d, 60 / k); if (h->look == 1) h->look_d = d;
    V3 left = cross1((V3){0, 1, 0}, d), top = cross1(d, left); const V3 ax[3] = {left, top, d}; for (int q = 0; q < 3; q++) { f32 s = sq(was.m[0][q] * was.m[0][q] + was.m[1][q] * was.m[1][q] + was.m[2][q] * was.m[2][q]); now.m[0][q] = ax[q].x * s; now.m[1][q] = ax[q].y * s; now.m[2][q] = ax[q].z * s; }
    static int told; if (step && !(told++ % 30) && told < 900) api->log("star: %d the friend's upper body: %s, %d degrees from the front, direction %d %d %d of 100\n", frames_, h->look == 1 ? "looks" : "goes back", (int)ang(d, front), (int)(d.x * 100), (int)(d.y * 100), (int)(d.z * 100));
    bones_move(p, l, up, b, m34_mul(now, m34_inv(was))); }
/* a point with a script's own matrix instead of its animation's (editorSetRTMtx with "replace"): it and everything behind it moves */
static void point_own(Pic *p, HX *h) {
    const char *const *l = cast[friend_cast].gear_bone; const signed char *up = cast[friend_cast].gear_up; if (!h->nrt_on || !l || !up) return; int b = bone_no(l, h->nrt_at); u64 mt = peek(peek(p->model + 48 + 248) + 32); f32 m[16]; if (b < 1 || !mt || !bone_at(p, up[b], m)) return;
    M34 own; m_cpy(&own, h->nrt, 48); M34 w = m34_mul(bone_m34(m), own); if (!bone_at(p, b, m)) return; bones_move(p, l, up, b, m34_mul(w, m34_inv(bone_m34(m)))); }
/* the blink on top of his other animations; it moves no bone, only the picture of his face (SA_FaceSubWink_tp) */
static void blink(Ctx *c, Pic *p, HX *h) { static int seen, up, id; int w = hx_no(h), k = cast[friend_cast].sub_slots; if (id != p->id) { id = p->id; up = 0; seen = wink[w].starts; }
    if (wink[w].playing && seen != wink[w].starts) { seen = wink[w].starts; up = 1; static u64 ref; static char nn[96]; ref = p->motion; cat(nn, "SA_", entry_(h, wink[w].kind), 96); const char *b = h->node[wink[w].node < 20 ? wink[w].node : 0]; call(c, F_SUB, 5, (u64[]){p->anim, (u64)k, P(&ref), P(nn), P(b && b[0] ? b : "TopL")}); }
    if (up && !wink[w].playing) { up = 0; call(c, F_SUBCLEAR, 2, (u64[]){p->anim, (u64)(k - 1)}); }
    if (up) call(c, F_SUBFRAME, 3, (u64[]){p->anim, (u64)(k - 1), fl((f32)wink[w].age)}); }
#ifdef BONE_LOG      /* test only: his bones as the picture has them: how many moved since the frame before, and a few places relative to TopL */
/* which parts of an animation the game has bound: body +264, bones shown +496, material +688 (picture +16) and +1272 */
static void face_log(void) { u64 in = fpic[0].anim ? AT(fpic[0].anim, 0, u64) : 0, l = in ? AT(in, 2120, u64) : 0; static u32 was = ~0u; static int told; if (!l) return; u32 now = 0; for (int s = 0; s <= cast[friend_cast].sub_slots && s < AT(l, 104, int); s++) { u64 q = AT(l, 112 + 8 * s, u64); if (!q) continue; u64 f = AT(q, 688, u64); now |= (u32)((AT(q, 264, u64) != 0) | (f && AT(f, 16, u64) ? 2 : 0) | (f && AT(f, 296, u64) ? 4 : 0)) << (4 * s); }
    if (now != was && told++ < 200) { was = now; api->log("face: %d %s parts %x, blinks %d playing %d\n", frames_, heroes[1].anim_name, now, wink[1].starts, wink[1].playing); } }
static void bone_log(void) {
    face_log();
    static f32 was[64][16]; static char an[64]; static int n, still; if (!hxs[1].on || !fpic[0].id || fpic[0].bad) return; Obj *o = &heroes[1]; f32 m[16], top[16]; int moved = 0, all = 0; if (!bone_at(&fpic[0], 0, top)) return;
    for (int i = 0; cast[friend_cast].bone[i] && i < 64; i++) { if (!bone_at(&fpic[0], i, m)) continue; all++; f32 d = 0; for (int k = 0; k < 15; k++) { f32 v = m[k] - (k >= 12 ? top[k] : 0), e = v - was[i][k]; d += e < 0 ? -e : e; was[i][k] = v; } if (d > .0005f) moved++; }
    if (!s_eq(an, o->anim_name)) { if (n++ < 400) api->log("bones: %d now %s length %d loop %d\n", frames_, o->anim_name, m_(o->anim_len), o->anim_loop); cp(an, o->anim_name, 64); }
    int r = bone_no(cast[friend_cast].bone, "R_HandJ"), l = bone_no(cast[friend_cast].bone, "L_HandJ"); if (n < 400) api->log("bones: %d %s frame %d state %s: %d of %d moved, right hand %d %d, left hand %d %d\n", frames_, o->anim_name, m_(o->frame), o->state + 14, moved, all, r < 0 ? 0 : m_(was[r][12]), r < 0 ? 0 : m_(was[r][13]), l < 0 ? 0 : m_(was[l][12]), l < 0 ? 0 : m_(was[l][13])); }
#else
static void bone_log(void) {}
#endif
#ifdef DEE_DUMP      /* test only: every bone of him and of what he carries, each frame, for comparing with the original's curves */
__declspec(dllimport) int WriteFile(void *, const void *, u32, u32 *, void *);
static void dee_dump(void) { static void *f; HX *h = &hxs[1]; if (!h->on || !fpic[0].id || fpic[0].bad) return; if (!f) f = CreateFileA("C:\\Games\\StarAllies\\dev\\out\\dee.bin", 0x40000000u, 0, 0, 2, 0, 0); static struct { char name[32], gname[32], state[64]; f32 fr, gfr, blend, gblend, rate, grate; int at, nplay, gnplay, script, sub, right, scr_gear, node, loop, gloop, len, glen; f32 rot, x, y, sc; u32 vis; int stop; f32 m[52][16], g[16][16]; } r;
    m_set(&r, 0, sizeof r); Obj *o = &heroes[1], *g = &h->gear[1]; cp(r.name, o->anim_name, 32); cp(r.gname, g->anim_name, 32); cp(r.state, o->state, 64); r.fr = o->frame; r.gfr = g->frame; r.blend = o->blend; r.gblend = g->blend; r.rate = o->rate; r.grate = g->rate; r.at = frames_; r.nplay = o->nplay; r.gnplay = g->nplay; r.script = o->script; r.sub = h->sub[2]; r.right = o->right; r.node = g->sub[0]; r.loop = o->anim_loop; r.gloop = g->anim_loop; r.len = (int)o->anim_len; r.glen = (int)g->anim_len; r.rot = o->rh.cur; r.x = o->pos.x; r.y = o->pos.y; r.sc = o->scale; r.stop = o->hitstop;
    for (int i = 0; i < 52 && cast[friend_cast].bone[i]; i++) bone_at(&fpic[0], i, r.m[i]); if (cast[friend_cast].gear && fpic[1].id && !fpic[1].bad) { for (int i = 0; i < 16; i++) bone_at(&fpic[1], i, r.g[i]); u64 bits = AT(fpic[1].model + 48, 200, u64); if (bits) r.vis = AT(bits, 0, u32); } u32 w; WriteFile(f, &r, sizeof r, &w, 0); }
#endif
static void friend_draw(Ctx *c) {
    sa_world = friend_world; sa_before = friend_before;
    HX *h = &hxs[1]; Obj *o[2] = {&heroes[1], &h->gear[1]}; for (int i = 0; i < 2; i++) { Pic *p = &fpic[i]; if (i && !cast[friend_cast].gear) { if (p->id) drop(p); continue; } if (p->id && (!h->on || p->id != o[i]->id)) drop(p); if (!h->on) continue; if (!p->id) { p->id = o[i]->id; p->bad = !make(c, p, o[i]); if (p->bad) api->log("star: the friend has no picture %d\n", i); p->bind = 0; if (i && h->gbind >= 0 && h->gbind < 8 && h->gnode[h->gbind]) { for (int b = 0; parasol_bone[b]; b++) if (s_eq(parasol_bone[b], h->gnode[h->gbind])) p->bind = b + 1; api->log("star: the parasol's animations begin at bone %d %s, from %s\n", p->bind - 1, h->gnode[h->gbind], o[i]->anim_path); } } if (p->bad) continue;
        if (!i) { int on = cast[friend_cast].hold && h->sub[2] == 5 ? 1 + (o[0]->right != 0) : 0; static int was, sub_from; if (on != p->eye || was != p->id) { was = p->id; sub_from = h->life; /* from its beginning, also when it changes sides */ p->eye = on; if (!on) call(c, F_SUBCLEAR, 2, (u64[]){p->anim, 0}); else { static u64 ref; ref = p->motion; call(c, F_SUB, 5, (u64[]){p->anim, 1, P(&ref), P(cast[friend_cast].hold), P(on == 2 ? "R_ShoulderJ" : "L_ShoulderJ")}); } } if (on) call(c, F_SUBFRAME, 3, (u64[]){p->anim, 0, fl((f32)((h->life - sub_from) % 60))}); }
        if (!i) blink(c, p, h);
        if (i) { f32 m[16]; const char *n = h->node[h->gear[1].sub[0] < 20 ? h->gear[1].sub[0] : 0]; int b = bone_no(cast[friend_cast].bone, n); Obj *g = o[1]; if (bone_at(&fpic[0], b, m)) { g->inst = 1; g->mtx_age = g->age; g->mtx_sc = 1; for (int q = 0; q < 3; q++) { f32 k = 0; for (int r = 0; r < 3; r++) k += m[4 * q + r] * m[4 * q + r]; k = k > 1e-8f ? 1 / sq(k) : 0; for (int r = 0; r < 3; r++) g->mtx[r][q] = m[4 * q + r] * k; } g->mtx[0][3] = m[12] + OX; g->mtx[1][3] = m[13] + OY; g->mtx[2][3] = m[14]; if (h->rt_on) { M34 w, own; m_cpy(&w, g->mtx, 48); m_cpy(&own, h->rt, 48); w = m34_mul(w, own); m_cpy(g->mtx, &w, 48); } } }
        draw(c, p, o[i]); if (!i) body_look(p, h); }
    /* what his ability does last in a frame, with every point where it is now (sa 218c0c after each step): it holds the parasol upright */
    if (h->on && h->fix_due) { h->fix_due = 0; abil(h, "procFixPos()"); } if (h->on && fpic[1].id && !fpic[1].bad) point_own(&fpic[1], h); bone_log();
#ifdef DEE_DUMP
    dee_dump();
#endif
}
static int friend_shown(int i) { return hxs[1].on && fpic[i].id && fpic[i].model && !fpic[i].bad && heroes[1].visible && (!i || (hxs[1].gear[1].live && hxs[1].gear[1].visible)); }
static void friend_reset(void) { hxs[1].on = 0; for (int i = 0; i < 2; i++) { fpic[i].id = 0; fpic[i].model = fpic[i].loc = 0; fpic[i].bad = 0; } for (int i = 0; i < 4; i++) hx_down[i] = hx_up[i] = 0; }
#ifndef TEST_FALL
#define TEST_FALL 0
#endif
#ifdef PAD2      /* test only: the friend falls at frame 1200, player 1 goes to him and holds X */
static void test_p1(u64 st, int id) { if (id != 0 || !running || !hxs[1].on) return; static int done; if (TEST_FALL && frames_ == 1200 && !done) { done = 1; heroes[1].hp = 0; api->log("star: %d test: the friend has no health\n", frames_); }
    if (frames_ < 1230 || !hx_down[1]) return; f32 d = heroes[1].pos.x - heroes[0].pos.x; AT(st, 16, int) = d > 1 ? 32767 : d < -1 ? -32767 : 0; AT(st, 20, int) = 0; AT(st, 8, u64) = d > -1.2f && d < 1.2f ? 4 : 0; }
#endif
