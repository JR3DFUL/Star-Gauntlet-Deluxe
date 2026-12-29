/* fx.c : Star Allies' effects. His scripts say which effect starts when, where and on which bone (sa_host.c, fxq); here Deluxe's effect engine plays his own effect files:
   each file gets a slot of the effect manager, each set a number, as Deluxe's own start-up does it. fx_table.h says which file and set belong to which of his numbers. */
#ifndef FX_TABLE
#define FX_TABLE "fx_table.h"
#endif
#include FX_TABLE                                /* static const struct { int id; const char *file, *set; } fx_tab[] */
enum { X_NEW, X_SLOT, X_SET, X_N, X_P, X_T, X_RELEASE, X_VANISH, X_RATIO, X_PSCALE, X_SETUP, X_NODE, X_LAYER, NX };
static const u32 fx_at[NX] = {0x746990, 0x744bc4, 0x744a60, 0x746b40, 0x746a74, 0x746e48, 0x747278, 0x7472c0, 0x7473a4, 0x7436dc, 0x843238, 0x8785b4, 0x747394}; static ImportFn xf[NX];
static void fx_through(Ctx *c, void *u) { xf[(int)(u64)u](c); }
static void fx_hooks(void) { for (int i = 0; i < NX; i++) if (!api->hook(G + fx_at[i], fx_through, (void *)(u64)i, &xf[i])) api->log("fx: function %d not found\n", i); }
static u64 xcall(Ctx *c, int k, int n, const u64 *a) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; argb[1] = 0; for (int i = 0; i < n; i++) argb[2 + i] = a[i]; fakef.args = argb + 2; c->x[0] = (u64)&fakep; xf[k](c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; return argb[1]; }
static u64 xraw(Ctx *c, int k, u64 a0, u64 a1, u64 *second) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = a0; c->x[1] = a1; xf[k](c); u64 r = c->x[0]; if (second) *second = c->x[1]; for (int i = 0; i < 31; i++) c->x[i] = keep[i]; return r; }

typedef struct { V3 off; f32 axis[9]; f32 scale; i32 start; u8 turned, pad[7]; } FxOpt; _Static_assert(sizeof(FxOpt) == 64, "option");
typedef struct { u64 self, list[3]; V3 pos; f32 axis[9]; V3 scale; i32 pad; } FxMove; _Static_assert(__builtin_offsetof(FxMove, pos) == 32 && __builtin_offsetof(FxMove, scale) == 80, "transform");
#define NFILE 48
#define NHOLD 96
static u64 fx_mgr, fx_layer; static struct { u64 z[2], mgr; } fx_box; static int fx_ok, fx_nfile; static struct { const char *name; int slot; } fx_file[NFILE];
#define NTAB (int)(sizeof fx_tab / sizeof *fx_tab)
static int fx_kind[NTAB + 1]; typedef struct { u64 req; int obj, holder, live; f32 ratio; int cur; u64 age; } Hold; static Hold hold_[NHOLD]; static int fx_said;
static const f32 fx_straight[9] = {0, 0, 1, 0, 1, 0, 1, 0, 0};                      /* no turn, as both games write it: ahead, up, side */
static u64 fx_slot(int i) { return AT(fx_mgr, 22368, u64) + 192 * (u64)i; } static int fx_slots(void) { return AT(fx_mgr, 22360, int); }
static u8 fx_old_slot[NFILE][192]; static int fx_kinds(void) { return (int)((AT(fx_mgr, 8, u64) - AT(fx_mgr, 0, u64)) / 58); }

