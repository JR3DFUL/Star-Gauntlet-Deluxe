/* fx.c : Star Allies' effects. His scripts say which effect starts when, where and on which bone (sa_host.c, fxq); here Deluxe's effect engine plays his own effect files:
   each file gets a slot of the effect manager, each set a number, as Deluxe's own start-up does it. fx_table.h says which file and set belong to which of his numbers. */
#if defined(YGGY) && !defined(FX_TABLE)
#define FX_TABLE "fx_table_yggy.h"               /* the same and the swing of the stick enemy, whom only Yggy drops */
#endif
#ifndef FX_TABLE
#define FX_TABLE "fx_table.h"
#endif
#include FX_TABLE                                /* static const struct { int id; const char *file, *set; } fx_tab[] */
typedef struct { int id; const char *file, *set, *his; } FxRow; static const FxRow fx_own[] = {
#include "fx_rows_ability.h"
};
#define NTAB0 (int)(sizeof fx_tab / sizeof *fx_tab)
static const FxRow *fx_row(int t) { return t < NTAB0 ? (const FxRow *)&fx_tab[t] : &fx_own[t - NTAB0]; }
static int fx_again(int t) { const FxRow *r = fx_row(t); for (int i = 0; i < t; i++) { const FxRow *q = fx_row(i); if (q->id == r->id && s_eq(q->file, r->file) && s_eq(q->set, r->set)) return 1; } return 0; }
enum { X_NEW, X_SLOT, X_SET, X_N, X_P, X_T, X_RELEASE, X_VANISH, X_RATIO, X_PSCALE, X_SETUP, X_NODE, X_LAYER, X_AWAY, X_POLY, X_POLYSLOT, X_PARAM, X_GAP, X_PSIZE, X_COLOR, X_LIFE, X_SEEN, X_END, NX };
static const u32 fx_at[NX] = {0x746990, 0x744bc4, 0x744a60, 0x746b40, 0x746a74, 0x746e48, 0x747278, 0x7472c0, 0x7473a4, 0x7436dc, 0x843238, 0x8785b4, 0x747394, 0x7471e0, 0x744970, 0x744a80, 0x7474bc, 0x747430, 0x743530, 0x743074, 0x747858, 0x7477f0, 0x7469e4}; static ImportFn xf[NX];
static void fx_through(Ctx *c, void *u) { xf[(int)(u64)u](c); }
/* ribbons (the heart's trail and its halo). Star Allies hands its shaders two corners per point, 80 bytes each; Deluxe one record of 48 bytes per point that its own shaders fetch themselves.
   Deluxe still lays out the 80 bytes for a shader that asks for them, so before such a ribbon is drawn its points are written as Star Allies writes them and handed over as corners. */
enum { RB_DRAW, RB_ROOM, RB_BIND, RB_BLOCK, NRB }; static const u32 rb_at[NRB] = {0x494420, 0x498ba8, 0x50524c, 0x48b9ac}; static ImportFn rb[NRB]; static int rb_on, rb_said, rb_n;
#ifdef RB_ALT
int rb_pic;
#endif
static void ribbon(Ctx *c, void *u) {
    int k = (int)(u64)u; if (k == RB_BLOCK && rb_on) { u64 q = c->x[0]; rb[k](c); AT(q, 72, f32) = 0; return; }      /* there: which of two crossed ribbons; Deluxe has the number of the ribbon */
    if (k != RB_DRAW || AT(c->x[3], 74, signed char) != -1) { rb[k](c); return; }
#ifdef RB_ALT      /* test: pictures in turn without the ribbon, as it is here, without, and as Deluxe draws it by itself */
    { extern int rb_pic; int q = rb_pic & 3; static int n_; if (n_++ < 900) api->log("ribbon: %d picture %d turn %d\n", frames_, rb_pic, q); if (!(q & 1)) return; if (q == 3) { rb[k](c); return; } }
#endif
    u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; u64 cmd = keep[0], res = AT(keep[2], 592, u64), st = keep[5], one = keep[6]; int n = AT(one, 120, int) / 2, stream = AT(res, 1068, int);
    u64 from = (AT(st, 56, u64) + AT(st, 64, u64) * AT(st, 116, u32) + (u64)((long long)AT(st, 96, int) * AT(one, 116, int) * 48)) & ~3ull; static u64 room[2]; room[0] = room[1] = 0;
    c->x[0] = keep[1]; c->x[1] = P(room); c->x[2] = (u64)n * 160; rb[RB_ROOM](c); u64 to = c->x[0];
    if (rb_said < 6) { rb_said++; api->log("fx: ribbon of %d points, stream %d, room %llx\n", n, stream, to); }
    if (to && n > 0 && stream >= 0) {
        for (int i = 0; i < n; i++) for (int e = 0; e < 2; e++) { const f32 *a = (const f32 *)(from + 48 * (u64)i); f32 *b = (f32 *)(to + 80 * (u64)(2 * i + e)); for (int j = 0; j < 11; j++) b[j] = a[j]; b[3] = e ? -a[3] : a[3]; b[11] = i; for (int j = 12; j < 20; j++) b[j] = 0; }
        c->x[0] = cmd; c->x[1] = (u32)stream; c->x[2] = P(room); c->x[3] = 80; c->x[4] = (u64)n * 160; rb[RB_BIND](c);
        for (int i = 0; i < 31; i++) c->x[i] = keep[i]; rb_on = 1; rb[RB_DRAW](c); rb_on = 0; rb_n++; return;
    }
    for (int i = 0; i < 31; i++) c->x[i] = keep[i];
}
static void fx_hooks(void) { for (int i = 0; i < NRB; i++) if (!api->hook(G + rb_at[i], ribbon, (void *)(u64)i, &rb[i])) api->log("fx: ribbon function %d not found\n", i);
    for (int i = 0; i < NX; i++) if (!api->hook(G + fx_at[i], fx_through, (void *)(u64)i, &xf[i])) api->log("fx: function %d not found\n", i); }
