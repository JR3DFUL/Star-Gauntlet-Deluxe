/* the picture of what an enemy holds (stick.c): it lies on the bone of the hand its script names, and moves by its own animations */
static Pic staffpic[12]; static u32 gbone[12];
static Pic *gear_pic(Obj *by, int no) { Gear *g = gear_nth(by, no); return g ? &staffpic[g - gears] : 0; }
static int gear_node(Obj *o, const char *name, V3 *out) { Gear *g = gear_is(o); if (!g) return 0; *out = g->by->pos; f32 m[16]; Pic *p = &staffpic[g - gears];
    if (p->id == o->id && s_eq(name, "EdgeL") && bone_at(p, 5, m)) *out = (V3){m[12] + OX, m[13] + OY, m[14]}; return 1; }      /* its bones: TopL AllL Stick1J Spear2BackJ Stick2FrontJ EdgeL HitPositionL StickM */
#ifndef SA_BOSS
/* Burning Leo spits from his mouth: where that bone of his picture is now */
static u32 leo_mouth = ~0u; static int leo_node(Obj *o, const char *name, V3 *out) { if (!has(o->type, "Burningleo.Burningleo") || !s_eq(name, "MouthL")) return 0; f32 m[16]; int k = (int)(o - pool_o); if (leo_mouth != ~0u && k >= 0 && k < 96 && pic[k].id == o->id && !pic[k].bad && bone_at(&pic[k], (int)leo_mouth, m)) *out = (V3){m[12] + OX, m[13] + OY, m[14]}; return 1; }
static void leo_look(Ctx *c) { if (leo_mouth != ~0u) return; for (int k = 0; k < 96; k++) if (pool_o[k].live && pic[k].id == pool_o[k].id && !pic[k].bad && has(pool_o[k].type, "Burningleo.Burningleo")) { u64 ref[2] = {0}; if (fx_node(c, &pool_o[k], "MouthL", ref) == 1) leo_mouth = (u32)ref[1], api->log("star: %d his mouth is bone %d\n", frames_, leo_mouth); return; } }
#else
#define leo_look(c)
#endif
static void gear_draw(Ctx *c) {
    leo_look(c);
    for (int i = 0; i < 12; i++) { Gear *g = &gears[i]; Obj *o = &g->o; Pic *p = &staffpic[i]; int on = gear_on(g); if (p->id && (!on || p->id != o->id)) drop(p); if (!on) continue; int k = (int)(g->by - pool_o); if (k < 0 || k > 95 || pic[k].id != g->by->id || pic[k].bad) continue;
        if (!p->id) { u64 ref[2] = {0}; int f = fx_node(c, g->by, g->hand, ref); gbone[i] = (u32)ref[1]; p->id = o->id; p->bad = !make(c, p, o); static int n; if (n++ < 12) api->log("star: %d %s holds a %s on bone %s (%d, %s)%s\n", frames_, g->by->type + 15, tail(o->model_path), g->hand, gbone[i], f == 1 ? "found" : "NOT FOUND", p->bad ? ", NO PICTURE" : ""); }
        if (p->bad) continue; f32 m[16]; if (bone_at(&pic[k], (int)gbone[i], m)) {
            o->inst = 1; o->mtx_age = o->age; o->mtx_sc = shown(g->by) && o->visible ? g->by->scale * g->by->scale_base * g->by->scale_model * g->by->scale_state : .0001f;
            for (int q = 0; q < 3; q++) { f32 l = 0; for (int r = 0; r < 3; r++) l += m[4 * q + r] * m[4 * q + r]; l = l > 1e-8f ? 1 / sq(l) : 0; for (int r = 0; r < 3; r++) o->mtx[r][q] = m[4 * q + r] * l; } o->mtx[0][3] = m[12] + OX; o->mtx[1][3] = m[13] + OY; o->mtx[2][3] = m[14]; }
        draw(c, p, o); static int w; if (o->anim_name[0] && o->frame == 1 && w++ < 12) api->log("star: %d the staff plays %s\n", frames_, o->anim_name); } }
static void gear_reset(void) { for (int i = 0; i < 12; i++) { gears[i].o.live = 0; gears[i].by = 0; staffpic[i].id = 0; staffpic[i].model = staffpic[i].loc = 0; staffpic[i].bad = 0; } }
/* the spider's thread: seven pieces from his body up to where he came from, each bone measured from the one before; a loose thread has two. The first hangs on him, whatever his animation does */
static void thread(Ctx *c, Pic *p, Obj *o) {
    static const char *const body[] = {"ThreadL", "ThreadRootJ", "Thread01J", "Thread02J", "Thread03J", "Thread04J", "Thread05J", "Thread06J", "Thread07J"}, *const loose[] = {"Rot2L", "CB1ThreadJ", "CB2ThreadJ"}; static int at[2][9], known[2];
    int k = has(o->type, "Como.Thread"), n = k ? 3 : 9; if (!known[k]) { int ok = 1; for (int i = 0; i < n; i++) { u64 ref[2] = {0}; ok &= fx_node_(c, p, k ? loose[i] : body[i], ref) == 1; at[k][i] = (int)ref[1]; } known[k] = ok ? 1 : -1; api->log("star: %d the thread's bones %s: %d to %d\n", frames_, ok ? "are there" : "ARE NOT THERE", at[k][0], at[k][n - 1]); }
    u64 mt = peek(peek(p->model + 48 + 248) + 32); f32 m[16]; if (known[k] < 0 || !mt || !bone_at(p, at[k][0], m)) return; V3 q = k ? (V3){o->pos.x - OX, o->pos.y - OY, o->pos.z} : (V3){m[12], m[13], m[14]};
    /* G3D.NodeRef.editorSetTrans (sa 50de0) puts the position into the bone's own place, that is measured from the bone before it and turned with it */
    f32 w[16]; m_cpy(w, m, 64); for (int i = 1; i < n; i++) { V3 t = o->bone_t[i]; q.x += t.x * w[0] + t.y * w[4] + t.z * w[8]; q.y += t.x * w[1] + t.y * w[5] + t.z * w[9]; q.z += t.x * w[2] + t.y * w[6] + t.z * w[10]; if (!bone_at(p, at[k][i], m)) return; m_cpy(w, m, 64); if (o->mesh_off) for (int r = 0; r < 12; r++) m[r] = 0; m[12] = q.x; m[13] = q.y; m[14] = q.z; m_cpy((void *)(mt + 64 * (u64)at[k][i]), m, 64); }
    static int said, when; if (o->age % 40 == 20 && said < 24 && when != frames_) { said++; when = frames_; api->log("star: %d %s thread: %s, from %d %d to %d %d, he came from %d, faces %d degrees\n", frames_, k ? "loose" : "his", o->mesh_off ? "cut" : "whole", m_(o->pos.x), m_(o->pos.y), m_(q.x + OX), m_(q.y + OY), m_(o->base.y), (int)(o->rh.cur * 57.29578f)); } }
