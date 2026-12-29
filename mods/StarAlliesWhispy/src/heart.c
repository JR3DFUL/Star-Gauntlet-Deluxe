/* Friend Hearts ("Kibidango" in the program): who can be hit by one now, and what his script does then (<type>.KibidangoReact.OnCollided). Story mode only, as there */
typedef struct { int ok, state, able, air, mark, hit, by; Box3 box; Obj *o; } Heart;
static Heart hearts[100]; static Heart *ht(Obj *o) { Heart *h = o >= pool_o && o < pool_o + 96 ? &hearts[o - pool_o] : &hearts[96 + ((o - heroes) & 3)]; h->o = o; return h; }
static int heart_by; static void ht_new(Obj *o) { Heart *h = ht(o); m_set(h, 0, sizeof *h); h->o = o; h->by = heart_by; h->state = h->able = 1; f32 r = o->radius > 0 ? o->radius : .5f; h->box = (Box3){{-r, 0, -r}, {r, 2 * r, r}}; }
static int ht_on(Heart *h) { return h->ok && h->state && h->able && h->o && h->o->live && !h->o->dying; }
#define HT(i) ((Heart *)a[i].p)
NAT("Scn.Step.Chara.Obj.kibidangoTarget()") { a[0].p = ht(O(1)); } NAT("Scn.Step.Kibidango.Target.mark()") { a[0].p = a[1].p; }
#define KT(n) NAT("Scn.Step.Kibidango.Target." n)
#define KM(n) NAT("Scn.Step.Kibidango.Mark." n)
KT("isValid()const") RI(ht_on(HT(1))) KT("setIsValid(bool)") { HT(0)->ok = a[1].w != 0; } KT("setIsValidState(bool)") { HT(0)->state = a[1].w != 0; } KT("setIsEnableTarget(bool)") { HT(0)->able = a[1].w != 0; } KT("setBaseAmbit(const ref Hel.Geo.Aabb3)") { HT(0)->box = *B3(1); } KT("isPlaceAir()") RI(HT(1)->air) KT("setIsPlaceAir(bool)") { HT(0)->air = a[1].w != 0; }
KT("pos()") { *V(0) = HT(1)->o->pos; } KT("prevPos()") { *V(0) = HT(1)->o->pos; } KT("centerPos()") { Obj *o = HT(1)->o; *V(0) = (V3){o->pos.x + o->center.x, o->pos.y + o->center.y, 0}; } KT("prevCenterPos()") { Obj *o = HT(1)->o; *V(0) = (V3){o->pos.x + o->center.x, o->pos.y + o->center.y, 0}; }
KM("setIsValid(bool)") { HT(0)->mark = a[1].w != 0; } KM("setIsShowForce(bool)") { } KM("isShowForce()const") RI(0) KM("setOffset(const ref Hel.Vector3)") { } KM("setIsEffect(bool)") { }
static void ht_hit(Heart *h, int player) {
    char c[128]; cat(c, h->o->type, ".KibidangoReact", 128); if (!vm_cls(c)) cp(c, "Scn.Step.Chara.KibidangoReact", 128); Fn *f = vm_fn(c, "OnCollided(Scn.Step.Chara.Obj,int)"); h->hit = 1; vm_logf("a heart of player %d reaches %s", player, h->o->type + 15); if (!f) return; Reg r[2] = {{.p = h->o}, {.i = player}}; vm_call(f, 2, r); }