static u64 xcall(Ctx *c, int k, int n, const u64 *a) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; argb[1] = 0; for (int i = 0; i < n; i++) argb[2 + i] = a[i]; fakef.args = argb + 2; c->x[0] = (u64)&fakep; xf[k](c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; return argb[1]; }
static u64 xraw(Ctx *c, int k, u64 a0, u64 a1, u64 *second) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = a0; c->x[1] = a1; xf[k](c); u64 r = c->x[0]; if (second) *second = c->x[1]; for (int i = 0; i < 31; i++) c->x[i] = keep[i]; return r; }

typedef struct { V3 off; f32 axis[9]; f32 scale; i32 start; u8 turned, pad[7]; } FxOpt; _Static_assert(sizeof(FxOpt) == 64, "option");
#define NFILE 48
#define NHOLD 400
static u64 fx_mgr, fx_layer; static struct { u64 z[2], mgr; } fx_box; static int fx_ok, fx_nfile; static struct { const char *name; int slot; } fx_file[NFILE];
#define NTAB (NTAB0 + (int)(sizeof fx_own / sizeof *fx_own))
static int fx_kind[NTAB + 1]; typedef struct { u64 req; int obj, holder, live, layer; f32 ratio; int cur; u64 age; } Hold; static Hold hold_[NHOLD]; static int fx_said;
static const f32 fx_straight[9] = {0, 0, 1, 0, 1, 0, 1, 0, 0};                      /* no turn, as both games write it: ahead, up, side */
static u64 fx_slot(int i) { return AT(fx_mgr, 22368, u64) + 192 * (u64)i; } static int fx_slots(void) { return AT(fx_mgr, 22360, int); }
static u8 fx_old_slot[NFILE][192]; static int fx_kinds(void) { return (int)((AT(fx_mgr, 8, u64) - AT(fx_mgr, 0, u64)) / 58); }

/* the numbers from 2150 on are drawn by the engine itself as models: a file with a model and its animations (Start, Main, End), all played by the effect. Star Allies says which file and how in Scn.Step.Effect.Setup
   (setPolyResSlot, setPolyGenContext): a = its parts (1: ends with End, 2: begins with Start), b = Main goes round, c = what it takes from its place (1 where, 2 turned how, 4 how big, 8 only at the start). Deluxe has
   the same machine (Eft.Manager.SetPolySlot, SetPoly; 831618 writes the same 58 bytes as sa 287e4) and MoonSault, Rising and Spin point for point; the others are his files (port_polyfx.py) */
static const struct { int id; const char *file; u8 a, b, c; } fx_poly[] = {
    {2153, "Step/Effect/StarAllies/Kibidango", 0, 1, 7},
    {2158, "Step/Effect/StarAllies/PointStarBlueGet", 0, 0, 7}, {2159, "Step/Effect/StarAllies/PointStarGreenGet", 0, 0, 7}, {2160, "Step/Effect/StarAllies/PointStarRedGet", 0, 0, 7}, {2161, "Step/Effect/StarAllies/PointStarYellowGet", 0, 0, 7},
    {2172, "Step/Effect/Fighter/MoonSault", 0, 0, 7}, {2173, "Step/Effect/Fighter/Rising", 3, 0, 7}, {2174, "Step/Effect/Fighter/Spin", 3, 0, 7}, {2175, "Step/Effect/Fighter/Spin", 1, 0, 7}};
#define NPOLY ((int)(sizeof fx_poly / sizeof *fx_poly))
static int poly_kind[NPOLY]; static u64 poly_slot(int i) { return AT(fx_mgr, 12424, u64) + 208 * (u64)i; }
int fx_has(int id) { if (fx_ok) for (int t = 0; t < NPOLY; t++) if (fx_poly[t].id == id) return poly_kind[t] >= 0; return 0; }
static void poly_begin(Ctx *c, int k, int ns) {
    int n = AT(fx_mgr, 12416, int), given = 0; for (int t = 0; t < NPOLY; t++) poly_kind[t] = -1; if (n < 1 || n > 512 || !AT(fx_mgr, 12424, u64)) { api->log("fx: no places for models\n"); return; }
    for (int t = 0; t < NPOLY; t++) {
        const char *f = fx_poly[t].file; int s = -1; for (int i = 0; i < n; i++) if (AT(poly_slot(i), 0, u8) && s_eq((char *)poly_slot(i) + 16, f)) s = i;
        if (s < 0) { for (int i = n - 1; i >= 0 && s < 0; i--) if (!AT(poly_slot(i), 200, u64) && (!AT(poly_slot(i), 0, u8) || has((char *)poly_slot(i) + 16, "/Mahoroa"))) s = i;      /* the last boss's are never wanted in this room */
            if (s < 0) { api->log("fx: no place for %s\n", f); continue; } xcall(c, X_POLYSLOT, 3, (u64[]){P(&fx_box), (u64)s, P(f)}); }
        if (!file_of(c, the_boss, f)) { api->log("fx: model not loaded: %s\n", f); continue; }
        int nk = fx_kinds(), g = -1; for (int i = 0; i < nk && g < 0; i++) { u64 e = AT(fx_mgr, 0, u64) + 58 * (u64)i; if (AT(e, 0, u8) == 1 && AT(e, 4, u16) == s && AT(e, 1, u8) == fx_poly[t].a && AT(e, 2, u8) == fx_poly[t].b && AT(e, 3, u8) == fx_poly[t].c) g = i; }
        if (g < 0) { for (; k >= 0; k--) { u64 e = AT(fx_mgr, 0, u64) + 58 * (u64)k; int q = AT(e, 4, u16); if (AT(e, 0, u8) != 1 && q < ns && !AT(fx_slot(q), 176, u64)) break; } if (k < 0) { api->log("fx: no number left\n"); return; }
            g = k--; xcall(c, X_POLY, 6, (u64[]){P(&fx_box), (u64)g, (u64)s, fx_poly[t].a, fx_poly[t].b, fx_poly[t].c}); }
        poly_kind[t] = g; given++; api->log("fx: model effect %d is number %d, place %d of %d %s\n", fx_poly[t].id, g, s, n, (char *)poly_slot(s) + 16);
    }
    api->log("fx: %d of %d model effects ready\n", given, NPOLY); }
