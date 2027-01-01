NativeFn vm_nat(const char *);
/* What Star Allies' other bosses ask the engine for that Whispy Woods never did. Read from its program (addresses in the notes); included by sa_host.c */
/* whom he goes for (sa 1a531c to 1a5f20): a count for every player, raised by the harm they do. Two lists: the one that is counted, and the one asked, which fix() copies over, highest first */
typedef struct { f32 v; int id, used; } HateRow; typedef struct { int of, on, top; HateRow now[5], work[5]; } Hate; static Hate hates[96];
static Hate *hate(Obj *o) { Hate *h = &hates[(o - pool_o) % 96]; if (h->of != o->id) { m_set(h, 0, sizeof *h); h->of = o->id; } return h; }
static int hate_out(int i) { return i < 0 || i >= nhero || !heroes[i].live; }
static HateRow *hate_row(Hate *h, int id) { h->on = 1; for (int i = 0; i < 5; i++) if (h->work[i].used && h->work[i].id == id) return &h->work[i]; for (int i = 0; i < 5; i++) if (!h->work[i].used) { h->work[i] = (HateRow){0, id, 1}; return &h->work[i]; } return 0; }
static void hate_tidy(Hate *h) { if (!h->on) return; for (int i = 0; i < 5; i++) if (h->work[i].used) { if (hate_out(h->work[i].id)) h->work[i] = (HateRow){0}; else if (heroes[h->work[i].id].hp <= 0) h->work[i].v = 0; } for (int i = 0; i < nhero; i++) if (!hate_out(i)) hate_row(h, i); }
static int hate_seen(int i) { if (hate_out(i) || heroes[i].hp <= 0) return 0; V3 p = heroes[i].pos; return p.x >= W.view.lo.x && p.x <= W.view.hi.x && p.y >= W.view.lo.y && p.y <= W.view.hi.y; }
static int hate_most(Hate *h) { int best = -1; f32 v = -1; if (hate_seen(h->top)) { best = h->top; for (int i = 0; i < 5; i++) if (h->now[i].used && h->now[i].id == h->top) { v = h->now[i].v; break; } } for (int i = 0; i < 5; i++) if (hate_seen(h->now[i].id)) { if (h->now[i].v > v) return h->now[i].id; break; } return best < 0 ? 0 : best; }
NAT("Scn.Step.CharaUtil.HateCtrl.add(int,float)") { int i = a[1].i; if (hate_out(i)) return; Hate *h = hate(O(0)); if (!h->on) { h->on = 1; hate_tidy(h); } HateRow *r = hate_row(h, i); if (r) r->v += a[2].f; }
NAT("Scn.Step.CharaUtil.HateCtrl.subTop(float)") { Hate *h = hate(O(0)); int i = hate_most(h); if (hate_out(i)) return; HateRow *r = hate_row(h, i); if (r) r->v = r->v > a[1].f ? r->v - a[1].f : 0; }
NAT("Scn.Step.CharaUtil.HateCtrl.fix()") { Hate *h = hate(O(0)); if (!h->on) return; hate_tidy(h); for (int i = 1; i < 5; i++) for (int k = i; k && h->work[k].v > h->work[k - 1].v; k--) { HateRow t = h->work[k]; h->work[k] = h->work[k - 1]; h->work[k - 1] = t; } m_cpy(h->now, h->work, sizeof h->now); }
NAT("Scn.Step.CharaUtil.HateCtrl.shiftSearchTop()") { Hate *h = hate(O(0)); int at = -1; for (int i = 0; i < 5; i++) if (h->now[i].v > 0 || h->work[i].v > 0) return; for (int i = 0; i < 5; i++) if (h->work[i].used && h->work[i].id == h->top) { at = i; break; } for (int k = 1; k <= 5; k++) { int i = (at + k) % 5; if (h->work[i].used) { h->top = h->work[i].id; return; } } }
NAT("Scn.Step.CharaUtil.HateCtrl.getMostHatedHero()") { hp_ptr(a, hate_most(hate(O(1)))); }

/* Scn.Step.Gimmick: things of a room that are scripts of their own (Kracko's rain, 14 of them know the bosses). The game keeps one script Manager; every kind has a Master in it that steps its objects.
   A BasicObjSet is a place with a body and a model: here one of the pool's objects (gim = 1) with the model beside it */
typedef struct { int live, seen, group; char path[96], motion[96], entry[48], anim[96], was[96], sub[64]; f32 was_frame, blend, age, sframe, slen; int sloop, son; f32 frame, rate, len; int loop, end, looped, visible, changed; int gen, many; V3 scale, trans, mscale; f32 m[3][4]; int own; f32 (*inst)[12]; int ninst, cap, mem; Obj *of; const char *no_mesh[NMESH]; } GModel;
#ifndef NGM
#define NGM 900
#endif
GModel gmodels[NGM]; static Obj *gim_last; typedef struct { const char *path, *entry, *motion; int coll, hits, attacks; } GDesc; enum { ROOM_MEM = 0x4000 /* BasicObjSetDesc.Create (sa 1ea5ec) */ };
static int is_gm(void *p) { return (u8 *)p >= (u8 *)gmodels && (u8 *)p < (u8 *)(gmodels + NGM); } static f32 *gm_place(void *p) { return &((GModel *)p)->m[0][0]; } static const char **hidden_of(Obj *o) { return is_gm(o) ? ((GModel *)o)->no_mesh : o->no_mesh; }
#define GM(i) ((GModel *)a[i].p)
static void m34_unit(f32 m[3][4]) { m_set(m, 0, 48); m[0][0] = m[1][1] = m[2][2] = 1; }
/* mem: the room for one animation that is being played (Gimmick.Model.New's second number: G3D.HeavyModelRecipe.animWorkMemSizePerSlot). Where an animation does not fit, Deluxe does not play it at all: Void's colossus stood stiff */
static GModel *gm_new(const char *path, const char *entry, const char *motion, int cap, int mem) {
    GModel *g = 0; for (int i = 0; i < NGM; i++) if (!gmodels[i].live) { g = &gmodels[i]; break; } if (!g) { vm_logf("no room for one more model: %s", path); vm_errors++; g = &gmodels[NGM - 1]; }
    f32 (*was)[12] = g->inst; int c = g->cap; m_set(g, 0, sizeof *g); mat_forget((Obj *)g); g->inst = was; g->cap = c; g->live = 1; { static int gen; g->gen = ++gen; g->many = cap > 0; } cp(g->path, path, 96); cp(g->motion, motion && *motion ? motion : path, 96); cp(g->entry, entry && *entry ? entry : "TopL", 48); g->mem = mem; g->rate = 1; g->visible = 1; g->scale = g->mscale = (V3){1, 1, 1}; m34_unit(g->m); g->own = 1;
    if (cap > g->cap) { if (g->inst) vm_free(g->inst); g->inst = vm_alloc(48 * cap); g->cap = cap; } return g; }
/* the animation by name: a skeletal one or one of the materials alone, whichever the file has */
static AnimInfo *gm_find(GModel *g, const char *file, const char *n) { for (int i = 0; i < nai; i++) if (s_eq(ai[i].name, n) && (file ? s_eq(ai[i].path, file) : s_eq(ai[i].path, g->motion) || s_eq(ai[i].path, g->path))) return &ai[i]; return 0; }
/* out of another file than his own (1ef02c, 1ef010): the tools have put a scene's animations beside his own as <the scene's folder>:<name> */
static void gm_effects(GModel *g, f32 from, f32 to), gm_effects_end(GModel *g, int what);      /* the effects its animations start by themselves (sa_host2.c) */
static void gm_play_(GModel *g, const char *file, const char *n, f32 blend) { gm_effects_end(g, 2); cp(g->was, g->anim, 96); g->was_frame = g->frame; g->blend = blend; g->age = 0; if (file && (s_eq(file, g->motion) || s_eq(file, g->path))) file = 0; AnimInfo *any = gm_find(g, file, n);
    if (file) { int e = s_len(file), b; while (e && file[e] != '/') e--; b = e; while (b && file[b - 1] != '/') b--; char f[96]; cp(f, file + b, e - b + 1 < 96 ? e - b + 1 : 96); cat(g->anim, f, ":", 96); cat(g->anim, g->anim, n, 96); } else cp(g->anim, n, 96);
    g->frame = 0; g->end = g->looped = 0; g->rate = 1; g->changed++; g->len = 1; g->loop = 0; if (any) g->len = any->len, g->loop = any->loop; else vm_logf("animation length not known: %s %s", file ? file : g->motion, n); }