KT("notifyCollide(int)") { ht_hit(HT(0), a[1].i); }
static Heart *ht_near(Box3 *b, V3 at) { Heart *r = 0; f32 best = 1e9f; for (int i = 0; i < 96; i++) { Heart *h = &hearts[i]; if (!pool_o[i].live || !ht_on(h)) continue; V3 p = h->o->pos; if (b && (p.x + h->box.hi.x < b->lo.x || p.x + h->box.lo.x > b->hi.x || p.y + h->box.hi.y < b->lo.y || p.y + h->box.lo.y > b->hi.y)) continue; f32 x = p.x - at.x, y = p.y - at.y, d = x * x + y * y; if (d < best) { best = d; r = h; } } return r; }
NAT("Scn.Step.Component.kibidangoManager()") { a[0].p = &hearts[0]; } NAT("Scn.Step.Kibidango.Manager.isValid()const") RI(!W.mode_arena) NONE("Scn.Step.Kibidango.Manager.requestMarkShow()") NONE("Scn.Step.Kibidango.Manager.requestMarkHide()")
NAT("Scn.Step.Kibidango.Manager.findCollidedTarget(const ref Hel.Geo.Aabb3)") { Box3 *b = B3(2); *(Heart **)a[0].p = ht_near(b, (V3){(b->lo.x + b->hi.x) / 2, (b->lo.y + b->hi.y) / 2, 0}); } NAT("Scn.Step.Kibidango.Manager.findNearestTarget(const ref Hel.Geo.Aabb3,const ref Hel.Vector3)") { *(Heart **)a[0].p = ht_near(B3(2), *V(3)); }
NAT("Scn.Step.Kibidango.TargetRef.isValid()const") RI(*(Heart **)a[1].p != 0) NAT("Scn.Step.Kibidango.TargetRef.obj()const") { a[0].p = *(Heart **)a[1].p; }
/* his name with the dotted picture behind it, in story mode: the interface is Deluxe's here */
NONE("Scn.Step.Chara.BossStagingUtil.StartHalftone(Scn.Step.Chara.Obj,Scn.Step.Info.BossNameKind,string)")
/* the food he throws when he is a friend: Item.Desc is filled and handed to the item manager at once */
typedef struct { int kind, sub, var, moving; V3 pos, vel; } ItemDesc;
static ItemDesc item_desc; static int items_made; static void item_new(ItemDesc *d);
NAT("Scn.Step.Component.itemManager()") { a[0].p = &W; } static int items_live(void); NAT("Scn.Step.Item.Manager.count()const") RI(items_live())
NAT("Scn.Step.Item.Desc.Create(int,int,int,const ref Hel.Vector3,const ref Hel.Vector3,bool)") { item_desc = (ItemDesc){a[1].i, a[2].i, a[3].i, 1, *V(4), *V(5)}; }
NAT("Scn.Step.Item.Desc.Create(int,int,int,const ref Hel.Vector3,bool)") { item_desc = (ItemDesc){a[1].i, a[2].i, a[3].i, 0, *V(4), {0, 0, 0}}; }
NAT("Scn.Step.Item.Manager.create(const ref Scn.Step.Item.Desc)") { items_made++; ItemDesc *d = &item_desc; vm_logf("item %d: kind %d %d %d at %d %d speed %d %d (thousandths)", items_made, d->kind, d->sub, d->var, (int)(d->pos.x * 1000), (int)(d->pos.y * 1000), (int)(d->vel.x * 1000), (int)(d->vel.y * 1000)); item_new(d); }
NAT("Scn.Step.Item.ObjPtr.isValid()const") RI(0)
/* a heart knows its thrower by the owner number of its attack */
NAT("Scn.Step.OColl.Owner.rootId()const") { a[0].w = 0; a[0].i = (int)(ht(O(1)) - hearts); } NAT("Scn.Step.OColl.Owner.parentId()const") { a[0].w = 0; a[0].i = (int)(ht(O(1)) - hearts); } NAT("Scn.Step.Hero.Manager.objFromObjCollOwnerId(int)const") { int i = a[2].i; *(Obj **)a[0].p = i >= 0 && i < 96 && has(pool_o[i].type, "Kibidango") ? &heroes[hearts[i].by & 3] : 0; }
static int farewell; NAT("Scn.Step.Hero.DemoManager.sendSignal(int)") { farewell = 1; } NAT("Scn.Step.Hero.DemoManager.isClearDanceFinishAll()const") RI(1)      /* the dance is Deluxe's, after the fight */
/* AnimScriptThrowHelperBall: the nearest that takes one, in a box of 6 x 7 round a point 3 ahead of the thrower and half above his middle; CalcVelocity gives the speed that carries the heart there */
static Obj *heart_throw(int who, V3 mid, V3 from, int right) {
    f32 g = right ? 1 : -1; V3 m = {mid.x + 3 * g, mid.y + .5f, 0}, v = {3 * g, .5f, 0}, to = v; Box3 b = {{m.x - 6, m.y - 7, -3}, {m.x + 6, m.y + 7, 3}}; Heart *h = ht_near(&b, mid);
    if (h) { to = (V3){h->o->pos.x + h->o->center.x - from.x, h->o->pos.y + h->o->center.y - from.y, 0}; if (to.x * g < 0) to.x = -to.x; if (to.x * g < .5f) to.x = .5f * g; to.x *= g; } else to.x *= g;
    Fn *f = vm_fn("Scn.Step.Hero.Common.ThrowGuideAlgorithm", "const Hel.Vector3 CalcVelocity(const ref Hel.Vector3)"); if (!f) f = vm_fn("Scn.Step.Hero.Common.ThrowGuideAlgorithm", "CalcVelocity(const ref Hel.Vector3)"); if (!f) vm_logf("no arc"); v = (V3){0, 0, 0}; Reg r[2] = {{.p = &v}, {.p = &to}}; if (f) vm_call(f, 2, r); v.x *= g;
    heart_by = who; Obj *o = sa_spawn("Scn.Step.Chara.AbilityNormal.Kibidango", 0, 0, 0, from, right); if (!o) return 0; o->vel = v; cp(o->model_path, "Heart", 96); vm_logf("player %d throws a heart, speed %d %d, at %s", who + 1, (int)(v.x * 1000), (int)(v.y * 1000), h ? h->o->type + 15 : "nobody"); return o; }
/* ---- the items: Scn.Step.Item.* in short. They fall as StateFall does (0.005 a frame, 0.15 at most), turn 2 degrees a frame from where they stand on the 30 degree wheel, lie for the time his script gives them,
   and fly to whoever touches them (StateGetGeneral: 3 to 20 frames). Fruit gives back a fifth of the health (GetRecoveryQuantity) */