/* what one has asked for: his sets by number or name, then the models */
static int fx_match(int t, const FxReq *q) { if (t >= NTAB) return !q->set && poly_kind[t - NTAB] >= 0 && fx_poly[t - NTAB].id == q->id ? poly_kind[t - NTAB] : -1; return fx_kind[t] >= 0 && (q->set ? s_eq(fx_row(t)->his, q->set) : fx_row(t)->id == q->id) ? fx_kind[t] : -1; }

/* at the start of a fight: his files into slots nobody uses in this room, his sets onto numbers that belong to such slots */
/* see ride_put */
typedef struct { FxMove m; int obj, w, no; V3 off; f32 ax[9], sc; } Ride;
#define NRIDE 48
static Ride ride[NRIDE];
static void ride_new(Ride *r) { m_set(r, 0, sizeof *r); u64 l = P(&r->m) + 8; r->m.self = P(&r->m); r->m.list[0] = r->m.list[1] = l; r->m.scale = (V3){1, 1, 1}; }
/* the requestors we had made are ours to delete, while their manager is still there (made.c) */
static void fx_gone(Ctx *c) { for (int i = 0; i < NHOLD; i++) { if (hold_[i].req) xcall(c, X_END, 1, (u64[]){hold_[i].req}); hold_[i] = (Hold){0}; } }
static void fx_begin(Ctx *c) {
    int mine_ = -1; for (int g = 0; g < fx_nfile; g++) if (fx_file[g].slot >= 0) mine_ = g; int was = mine_ >= 0 ? fx_file[mine_].slot : -1; const char *wn = mine_ >= 0 ? fx_file[mine_].name : ""; u64 wm = fx_mgr;
    fx_ok = 0; fx_nfile = 0; fx_said = 0; nfx = 0; if (!NTAB || !fx_tab[0].id) { api->log("fx: no effect files yet\n"); return; }
    u64 box = AT(the_boss, 936, u64); if (!box) return; u64 rq = box + 120 + 32; fx_mgr = AT(rq, 0, u64); fx_layer = AT(rq, 56, u64); if (!fx_mgr) { api->log("fx: no manager\n"); return; } fx_box.mgr = fx_mgr;
    { int again = was >= 0 && wm == fx_mgr && was < fx_slots() && s_eq((char *)fx_slot(was) + 13, wn) && AT(fx_slot(was), 176, u64);      /* the same room once more: what still plays goes; in a new room the engine has thrown all of it away */
      for (int i = 0; i < NHOLD; i++) { if (again && hold_[i].req) xcall(c, X_VANISH, 1, (u64[]){hold_[i].req}); hold_[i] = (Hold){0}; } if (!again) for (int i = 0; i < NRIDE; i++) ride_new(&ride[i]); if (!again) for (int i = 0; i < NMOVE; i++) move_new(&fx_moves[i]); api->log("fx: manager %llx, %s\n", fx_mgr, again ? "same room again" : "new room"); }
    int ns = fx_slots(), nk = fx_kinds(), used = 0, loaded = 0; for (int i = 0; i < ns; i++) { u64 s = fx_slot(i); used += AT(s, 12, u8); loaded += AT(s, 176, u64) != 0; }
    api->log("fx: effect slots %d, named %d, loaded %d, numbers %d\n", ns, used, loaded, nk);
#ifdef FX_DUMP
    for (int i = 0; i < ns; i++) { u64 s = fx_slot(i); if (AT(s, 176, u64)) api->log("fx: slot %d id %d %s\n", i, AT(s, 8, int), (char *)s + 13); }
#endif
    for (int t = 0; t < NTAB; t++) {                                                 /* the files */
        int f = 0; while (f < fx_nfile && !s_eq(fx_file[f].name, fx_row(t)->file)) f++; if (f < fx_nfile) continue; if (f >= NFILE) { api->log("fx: too many files\n"); break; }
        int s = -1; for (int i = 0; i < ns; i++) if (s_eq((char *)fx_slot(i) + 13, fx_row(t)->file)) s = i;
        if (s < 0) for (int pass = 0; pass < 2 && s < 0; pass++) for (int i = ns - 1; i >= 0; i--) if (!AT(fx_slot(i), 176, u64) && (pass || !AT(fx_slot(i), 12, u8))) { int mine = 0; for (int g = 0; g < fx_nfile; g++) mine |= fx_file[g].slot == i; if (!mine) { s = i; break; } }
        fx_file[fx_nfile].name = fx_row(t)->file; fx_file[fx_nfile++].slot = s; if (s < 0) { api->log("fx: no slot for %s\n", fx_row(t)->file); continue; }
        if (!AT(fx_slot(s), 176, u64)) { xcall(c, X_SLOT, 3, (u64[]){P(&fx_box), (u64)s, P(fx_row(t)->file)}); xraw(c, X_SETUP, fx_slot(s), 0, 0); }
        u64 h = AT(fx_slot(s), 184, u64); api->log("fx: %s in slot %d: %s\n", fx_row(t)->file, s, h && peek(h) ? "loaded" : "NOT LOADED"); if (!(h && peek(h))) fx_file[fx_nfile - 1].slot = -1;
    }
    int k = nk - 1, given = 0; for (int t = 0; t < NTAB; t++) {                      /* the sets */
        int f = 0; while (f < fx_nfile && !s_eq(fx_file[f].name, fx_row(t)->file)) f++; fx_kind[t] = -1; if (f >= fx_nfile || fx_file[f].slot < 0 || fx_again(t)) continue;
        for (; k >= 0; k--) { u64 e = AT(fx_mgr, 0, u64) + 58 * (u64)k; int s = AT(e, 4, u16); if (AT(e, 0, u8) != 1 && s < ns && !AT(fx_slot(s), 176, u64)) break; }      /* 1: one of Deluxe's own that are drawn as models (its places are counted by themselves); Kirby's abilities want them */
        if (k < 0) { api->log("fx: no number left\n"); break; } xcall(c, X_SET, 4, (u64[]){P(&fx_box), (u64)k, (u64)fx_file[f].slot, P(fx_row(t)->set)}); fx_kind[t] = k--; given++;
    }
    fx_ok = given; api->log("fx: %d of %d sets ready\n", given, NTAB); poly_begin(c, k, ns);
}
/* a holder's owner: a thing of the pool by its number; a player and what he carries have numbers of their own (2, 1002) that the pool gives out as well, so they are marked */
static int fx_key(Obj *o) { return !o ? 0 : o >= pool_o && o < pool_o + 96 ? o->id : o->id | 0x40000000; }
extern int loose_there(int id);
static int tempt_key(int key); static void *tempt_tr(FxReq *q);      /* tempt.c */
static int fx_there(int key) { if (!key) return 1; if (key & 0x40000000) { if (tempt_key(key)) return 1; if (loose_there(key & 0x3fffffff)) return 1; for (int i = 0; i < 4; i++) if (hxs[i].on) { if (hxs[i].me && fx_key(hxs[i].me) == key) return 1; for (int g = 0; g < 5; g++) if (hxs[i].gear[g].live && fx_key(&hxs[i].gear[g]) == key) return 1; } return 0; }
    for (int k = 0; k < 96; k++) if (pool_o[k].live && pool_o[k].id == key) return 1; return 0; }
