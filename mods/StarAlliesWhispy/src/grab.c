/* A player grabs something and throws it (Knuckle Joe's StateCatch): the player's side is Scn.Step.CharaUtil.CaptureAttacker with a slot number, the grabbed one's side
   Scn.Step.Capture.Receiver. Its own scripts do the rest: CaptureReceive.OnCaptured, Captured.StateFighterHold, Captured.StateCommonThrown. */
#define NSLOT 4
static struct { Obj *o; int id, kind, set, held, right; V3 off, at; } grab[4][NSLOT];      /* per player and slot: whom, how it goes on, still held */
static int gr_who(void *p) { for (int i = 0; i < 4; i++) if (p == &heroes[i]) return i; return -1; }
static int gr_find(Obj *o, int *w, int *s) { for (int i = 0; i < 4; i++) for (int k = 0; k < NSLOT; k++) if (grab[i][k].o == o && grab[i][k].id == o->id) { *w = i; *s = k; return 1; } return 0; }
static int gr_held(int w) { int n = 0; for (int k = 0; k < NSLOT; k++) n += grab[w][k].o && grab[w][k].held && grab[w][k].o->live && grab[w][k].o->id == grab[w][k].id; return n; }
#define CA(n) NAT("Scn.Step.CharaUtil.CaptureAttacker." n)
CA("chkCapture(int,Scn.Step.Capture.SlotKind,int,int,const ref Hel.Geo.Aabb3)") {
    int w = gr_who(a[1].p), s = a[2].i, yes = 0; Box3 b = *B3(6); if (w < 0) yes = boss_catch(O(1), b, a[2].i, a[5].i);
    if (w >= 0 && s >= 0 && s < NSLOT && !(grab[w][s].o && grab[w][s].held)) for (int i = 0; i < 96 && !yes; i++) { Obj *t = &pool_o[i]; int x, y; if (t->team == 8 /* a boss */ || !t->live || t->dying || t->owner || t->hp <= 0 || !t->can_capture || (gr_find(t, &x, &y) && grab[x][y].held)) continue;
        V3 c = mid(t); f32 r = t->radius; if (b.lo.x > c.x + r || b.hi.x < c.x - r || b.lo.y > c.y + r || b.hi.y < c.y - r) continue;
        char cls[160]; cat(cls, t->type, ".CaptureReceive", 160); Fn *f = vm_fn(cls, "OnCaptured(Scn.Step.Chara.Obj)"); if (!f) f = vm_fn("Scn.Step.Chara.CaptureReceive", "OnCaptured(Scn.Step.Chara.Obj)"); if (!f) continue;
        grab[w][s].o = t; grab[w][s].id = t->id; grab[w][s].kind = a[5].i; grab[w][s].set = 1; grab[w][s].held = 1; grab[w][s].right = heroes[w].right; grab[w][s].at = mid(&heroes[w]); grab[w][s].off = (V3){t->pos.x - heroes[w].pos.x, t->pos.y - heroes[w].pos.y, 0};
        Reg r1 = {.p = t}; vm_call(f, 1, &r1); grab[w][s].set = 0; vm_logf("hero: grabs %s", t->type + 15); yes = 1; }
    RI(yes) }