static void gm_play(GModel *g, const char *n) { gm_play_(g, 0, n, 0); }
/* as the engine asks (271a9c): never with a looping one, also true before the first animation (the length is 0 then, 4d128) */
static int gm_ended(GModel *g) { return !g->loop && (g->rate > 0 ? g->len <= g->frame : g->rate < 0 ? g->frame <= 0 : 0); }
static void gm_step(GModel *g) { g->age += 1; if (g->son && g->sframe < g->slen) { g->sframe += 1; if (g->sloop) while (g->slen > 0 && g->sframe >= g->slen) g->sframe -= g->slen; else if (g->sframe > g->slen) g->sframe = g->slen; } if (!g->anim[0] || g->end) return; if (g->rate > 0) gm_effects(g, g->frame, g->frame + g->rate); g->looped = 0; g->frame += g->rate; if (g->rate < 0) { if (g->frame < 0) { if (g->loop) { g->looped = 1; while (g->len > 0 && g->frame < 0) g->frame += g->len; } else g->frame = 0, g->end = 1; } return; } if (g->frame < g->len) return; if (g->loop) { g->looped = 1; while (g->len > 0 && g->frame >= g->len) g->frame -= g->len; } else g->frame = g->len, g->end = 1; }
#define GK(n) "Scn.Step.Gimmick." n
NAT(GK("BasicObjSetDesc.Create()")) { m_set(a[0].p, 0, sizeof(GDesc)); }
#define DS ((GDesc *)a[0].p)
/* 1ea660: one name is the file of both the model and its motions; the second name is the entry in it, a third the motions' file */
NAT(GK("BasicObjSetDesc.useModel(string)")) { DS->path = DS->motion = a[1].p; } NAT(GK("BasicObjSetDesc.useModel(string,string)")) { DS->path = DS->motion = a[1].p; DS->entry = a[2].p; } NAT(GK("BasicObjSetDesc.useModel(string,string,int)")) { DS->path = DS->motion = a[1].p; DS->entry = a[2].p; } NAT(GK("BasicObjSetDesc.useModel(string,string,string)")) { DS->path = a[1].p; DS->entry = a[2].p; DS->motion = a[3].p; }
NAT(GK("BasicObjSetDesc.useObjColl()")) { DS->coll = 1; } NAT(GK("BasicObjSetDesc.useObjColl(int,int,int)")) { DS->coll = 1; DS->hits = a[2].i; DS->attacks = a[3].i; } NAT(GK("BasicObjSetDesc.useObjColl(int,int,int,bool)")) { DS->coll = 1; DS->hits = a[2].i; DS->attacks = a[3].i; } NONE(GK("BasicObjSetDesc.useNodeLocalMatrix()")) NAT(GK("BasicObjSetDesc.useObjColl(int,int,int,int,bool)")) { DS->coll = 1; DS->hits = a[2].i; DS->attacks = a[3].i; } NONE(GK("BasicObjSetDesc.useHitPoint()"))
/* 245e2c, 245e50: a place of the map in sixteenths */
NAT("Scn.Step.MaproPos.FromWorldPos(const ref Hel.Vector2)") { V2 p = *(V2 *)a[1].p; ((i32 *)a[0].p)[0] = (i32)(p.x * 16); ((i32 *)a[0].p)[1] = (i32)(p.y * 16); } NAT("Scn.Step.MaproPos.this(int,int)") { ((i32 *)a[0].p)[0] = a[1].i; ((i32 *)a[0].p)[1] = a[2].i; } NAT("Scn.Step.MaproPos.toWorldPos()const") { i32 *p = a[1].p; *(V2 *)a[0].p = (V2){p[0] / 16.f, p[1] / 16.f}; }
NAT("Mint.ManagedRawptr.Generic(register)") { a[0] = a[3]; } NONE("Mint.ManagedRawptr._reset()")
NAT(GK("BasicObjSet.New(Scn.Step.Component,const ref Scn.Step.MaproPos,const ref Scn.Step.Gimmick.BasicObjSetDesc)")) { i32 *p = a[2].p; GDesc *d = a[3].p; Obj *o = 0; for (int i = 95; i >= 0; i--) if (!pool_o[i].live) { o = &pool_o[i]; break; } if (!o) { vm_logf("no room for a thing of the room"); vm_errors++; a[0].u = 0; return; }
    Fiber *s = o->sf, *b = o->bf, *sh = o->shf, *ff = o->flash.f; mat_forget(o); m_set(o, 0, sizeof *o); o->sf = s; o->bf = b; o->shf = sh; o->flash.f = ff; if (s) s->live = 0; if (b) b->live = 0; if (sh) sh->live = 0; o->live = o->gim = 1; o->id = ++next_id; if (!gim_last || !gim_last->live) gim_last = o; cp(o->type, vm_from, 96); o->pos = o->base = (V3){p[0] / 16.f, p[1] / 16.f, 0}; o->hp = o->hp_max = 1; o->scale = o->scale_base = o->scale_model = o->scale_state = 1; o->rate = 1; o->visible = 1; o->body_hits = o->body_attacks = d->coll; o->no_body = 1; o->signal = 0xffffffffu; o->team = 9; o->anim_len = 1; o->dead_quake = -1; o->eye_rate = 1;
    for (int i = 0; i < 10; i++) o->fx[i] = (Fx){o, i < 4 ? i : 46 + i}; if (d->path) { o->gmod = gm_new(d->path, d->entry, d->motion, 0, ROOM_MEM); ((GModel *)o->gmod)->of = o; } a[0].p = o; }
#define GO(n) SELF(GK("BasicObjSet.") n)
GO("location()") GO("location()const") GO("objColl()") GO("stop()") GO("random()") GO("culling()") GO("soundSE()") GO("move()") GO("hitStop()") GO("hitPoint()") GO("shake()") NAT(GK("BasicObjSet.comp()")) { gim_last = O(1); a[0].p = &W; }
NAT(GK("BasicObjSet.model()")) { a[0].p = O(1)->gmod; } NAT(GK("BasicObjSet.model()const")) { a[0].p = O(1)->gmod; }
NAT(GK("BasicObjSet.effect()")) { a[0].p = &O(1)->fx[0]; }
NAT(GK("BasicObjSet.isNeedUpdate()const")) RI(1)      /* only a thing that is set to rest off the picture is not (useUpdateOnlyInScreen) */ NAT(GK("Stop.isObjStopped()const")) RI(0) NAT(GK("BasicObjSet.isInScreen()const")) { V3 p = O(1)->pos; RI(p.x > W.view.lo.x - 1 && p.x < W.view.hi.x + 1 && p.y > W.view.lo.y - 1 && p.y < W.view.hi.y + 1) }
NAT(GK("BasicObjSet.procAnim()")) { if (O(0)->gmod) gm_step(O(0)->gmod); } NAT(GK("BasicObjSet.procMove()")) { Obj *o = O(0); GModel *g = o->gmod; if (g) { m34_unit(g->m); g->m[0][3] = o->pos.x; g->m[1][3] = o->pos.y; g->m[2][3] = o->pos.z; } }
NONE(GK("BasicObjSet.procMoveLand()")) NONE("GObj.Location.updatePrevPos()") NAT("Scn.Step.CharaUtil.Culling.setIsValid(bool)") { O(0)->nocull = !(a[1].w & 1); } NAT("Scn.Step.CharaUtil.Culling.isValid()const") RI(!O(1)->nocull) NAT("Scn.Step.CharaUtil.Culling.setTargetRect(const ref Hel.Geo.Aabb2)") { O(0)->crect = *(Box2 *)a[1].p; }
NAT("Scn.Step.CharaUtil.Culling.targetRect()const") { *(Box2 *)a[0].p = O(1)->crect; } NAT("Scn.Step.CharaUtil.Culling.DefaultTargetRect()") { *(Box2 *)a[0].p = (Box2){{-3, -3}, {3, 3}}; } NAT("Scn.Step.CharaUtil.Culling.chkCulling()const") RI(culled(O(1)))
SELF("Scn.Step.OColl.LiteObjColl.hit()") SELF("Scn.Step.OColl.LiteObjColl.owner()") NAT("Scn.Step.OColl.Hit.isCollide()const") RI(O(1)->dmg.valid) NAT("Scn.Step.OColl.Hit.createDamageInfo()const") { m_cpy(a[0].p, &O(1)->dmg, sizeof(Dmg)); } NAT("Scn.Step.OColl.Hit.collidedPos()const") { *V(0) = O(1)->dmg.at; } /* an attack has a number for the stroke and one for the series, new ones when it is made and with renew(); the numbers before can come back, and another attack can take them over (sa 151a74, 152024, 151fb4, 151fc0, 151f90) */
static int attack_no; static void attack_ids(Obj *o) { if (!o->aid) o->aid = o->aid0 = ++attack_no, o->cid = o->cid0 = ++attack_no; }
NAT("Scn.Step.OColl.Attack.renew()") { Obj *o = O(0); o->renewed++; attack_ids(o); o->aid0 = o->aid; o->cid0 = o->cid; o->aid = ++attack_no; o->cid = ++attack_no; }
NAT("Scn.Step.OColl.Attack.restorePrevAttackId()") { attack_ids(O(0)); O(0)->aid = O(0)->aid0; } NAT("Scn.Step.OColl.Attack.restorePrevComboId()") { attack_ids(O(0)); O(0)->cid = O(0)->cid0; }
NAT("Scn.Step.OColl.Attack.duplicateAttackId(const Scn.Step.OColl.Attack)") { if (O(0) && O(1)) { attack_ids(O(1)); attack_ids(O(0)); O(0)->aid = O(1)->aid; O(0)->cid = O(1)->cid; } }