/* Deluxe's effect layers stand in the same order as its groups of models (791420: the manager at 16524c8, + 24, + 360 + 8 times the number) */
static u64 fx_layer_of(int sa) { int k = dx_group(sa); u64 m = peek(peek(G + 0x1652000 + 1224) + 24); return k < 0 || !m ? 0 : peek(m + 360 + 8 * (u64)k); }
static int fx_empty(Hold *h) { return AT(h->req, 16, u64) == h->req + 8; }
static Hold *fx_hold(Ctx *c, int obj, int holder, int make) {
    Hold *e = 0; for (int i = 0; i < NHOLD; i++) { Hold *h = &hold_[i]; if (h->live && h->obj == obj && h->holder == holder) return h; if (!e && !h->live && (!h->req || fx_empty(h))) e = h; }
    if (!e && make) for (int i = 0; i < NHOLD && !e; i++) if (hold_[i].holder >= 60 && hold_[i].ratio == 1 && fx_empty(&hold_[i])) e = &hold_[i];      /* one of the room that has nothing running */
    if (!make || !e) return 0; if (!e->req) { static u64 layer; layer = fx_layer; e->req = xcall(c, X_NEW, 2, (u64[]){P(&fx_box), fx_layer}); if (!e->req) return 0; } if (e->layer) { e->layer = 0; xcall(c, X_LAYER, 2, (u64[]){e->req, fx_layer}); } e->live = 1; e->cur = -1; e->obj = obj; e->holder = holder; e->ratio = 1; return e;
}
static int fx_count(Hold *h) { int n = 0; for (u64 q = AT(h->req, 16, u64); q != h->req + 8 && n < 99; q = AT(q, 8, u64)) n++; return n; }
/* a bone of one of his pictures: the name as his scripts have it */
/* a player's body (gear 0) or what he carries: its nodes are those his own script names (ModelDesc.setNodeName) */
static Pic fpic[2]; static HX *fx_player(Obj *o, int *g) { for (int i = 1; i < 4; i++) if (hxs[i].on) { if (o == hxs[i].me) { *g = 0; return &hxs[i]; } if (o == &hxs[i].gear[1]) { *g = 1; return &hxs[i]; } } return 0; }
static const char *fx_bone(Obj *o, int i) { int g; HX *h = fx_player(o, &g); if (h) { const char *n = g ? i >= 0 && i < 8 ? h->gnode[i] : 0 : i >= 0 && i < 20 ? h->node[i] : 0; return n && n[0] ? n : "TopL"; }
#ifdef SA_BOSS
    { const char *n = i >= 0 ? node_name((Node){o, i, 0}) : 0; if (n) return n; }
#endif
    static const char *W[] = {"TopL", "ControlL_P", "RootJ", "C_BodyToLeg_P", "C_BodyRotJ", "C_Body1J", "C_Body2J", "C_MouthJ", "R_EyeRootJ", "R_EyeTopJ", "R_EyeBottomJ", "L_EyeRootJ", "L_EyeTopJ", "L_EyeBottomJ"}; return o == whispy && i >= 0 && i < 14 ? W[i] : has(o->type, "Waddledee") && i >= 0 && i < 2 ? i ? "RShoulderJ" : "RHaveL" : "TopL"; }
