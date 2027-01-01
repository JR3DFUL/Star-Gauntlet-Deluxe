/* cam_base.c : the room's own view. Star Allies builds it for every room in Camera.Setup.Exec, which runs here as it is and brings five filters along: MainFilter (follows the players, 10.5 to 12.25 high), MainAdjustFilter, NoInterpOneShotFilter,
   StabilizeFilter (a view that is less than one cell smaller than what the players may use grows to it) and DemoFookFilter (no lock while a scene runs). This file only gives the answers these scripts ask for.
   What the camera sees of a player (Hero.CameraTargetCtrl, sa 1fa21c, 1fa360, 1fa52c): a box 12 by 7, 16 by 9 for the first player, 1.5 above their place; up to 2 cells ahead of them when they walk (a fiftieth of the way per step, turned only by a move of
   0.1); the height follows the ground they stand on at 0.035 per step, and a jump of up to 4.5 cells does not move it, unless they hover or are in water. All players together: the box around all of these (sa 18321c, 1fa6e4) */
typedef struct { f32 y, sm, base, off, px; Box2 box; int on; } CamTarget; static CamTarget ct_[4]; static f32 cam_max_h = 12.25f; int hero_foot[4];      /* bits: 1 in the air, 2 hovers, 4 in water (star_whispy.c: hero_in) */
static void targets_step(void) {
    for (int i = 0; i < 4; i++) { Obj *o = &heroes[i]; CamTarget *c = &ct_[i]; if (i >= nhero || !o->live) { c->on = 0; continue; }
        int fl = own_hero(o) ? (o->air ? 1 : 0) | (hx(o)->flag[14].on ? 2 : 0) : hero_foot[i]; f32 x = o->pos.x, y = c->y = o->pos.y;
        if (!c->on) { c->on = 1; c->sm = c->base = y; c->off = 0; c->px = x; }
        if (!(fl & 1) || fl & 6 || y < c->base || y > c->base + 4.5f) c->base = y;
        c->sm += (c->base - c->sm) * .035f; f32 dx = x - c->px, ad = dx < 0 ? -dx : dx;
        if (ad >= 1e-4f && (c->off * dx >= 0 || ad >= .1f)) { c->off += ((dx < 0 ? -2 : 2) - c->off) * .02f; c->px = x; }
        f32 w = i ? 6 : 8, h = i ? 3.5f : 4.5f, mx = x + c->off, my = y + (c->sm - y) * .35f + 1.5f; c->box = (Box2){{mx - w, my - h}, {mx + w, my + h}}; }
}
static Box2 targets_all(void) { Box2 b = {{0, 0}, {0, 0}}; int n = 0; for (int i = 0; i < 4; i++) { if (!ct_[i].on) continue; Box2 q = ct_[i].box; if (!n++) b = q; else { if (q.lo.x < b.lo.x) b.lo.x = q.lo.x; if (q.lo.y < b.lo.y) b.lo.y = q.lo.y; if (q.hi.x > b.hi.x) b.hi.x = q.hi.x; if (q.hi.y > b.hi.y) b.hi.y = q.hi.y; } } return b; }
NAT("Scn.Step.Camera.Manager.targetRect()") { *B2(0) = targets_all(); } NAT("Scn.Step.Hero.CameraTargetCtrl.targetRect()const") { int i = (int)(O(1) - heroes); *B2(0) = i >= 0 && i < 4 ? ct_[i].box : targets_all(); }
SELF("Scn.Step.Hero.Obj.cameraTargetCtrl()") ZERO("Scn.Step.Hero.CameraTargetCtrl.isConsign()const") NAT("Scn.Step.Hero.CameraTargetCtrl.consignIndex()const") { a[0].i = -1; }
SELF("Scn.Step.Hero.Obj.piggybackCtrl()") NAT("Scn.Step.Hero.PiggybackCtrl.rootObj()const") { *(Ptr *)a[0].p = (Ptr){O(1), O(1)->id}; }
NAT("Scn.Step.Camera.FilterCtrl.setDefaultHeightMax(float)") { cam_max_h = a[1].f; } NAT("Scn.Step.Camera.FilterCtrl.defaultHeightMax()const") RF(cam_max_h)
static int cam_prio(int p, int all) { for (int i = 0; i < FILTS; i++) if (W.filt[i].live && W.filt[i].prio == p && (all || !W.filt[i].ending)) return 1; return 0; }
NAT("Scn.Step.Camera.FilterCtrl.isActiveFilterByPriority(int)const") RI(cam_prio(a[2].i, 1)) NAT("Scn.Step.Camera.FilterCtrl.isActiveFilterByPriorityExceptEndBlend(int)const") RI(cam_prio(a[2].i, 0))
NAT("Scn.Step.Camera.Filter.setBlendRate(float)") { FL(0)->rate = a[1].f; } NONE("Scn.Step.Camera.ViewRectCtrl.setBeforeStabilizerLayerIndex(int)")      /* always 6: CAGE_LAYER */
SELF("Scn.Step.Info.GameStatus.wipe()") ZERO("Scn.Step.Info.Wipe.isVisible()")      /* Deluxe's own curtain is open before the fight begins */
SELF("Scn.Step.Component.cullingManager()")
NAT("Scn.Step.CharaUtil.MoveLimitManager.setIsValidLockCameraView(bool)") { W.scene = !(a[1].w & 1); }
static void cam_setup(void) {
    m_set(ct_, 0, sizeof ct_); targets_step(); Fn *f = vm_fn("Scn.Step.Camera.Setup", "Exec(Scn.Step.Camera.Manager,Scn.Step.Component)"); Reg r[2] = {{.p = &W}, {.p = &W}}; if (!f) { vm_logf("no camera setup"); return; } vm_call(f, 2, r);
    for (int i = 0; i < FILTS; i++) if (W.filt[i].live) vm_logf("room camera %s at %d", W.filt[i].cls, W.filt[i].prio); }
/* where MainFilter stands with these players (its first step has nothing to hold), for whatever asks before the first step */
static void cam_first(V3 *t, f32 *h) { Box2 b = targets_all(); f32 k = b.hi.y - b.lo.y, w = (b.hi.x - b.lo.x) * 9 / 16; if (w > k) k = w; if (k < 10.5f) k = 10.5f; if (k > cam_max_h) k = cam_max_h; *t = (V3){(b.lo.x + b.hi.x) / 2, (b.lo.y + b.hi.y) / 2, 0}; *h = k; cam_fit(t, h); }