/* effects of a room's thing: two askers, one for what stays and one for the rest */
#define NGEFF 2000
typedef struct { Fx f[2]; } GEffect; static GEffect geff[NGEFF]; static int ngeff;
NAT(GK("Effect.New(Scn.Step.Component)")) { GEffect *e = &geff[ngeff % NGEFF]; *e = (GEffect){{{gim_last, 60 + ngeff % NGEFF * 2}, {gim_last, 61 + ngeff % NGEFF * 2}}}; ngeff++; if (ngeff % 500 == 0) vm_logf(ngeff <= NGEFF ? "%d askers for effects" : "%d askers for effects, more than there are places", ngeff); a[0].p = e; } NAT(GK("Stop.add(Scn.Step.Gimmick.Effect)")) { GEffect *e = a[1].p; if ((u8 *)e >= (u8 *)geff && (u8 *)e < (u8 *)(geff + NGEFF)) e->f[0].o = e->f[1].o = O(0); }
SELF(GK("Effect.normal()")) NAT(GK("Effect.loop()")) { a[0].p = (Fx *)a[1].p + 1; }      /* (a BasicObjSet's own: its holders 0 and 1) */
/* models */
NAT(GK("Random.New(Scn.Step.Component)")) { a[0].p = &W; } NONE(GK("Random.Delete(Scn.Step.Gimmick.Random)")) NAT(GK("Model.addInstance(const ref Hel.Matrix34)")) { GModel *g = GM(0); if (g->ninst < g->cap) m_cpy(g->inst[g->ninst++], a[1].p, 48); } NAT(GK("Model.clearInstance()")) { GM(0)->ninst = 0; } NONE(GK("Model.updateWorldMtx()"))
/* a part of the interface that is not shown here (the button that skips the scene is Deluxe's own: BossDemoUtil): the script only writes into it */
/* Ui.System: the pages are script objects, one of each type (sa 271518 makes it: its own constructor with the system and what the caller gives; 271660 and 2716cc look it up by the type) */
static struct { u32 type; void *o; Cls *c; } ui_mas[16]; static int nui_mas, ui_gen; extern Cls *vm_cls_of(u32 h);
NAT("Ui.System.createMasterObject(string,object)") {
    Cls *c = vm_cls_of(a[2].w); const char *sig = a[4].p; if (!c || nui_mas == 16) { vm_logf("no page %x", a[2].w); a[0].p = 0; return; }
    void *o = vm_alloc(vm_size(c->name)); ui_mas[nui_mas].type = a[2].w; ui_mas[nui_mas].c = c; ui_mas[nui_mas++].o = o; Fn *f = vm_fn(c->name, sig); Reg q[3] = {{.p = o}, a[1], a[5]}; if (f) vm_call(f, 3, q); else vm_logf("no %s in %s", sig, c->name); a[0].p = o; }
static void *ui_of(u32 type) { for (int i = 0; i < nui_mas; i++) if (ui_mas[i].type == type) return ui_mas[i].o; return 0; }
/* the pages that belong to the whole game (panels, names) are Deluxe's own here: for those the scripts write into nothing, as before */
static int vm_off(Cls *c, const char *n) { if (c) { vm_size(c->name); for (int i = 0; i < c->nvar; i++) if (has(c->var[i].name, n)) return c->var[i].off; } return -1; }
/* the page of the fight itself (Scn.Step.Info.Master) is Deluxe's own panel here. One thing in it is read by a script: the two lists of how the four controllers are held (ControllerInfoCtrl: what they are, what they were), so that a change of the
   mode is not taken for a change of a controller. Those are there; everything else in it is empty */
static void *info_page(Cls *c) {
    static struct { void *o; int gen; } had; if (had.o && had.gen == ui_gen) return had.o; Cls *g = vm_cls_of(vm_hash("Scn.Step.Info.GameStatusMint")), *k = vm_cls_of(vm_hash("Scn.Step.Info.ControllerInfoCtrl")); if (!g || !k) return 0;
    int og = vm_off(c, "mGameStatus"), ok = vm_off(g, "mControllerInfo"), l[2] = {vm_off(k, "mStyleArrayPre"), vm_off(k, "mStyleArray")}; if (og < 0 || ok < 0 || l[0] < 0 || l[1] < 0) { vm_logf("no page of the fight: %d %d %d %d", og, ok, l[0], l[1]); return 0; }
    u8 *m = vm_alloc(vm_size(c->name)), *q = vm_alloc(vm_size(g->name)), *r = vm_alloc(vm_size(k->name)); *(void **)(m + og) = q; *(void **)(q + ok) = r; for (int i = 0; i < 2; i++) { Arr *w = vm_alloc(sizeof *w); w->sz = 8; w->n = w->cap = 4; w->d = vm_alloc(32); *(void **)(r + l[i]) = w; }
    had.o = m; had.gen = ui_gen; return m; }
static void *name_page(void);
static void *ui_any(u32 type) { void *p = ui_of(type); if (p) return p; Cls *c = vm_cls_of(type); return c && s_eq(c->name, "Scn.Step.Info.Master") ? info_page(c) : c && s_eq(c->name, "Scn.Step.Info.BossNameStaging") ? name_page() : 0; }
static void g_part(Fiber *t, Reg *a); NAT("Ui.System.getMaster()") { void *p = ui_any(a[2].w); if (p) a[0].p = p; else g_part(t, a); } NAT("Ui.System.findMaster()") { void *p = ui_any(a[2].w); if (p) a[0].p = p; else g_part(t, a); }
NAT("Ui.System.callReset(object)") { for (int i = 0; i < nui_mas; i++) if (ui_mas[i].o == a[1].p) { Fn *f = vm_fn(ui_mas[i].c->name, "reset()"); Reg q = {.p = a[1].p}; if (f) vm_call(f, 1, &q); } }
/* a place or a voice that belongs to no thing (Gimmick.LocationRepos, SoundSERepos): an object that only has a place */
#define NLOOSE 400
static Obj *loose; static int nloose; static Obj *loose_new(V3 at) { if (!loose) loose = vm_alloc(sizeof(Obj) * NLOOSE); if (nloose == NLOOSE) { vm_logf("no room for one more place"); vm_errors++; nloose--; } Obj *o = &loose[nloose++]; m_set(o, 0, sizeof *o); o->live = o->gim = 1; o->id = ++next_id; cp(o->type, vm_from, 96); o->pos = o->base = at; o->scale = o->scale_base = o->scale_model = o->scale_state = 1; o->rate = 1; o->anim_len = 1; return o; }
NAT(GK("Location.New(Scn.Step.Component,const ref Hel.Vector3)")) { a[0].p = loose_new(*V(2)); } NAT(GK("SoundSE.New(Scn.Step.Component)")) { a[0].p = loose_new((V3){0, 0, 0}); } SELF(GK("SoundSE.native()")) SELF(GK("Location.gobjLocation()")) NONE(GK("Stop.add(Scn.Step.CharaUtil.SoundSE)"))
static void gm_unedit(GModel *g);
/* a bone of a model of the room: the model itself is what the bone belongs to (gm_node); for effects and the like, which hang on things, one that stands alone gets a thing of its own */
NAT(GK("Model.node(string)")) { *(Node *)a[0].p = (Node){O(1), -1, bone_w(a[2].p)}; }
static Obj *gm_thing(GModel *g) { if (!g->of || !g->of->live || g->of->gmod != g) { g->of = loose_new((V3){g->m[0][3], g->m[1][3], g->m[2][3]}); g->of->gmod = g; } return g->of; }
static Obj *thing_of(void *p) { return gm_thing(p); }
int loose_there(int id) { for (int i = 0; i < nloose; i++) if (loose[i].id == id) return loose[i].live && (!loose[i].gmod || ((GModel *)loose[i].gmod)->live); return 0; }
NAT(GK("Location.pos()const")) { *V(0) = O(1)->pos; } NAT(GK("Location.setPos(const ref Hel.Vector3)")) { O(0)->pos = *V(1); } NAT(GK("Location.toCenter()const")) { *V(0) = O(1)->center; } NAT(GK("Location.setToCenter(const ref Hel.Vector3)")) { O(0)->center = *V(1); } NAT(GK("Location.centerPos()const")) { V3 p = O(1)->pos, c = O(1)->center; *V(0) = (V3){p.x + c.x, p.y + c.y, p.z + c.z}; }
typedef struct { int off; void *o; } Inval; static Inval *invals[32]; static int ninval;      /* whether a page is worked through at all */
NAT("Ui.In.Invalidater.New(Ui.System,object)") { Inval *v = vm_alloc(sizeof(Inval)); m_set(v, 0, sizeof *v); v->o = a[2].p; if (ninval < 32) invals[ninval++] = v; a[0].p = v; } NONE("Ui.In.Invalidater.Delete(Ui.In.Invalidater)") NAT("Ui.In.Invalidater.setIsValid(bool)") { if (a[0].p) ((Inval *)a[0].p)->off = !a[1].w; } NAT("Ui.In.Invalidater.isValid()const") RI(a[1].p && !((Inval *)a[1].p)->off)
static u64 ui_page[64], ui_part[64]; NAT("Ui.System.createMasterInt(string,int)") { for (int i = 0; i < 64; i++) ui_page[i] = (u64)ui_part; a[0].p = ui_page; }
NAT(GK("Model.New(Scn.Step.Component,string,string,string,bool,int,int,int,bool)")) { a[0].p = gm_new(a[2].p, a[3].p, a[4].p, a[8].i, a[7].i); }
SELF(GK("Model.model()")) NAT(GK("Model.play(string)")) { gm_play(GM(0), a[1].p); } NAT(GK("Model.start(string)")) { gm_play(GM(0), a[1].p); } NAT(GK("Model.start(string,Util.AnimMode)")) { gm_play(GM(0), a[1].p); GM(0)->loop = a[2].i == 1; } NAT(GK("Model.tryToStart(string,Util.AnimMode)")) { GModel *g = GM(1); int ok = 0; for (int i = 0; i < nai && !ok; i++) ok = s_eq(ai[i].name, a[2].p) && (s_eq(ai[i].path, g->motion) || s_eq(ai[i].path, g->path)); if (ok) { gm_play(g, a[2].p); g->loop = a[3].i == 1; } a[0].i = ok; }      /* 1ef124: only if the model has it */ NAT(GK("Model.setFrame(float)")) { GM(0)->frame = a[1].f; } NAT(GK("Model.setFrameToTail()")) { GM(0)->frame = GM(0)->len; GM(0)->end = !GM(0)->loop; } NAT(GK("Model.setFrameRate(float)")) { GM(0)->rate = a[1].f; } NAT(GK("Model.frame()const")) RF(GM(1)->frame) NAT(GK("Model.frameRate()const")) RF(GM(1)->rate) NAT(GK("Model.totalFrame()const")) RI(GM(1)->len) NAT(GK("Model.isAnimEnd()const")) RI(gm_ended(GM(1))) NAT(GK("Model.isLooped()const")) RI(GM(1)->looped)
NAT(GK("Model.setIsVisible(bool)")) { GM(0)->visible = a[1].w != 0; } NAT(GK("Model.isVisible()const")) RI(GM(1)->visible) NAT(GK("Model.setMatrix(const ref Hel.Matrix34)")) { m_cpy(GM(0)->m, a[1].p, 48); } NAT(GK("Model.setScale(const ref Hel.Vector3)")) { GM(0)->scale = *V(1); } NAT(GK("Model.setTrans(const ref Hel.Vector3)")) { GModel *g = GM(0); V3 p = *V(1); g->m[0][3] = p.x; g->m[1][3] = p.y; g->m[2][3] = p.z; } NAT(GK("Model.updateFrame()")) { gm_step(GM(0)); } NAT(GK("Model.matrix()const")) { a[0].p = GM(1)->m; }
SELF("G3D.Model.instances()") NAT("G3D.InstancingBuffer.clear()") { if (is_gm(a[0].p)) GM(0)->ninst = 0; } NAT("G3D.InstancingBuffer.add(const ref Hel.Matrix34)") { GModel *g = GM(0); if (!is_gm(g)) return; if (g->ninst < g->cap) m_cpy(g->inst[g->ninst++], a[1].p, 48); else { static int n; if (n++ < 5) vm_logf("more copies than asked for: %s %d", g->path, g->cap); } } NAT("G3D.InstancingBuffer.count()const") RI(is_gm(a[1].p) ? GM(1)->ninst : 0) NAT("G3D.InstancingBuffer.capacity()const") RI(is_gm(a[1].p) ? GM(1)->cap : 0)
NAT("G3D.Model.setModelScale(const ref Hel.Vector3)") { if (is_gm(a[0].p)) GM(0)->mscale = *V(1); else { V3 s = *V(1); O(0)->st3 = s; } } NAT("G3D.Model.modelScale()const") { *V(0) = is_gm(a[1].p) ? GM(1)->mscale : O(1)->st3.x ? O(1)->st3 : (V3){1, 1, 1}; }