/* the bone as the engine's own Model.SetNode looks it up: {model, number}; a name the model does not have means its root, as there */
static Pic *gear_pic(Obj *by, int no);
static int fx_node_(Ctx *c, Pic *p, const char *bone, u64 *ref) { if (!p || !p->id || !p->model || p->bad || !AT(p->model, 104, u64)) return 0; ref[0] = xraw(c, X_NODE, p->model + 48, P(bone), &ref[1]); ref[1] &= 0xffffffff; if (ref[0]) return 1; ref[0] = p->model + 48; ref[1] = 0; return 2; }
#ifdef SA_BOSS
static u64 gm_shown_as(void *g);      /* boss_pic.c: the picture of a model of the room */
#else
#define gm_shown_as(g) 0ull
#endif
static int fx_node(Ctx *c, Obj *o, const char *bone, u64 *ref) { if (o->gmod && !(o >= pool_o && o < pool_o + 96 && pic[o - pool_o].id == o->id && pic[o - pool_o].model)) { u64 md = gm_shown_as(o->gmod); if (!md || !AT(md, 104, u64)) return 0; ref[0] = xraw(c, X_NODE, md + 48, P(bone), &ref[1]); ref[1] &= 0xffffffff; if (ref[0]) return 1; ref[0] = md + 48; ref[1] = 0; return 2; } int i = (int)(o - pool_o), g; HX *h = fx_player(o, &g); u64 md = h && h == &hxs[1] ? fpic[g].model : 0; if (h) { if (!md || fpic[g].bad || !AT(md, 104, u64)) return 0; } else if (i < 0 || i >= 96 || pic[i].id != o->id || !pic[i].model || pic[i].bad || !AT(pic[i].model, 104, u64)) return 0; if (!h) md = pic[i].model; ref[0] = xraw(c, X_NODE, md + 48, P(bone), &ref[1]); ref[1] &= 0xffffffff; if (ref[0]) return 1; ref[0] = md + 48; ref[1] = 0; return 2; }
static V3 fx_place(const u64 *ref) { u64 m = peek(peek(ref[0] + 248) + 32) + 64 * ref[1] + 48; u64 xy = peek(m), z = peek(m + 8); f32 v[4]; m_cpy(v, &xy, 8); m_cpy(v + 2, &z, 8); return (V3){v[0] + OX, v[1] + OY, v[2]}; }
/* Star Allies' switch "once" (sa 2df20): the effect is put at the bone when it starts and does not follow it afterwards. Deluxe has the same switch on its effect object, set by
   Eft.StdRequestor.ConstraintAway (7471e0) for all of a requestor's effects; here only the one just started */
static void fx_away(Hold *h) { u64 q = AT(h->req, 8, u64); if (q == h->req + 8 || !q) return; u64 e = AT(q, 24, u64); if (!e || !AT(e, 185, u8)) return; if (AT(e, 0, u64)) AT(AT(e, 0, u64), 453, u8) = 1; if (AT(e, 8, u64)) AT(AT(e, 8, u64), 4692, u8) = 1; }
/* Eft.StdRequestor.ChangePtclEmitterColor0 and 1 (747628, 7476dc): every effect this holder has running takes the colour */
static void fx_tint(Ctx *c, Hold *h, int k, const f32 *rgba) { for (u64 q = AT(h->req, 16, u64), n = 0; q && q != h->req + 8 && n < 64; q = AT(q, 8, u64), n++) { u64 e = AT(q, 24, u64), z = e ? AT(e, 0, u64) : 0; if (!z || !AT(z, 449, u8) || !AT(z, 0, u64) || AT(z, 8, u32) != AT(AT(z, 0, u64), 84, u32)) continue; int m = 0; for (u64 p = AT(AT(z, 0, u64), 384, u64); p && m < 64; p = AT(p, 136, u64), m++) m_cpy((void *)(p + 1296 + 16 * (u64)k), rgba, 16); static int told; if (told++ < 12) api->log("fx: %d colour %d of an effect set: %d emitters\n", frames_, k, m); } }      /* nn::vfx EmitterSet: its emitters from 384 on, one after the other at 136 (4751f8, 47521c) */
#ifdef ALL_DUMP      /* test only: how the effects that are given a direction stand in the running game */
static struct { u64 z; int id, age; f32 ax[9]; char who[24]; int right, model; } td_[24];
static void turned_note(Hold *h, FxReq *q) { u64 l = AT(h->req, 8, u64), e = l != h->req + 8 && l ? AT(l, 24, u64) : 0, z = e ? AT(e, 0, u64) : 0; if (!q->turned || !z) return; static int at; int k = at++ % 24; td_[k].z = z; td_[k].model = AT(e, 8, u64) != 0; td_[k].id = q->id; td_[k].age = 0; m_cpy(td_[k].ax, q->axis, 36); td_[k].right = q->o ? q->o->right : -1; int n = q->o ? s_len(q->o->type) : 0; cp(td_[k].who, q->o ? q->o->type + (n > 23 ? n - 23 : 0) : "-", 24); }
static void turned_log(void) { static int said; for (int k = 0; k < 24; k++) { u64 z = td_[k].z; if (!z || !AT(z, 449, u8) || ++td_[k].age > 13) { td_[k].z = 0; continue; } if (td_[k].age != 3 && td_[k].age != 12) continue; if (said++ > 400) return; f32 *m = &AT(z, 304, f32), *a = td_[k].ax;
    api->log("turned: %d effect %d of %s right %d age %d asked front %d %d %d up %d %d %d left %d %d %d game %d %d %d  %d %d %d  %d %d %d parent %d model %d\n", frames_, td_[k].id, td_[k].who, td_[k].right, td_[k].age, m_(a[0]), m_(a[1]), m_(a[2]), m_(a[3]), m_(a[4]), m_(a[5]), m_(a[6]), m_(a[7]), m_(a[8]), m_(m[0]), m_(m[1]), m_(m[2]), m_(m[3]), m_(m[4]), m_(m[5]), m_(m[6]), m_(m[7]), m_(m[8]), AT(z, 376, u64) != 0, td_[k].model); } }