/* at the start of a fight: his files into slots nobody uses in this room, his sets onto numbers that belong to such slots */
static void fx_begin(Ctx *c) {
    int mine_ = -1; for (int g = 0; g < fx_nfile; g++) if (fx_file[g].slot >= 0) mine_ = g; int was = mine_ >= 0 ? fx_file[mine_].slot : -1; const char *wn = mine_ >= 0 ? fx_file[mine_].name : ""; u64 wm = fx_mgr;
    fx_ok = 0; fx_nfile = 0; fx_said = 0; nfx = 0; if (!NTAB || !fx_tab[0].id) { api->log("fx: no effect files yet\n"); return; }
    u64 box = AT(the_boss, 936, u64); if (!box) return; u64 rq = box + 120 + 32; fx_mgr = AT(rq, 0, u64); fx_layer = AT(rq, 56, u64); if (!fx_mgr) { api->log("fx: no manager\n"); return; } fx_box.mgr = fx_mgr;
    { int again = was >= 0 && wm == fx_mgr && was < fx_slots() && s_eq((char *)fx_slot(was) + 13, wn) && AT(fx_slot(was), 176, u64);      /* the same room once more: what still plays goes; in a new room the engine has thrown all of it away */
      for (int i = 0; i < NHOLD; i++) { if (again && hold_[i].req) xcall(c, X_VANISH, 1, (u64[]){hold_[i].req}); hold_[i] = (Hold){0}; } api->log("fx: manager %llx, %s\n", fx_mgr, again ? "same room again" : "new room"); }
    int ns = fx_slots(), nk = fx_kinds(), used = 0, loaded = 0; for (int i = 0; i < ns; i++) { u64 s = fx_slot(i); used += AT(s, 12, u8); loaded += AT(s, 176, u64) != 0; }
    api->log("fx: effect slots %d, named %d, loaded %d, numbers %d\n", ns, used, loaded, nk);
#ifdef FX_DUMP
    for (int i = 0; i < ns; i++) { u64 s = fx_slot(i); if (AT(s, 176, u64)) api->log("fx: slot %d id %d %s\n", i, AT(s, 8, int), (char *)s + 13); }
#endif
    for (int t = 0; t < NTAB; t++) {                                                 /* the files */
        if ((!story_want && s_eq(fx_tab[t].file, "StarAllies/Farewell")) || (!story_want && !friend_want && s_eq(fx_tab[t].file, "StarAllies/HeroCommon"))) continue;      /* only where they can play */
        int f = 0; while (f < fx_nfile && !s_eq(fx_file[f].name, fx_tab[t].file)) f++; if (f < fx_nfile) continue; if (f >= NFILE) { api->log("fx: too many files\n"); break; }
        int s = -1; for (int i = 0; i < ns; i++) if (s_eq((char *)fx_slot(i) + 13, fx_tab[t].file)) s = i;
        if (s < 0) for (int pass = 0; pass < 2 && s < 0; pass++) for (int i = ns - 1; i >= 0; i--) if (!AT(fx_slot(i), 176, u64) && (pass || !AT(fx_slot(i), 12, u8))) { int mine = 0; for (int g = 0; g < fx_nfile; g++) mine |= fx_file[g].slot == i; if (!mine) { s = i; break; } }
        fx_file[fx_nfile].name = fx_tab[t].file; fx_file[fx_nfile++].slot = s; if (s < 0) { api->log("fx: no slot for %s\n", fx_tab[t].file); continue; }
        if (!AT(fx_slot(s), 176, u64)) { xcall(c, X_SLOT, 3, (u64[]){P(&fx_box), (u64)s, P(fx_tab[t].file)}); xraw(c, X_SETUP, fx_slot(s), 0, 0); }
        u64 h = AT(fx_slot(s), 184, u64); api->log("fx: %s in slot %d: %s\n", fx_tab[t].file, s, h && peek(h) ? "loaded" : "NOT LOADED"); if (!(h && peek(h))) fx_file[fx_nfile - 1].slot = -1;
    }
    int k = nk - 1, given = 0; for (int t = 0; t < NTAB; t++) {                      /* the sets */
        int f = 0; while (f < fx_nfile && !s_eq(fx_file[f].name, fx_tab[t].file)) f++; fx_kind[t] = -1; if (f >= fx_nfile || fx_file[f].slot < 0) continue;
        for (; k >= 0; k--) { u64 e = AT(fx_mgr, 0, u64) + 58 * (u64)k; int s = AT(e, 4, u16); if (s < ns && !AT(fx_slot(s), 176, u64)) break; }
        if (k < 0) { api->log("fx: no number left\n"); break; } xcall(c, X_SET, 4, (u64[]){P(&fx_box), (u64)k, (u64)fx_file[f].slot, P(fx_tab[t].set)}); fx_kind[t] = k--; given++;
    }
    fx_ok = given; api->log("fx: %d of %d sets ready\n", given, NTAB);
}
static int fx_empty(Hold *h) { return AT(h->req, 16, u64) == h->req + 8; }
static Hold *fx_hold(Ctx *c, int obj, int holder, int make) {
    Hold *e = 0; for (int i = 0; i < NHOLD; i++) { Hold *h = &hold_[i]; if (h->live && h->obj == obj && h->holder == holder) return h; if (!e && !h->live && (!h->req || fx_empty(h))) e = h; }
    if (!make || !e) return 0; if (!e->req) { static u64 layer; layer = fx_layer; e->req = xcall(c, X_NEW, 2, (u64[]){P(&fx_box), fx_layer}); if (!e->req) return 0; } e->live = 1; e->cur = -1; e->obj = obj; e->holder = holder; e->ratio = 1; return e;
}
static int fx_count(Hold *h) { int n = 0; for (u64 q = AT(h->req, 16, u64); q != h->req + 8 && n < 99; q = AT(q, 8, u64)) n++; return n; }
/* a bone of one of his pictures: the name as his scripts have it */
static const char *fx_bone(Obj *o, int i) { static const char *W[] = {"TopL", "ControlL_P", "RootJ", "C_BodyToLeg_P", "C_BodyRotJ", "C_Body1J", "C_Body2J", "C_MouthJ", "R_EyeRootJ", "R_EyeTopJ", "R_EyeBottomJ", "L_EyeRootJ", "L_EyeTopJ", "L_EyeBottomJ"}; return o == whispy && i >= 0 && i < 14 ? W[i] : has(o->type, "Waddledee") && i >= 0 && i < 2 ? i ? "RShoulderJ" : "RHaveL" : "TopL"; }
/* the bone as the engine's own Model.SetNode looks it up: {model, number}; a name the model does not have means its root, as there */
static int fx_node(Ctx *c, Obj *o, const char *bone, u64 *ref) { int i = (int)(o - pool_o); if (i < 0 || i >= 96 || pic[i].id != o->id || !pic[i].model || pic[i].bad || !AT(pic[i].model, 104, u64)) return 0; ref[0] = xraw(c, X_NODE, pic[i].model + 48, P(bone), &ref[1]); ref[1] &= 0xffffffff; if (ref[0]) return 1; ref[0] = pic[i].model + 48; ref[1] = 0; return 2; }
static V3 fx_place(const u64 *ref) { u64 m = peek(peek(ref[0] + 248) + 32) + 64 * ref[1] + 48; u64 xy = peek(m), z = peek(m + 8); f32 v[4]; m_cpy(v, &xy, 8); m_cpy(v + 2, &z, 8); return (V3){v[0] + OX, v[1] + OY, v[2]}; }
static void fx_start(Ctx *c, FxReq *q) {
    Hold *h = fx_hold(c, q->o ? q->o->id : 0, q->holder, 1); int n = 0, on = 0; V3 bp = q->at; if (!h) { api->log("fx: no holder left\n"); return; }
    for (int t = 0; t < NTAB; t++) if (fx_kind[t] >= 0 && (q->set ? s_eq(fx_tab[t].his, q->set) : fx_tab[t].id == q->id)) {
        static FxOpt o; o = (FxOpt){{0, 0, 0}, {0}, q->scale, 0, 1}; m_cpy(o.axis, q->turned ? q->axis : fx_straight, 36); static V3 at; static u64 ref[2]; at = (V3){q->at.x - OX, q->at.y - OY, q->at.z}; n++;
        const char *b = q->name && q->name[0] ? q->name : q->o ? fx_bone(q->o, q->node) : "TopL";
        if (q->node != -2 && q->o && (on = fx_node(c, q->o, b, ref))) bp = fx_place(ref), xcall(c, X_N, 4, (u64[]){h->req, (u64)fx_kind[t], P(ref), P(&o)});
        else { if (q->loc && q->o) at = (V3){q->o->pos.x + q->at.x - OX, q->o->pos.y + q->at.y - OY, q->o->pos.z + q->at.z}; xcall(c, X_P, 4, (u64[]){h->req, (u64)fx_kind[t], P(&at), P(&o)}); }
    }
    if (h->ratio != 1) xcall(c, X_RATIO, 2, (u64[]){h->req, fl(h->ratio)});
    static int miss[8], nm; if (!n) { for (int i = 0; i < nm; i++) if (miss[i] == q->id) return; if (nm < 8) miss[nm++] = q->id; }
    if (fx_said++ < 120) api->log("fx: %d effect %d %s of %s on %s (%s) at %d %d: %d parts, %d playing\n", frames_, q->id, q->set ? q->set : "", q->o ? q->o->type + 15 : "-", q->node == -2 ? "a place" : q->name && q->name[0] ? q->name : q->o ? fx_bone(q->o, q->node) : "?", on == 1 ? "follows" : on == 2 ? "follows the root" : "fixed", m_(bp.x), m_(bp.y), n, fx_count(h));
}
/* every frame, after his pictures are in place */
/* what he asks for through effect().state() belongs to the state he is in: his leaves (861) and his vacuum (863) have no end of their own in the file and no script stops them; they stop coming when the state changes */
static void fx_states(Ctx *c) {
    for (int i = 0; i < NHOLD; i++) { Hold *h = &hold_[i]; if (!h->live || h->holder != 1 || !h->obj) continue; Obj *o = 0; for (int k = 0; k < 96 && !o; k++) if (pool_o[k].live && pool_o[k].id == h->obj) o = &pool_o[k]; if (!o) continue;
        if (h->cur >= 0 && (h->cur != o->cur || (u64)o->state_age < h->age) && !fx_empty(h)) { int n = fx_count(h); xcall(c, X_RELEASE, 1, (u64[]){h->req}); if (fx_said < 400) fx_said++, api->log("fx: %d state of %s changed, %d effects let go\n", frames_, o->type + 15, n); }
        h->cur = o->cur; h->age = (u64)o->state_age; } }