/* Mint.StateChangerClass (sa 13e96c on): the state now, the one to come, and up to so many of its functions by number */
static void method(void *self, const char *cls, const char *fn, Reg x, int n);
typedef struct { char state[128], next[128], proc[12][24]; u8 buf[2][1024]; int cur, has, busy; void *cb; char cb_cls[128]; } Gsc; static Gsc *gscs[96]; static int ngsc;
#define SCC(n) NAT("Mint.StateChangerClass." n)
#define GS(i) (*(Gsc **)a[i].p)
static void gs_new(Reg *a) { Gsc *g = vm_alloc(sizeof *g); m_set(g, 0, sizeof *g); GS(0) = g; if (ngsc < 96) gscs[ngsc++] = g; }
SCC("this(int)") { gs_new(a); } SCC("this(int,int)") { gs_new(a); } SCC("this(int,int,int)") { gs_new(a); } SCC("setProc(int,string)") { if (a[1].w < 12) cp(GS(0)->proc[a[1].w], a[2].p, 24); }
SCC("setNextState(string,register)") { Gsc *g = GS(0); int n = vm_size(a[1].p); if (n > 1024) n = 1024; cp(g->next, a[1].p, 128); m_cpy(g->buf[g->cur ^ 1], a[2].p, n); g->has = 1; }
static void gs_call(Gsc *g, const char *f) { if (!g->state[0] || !*f) return; char n[40]; cat(n, f, "()", 40); method(g->buf[g->cur], g->state, n, (Reg){0}, 1); }
static void gs_change(Gsc *g) { for (int k = 0; g->has && k < 8; k++) { g->has = 0; char nx[128]; cp(nx, g->next, 128); gs_call(g, "onEnd"); g->cur ^= 1; cp(g->state, nx, 128); if (g->cb) method(g->cb, g->cb_cls, "onStateChanged()", (Reg){0}, 1); gs_call(g, "onStart"); } }
SCC("setCallback(object)") { GS(0)->cb = a[1].p; cp(GS(0)->cb_cls, vm_from, 128); }      /* 13ee34: <the class of the one who asks>.onStateChanged() */ extern Cls *vm_cls_of(u32 h); SCC("setNextState(register)") { Gsc *g = GS(0); Cls *k = vm_cls_of(a[1].w); if (!k) { vm_logf("no state %x", a[1].w); return; } int n = vm_size(k->name); if (n > 1024) n = 1024; cp(g->next, k->name, 128); m_cpy(g->buf[g->cur ^ 1], a[3].p, n); g->has = 1; }      /* the state by its type */
SCC("changeStateIfPossible()") { gs_change(GS(0)); } SCC("proc(int)") { if (a[1].w < 12) gs_call(GS(0), GS(0)->proc[a[1].w]); } SCC("procAndChangeStatus(int)") { Gsc *g = GS(0); if (a[1].w < 12) gs_call(g, g->proc[a[1].w]); gs_change(g); }
SCC("currentStateName()const") { a[0].p = GS(1)->state; } SCC("nextStateName()const") { a[0].p = GS(1)->next; } SCC("hasNextState()const") RI(GS(1)->has)

/* the script Manager itself */
static void *gim_man; static void gim_make(void) { if (gim_man) return; Reg c = {.p = &W}; Fn *f = vm_fn("Scn.Step.Gimmick.Manager", "Init(Scn.Step.Component)"); if (f) vm_call(f, 1, &c); if (!gim_man) vm_logf("no manager for the things of the room"); }
NAT(GK("ManagerHolder.setManagerObject(string,object)")) { gim_man = a[2].p; } NAT(GK("ManagerHolder.managerObject()const")) { gim_make(); a[0].p = gim_man; }
NAT(GK("ManagerHolder.createMaster(string)")) { gim_make(); char c[128]; cat(c, "Scn.Step.Gimmick.", a[1].p, 128); cat(c, c, ".Master", 128); Reg r = {.p = &W}; Fn *f = vm_fn(c, "Init(Scn.Step.Component)"); if (f) vm_call(f, 1, &r); else vm_logf("no master %s", a[1].p); }
/* what is drawn: in every frame the scripts hand the models that are to be seen to one of the picture's groups (onProcReadyToDraw). A model that was handed over once and is not this time is not seen;
   in the battle in space (SPACE_FIELD) none is that was never handed over */
static int gm_turn; NAT("Scn.Step.Core.G3DScene.group(Scn.Step.Core.GFXGroupKind)") { a[0].w = a[2].w + 1; }
static void gm_shown(GModel *g, u64 group) { if (g) g->seen = gm_turn, g->group = (int)group - 1; }
NAT(GK("BasicObjSet.registerToGroup(const G3D.Group)")) { gm_shown(O(0)->gmod, a[1].w); } NAT(GK("Model.registerToGroup(const G3D.Group)")) { if (is_gm(a[0].p)) gm_shown(GM(0), a[1].w); }
static int gm_drawn(GModel *g) {
#ifdef SPACE_FIELD
    if (!g->seen) return 0;
#endif
    return !g->seen || g->seen == gm_turn; }
/* the scenery that is added to the map's own, and which of the two is there; the map's own background is a model of the room here (SPACE_FIELD: its file) */
int deco_inside = 1, deco_field; static GModel *deco_out;
NAT("Scn.Step.Decor.Manager.setIsDecoExtActive(bool)") { deco_inside = a[1].w & 1; }
NAT("Scn.Step.Decor.Manager.addDecoExt(int)") { deco_field = 1;
#ifdef SPACE_FIELD
    if (!deco_out) deco_out = gm_new(SPACE_FIELD, "TopL", 0, 0, 0);
#endif
}
/* the fog of the map's own scenery (Decor.Fog): colour, from, to (whole numbers), least, most; space.c writes the file's values in and takes them out again. The shaking of the room's background (Bg.setModelRTMtx) */
f32 deco_fog[9], deco_bg[12]; int deco_shaken;
SELF("Scn.Step.Decor.DecoManager.fog()") NAT("Scn.Step.Decor.Fog.color()const") { m_cpy(a[0].p, deco_fog, 16); } NAT("Scn.Step.Decor.Fog.setColor(const ref Hel.Util.Color4)") { m_cpy(deco_fog, a[1].p, 16); }
NAT("Scn.Step.Decor.Fog.minRate()const") RF(deco_fog[6]) NAT("Scn.Step.Decor.Fog.maxRate()const") RF(deco_fog[7]) NAT("Scn.Step.Decor.Fog.setMinRate(float)") { deco_fog[6] = a[1].f; } NAT("Scn.Step.Decor.Fog.setMaxRate(float)") { deco_fog[7] = a[1].f; }
NAT("Scn.Step.Decor.Bg.Bg.setModelRTMtx(const ref Hel.Matrix34)") { m_cpy(deco_bg, a[1].p, 48); deco_shaken = 1; }
static void deco_show(void) { if (deco_out) deco_out->seen = deco_inside ? -1 : gm_turn; }
static void gimmicks(void) { if (!gim_man) return; gm_turn++; static const char *const P[] = {"onProcMoveLand()", "onProcAnim()", "onProcMove()", "onProcFixPos()", "onProcObjCollReact()", "onProcEnd()", "onProcReadyToDraw()"};
    for (int i = 0; i < 7; i++) { if (i == 4) for (int k = 0; k < 96; k++) if (pool_o[k].live && pool_o[k].gim) { Obj *o = &pool_o[k]; o->age++; o->dmg = o->cand; o->cand.valid = 0; } method(gim_man, "Scn.Step.Gimmick.Manager", P[i], (Reg){0}, 1); } deco_show(); }