#endif
#ifdef ALL_DUMP
#define TNOTE(h, q) turned_note(h, q)
#else
#define TNOTE(h, q) (void)0
#endif
#ifdef ALL_DUMP      /* test only: the effects drawn as models: how long each one plays */
static struct { u64 req, e, p; int id, from; } pl_[24]; static void poly_note(Hold *h, FxReq *q) { static int at; u64 l = AT(h->req, 8, u64), e = l != h->req + 8 && l ? AT(l, 24, u64) : 0; int k = at++ % 24; pl_[k].req = h->req; pl_[k].e = e; pl_[k].p = e ? AT(e, 8, u64) : 0; pl_[k].id = q->id; pl_[k].from = frames_; V3 z = q->tr ? ((FxMove *)q->tr)->scale : (V3){q->scale, 0, 0}; api->log("poly: %d effect %d starts, holder %d, model %d, %d playing, at %d %d, size %d\n", frames_, q->id, q->holder, e && AT(e, 8, u64), fx_count(h), m_(q->at.x), m_(q->at.y), m_(z.x)); }
static void poly_log(void) { for (int k = 0; k < 24; k++) if (pl_[k].id) { int on = 0; for (u64 q = AT(pl_[k].req, 16, u64), n = 0; q && q != pl_[k].req + 8 && n < 64; q = AT(q, 8, u64), n++) if (AT(q, 24, u64) == pl_[k].e && AT(pl_[k].e, 8, u64) == pl_[k].p) on = 1; if (!on) { api->log("poly: %d effect %d over after %d frames\n", frames_, pl_[k].id, frames_ - pl_[k].from); pl_[k].id = 0; } } }
#define PNOTE(h, q) poly_note(h, q)
#else
#define PNOTE(h, q) (void)0
#endif
/* Things without a picture (a fighter's punch and balls: no ModelDesc in his program, all that is seen of them is their effect on the root of an empty model). Here they have no model to follow, so the
   effect rides on an Eft.Transform (StdRequestor.RequestT, 746e48; made as 747aa4 makes it) that is put where that root is, turned and as big, on every frame: Deluxe reads it anew each time (838e00).
   A request's own direction, size and offset count within it */
static int ride_free(Ride *r) { return !r->m.self || (!r->obj && r->m.list[0] == P(&r->m) + 8); }
static void ride_put(Ride *r, Obj *o) {
    V3 e[3], at_ = {o->pos.x + o->view_off.x, o->pos.y + o->view_off.y, o->pos.z + o->view_off.z}; sa_seen(o, e); f32 k = o->scale * o->scale_base * o->scale_model * o->scale_state * r->sc;
    M34 b; Gear *hg = r->w && r->no >= 0 ? gear_nth(o, r->no) : 0; if (hg ? node_mtx((Node){&hg->o, -1, r->w}, &b) : r->w && r->no < 0 && node_mtx((Node){o, -1, r->w}, &b)) { f32 z = 0; for (int j = 0; j < 3; j++) { f32 l = sq(b.m[0][j] * b.m[0][j] + b.m[1][j] * b.m[1][j] + b.m[2][j] * b.m[2][j]), y = l > 1e-5f ? 1 / l : 0; e[j] = (V3){b.m[0][j] * y, b.m[1][j] * y, b.m[2][j] * y}; z = l; } k = z * r->sc; at_ = (V3){b.m[0][3], b.m[1][3], b.m[2][3]}; }      /* on one of its bones: it has a skeleton though nothing to see */
    V3 f = {r->off.x * k, r->off.y * k, r->off.z * k};
    for (int i = 0; i < 3; i++) { f32 *a = r->ax + 3 * i; r->m.axis[3 * i] = a[0] * e[0].x + a[1] * e[1].x + a[2] * e[2].x; r->m.axis[3 * i + 1] = a[0] * e[0].y + a[1] * e[1].y + a[2] * e[2].y; r->m.axis[3 * i + 2] = a[0] * e[0].z + a[1] * e[1].z + a[2] * e[2].z; }
    r->m.pos = (V3){at_.x - OX + f.x * e[0].x + f.y * e[1].x + f.z * e[2].x, at_.y - OY + f.x * e[0].y + f.y * e[1].y + f.z * e[2].y, at_.z + f.x * e[0].z + f.y * e[1].z + f.z * e[2].z}; r->m.scale = (V3){k, k, k}; }
static Ride *ride_for(FxReq *q) { Obj *o = q->o; int i = (int)(o - pool_o); if (q->node == -2 || !o || i < 0 || i >= 96 || pic[i].id != o->id) return 0; if (q->node <= -5) { Pic *g = nskel && q->name ? gear_pic(o, -5 - q->node) : 0; if (!g || !g->bad) return 0; } else if (!pic[i].bad) return 0;
    for (int k = 0; k < NRIDE; k++) if (ride_free(&ride[k])) { Ride *r = &ride[k]; ride_new(r); r->obj = o->id; const char *bn = !nskel ? 0 : q->name && q->name[0] ? q->name : q->node >= 0 ? node_name((Node){o, q->node, 0}) : 0;
        r->w = bn ? bone_w(bn) : 0; r->no = q->node <= -5 ? -5 - q->node : -1;      /* -1: a bone of its own. By name, for 0 is a bone like the others (Kracko.Beam.NodeKind: BeamA1L) and an animation's effect has only the name (King Dedede's torn clothes, on a model that is bones only) */
        r->off = q->off; r->sc = 1; m_cpy(r->ax, q->turned ? q->axis : fx_straight, 36); ride_put(r, o); return r; } return 0; }