static void fx_step(Ctx *c) {
    if (fx_ok) fx_states(c);
    if (fx_ok) for (int i = 0; i < nfx; i++) { FxReq *q = &fxq[i]; if (q->what == 1) {
#ifndef FX_OFF                                                                                     /* test: everything loaded, nothing shown, to compare pictures */
            fx_start(c, q);
#endif
            continue; }
        Hold *h = fx_hold(c, q->o ? q->o->id : 0, q->holder, q->what > 3); if (!h) continue;
        if (q->what == 2) xcall(c, X_RELEASE, 1, (u64[]){h->req}); else if (q->what == 3) xcall(c, X_VANISH, 1, (u64[]){h->req});
        else if (q->what == 5) { h->ratio = q->scale; xcall(c, X_RATIO, 2, (u64[]){h->req, fl(h->ratio)}); }
        else if (q->what == 4) { static struct { u64 req; char key[32]; } px; px.req = h->req; static V3 s; s = q->at; xcall(c, X_PSCALE, 2, (u64[]){P(&px), P(&s)}); } }
    nfx = 0; if (!fx_ok) return;
    for (int i = 0; i < NHOLD; i++) { Hold *h = &hold_[i]; if (!h->live) continue; int there = !h->obj; for (int k = 0; k < 96 && !there; k++) there = pool_o[k].live && pool_o[k].id == h->obj; if (!there) { xcall(c, X_RELEASE, 1, (u64[]){h->req}); h->live = 0; } }      /* who asked is gone: it fades out */
}