static void gim_reset_dry(void); static void pan_reset(void); static void gim_reset(void) { deco_inside = 1; deco_field = deco_shaken = 0; deco_out = 0; gim_man = 0; gim_last = 0; nloose = 0; nui_mas = ninval = 0, ui_gen++; pan_reset(); gim_last = 0; for (int i = 0; i < NGM; i++) gmodels[i].live = 0, mat_forget((Obj *)&gmodels[i]); for (int i = 0; i < ngsc; i++) vm_free(gscs[i]); ngsc = 0; m_set(hates, 0, sizeof hates); gim_reset_dry(); }
/* bosses and the things of the room are never taken away for being out of the picture */
static int stays(Obj *o) { return o->gim != 0; }

/* what stops a waterfall: circles the players' parasols make (sa f425c) */
static struct { int used, big; V2 c; f32 r, z0, z1; } dry[8]; static void gim_reset_dry(void) { m_set(dry, 0, sizeof dry); }
#define AO(n) NAT("Scn.Step.Core.AreaOperation." n)
AO("createWaterfallBlockingArea(const ref Hel.Geo.Circle2,float,float,bool)") { f32 *c = a[2].p; int i = 0; while (i < 7 && dry[i].used) i++; dry[i].used = 1; dry[i].c = (V2){c[0], c[1]}; dry[i].r = c[2]; dry[i].z0 = a[3].f; dry[i].z1 = a[4].f; dry[i].big = a[5].w != 0; RI(i + 1) } AO("clearWaterfallBlockingArea(int)") { if (a[1].i > 0 && a[1].i <= 8) dry[a[1].i - 1].used = 0; }
/* 1b7d38, 1b7f4c: the point of the falling line that lies nearest to the circle's middle, if it is inside; where the water ends is the circle's edge straight above it, the highest of all */
static int dry_at(V3 p, f32 h, int big, int above, V2 *at) { int hit = 0; if (at) *at = (V2){0, 0}; for (int i = 0; i < 8; i++) { if (!dry[i].used || (big && !dry[i].big) || p.z < dry[i].z0 || p.z > dry[i].z1) continue; f32 y = dry[i].c.y, dx = p.x - dry[i].c.x; if (y > p.y) y = p.y; if (y < p.y - h) y = p.y - h; f32 dy = y - dry[i].c.y, r2 = dry[i].r * dry[i].r; if (dx * dx + dy * dy > r2 || (above && y + 1e-5f < dry[i].c.y)) continue; hit = 1; f32 t = y + sq(r2 - dx * dx); if (at && t > at->y) *at = (V2){p.x, t}; } return hit; }
AO("isIntersectsWaterfallBlockingArea(const ref Hel.Vector3,float,bool,bool)const") RI(dry_at(*V(2), a[3].f, a[4].w != 0, a[5].w != 0, 0)) AO("intersectedPointWithWaterfallBlockingArea(const ref Hel.Vector3,float,bool)const") { V2 q; dry_at(*V(2), a[3].f, a[4].w != 0, 0, &q); *(V2 *)a[0].p = q; }

/* the same functions under a second name */
static NativeFn other_name(const char *n) { static const char *const T[][2] = {{"Scn.Step.Gimmick.EffectRequestor.", "Scn.Step.CharaUtil.Effect."}, {"Scn.Step.Gimmick.SoundSE.", "Scn.Step.CharaUtil.SoundSE."}, {"Scn.Step.Gimmick.BasicObjSet.", "Scn.Step.Chara.Obj."}};
    for (int i = 0; i < 3; i++) { int k = 0; while (T[i][0][k] && T[i][0][k] == n[k]) k++; if (T[i][0][k]) continue; char c[256]; cat(c, T[i][1], n + k, 256); NativeFn f = vm_nat(c); extern int vm_twin; vm_twin = f != 0; return f; } return 0; }

/* ---- numbers ---- */
static int none3(V3 p) { return p.x == 0 && p.y == 0 && p.z == 0; }
/* an Axis3 put together again from two of its three (sa c11f0, c1350). When the two lie on one line the third stays what it was until the end */
NAT("Hel.Axis3.restructFrontUp()") { Ax3 *x = a[0].p; V3 l = cross1(x->v[1], x->v[0]); int no = none3(l); if (!no) x->v[2] = l; x->v[1] = cross1(x->v[0], x->v[2]); if (no) x->v[2] = cross1(x->v[1], x->v[0]); }
NAT("Hel.Axis3.restructUpLeft()") { Ax3 *x = a[0].p; V3 f = cross1(x->v[2], x->v[1]); int no = none3(f); if (!no) x->v[0] = f; x->v[2] = cross1(x->v[1], x->v[0]); if (no) x->v[0] = cross1(x->v[2], x->v[1]); }      /* c1400 */
NAT("Hel.Axis3.restructUpFront()") { Ax3 *x = a[0].p; V3 l = cross1(x->v[1], x->v[0]); int no = none3(l); if (!no) x->v[2] = l; x->v[0] = cross1(x->v[2], x->v[1]); if (no) x->v[2] = cross1(x->v[1], x->v[0]); }
/* 76b84: along the arc; two that point the same way are mixed straight, two opposite ones go by way of (-y, x) */
NAT("Hel.Vector3.slerp(const ref Hel.Vector3,float)const") { V3 p = *V(1), q = *V(2), o; f32 w_ = a[3].f, d = p.x * q.x + p.y * q.y + p.z * q.z;
    if (d + 1 <= 1e-5f) { V3 w = {-p.y, p.x, 0}; f32 g = (w_ < .5f ? 2 * w_ : 2 * w_ - 1) * PI / 2, c = m_cos(g), s = m_sin(g); if (w_ < .5f) o = (V3){c * p.x + s * w.x, c * p.y + s * w.y, c * p.z}; else o = (V3){c * w.x + s * q.x, c * w.y + s * q.y, s * q.z}; }
    else if (1 - d <= 1e-5f) o = (V3){p.x + (q.x - p.x) * w_, p.y + (q.y - p.y) * w_, p.z + (q.z - p.z) * w_};
    else { f32 g = m_atan2(sq(1 - d * d), d), s = m_sin(g), u = m_sin((1 - w_) * g) / s, v = m_sin(w_ * g) / s; o = (V3){p.x * u + q.x * v, p.y * u + q.y * v, p.z * u + q.z * v}; }
    f32 l = sq(o.x * o.x + o.y * o.y + o.z * o.z); *V(0) = l > 0 ? (V3){o.x / l, o.y / l, o.z / l} : o; }
NAT("Hel.Vector3.rotateRadAssign(const ref Hel.Vector3,float)") { V3 *p = V(0), k = *V(1), v = *p; f32 g = a[2].f, c = m_cos(g), s = m_sin(g), d = (k.x * v.x + k.y * v.y + k.z * v.z) * (1 - c); *p = (V3){v.x * c + (k.y * v.z - k.z * v.y) * s + k.x * d, v.y * c + (k.z * v.x - k.x * v.z) * s + k.y * d, v.z * c + (k.x * v.y - k.y * v.x) * s + k.z * d}; }
NAT("Hel.Vector3.opDiv(float)const") { V3 p = *V(1); f32 k = a[2].f; *V(0) = (V3){p.x / k, p.y / k, p.z / k}; }
static int near3(V3 p, V3 q, f32 e) { return ab(p.x - q.x) <= e && ab(p.y - q.y) <= e && ab(p.z - q.z) <= e; } NAT("Hel.Vector3.equalsLoose(const ref Hel.Vector3)const") RI(near3(*V(1), *V(2), 1e-5f)) NAT("Hel.Vector3.equalsLoose(const ref Hel.Vector3,float)const") RI(near3(*V(1), *V(2), a[3].f))
NAT("Hel.Geo.Aabb3.min()const") { *V(0) = B3(1)->lo; } NAT("Hel.Geo.Aabb3.max()const") { *V(0) = B3(1)->hi; }
NAT("Hel.Vector4.this(float,float,float,float)") { f32 *p = a[0].p; p[0] = a[1].f; p[1] = a[2].f; p[2] = a[3].f; p[3] = a[4].f; }
/* a colour of a material before a script changes it: the model file's own value (written by the converter into the list of names) */
typedef struct { const char *path, *mat, *param; V3 v; } MatFirst; static MatFirst mfirst[768]; static int nmfirst;
void sa_first(const char *path, const char *mat, const char *param, f32 x, f32 y, f32 z) { if (nmfirst < 768) mfirst[nmfirst++] = (MatFirst){path, mat, param, {x, y, z}}; }
/* the materials of a model, in the file's order (tools/boss_first.py); whether one has a number a script looks for */
static const char *mat_nth(Obj *o, int k) { const char *path = is_gm(o) ? ((GModel *)o)->path : o->model_path, *was = 0; for (int i = 0; i < nmfirst; i++) if (s_eq(mfirst[i].path, path) && (!was || !s_eq(was, mfirst[i].mat))) { was = mfirst[i].mat; if (!k--) return was; } return 0; }
/* Hero.ColorManager: at the start it reads the numbers of Common/Hero/ElementColor, material lambert1, one for each element by its name (1fc4a0, names 4d1760); a name that is not there is 0 0 0 1 (1fc8dc) */
SELF("Scn.Step.Hero.Manager.colorManager()") NAT("Scn.Step.Hero.ColorManager.getElementColor(int)const") { static const char *const N[] = {"Invalid", "Plane", "Flame", "Freeze", "Thunder", "Aqua", "Wind", "Slash", "Blow", "Blast"}; f32 *c = a[0].p; int e = a[2].i; c[0] = c[1] = c[2] = 0; c[3] = 1; if (e < 1 || e > 9) return;
    for (int i = 0; i < nmfirst; i++) if (s_eq(mfirst[i].path, "Common/Hero/ElementColor") && s_eq(mfirst[i].mat, "lambert1") && s_eq(mfirst[i].param, N[e])) { V3 v = mfirst[i].v; c[0] = v.x; c[1] = v.y; c[2] = v.z; return; } vm_logf("no colour for element %s", N[e]); }