CA("isCapture()const") { int w = gr_who(a[1].p); int n = 0; if (w >= 0) n = gr_held(w); else for (int i = 0; i < 4; i++) n += heroes[i].captor == O(1); RI(n > 0) }
CA("attackerCountMax()const") RI(gr_who(a[1].p) >= 0 ? NSLOT : 1)
CA("setNextStateKind(int)") { if (gr_who(a[0].p) < 0) EACH(O(0)) if (h->cap_ix == 0) h->cap_next = a[1].i, h->cap_nset = 1; }      /* the first one held (sa 19c694) */
CA("setNextStateKind(int,int)") { int w = gr_who(a[0].p), s = a[1].i; if (w < 0) { int kk = a[2].i; EACH(O(0)) if (h->cap_ix == s) h->cap_next = kk, h->cap_nset = 1; return; } if (w >= 0 && s >= 0 && s < NSLOT && grab[w][s].o) { grab[w][s].kind = a[2].i; grab[w][s].set = 1; grab[w][s].right = heroes[w].right; } }
CA("setConstraintOffset(int,const ref Hel.Vector3)") { int w = gr_who(a[0].p), s = a[1].i; if (w >= 0 && s >= 0 && s < NSLOT) grab[w][s].off = *V(2); if (w < 0) { V3 q = *V(2); if (!O(0)->right) q.x = -q.x, q.z = -q.z; EACH(O(0)) if (h->cap_ix == s) { h->cap_off = q; h->cap_set = 1; } } }
CA("resetConstraintOffset(int)") { int w = gr_who(a[0].p), s = a[1].i; if (w >= 0 && s >= 0 && s < NSLOT) grab[w][s].off = (V3){0, 0, 0}; }
CA("setIsResistible(bool)") { if (gr_who(a[0].p) < 0) EACH(O(0)) h->cap_res = a[1].w != 0; }      /* the things of this fight do not struggle; whoever is in his mouth does while he chews */
CA("resistPower(int)const") RI(0)
static void gr_release(int w) { for (int k = 0; k < NSLOT; k++) if (grab[w][k].o) { grab[w][k].held = 0; grab[w][k].at = mid(&heroes[w]); } }
#define CR(n) NAT("Scn.Step.Capture.Receiver." n)
#define GR int w = 0, s = 0, on = gr_find(O(1), &w, &s);
CR("isCaptured()const") { GR RI(on && grab[w][s].held) } CR("wasSetNextStateKind()const") { GR RI(on && grab[w][s].set) } CR("nextStateKind()const") { GR RI(on ? grab[w][s].kind : 0) }
CR("isAttackerRightDir()const") { GR RI(on ? grab[w][s].right : 0) } CR("attackerId()const") { GR RI(on ? heroes[w].id : 0) } CR("attackerCenterPosRetained()const") { GR *V(0) = on ? grab[w][s].at : mid(O(1)); }
CR("clearNextStateKind()") { int w, s; if (gr_find(O(0), &w, &s)) grab[w][s].set = 0; }
NAT("Scn.Step.Hero.Manager.objFromCaptureAttackerId(uint)const") { Obj *r = 0; for (int i = 0; i < nhero; i++) if (heroes[i].id == a[2].i) r = &heroes[i]; *(Obj **)a[0].p = r; }
/* thrown, it is a weapon of the one who threw it until it has landed */
NAT("Scn.Step.OColl.Owner.setParentInterim(const Scn.Step.OColl.Owner)") { int k = side_of(a[1].p); if (gr_who(a[0].p) < 0 && is_obj(a[0].p)) O(0)->owner = k; }
NAT("Scn.Step.OColl.Owner.unsetParentInterim()") { if (gr_who(a[0].p) < 0 && is_obj(a[0].p)) O(0)->owner = 0; }
NAT("GObj.HitPoint.dec(int)") { Obj *o = O(0); o->hp -= a[1].i; if (o->hp < o->hp_min) o->hp = o->hp_min; if (o->hp < 0) o->hp = 0; }
/* these three hand back the length there was, so the vector is the second one */
NAT("Hel.Vector3.unitAssign()") { V3 *v = V(1); f32 l = sq(v->x * v->x + v->y * v->y + v->z * v->z); if (l > 0) { v->x /= l; v->y /= l; v->z /= l; } RF(l) }
NAT("Hel.Vector3.setLength(float)") { V3 *v = V(1); f32 l = sq(v->x * v->x + v->y * v->y + v->z * v->z), k = l > 0 ? a[2].f / l : 0; v->x *= k; v->y *= k; v->z *= k; RF(l) }
NAT("Hel.Vector2.permittedUnitAssign()") { V2 *v = a[1].p; f32 l = sq(v->x * v->x + v->y * v->y); if (l > 0) { v->x /= l; v->y /= l; } RF(l) }
/* every frame, after the players: what is held stays where the hand is; a player who falls or is swallowed lets go */
static void gr_step(void) {
    for (int w = 0; w < 4; w++) { if (heroes[w].hp <= 0 || heroes[w].captor) gr_release(w); for (int k = 0; k < NSLOT; k++) { Obj *o = grab[w][k].o; if (!o) continue; if (!o->live || o->id != grab[w][k].id) { grab[w][k].o = 0; grab[w][k].held = 0; continue; }
        if (grab[w][k].held) { o->pos.x = heroes[w].pos.x + grab[w][k].off.x; o->pos.y = heroes[w].pos.y + grab[w][k].off.y; o->vel = (V3){0, 0, 0}; } } } }

/* what the bounce of a thrown enemy asks (DamagedUtil.ReflectWall) */
/* the camera's rectangle made smaller round its centre, engine 185038: both sides times (height - margin) / height */
static Box2 view_less(Box2 v, f32 m) { f32 h = v.hi.y - v.lo.y; if (h <= 0 || m == 0) return v; f32 k = (h - m) / h, cx = (v.lo.x + v.hi.x) / 2, cy = (v.lo.y + v.hi.y) / 2, w = (v.hi.x - v.lo.x) / 2 * k; h = h / 2 * k; return (Box2){{cx - w, cy - h}, {cx + w, cy + h}}; }
NAT("Scn.Step.Camera.Manager.viewRect(float)const") { *B2(0) = view_less(W.view, a[2].f); }
NAT("Scn.Step.Camera.ViewRectCtrl.viewRectBeforeStabilizer(float)const") { *B2(0) = view_less(W.cage, a[2].f); }
/* the normal of what was touched: result is {land, wall}, wall 1 left 2 right */
NAT("Scn.Step.CharaUtil.MapCollResult.normal()const") { int *r = a[1].p; V2 *n = a[0].p; n->x = r[1] == 1 ? 1 : r[1] == 2 ? -1 : 0; n->y = r[1] ? 0 : r[0] ? 1 : 0; }
/* engine 76f08 */
static void reflect_(V3 *v, const V3 *n, f32 e) { f32 d = v->x * n->x + v->y * n->y + v->z * n->z; if (d <= 1e-4f && d >= -1e-4f) return; f32 k = (-1 - e) * d; v->x += n->x * k; v->y += n->y * k; v->z += n->z * k; }
NAT("Hel.Vector3.reflectAssign(const ref Hel.Vector3,float)") { reflect_(V(0), V(1), a[2].f); }