static void rides(void) { for (int k = 0; k < NRIDE; k++) { Ride *r = &ride[k]; if (!r->obj) continue; Obj *o = 0; for (int i = 0; i < 96 && !o; i++) if (pool_o[i].live && pool_o[i].id == r->obj) o = &pool_o[i]; if (o) ride_put(r, o); else r->obj = 0;      /* gone: what still fades out stays there */
#ifdef ALL_DUMP
        static int said; u64 x = r->m.list[1]; if (o && said < 200 && x != P(&r->m) + 8) { said++; api->log("ride: %d %s right %d at %d %d axis front %d %d %d left %d %d %d\n", frames_, o->type + 15, o->right, m_(o->pos.x), m_(o->pos.y), m_(r->m.axis[0]), m_(r->m.axis[1]), m_(r->m.axis[2]), m_(r->m.axis[6]), m_(r->m.axis[7]), m_(r->m.axis[8])); }
#endif
    } }
#ifdef ALL_DUMP
#define RNOTE(h, q, r) do { FxReq q_ = *(q); q_.turned = 1; m_cpy(q_.axis, (r)->m.axis, 36); turned_note(h, &q_); } while (0)
#else
#define RNOTE(h, q, r) (void)0
#endif
static void fx_start(Ctx *c, FxReq *q) {
    Ride *rd = 0; if (q->holder == 32 && !q->tr) q->tr = tempt_tr(q);
    Hold *h = fx_hold(c, fx_key(q->by ? q->by : q->o), q->holder, 1); int n = 0, on = 0; V3 bp = q->at; if (!h) { api->log("fx: no holder left\n"); return; }
    for (int t = 0, kd; t < NTAB + NPOLY; t++) if ((kd = fx_match(t, q)) >= 0) {
        static FxOpt o; o = (FxOpt){q->off, {0}, q->scale, q->ahead, 1}; m_cpy(o.axis, q->turned ? q->axis : fx_straight, 36); static V3 at; static u64 ref[2]; at = (V3){q->at.x - OX, q->at.y - OY, q->at.z}; n++;
        const char *b = q->name && q->name[0] ? q->name : q->o ? fx_bone(q->o, q->node) : "TopL";
        if (q->node != -2 && q->o && (on = q->node <= -5 ? fx_node_(c, gear_pic(q->o, -5 - q->node), b, ref) : fx_node(c, q->o, b, ref))) bp = fx_place(ref), xcall(c, X_N, 4, (u64[]){h->req, (u64)kd, P(ref), P(&o)}), q->once ? fx_away(h) : (void)0, TNOTE(h, q);
        else if (q->tr) { FxMove *m = q->tr; on = 1; bp = (V3){m->pos.x + OX, m->pos.y + OY, m->pos.z}; xcall(c, X_T, 4, (u64[]){h->req, (u64)kd, P(m), P(&o)}); }
        else if (rd || (rd = ride_for(q))) { on = 1; bp = (V3){rd->m.pos.x + OX, rd->m.pos.y + OY, rd->m.pos.z}; xcall(c, X_T, 4, (u64[]){h->req, (u64)kd, P(&rd->m), (o.off = (V3){0, 0, 0}, P(&o))}); RNOTE(h, q, rd); }
        else { if (q->loc && q->o) at = (V3){q->o->pos.x + q->at.x - OX, q->o->pos.y + q->at.y - OY, q->o->pos.z + q->at.z}; xcall(c, X_P, 4, (u64[]){h->req, (u64)kd, P(&at), P(&o)}); TNOTE(h, q); }
    }
    for (int k = 0; k < 2; k++) if (q->tint >> k & 1) fx_tint(c, h, k, q->col[k]);
    if (h->ratio != 1) xcall(c, X_RATIO, 2, (u64[]){h->req, fl(h->ratio)});
    static int miss[32], nm; if (!n) { for (int i = 0; i < nm; i++) if (miss[i] == q->id) return; if (nm < 32) miss[nm++] = q->id, api->log("fx: %d asked for but not there: effect %d %s of %s\n", frames_, q->id, q->set ? q->set : "", q->o ? q->o->type + 15 : "-"); }
    if (q->id >= 2150 && n) PNOTE(h, q);
    if (fx_said++ < 120) api->log("fx: %d effect %d %s of %s on %s (%s) at %d %d: %d parts, %d playing\n", frames_, q->id, q->set ? q->set : "", q->o ? q->o->type + 15 : "-", q->tr ? "a transform" : q->node == -2 ? "a place" : q->name && q->name[0] ? q->name : q->o ? fx_bone(q->o, q->node) : "?", q->once && on ? "placed once" : on == 1 ? "follows" : on == 2 ? "follows the root" : "fixed", m_(bp.x), m_(bp.y), n, fx_count(h));
}
/* every frame, after his pictures are in place */
/* what he asks for through effect().state() belongs to the state he is in: his leaves (861) and his vacuum (863) have no end of their own in the file and no script stops them; they stop coming when the state changes */
static void fx_states(Ctx *c) {
    for (int i = 0; i < NHOLD; i++) { Hold *h = &hold_[i]; if (!h->live || h->holder != 1 || !h->obj) continue; Obj *o = 0; for (int k = 0; k < 96 && !o; k++) if (pool_o[k].live && pool_o[k].id == h->obj) o = &pool_o[k]; if (!o) continue;
        if (h->cur >= 0 && (h->cur != o->cur || (u64)o->state_age < h->age) && !fx_empty(h)) { int n = fx_count(h); xcall(c, X_RELEASE, 1, (u64[]){h->req}); if (fx_said < 400) fx_said++, api->log("fx: %d state of %s changed, %d effects let go\n", frames_, o->type + 15, n); }
        h->cur = o->cur; h->age = (u64)o->state_age; } }