static int mat_has(Obj *o, const char *m, const char *p) { const char *path = is_gm(o) ? ((GModel *)o)->path : o->model_path; for (int i = 0; i < nmfirst; i++) if (s_eq(mfirst[i].path, path) && s_eq(mfirst[i].mat, m) && s_eq(mfirst[i].param, p)) return 1; return 0; }
NAT("G3D.Model.materialCount()const") { int n = 0; while (mat_nth(O(1), n)) n++; RI(n) } NAT("G3D.Model.material(uint)") { *(Mat *)a[0].p = (Mat){O(1), mat_nth(O(1), a[2].i)}; }
static V3 mat_first(Obj *o, const char *m, const char *p) { const char *path = is_gm(o) ? ((GModel *)o)->path : o->model_path; for (int i = 0; i < nmfirst; i++) if (s_eq(mfirst[i].path, path) && s_eq(mfirst[i].mat, m) && s_eq(mfirst[i].param, p)) return mfirst[i].v; return (V3){1, 1, 1}; }
/* the bone a script turns by hand */
/* what a script turns, moves or puts in the place of a bone's own motion (G3D.NodeRef.editor..., 4fad8, 4fc38): put on top of what the animation gives, scale to scale, the rest inside the bone's own space, or instead of it */
typedef struct { GModel *g; int gen, instead; char bone[32]; f32 r[3][3]; V3 t, s; } BoneEdit;
#define NEDIT 256
static BoneEdit bedit[NEDIT];
/* g: a model of the room, or a thing (Obj), which then says so itself (edited) */
static int edit_dead(BoneEdit *e) { return is_gm(e->g) ? !e->g->live || e->g->gen != e->gen : !((Obj *)e->g)->live || ((Obj *)e->g)->id != e->gen; }
static BoneEdit *bone_edit(GModel *g, const char *bone, int make) { BoneEdit *f = 0; for (int i = 0; i < NEDIT; i++) { BoneEdit *e = &bedit[i]; if (e->g && edit_dead(e)) e->g = 0; if (e->g == g && s_eq(e->bone, bone)) return e; if (!e->g && !f) f = e; }
    if (!make) return 0; if (!f) { static int t; if (!t++) vm_logf("no room for one more turned bone"); return 0; } m_set(f, 0, sizeof *f); f->g = g; if (is_gm(g)) f->gen = g->gen; else f->gen = ((Obj *)g)->id, ((Obj *)g)->edited = 1; cp(f->bone, bone, 32); f->r[0][0] = f->r[1][1] = f->r[2][2] = 1; f->s = (V3){1, 1, 1}; return f; }
static void edit_bone(const char *bone, f32 *v, f32 r[3][3]) { BoneEdit *e = bone_edit(bedit_of, bone, 0); if (!e) return; f32 *t = &e->t.x, *s = &e->s.x, q[3][3];
    if (e->instead) { m_cpy(r, e->r, 36); for (int i = 0; i < 3; i++) v[i] = s[i], v[7 + i] = t[i]; return; }
    for (int i = 0; i < 3; i++) { v[i] *= s[i]; v[7 + i] += r[i][0] * t[0] + r[i][1] * t[1] + r[i][2] * t[2]; for (int c = 0; c < 3; c++) q[i][c] = r[i][0] * e->r[0][c] + r[i][1] * e->r[1][c] + r[i][2] * e->r[2][c]; } m_cpy(r, q, 36); }
/* the bone is one of this table: of a room's model any, of a thing one asked for by its name */
static int edit_by(Node n) { return n.o && !hero_gear(n.o) && !n.o->hero && (is_gm(n.o) || BONE(n)); }
static BoneEdit *edit_n(Node n) { return bone_edit((GModel *)n.o, BONE(n) ? BONE(n) : "TopL", 1); }
static Skel *gm_skel(GModel *g) { static Obj q; cp(q.model_path, g->path, sizeof q.model_path); cp(q.entry, g->entry, sizeof q.entry); return skel_of(&q); }
static const char *bone_of(int w, void *o) { Skel *s = o && is_gm(o) ? gm_skel(o) : 0; return s && -1 - w < s->nb ? (const char *)s->bone + 76 * (-1 - w) : 0; }
static int gm_node(Node n, M34 *out) { static Obj o; GModel *g = (GModel *)n.o; M34 b; const char *name = BONE(n) ? BONE(n) : "TopL"; o.model_path[0] = 0; cp(o.model_path, g->path, sizeof o.model_path); cp(o.entry, g->entry, sizeof o.entry); cp(o.anim_name, g->anim, sizeof o.anim_name); o.frame = g->frame; cp(o.was_anim, g->was, sizeof o.was_anim); o.was_frame = g->was_frame; o.blend = g->blend; o.anim_age = g->age; bedit_of = g; int ok = bone_mtx(&o, name, &b); bedit_of = 0; if (!ok) return 0;
    f32 z[3] = {g->scale.x * g->mscale.x, g->scale.y * g->mscale.y, g->scale.z * g->mscale.z}; for (int i = 0; i < 3; i++) for (int c = 0; c < 4; c++) { f32 v = 0; for (int k = 0; k < 3; k++) v += g->m[i][k] * z[k] * b.m[k][c]; out->m[i][c] = v + (c == 3 ? g->m[i][3] : 0); } return 1; }