typedef struct { Obj o; int kind, sub, life, got, left, of; V3 vel, from; f32 rot; } Item;
static Item items[60]; static int items_age, items_taken[4]; static const char *item_what(int kind, int sub) { static const char *const f[] = {"Banana", "FruitCherry", "WaterMelon", "Orange", "Melon"}; return kind == 0 ? "StarYellow" : kind == 2 ? "StarRed" : kind == 7 ? "Piece" : kind == 6 && sub >= 7 && sub < 12 ? f[sub - 7] : 0; }
static void item_new(ItemDesc *d) { static int id = 50000; const char *w = item_what(d->kind, d->sub); if (!w) return; for (int i = 0; i < 60; i++) { Item *t = &items[i]; if (t->o.live) continue; m_set(t, 0, sizeof *t); Obj *o = &t->o; cp(o->type, "Scn.Step.Item.Obj", 96); cp(o->model_path, w, 96); o->live = 1; o->id = ++id; o->pos = d->pos; o->pos.z = 0; o->visible = 1; o->scale = o->scale_base = o->scale_model = o->scale_state = 1; o->mtx_sc = 1; o->air = 1; t->kind = d->kind; t->sub = d->sub; t->vel = d->vel; t->life = 600; t->rot = d->pos.x * 30 - items_age * 6.f; return; } }
/* one frame; heal(player, share of the health) for what is eaten */
static void items_step(void (*heal)(int, f32), int (*can)(int)) {
    items_age++; for (int i = 0; i < 60; i++) { Item *t = &items[i]; Obj *o = &t->o; if (!o->live) continue; o->age++;
        if (t->got) { Obj *k = &heroes[t->got - 1]; t->left--; f32 r = 1 - (f32)t->left / t->of, e = r * r * (3 - 2 * r); V3 to = {k->pos.x, k->pos.y + .5f, 0}; o->pos = (V3){t->from.x + (to.x - t->from.x) * e, t->from.y + (to.y - t->from.y) * e + 1.5f * m_sin(r * 3.14159f), 0};
            if (t->left <= 0) { o->live = 0; items_taken[t->got - 1]++; ev(EV_SE, 0, t->kind == 0 ? 0x100022b : t->kind == 2 ? 0x100022c : t->kind == 7 ? 0x100015a : 0x1000238, 0, 0, o->pos, 1); if (t->kind == 6 && heal) heal(t->got - 1, .2f); continue; } }
        else { if (o->air) { t->vel.y -= .005f; if (t->vel.y < -.15f) t->vel.y = -.15f; o->pos.x += t->vel.x; o->pos.y += t->vel.y; if (o->pos.y < W.ground + .5f) { o->pos.y = W.ground + .5f; t->vel = (V3){0, 0, 0}; o->air = 0; } }
            if (--t->life <= 0) { o->live = 0; continue; }
            for (int p = 0; p < 4; p++) { Obj *k = &heroes[p]; if (!can || !can(p)) continue; f32 x = k->pos.x - o->pos.x, y = k->pos.y + .5f - o->pos.y; if (x < 0) x = -x; if (y < 0) y = -y; if (x > .85f || y > .85f) continue; f32 d = x + y; int n = (int)(3 + 17 * (d > 3 ? 1 : d / 3)); t->got = p + 1; t->from = o->pos; t->of = t->left = n; break; } }
        if (t->kind != 7 && !t->got) t->rot -= 2; o->visible = t->got || t->life > 120 || (t->life & 4); f32 q = t->rot * .0174533f, sn = m_sin(q), cs = m_sin(q + 1.570796f); o->mtx[0][0] = cs; o->mtx[0][1] = 0; o->mtx[0][2] = sn; o->mtx[1][0] = 0; o->mtx[1][1] = 1; o->mtx[1][2] = 0; o->mtx[2][0] = -sn; o->mtx[2][1] = 0; o->mtx[2][2] = cs;
        o->mtx[0][3] = o->pos.x; o->mtx[1][3] = o->pos.y; o->mtx[2][3] = o->pos.z; o->inst = 1; o->mtx_age = o->age; o->mtx_sc = o->visible ? 1 : .0001f; } }
static void items_reset(void) { farewell = 0; m_set(items, 0, sizeof items); items_age = items_made = 0; for (int i = 0; i < 4; i++) items_taken[i] = 0; }
static int items_live(void) { int n = 0; for (int i = 0; i < 60; i++) n += items[i].o.live != 0; return n; }
/* in story mode nothing follows his script but the way to the next stage: when the dark heart has flown off to the right (or after fifteen seconds) the fight is handed back */
static void farewell_step(void) { static int flown; if (!farewell) flown = 0; if (farewell < 0) return; int star = 0; for (int i = 0; i < 96; i++) if (pool_o[i].live && has(pool_o[i].type, "DemoDarkStar")) { star = 1; if (s_eq(pool_o[i].anim_name, "Escape")) flown++; } if (farewell) farewell++; if (flown > 100 || (farewell && !star && farewell > 60) || farewell > 900) { farewell = -1; ev(EV_CLEAR, 0, 0, 0, 0, (V3){0, 0, 0}, 1); } }