static void fx_step(Ctx *c) {
#ifdef ALL_DUMP
    if (fx_ok) turned_log(), poly_log();
#endif
#ifdef FX_WHERE                                                                                    /* test: where each running effect of his animations is */
    if (fx_ok && frames_ % 25 == 0 && frames_ > 100 && frames_ < 1000) for (int i = 0; i < NHOLD; i++) { Hold *h = &hold_[i]; if (!h->live || (h->holder != 10 && h->holder != 1)) continue; int k = 0; for (u64 q = AT(h->req, 16, u64); q != h->req + 8 && k < 9; q = AT(q, 8, u64), k++) { u64 e = AT(q, 24, u64), z = e ? AT(e, 0, u64) : 0; if (!z) continue;
        api->log("fxat: %d holder %d number %d kind %d away %d faded %d: %d %d %d %d %d %d\n", frames_, h->holder, k, AT(z, 24, int), AT(z, 453, u8), AT(z, 452, u8), m_(AT(z, 420, f32)), m_(AT(z, 424, f32)), m_(AT(z, 428, f32)), m_(AT(z, 384, f32)), m_(AT(z, 388, f32)), m_(AT(z, 392, f32))); } }
#endif
    rides(); if (fx_ok) fx_states(c);
    if (fx_ok) for (int i = 0; i < nfx; i++) { FxReq *q = &fxq[i]; if (q->what == 1) {
#ifndef FX_OFF                                                                                     /* test: everything loaded, nothing shown, to compare pictures */
            fx_start(c, q);
#endif
            continue; }
        Hold *h = fx_hold(c, fx_key(q->by ? q->by : q->o), q->holder, q->what > 3); if (!h) continue;
#ifdef ALL_DUMP
        { static int said; if ((q->what == 2 || q->what == 3) && !fx_empty(h) && said++ < 200) api->log("fxend: %d holder %d of %s, %d effects %s\n", frames_, q->holder, q->by ? q->by->type + 15 : "-", fx_count(h), q->what == 3 ? "gone at once" : q->once ? "left where they are and let go" : "let go"); }
#endif
        if (q->what == 2) { if (q->once) xcall(c, X_AWAY, 1, (u64[]){h->req}); xcall(c, X_RELEASE, 1, (u64[]){h->req}); }      /* a new animation: what the last one started is left where it is, then let go (sa 18cc3c); a new state only lets go (18cc14) */
        else if (q->what == 11) xcall(c, X_AWAY, 1, (u64[]){h->req});
        else if (q->what == 3) xcall(c, X_VANISH, 1, (u64[]){h->req});
        else if (q->what == 8) { static char key[64]; static f32 v[4]; cp(key, q->name, 64); m_cpy(v, q->col[0], 16); xcall(c, X_PARAM, 3, (u64[]){h->req, P(key), P(v)}); static int told; if (told++ < 6) api->log("fx: %d %s of an effect's model is %d %d %d %d\n", frames_, key, m_(v[0]), m_(v[1]), m_(v[2]), m_(v[3])); }
        else if (q->what == 9) xcall(c, X_GAP, 2, (u64[]){h->req, fl(q->scale)});
        else if (q->what == 10) { static struct { u64 req; char key[32]; } py; py.req = h->req; static V3 s; s = q->at; xcall(c, X_PSIZE, 2, (u64[]){P(&py), P(&s)}); }
        else if (q->what == 12) { static struct { u64 req; char key[32]; } pc; pc.req = h->req; static f32 v[4]; m_cpy(v, q->col[0], 16); xcall(c, X_COLOR, 2, (u64[]){P(&pc), P(v)}); }
        else if (q->what == 14) { u8 later = AT(h->req, 76, u8); xcall(c, X_SEEN, 2, (u64[]){h->req, (u64)(q->id != 0)}); AT(h->req, 76, u8) = later; }      /* only those that run now (sa 33e20); Deluxe would keep it for the next ones as well */
        else if (q->what == 15) { u64 l = q->id < 0 ? fx_layer : fx_layer_of(q->id); if (l) { h->layer = q->id >= 0; xcall(c, X_LAYER, 2, (u64[]){h->req, l}); static int told; if (told++ < 60) api->log("fx: %d holder %d of %s is drawn on layer %d\n", frames_, q->holder, q->by ? q->by->type + 15 : "-", q->id); } }
        else if (q->what == 13) xcall(c, X_LIFE, 2, (u64[]){h->req, fl(q->scale)});
        else if (q->what == 6 || q->what == 7) fx_tint(c, h, q->what - 6, q->col[q->what - 6]);
        else if (q->what == 5) { h->ratio = q->scale; xcall(c, X_RATIO, 2, (u64[]){h->req, fl(h->ratio)}); }
        else if (q->what == 4) { static struct { u64 req; char key[32]; } px; px.req = h->req; static V3 s; s = q->at; xcall(c, X_PSCALE, 2, (u64[]){P(&px), P(&s)}); } }
    nfx = 0; if (!fx_ok) return;
    for (int i = 0; i < NHOLD; i++) { Hold *h = &hold_[i]; if (!h->live) continue; if (!fx_there(h->obj)) { xcall(c, X_RELEASE, 1, (u64[]){h->req}); h->live = 0; } }      /* who asked is gone: it fades out */
}