NAT("G3D.Model.nodeFind(string)") { Obj *o = a[1].p; Node n = {0}; if (o) { static Obj q; Obj *s = o; if (is_gm(o)) { cp(q.model_path, ((GModel *)o)->path, sizeof q.model_path); cp(q.entry, ((GModel *)o)->entry, sizeof q.entry); s = &q; } Skel *k = skel_of(s); int b_ = k ? skel_bone(k, a[2].p) : -1; if (b_ >= 0) n = (Node){o, -1, bone_w((const char *)k->bone + 76 * b_)}; else if (!k) { static int t; if (t++ < 6) vm_logf("no skeleton read for %s", s->model_path); } } *(Node *)a[0].p = n; }
NAT("G3D.Model.resetNodeLocalMtxEditor()") { Obj *o = a[0].p; if (o && is_gm(o)) { gm_unedit(GM(0)); return; } if (!o || !is_obj(o)) return; o->node_dir_on = o->node_deg_on = 0; gm_unedit((GModel *)o); o->edited = 0; m_set(o->nscale, 0, sizeof o->nscale); }
NAT("G3D.NodeRef.editorSetRotateDeg(const ref Hel.Vector3)const") { Node n = *(Node *)a[0].p; V3 v = *V(1); if (edit_by(n)) { BoneEdit *e = edit_n(n); if (e) deg_m(v, e->r); return; } if (!n.o || n.i < 0) return; n.o->node_deg = v; n.o->node_deg_on = v.x != 0 || v.y != 0 || v.z != 0 ? 1 + n.i : 0; }      /* on top of what the animation does */
NAT("G3D.NodeRef.editorSetRotate(const ref Hel.Axis3)const") { Node n = *(Node *)a[0].p; if (edit_by(n)) { BoneEdit *e = edit_n(n); Ax3 *y = a[1].p; if (e) for (int i = 0; i < 3; i++) e->r[0][i] = (&y->v[i].x)[0], e->r[1][i] = y->v[i].y, e->r[2][i] = y->v[i].z; return; } if (!n.o) return; Ax3 *x = a[1].p; n.o->node_dir[0] = x->v[0]; n.o->node_dir[1] = x->v[1]; n.o->node_dir_on = 1 + n.i; }
/* ---- the things themselves ---- */
NAT("Scn.Step.Chara.Obj.basePosCtrl()const") { a[0] = a[1]; } NAT("Scn.Step.Chara.Obj.dirType()const") RI(O(1)->dir_type)
NAT("Scn.Step.Chara.Finder.findObjFromOCollOwnerId(int)") { Obj *o = 0; for (int i = 0; i < 96; i++) if (pool_o[i].live && !pool_o[i].dying && i == a[2].i) o = &pool_o[i]; *(Ptr *)a[0].p = o ? (Ptr){o, o->id} : (Ptr){0}; }
/* CharaUtil.ConstraintCtrl (e92bc): the whole model stands at another's bone or at a place given each frame */
#define CN(n) NAT("Scn.Step.CharaUtil.ConstraintCtrl." n)
SELF("Scn.Step.CharaUtil.Model.constraintCtrl()") CN("setNode(const ref G3D.NodeRef)") { Obj *o = O(0); Node n = *(Node *)a[1].p; o->con_to = n.o; o->con_id = n.o ? n.o->id : 0; o->con_node = n.i; o->con_w = n.w; o->con_on = 1; } CN("clearNode()") { O(0)->con_on = 0; O(0)->con_to = 0; } CN("clearAll()") { O(0)->con_on = 0; O(0)->con_to = 0; O(0)->con_off = (V3){0, 0, 0}; } CN("setPosition(const ref Hel.Vector3)") { O(0)->con_on = 2; O(0)->con_at = *V(1); }
NAT("Scn.Step.CharaUtil.Shake.setParent(Scn.Step.CharaUtil.Shake)") { O(0)->shake_of = O(1); } NAT("Scn.Step.CharaUtil.Shake.unsetParent()") { O(0)->shake_of = 0; }
NAT("Scn.Step.CharaUtil.StateChanger.changeStateIfPossible()") { Obj *o = O(1); int h = o->has_next; if (h) change(o); RI(h) }
NAT("Scn.Step.CharaUtil.AttackInfo.hitStopFrame()const") RI(((Dmg *)a[1].p)->stop) NAT("Scn.Step.CharaUtil.CaptureAttacker.isCapture()const") { int n = 0; for (int i = 0; i < nhero; i++) n |= heroes[i].captor == O(1); RI(n) }
/* effects changed while they run */
CE("changePtclParticleScale(const ref Hel.Vector2)") { V2 q = *(V2 *)a[1].p; fx_ask(10, FX(0), 0, (V3){q.x, q.y, 1}, 1); W.nev--; } CE("changePtclParticleScale(const ref Hel.Vector3)") { fx_ask(10, FX(0), 0, *V(1), 1); W.nev--; } CE("changePtclMdlShaderParam(string,const ref Hel.Vector4)") { FxReq *q = fx_ask(8, FX(0), 0, NOP3, 1); q->name = a[1].p; m_cpy(q->col[0], a[2].p, 16); W.nev--; } CE("changePtclColor(const ref Hel.Util.Color4)") { FxReq *q = fx_ask(12, FX(0), 0, NOP3, 1); m_cpy(q->col[0], a[1].p, 16); W.nev--; } CE("changePtclParticleLifeScale(float)") { fx_ask(13, FX(0), 0, NOP3, a[1].f); W.nev--; } CE("changePtclEmissionInterval(float)") { fx_ask(9, FX(0), 0, NOP3, a[1].f); W.nev--; }
/* the camera: keep a view fixed. Here only noted: his room's view never moves by the players */
NAT("Scn.Step.Camera.Filter.height()const") RF(((Filter *)a[1].p)->height)
NAT("Scn.Step.Camera.FilterCtrl.filterByName(string)") { a[0].u = 0; for (int i = 0; i < FILTS; i++) if (W.filt[i].live && has(W.filt[i].cls, a[2].p)) a[0].p = &W.filt[i]; }
/* light: the animation that runs, by name */
static char light_now[64]; NAT("Scn.Step.Decor.Light.Manager.currentAnimName()const") { a[0].p = light_now; }
/* what the arena is: Meta Knightmare and the difficulty are chosen in its menu; 1764c0 gives the number of the choice */
int sa_timed;      /* his script has the time counted: that is when the arena's clock stops */ NAT("Scn.Step.Arena.ScoreManager.addTimeScore()") { sa_timed = 1; }
int sa_difficulty; NAT("Scn.Step.Arena.Manager.difficulty()const") RI(sa_difficulty)
ZERO("Scn.Step.HelperGo.Manager.isValid()const") ZERO("Scn.Step.Demo.Manager.isActive()const") ZERO("Scn.Step.Demo.Manager.isSkiped()const") NONE("Scn.Step.Demo.Manager.end()") ZERO("Scn.Step.Chara.DemoCtrl.isDemoMode()const")
NAT("Scn.Step.Decor.Light.Manager.play(string)") { cp(light_now, a[1].p, 64); ev(EV_LIGHT, 0, 1, 0, a[1].p, NOP3, 1); }
NAT("Scn.Step.CharaUtil.Model.isAllEnd()") RI(O(1)->anim_end && (!O(1)->sf || !O(1)->sf->live))      /* sa 1ab120: the first animation (456f4, number 0) and the script (65910) */
/* a string put together: as Mint.FixedString.FromFormat, but the script holds only what leads to it */
static char mstr[64][192]; static int nmstr;
NAT("Mint.String.FromFormat(string,...)") { char *d = mstr[nmstr++ & 63]; Reg b[12]; for (int i = 0; i < 12; i++) b[i] = a[i]; b[0].p = d; vm_nat("Mint.FixedString.FromFormat(string,...)")(t, b); if ((u64)a[0].p >= (u64)t->stk && (u64)a[0].p < (u64)t->stk + NSTK) *(char **)a[0].p = d; else a[0].p = d; } NAT("Mint.String.readPtr()const") { char *p = a[1].p; a[0].p = p >= mstr[0] && p < mstr[0] + sizeof mstr ? p : *(char **)p; }
NAT("Hel.Matrix34.this(const ref Hel.Axis3,const ref Hel.Vector3,const ref Hel.Vector3)") { Ax3 x = *(Ax3 *)a[1].p; V3 q = *V(2), s = *V(3); *(M34 *)a[0].p = (M34){{{x.v[2].x * s.x, x.v[1].x * s.y, x.v[0].x * s.z, q.x}, {x.v[2].y * s.x, x.v[1].y * s.y, x.v[0].y * s.z, q.y}, {x.v[2].z * s.x, x.v[1].z * s.y, x.v[0].z * s.z, q.z}}}; }
NAT("Hel.Matrix34.Identity()") { *(M34 *)a[0].p = (M34){{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}}}; }
NONE("Scn.Step.CharaUtil.ModelDesc.setRetargetOriginalModelPath(string)")      /* done where his motion file is made: tools/retarget.py */ NONE(GK("Model.setIsAutoUpdateWorldMatrix(bool)"))
NAT("G3D.Model.material(string)") { *(Mat *)a[0].p = (Mat){O(1), a[2].p}; }
/* everything stands still only as a whole here (W.stop), and then nothing is asked */
NAT("Scn.Step.OStop.Flag.FromKind(Scn.Step.OStop.Kind)") RI(1u << (a[1].w & 31)) NAT("Scn.Step.OStop.Manager.isNotStopped(int)const") RI(1) NAT("Scn.Step.OStop.Manager.isStopped(int)const") RI(0)

/* ---- the last boss: four phases, 0 and 2 in space, 1 and 3 in the room (LastBoss.PhaseCtrl). Which one it begins with is the greater of the number kept from the last try and the door's (startPortalNo) */
int sa_phase; NAT("Scn.Step.VolatileDataAccessor.SetLastBossPhase(int)") { sa_phase = a[0].i; } NAT("Scn.Step.VolatileDataAccessor.LastBossPhase()") RI(sa_phase) 
#ifndef FROM_PHASE
#define FROM_PHASE 0      /* a test may begin with a later phase of the last boss */
#endif
NAT("Scn.Step.ContextAccessor.startPortalNo()const") RI(FROM_PHASE)
/* ---- several bosses with one bar: Scn.Step.Chara.BossPanelManager (sa 18a4d4 on): up to four of them with the kind of name each has; the bar is all their health together (add: 40 bytes each from +48, count +40; whole +208, now +212) */
extern int vm_enum_no(u32 h, const char *n);
static struct { Obj *o; int id, kind, hp, max; } pan[4]; static int npan, pan_now, pan_all; static void pan_reset(void) { npan = pan_now = pan_all = 0; }
static void pan_look(void) { for (int i = 0; i < npan; i++) if (pan[i].o->live && pan[i].o->id == pan[i].id) pan[i].hp = pan[i].o->hp > 0 ? pan[i].o->hp : 0; else pan[i].hp = 0; }
static void pan_sum(void) { pan_look(); pan_now = 0; for (int i = 0; i < npan; i++) pan_now += pan[i].hp; }
/* what the bar shows, for the side of Deluxe: of the one boss, or of all who are in the panel */
/* the last boss: one health for all phases (LastBoss.LastBoss), which the first core does not even touch; the bar shows what his scripts say (BossPanel.damage), a full one in every phase, and it is over when that one health is gone */
int sa_by_rate; extern f32 pan_rate;
int boss_hp(Obj *one) { if (sa_by_rate && one) { int n = (int)(pan_rate * 1000 + .999f); return one->hp <= 0 ? 0 : n < 1 ? 1 : n; } if (!npan) return one ? one->hp : 0; pan_look(); int n = 0; for (int i = 0; i < npan; i++) n += pan[i].hp; return n; }
int boss_hp_max(Obj *one) { if (sa_by_rate) return 1000; if (!npan) return one ? one->hp_max : 1; int n = 0; for (int i = 0; i < npan; i++) n += pan[i].max; return n > 0 ? n : 1; }
#define PM(n) NAT("Scn.Step.Chara.BossPanelManager." n)
NAT("Scn.Step.Chara.Manager.bossPanelManager()") { a[0].p = pan; }
PM("add(Scn.Step.Chara.Obj,Scn.Step.Info.BossNameKind)") { Obj *o = O(1); if (npan == 4) return; pan[npan].o = o; pan[npan].id = o->id; pan[npan].kind = a[2].i; pan[npan].hp = o->hp; pan[npan++].max = o->hp_max; }
/* 18a5c8: the whole is what they have at that moment as their full health; the name of two is the kind called "<one>And<other>", in either order (18a6b4, else 39) */
PM("appear(bool)") { pan_all = boss_hp_max(0); pan_sum(); int k = npan ? pan[0].kind : 39; if (npan > 1) { const char *x = vm_enum("Scn.Step.Info.BossNameKind", pan[0].kind), *y = vm_enum("Scn.Step.Info.BossNameKind", pan[1].kind); char n[128]; u32 h = vm_hash("Scn.Step.Info.BossNameKind"); cat(n, x ? x : "", "And", 128); cat(n, n, y ? y : "", 128); k = vm_enum_no(h, n); if (k < 0) { cat(n, y ? y : "", "And", 128); cat(n, n, x ? x : "", 128); k = vm_enum_no(h, n); } if (k < 0) k = 39; } ev(EV_PANEL, 0, k, a[1].i, 0, NOP3, 1); }
PM("damage()") { pan_sum(); } PM("tryToDead()") { pan_now = 0; } PM("isAliveBoss()const") RI(npan > 0 && pan_now > 0) PM("getHpRate()const") RF(pan_now <= 0 || !pan_all ? 0 : (f32)pan_now / pan_all)

/* ---- what the room's file says of a thing that stands in it: the engine hands the script Manager's createObj(Yaml.Data) one map of names and values per thing */
#define YMAX 24
typedef struct Yn { const char *s; f32 f; const char *k[YMAX]; struct Yn *v[YMAX]; int n; } Yn; static Yn y_none;
#define YD(i) (*(Yn **)a[i].p)
static Yn *y_text(const char *s) { Yn *y = vm_alloc(sizeof *y); m_set(y, 0, sizeof *y); y->s = s; return y; } static Yn *y_num(f32 f) { Yn *y = y_text(""); y->f = f; return y; }
static Yn *y_at(Yn *y, const char *k) { for (int i = 0; y && i < y->n; i++) if (s_eq(y->k[i], k)) return y->v[i]; return &y_none; } static void y_put(Yn *y, const char *k, Yn *v) { if (y->n < YMAX) { y->k[y->n] = k; y->v[y->n++] = v; } }
#define YN(n) NAT("Yaml.Data." n)
YN("opIndexGet(string)const") { YD(0) = y_at(YD(1), a[2].p); } YN("toInt()const") RI((i32)YD(1)->f) YN("toFloat()const") RF(YD(1)->f) YN("toBool()const") RI(YD(1)->f != 0) YN("toString()const") { a[0].p = (void *)(YD(1)->s ? YD(1)->s : ""); } YN("hasKey(string)const") RI(y_at(YD(1), a[2].p) != &y_none) YN("length()const") RI(YD(1)->n)
NAT("Scn.Step.Core.MintManager.enumValue(string,string)") RI(vm_enum_no(vm_hash(a[2].p), a[3].p)) NAT("Mint.Enum.Parse(string)") RI(vm_enum_no(a[1].w, a[3].p))
/* kind, place in sixteenths, then name and value in turn */
void sa_thing(const char *kind, int x, int y, const char *const *kv) { gim_make(); if (!gim_man) return; Reg q[3] = {{.u = 0}, {.p = gim_man}, {.p = (void *)kind}}; Fn *is = vm_fn("Scn.Step.Gimmick.Manager", "isMasterExist(string)"); if (!is) is = vm_fn("Scn.Step.Gimmick.Manager", "isMasterExist(string)const"); if (!is || !vm_call(is, 3, q).w) method(gim_man, "Scn.Step.Gimmick.Manager", "createMaster(string)", q[2], 2);
    Yn *n = y_text(""); y_put(n, "kind", y_text(kind)); y_put(n, "x", y_num((f32)x)); y_put(n, "y", y_num((f32)y)); for (; kv && kv[0]; kv += 2) y_put(n, kv[0], y_text(kv[1])); Reg v = {.p = &n}; method(gim_man, "Scn.Step.Gimmick.Manager", "createObj(const ref Yaml.Data)", v, 2); }
static void gm_unedit(GModel *g) { for (int i = 0; i < NEDIT; i++) if (bedit[i].g == g) bedit[i].g = 0; }
/* more of a room's model: with a blend from the pose before, out of another file, a heavy model's second place */
NAT(GK("Model.play(string,float)")) { gm_play_(GM(0), 0, a[1].p, a[2].f); } NAT(GK("Model.play(const ref G3D.ResFileRef,string)")) { gm_play_(GM(0), *(const char **)a[1].p, a[2].p, 0); } NAT(GK("Model.play(const ref G3D.ResFileRef,string,float)")) { gm_play_(GM(0), *(const char **)a[1].p, a[2].p, a[3].f); }
NAT(GK("Model.changeAnimMode(Util.AnimMode)")) { GM(0)->loop = a[1].i == 1; } NAT(GK("Model.currentGFXAnimName()const")) { const char *n = GM(1)->anim; for (const char *k = n; *k; k++) if (*k == ':') n = k + 1; a[0].p = (void *)n; }
NAT(GK("Model.isAnimating()const")) RI(GM(1)->anim[0] && !GM(1)->end) NAT(GK("Model.resetNodeLocalMtxEditor()")) { gm_unedit(GM(0)); } SELF(GK("Model.heavyModel()")) SELF("G3D.HeavyModel.model()")
NAT("G3D.HeavyModel.play(int,string)") { GModel *g = GM(0); if (a[1].i == 0) { gm_play_(g, 0, a[2].p, 0); return; } if (a[1].i != 1) { vm_logf("no place %d for an animation", a[1].i); return; } cp(g->sub, a[2].p, 64); g->sframe = 0; g->slen = 1; g->sloop = 0; g->son++; AnimInfo *i = gm_find(g, 0, a[2].p); if (i) g->slen = i->len, g->sloop = i->loop; else vm_logf("animation length not known: %s %s", g->path, g->sub); }
NAT("G3D.HeavyModel.clearAnim(int)") { if (a[1].i == 1) GM(0)->son = 0; else if (a[1].i == 0) GM(0)->anim[0] = 0; } NAT("G3D.Model.clearAnimation()") { if (is_gm(a[0].p)) { GM(0)->anim[0] = 0; GM(0)->son = 0; } }
NAT("G3D.ResFileRef.isValid()const") { const char *f = *(const char **)a[1].p; u32 ok = 0; for (int i = 0; f && i < nai && !ok; i++) ok = s_eq(ai[i].path, f); a[0].u = ok; }
NAT("G3D.Model.nodeCount()const") { Skel *s = is_gm(a[1].p) ? gm_skel(GM(1)) : skel_of(O(1)); u32 n = s ? s->nb : 0; a[0].u = n; } NAT("G3D.Model.node(uint)") { *(Node *)a[0].p = is_gm(a[1].p) ? (Node){O(1), -1, -1 - a[2].i} : (Node){O(1), a[2].i, 0}; } NAT("G3D.Model.node(string)") { *(Node *)a[0].p = (Node){O(1), -1, bone_w(a[2].p)}; }
NAT("G3D.NodeRef.name()const") { const char *n = node_name(*(Node *)a[1].p); a[0].p = (void *)(n ? n : ""); }
/* not in the table: what a player carries (gear_rt), and the nodes things know by number (nscale) */
static int edit_else(Node *q, const char *n, Reg *a) { if (q->o && hero_gear(q->o)) { if (has(n, "RTMtx")) gear_rt(q, a[1].p); return 1; } if (!q->o || is_gm(q->o) || !has(n, "SetScale")) return 0; *nscale(q) = *V(1); return 1; }
NAT("G3D.NodeRef.editorReset()") { Node q = *(Node *)a[0].p; if (edit_by(q)) { BoneEdit *e = bone_edit((GModel *)q.o, BONE(q) ? BONE(q) : "TopL", 0); if (e) e->g = 0; return; } if (!gear_rt(&q, 0) && q.o) *nscale(&q) = (V3){1, 1, 1}; }
#define EDIT(n) NAT("G3D.NodeRef." n) { Node q = *(Node *)a[0].p; BoneEdit *e = edit_by(q) ? edit_n(q) : 0; if (!e) { if (edit_else(&q, n, a)) return; static int t; if (!t++) vm_logf("a bone's %s has no model of the room", n); return; }
EDIT("editorSetTrans(const ref Hel.Vector3)const") e->t = *V(1); } EDIT("editorSetScale(const ref Hel.Vector3)const") e->s = *V(1); } EDIT("editorSetCalculateTypeToReplace()const") e->instead = 1; } EDIT("editorSetCalculateTypeToMultiply()const") e->instead = 0; }
EDIT("editorSetRTMtx(const ref Hel.Matrix34)const") f32 *m = a[1].p; for (int i = 0; i < 3; i++) { for (int c = 0; c < 3; c++) e->r[i][c] = m[4 * i + c]; (&e->t.x)[i] = m[4 * i + 3]; } }
NAT(GK("Model.releaseAndVanishAutoEffect()")) { gm_effects_end(GM(0), 3); } NONE(GK("Model.changeAutoReqGroup(int)")) NONE(GK("Stop.addAutoEffect(Scn.Step.Gimmick.Model)"))
