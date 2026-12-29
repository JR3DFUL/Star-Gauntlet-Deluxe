/* A player who is a Star Allies character: his own scripts (states, ability, movement) run here for one of heroes[]. The numbers and rules are those of the
   Star Allies program: movement of CommonParam, double press within 12 frames to run, buttons by their number in ButtonShift */
typedef struct { int on, prev; } Flag; typedef struct { int v, max; } Charge;
typedef struct {
    int on, kind, slot; char type[64]; Obj *me; Flag flag[48]; Charge charge[16];
    u64 hold, trig, last, hist[32], twice, exl, exr; int since[48]; int nh;
    int tapl, tapr, run_held, air_run, ground_run, ground_left, run_off; u64 kl, kr, krun;
    char ab[128], ab_next[128]; u8 abuf[2][1024]; int acur, ab_has;
    int guard, guard_scr[2], hovers, jumping; f32 jump_y, jump0; int prev_script; u32 se[32][8]; int sub[8]; int life;
    char entry[640][28]; Obj attack[2], gear[5]; int gear_kind[5]; int seen[8]; const char *node[20], *gnode[8]; char gentry[40][28]; const char *script[655];
} HX;
static HX hxs[4]; static Fx hfx[4][40]; static Obj *hx_of_part(Obj *o) { return o; }
static HX *hx(void *p) { for (int i = 0; i < 4; i++) { if (p == &heroes[i]) return &hxs[i]; if ((u8 *)p >= (u8 *)&hxs[i] && (u8 *)p < (u8 *)(&hxs[i] + 1)) return &hxs[i]; } return &hxs[0]; }
#define HO(i) hx(a[i].p)
/* ---- buttons: a set of ButtonShift numbers */
#define BM(i) (*(u64 *)a[i].p)
NAT("Scn.Step.Hero.ButtonMask.CreateFromShift(int)") { BM(0) = 1ull << (a[1].w & 63); }
NAT("Scn.Step.Hero.ButtonMask.opOr(const ref Scn.Step.Hero.ButtonMask)const") { u64 v = BM(1) | BM(2); BM(0) = v; } NAT("Scn.Step.Hero.ButtonMask.opAnd(const ref Scn.Step.Hero.ButtonMask)const") { u64 v = BM(1) & BM(2); BM(0) = v; }
NAT("Scn.Step.Hero.ButtonMask.opTilde()const") { u64 v = ~BM(1); BM(0) = v; } NAT("Scn.Step.Hero.ButtonMask.isZero()const") RI(BM(1) == 0) NAT("Scn.Step.Hero.ButtonMask.isAnyOn()const") RI(BM(1) != 0) NAT("Scn.Step.Hero.ButtonMask.opOrAssign(const ref Scn.Step.Hero.ButtonMask)") { BM(0) |= BM(1); }
static u64 past(HX *h, int n) { return n < 0 || n >= h->nh || n >= 32 ? 0 : h->hist[n]; }      /* what was held n frames ago */
#define HID_(n) NAT("Scn.Step.Hero.HID." n)
HID_("isHold(const ref Scn.Step.Hero.ButtonMask)const") RI((HO(1)->hold & BM(2)) != 0) HID_("isTrigger(const ref Scn.Step.Hero.ButtonMask)const") RI((HO(1)->trig & BM(2)) != 0)
HID_("isHoldRaw(const ref Scn.Step.Hero.ButtonMask)const") RI((HO(1)->hold & BM(2)) != 0) HID_("isTriggerRaw(const ref Scn.Step.Hero.ButtonMask)const") RI((HO(1)->trig & BM(2)) != 0)
HID_("isRelease(const ref Scn.Step.Hero.ButtonMask)const") RI((~HO(1)->hold & HO(1)->last & BM(2)) != 0) HID_("isDoubleTrigger(const ref Scn.Step.Hero.ButtonMask)const") RI((HO(1)->twice & BM(2)) != 0)
HID_("isHoldAnyButton()const") RI(HO(1)->hold != 0) HID_("isValid()const") RI(1) HID_("hold()const") { u64 v = HO(1)->hold; BM(0) = v; }
HID_("isHoldContinue(const ref Scn.Step.Hero.ButtonMask,uint)const") { HX *h = HO(1); u64 m = BM(2); int ok = 1; for (u32 i = 0; i < a[3].w && ok; i++) if (!(past(h, i) & m)) ok = 0; RI(ok) }
HID_("isHoldPast(const ref Scn.Step.Hero.ButtonMask,uint)const") { HX *h = HO(1); u64 m = BM(2); int ok = 0; for (u32 i = 0; i <= a[3].w; i++) if (past(h, i) & m) ok = 1; RI(ok) }
HID_("isTriggerPrecede(const ref Scn.Step.Hero.ButtonMask,uint)const") { HX *h = HO(1); u64 m = BM(2); int ok = 0; for (u32 i = 0; i <= a[3].w; i++) if (past(h, i) & ~past(h, i + 1) & m) ok = 1; RI(ok) }
HID_("setExclusive(const ref Scn.Step.Hero.ButtonMask,const ref Scn.Step.Hero.ButtonMask)") { } HID_("clearPastLog()") { HO(0)->nh = 0; }
static void buttons(HX *h, u64 b) {
    if ((b & 3) == 3) b &= ~3ull; h->last = h->hold; h->hold = b; h->trig = b & ~h->last; h->twice = 0; for (int i = 31; i; i--) h->hist[i] = h->hist[i - 1]; h->hist[0] = b; if (h->nh < 32) h->nh++;
    for (int i = 0; i < 48; i++) { if (h->trig >> i & 1) { if (h->since[i] && h->since[i] < 12) h->twice |= 1ull << i; h->since[i] = 1; } else if (h->since[i] && h->since[i] < 1000) h->since[i]++; }
    /* RunChecker: pressed twice to one side within 12 frames, and then for as long as it is held */
    if (!(b & (h->kl | h->kr))) h->run_held = 0; if (h->trig & h->kl) { if (h->tapl) h->run_held = 1; h->tapl = 12; h->tapr = 0; } else if (h->tapl) h->tapl--; if (h->trig & h->kr) { if (h->tapr) h->run_held = 1; h->tapr = 12; h->tapl = 0; } else if (h->tapr) h->tapr--;
    if (h->ground_left) h->ground_left--; else h->ground_run = 0; if (h->me->air) h->ground_run = 0; else h->air_run = 0; }
#define RUN(n) NAT("Scn.Step.Hero.RunChecker." n)
RUN("setKeyMaskL(const ref Scn.Step.Hero.ButtonMask)") { HO(0)->kl = BM(1); } RUN("setKeyMaskR(const ref Scn.Step.Hero.ButtonMask)") { HO(0)->kr = BM(1); } RUN("setButtonMaskRun(const ref Scn.Step.Hero.ButtonMask)") { HO(0)->krun = BM(1); }
RUN("isEnableRun()const") { HX *h = HO(1); RI(!h->run_off && !h->me->air && ((h->hold & h->krun) || h->air_run || (h->ground_run && (h->hold & (h->kl | h->kr))) || h->run_held)) }
RUN("isAirContinue()const") RI(HO(1)->air_run) RUN("isGroundContinue()const") RI(HO(1)->ground_run) RUN("setAirContinue()") { HO(0)->air_run = 1; } RUN("setGroundContinue()") { HX *h = HO(0); h->ground_run = 1; h->ground_left = 6; } RUN("cancelContinue()") { HX *h = HO(0); h->ground_run = h->air_run = 0; } RUN("setIsDisabled(bool)") { HO(0)->run_off = a[1].w != 0; }
/* ---- what a state says of itself: cleared when the next one begins */
#define FL_(k, n) NAT("Scn.Step.Hero.StateChecker." n "()") { a[0].p = &HO(1)->flag[k]; } NAT("Scn.Step.Hero.StateChecker." n "()const") { a[0].p = &HO(1)->flag[k]; }
FL_(0, "bombDropForce") FL_(1, "brainStop") FL_(2, "canDisconnectPiggyback") FL_(3, "canEnterDoor") FL_(4, "canHelperRestructure") FL_(5, "canSpaceJumpReady") FL_(6, "canWaterUpdateOnDead") FL_(7, "cannonIn") FL_(8, "commonMove") FL_(9, "damageFlat") FL_(10, "damageState") FL_(11, "disablePause") FL_(12, "forbidWaterState") FL_(13, "hideOperationGuide") FL_(14, "hover") FL_(15, "jumpStart") FL_(16, "run") FL_(17, "sceneChangeDecided") FL_(18, "spaceJump") FL_(19, "squat") FL_(20, "unionElementEffectHide") FL_(21, "wait") FL_(22, "waterFloat") 
#define FB_(k, n) NAT("Scn.Step.Hero.BasicActionChecker." n "()") { a[0].p = &HO(1)->flag[k]; } NAT("Scn.Step.Hero.BasicActionChecker." n "()const") { a[0].p = &HO(1)->flag[k]; }
FB_(23, "bigParasol") FB_(24, "bombDanger") FB_(25, "forbidJumpEnd") FB_(26, "forbidPassThroughLand") FB_(27, "haveBomb")
static int is_flag(void *p) { for (int i = 0; i < 4; i++) if (p >= (void *)hxs[i].flag && p < (void *)(hxs[i].flag + 48)) return 1; return 0; }
NAT("Scn.Step.CharaUtil.StateFlag.isValid()const") RI(is_flag(a[1].p) && ((Flag *)a[1].p)->on) NAT("Scn.Step.CharaUtil.StateFlag.setIsValid(bool)") { if (is_flag(a[0].p)) ((Flag *)a[0].p)->on = a[1].w != 0; } NAT("Scn.Step.CharaUtil.StateFlag.restoreByPrev()") { if (is_flag(a[0].p)) ((Flag *)a[0].p)->on = ((Flag *)a[0].p)->prev; }
/* ---- movement, CommonParam as the program sets it up */
#define CP(n, ...) NAT("Scn.Step.Hero.CommonParam." n "()const") { *(Par *)a[0].p = (Par){__VA_ARGS__}; }
CP("groundAccelLo", .075f, .0075f, .01f) CP("groundAccelHi", .1f, .01f, .01f) CP("groundDecel", .02f) CP("airAccelLo", .075f, .005f, .01f) CP("airAccelHi", .1f, .005f, .01f) CP("airDecel", .0025f) CP("groundAccelLoOnIce", .085f, .001f, .01f) CP("groundAccelHiOnIce", .105f, .0019f, .01f) CP("groundDecelOnIce", .001f)
CP("airFall", .25f, .0125f, .005f) CP("airFallWhenRise", .25f, .025f, .005f) CP("airFallForJumpHoldRise", .25f, .035f, .005f)
NAT("Scn.Step.Hero.CommonParam.jumpInitSpeed()const") RF(HO(1)->jump0 > 0 ? HO(1)->jump0 : .3f) NAT("Scn.Step.Hero.CommonParam.setJumpInitSpeed(float)") { HO(0)->jump0 = a[1].f; } NAT("Scn.Step.Hero.CommonParam.end(int)") { HO(0)->jump0 = 0; }
NAT("GObj.MoveParamAccel.Zero()") { *(Par *)a[0].p = (Par){0}; } NAT("GObj.MoveParamFall.Zero()") { *(Par *)a[0].p = (Par){0}; }
NAT("GObj.Move.decel(const ref GObj.MoveParamDecel)") { Obj *o = O(0); f32 k = *(f32 *)a[1].p; o->vel.x = to(o->vel.x, 0, k); o->vel.y = to(o->vel.y, 0, k); go(o); } NAT("GObj.Move.groundDecel(const ref GObj.MoveParamDecel)") { Obj *o = O(0); o->vel.x = to(o->vel.x, 0, *(f32 *)a[1].p); go(o); }
NAT("GObj.Move.resetSpeedH()") { O(0)->vel.x = 0; } NAT("GObj.Move.resetSpeedV()") { O(0)->vel.y = 0; }
NAT("Scn.Step.Hero.FlightCtrl.hoverCount()const") RI(HO(1)->hovers) NAT("Scn.Step.Hero.FlightCtrl.incHoverCount()") { HO(0)->hovers++; } NAT("Scn.Step.Hero.FlightCtrl.startJump()") { HX *h = HO(0); h->jumping = 1; h->jump_y = h->me->pos.y; } NAT("Scn.Step.Hero.FlightCtrl.jumpHeight()const") RF(HO(1)->me->pos.y - HO(1)->jump_y) NAT("Scn.Step.Hero.FlightCtrl.isJumping()const") RI(HO(1)->jumping) NAT("Scn.Step.Hero.FlightCtrl.setFlightKindDefault(int)") { HO(0)->seen[0] = a[1].i; } NAT("Scn.Step.Hero.FlightCtrl.getFlightKind()const") RI(HO(1)->seen[0])
NAT("Scn.Step.CharaUtil.MapCollResult.isHitWallL()const") RI(((int *)a[1].p)[1] == 1) NAT("Scn.Step.CharaUtil.MapCollResult.isHitWallR()const") RI(((int *)a[1].p)[1] == 2) NAT("MColl.LandManager.gridWidth()const") RF(1) NAT("MColl.LandManager.isExistLand(const ref Hel.Vector2,int)const") RI(((V2 *)a[2].p)->y < W.ground)
NAT("GObj.HitPoint.set(const ref Util.Decimal)") { O(0)->hp = (int)*(f32 *)a[1].p; }
NAT("Scn.Step.ContextAccessor.isArena()const") RI(W.mode_arena)
/* ---- time the scripts count */
#define CH(i) ((Charge *)a[i].p)
NAT("Scn.Step.Hero.FrameChecker.charge(int)") { { Charge *q = &HO(1)->charge[a[2].w & 15]; if ((a[2].w & 15) == 7 && !q->max) q->max = 70; a[0].p = q; } } NAT("Scn.Step.Hero.FrameChecker.charge(int)const") { { Charge *q = &HO(1)->charge[a[2].w & 15]; if ((a[2].w & 15) == 7 && !q->max) q->max = 70; a[0].p = q; } }
NAT("Scn.Step.CharaUtil.ChargeFrame.init(int)") { CH(0)->v = 0; CH(0)->max = a[1].i; } NAT("Scn.Step.CharaUtil.ChargeFrame.charge()") { if (CH(0)->v < CH(0)->max) CH(0)->v++; } NAT("Scn.Step.CharaUtil.ChargeFrame.frame()const") RI(CH(1)->v) NAT("Scn.Step.CharaUtil.ChargeFrame.isFull()const") RI(CH(1)->v >= CH(1)->max) NAT("Scn.Step.CharaUtil.ChargeFrame.reset()") { CH(0)->v = 0; }
NAT("Hel.Util.FrameCounter.advance(int)") { Count *q = a[0].p; q->cur += a[1].i; if (q->cur > q->total) q->cur = q->total; }
/* ---- ability */
#define AB(n) NAT("Scn.Step.Hero.AbilityCtrl." n)
AB("kind()const") RI(HO(1)->kind) AB("setNextAbilityState(string,register)") { HX *h = HO(0); int n = vm_size(a[1].p); if (n > 1024) n = 1024; cp(h->ab_next, a[1].p, 128); m_cpy(h->abuf[h->acur ^ 1], a[2].p, n); h->ab_has = 1; }
static void method(void *self, const char *cls, const char *fn, Reg x, int n);
static void abil(HX *h, const char *fn) { if (h->ab[0]) method(h->abuf[h->acur], h->ab, fn, (Reg){0}, 1); }
AB("tryToChangeState()") { HX *h = HO(1); int was = h->me->has_next; h->me->has_next = 0; abil(h, "tryToChangeState()"); int now = h->me->has_next; h->me->has_next |= was; RI(now) } AB("tryToChangeStateWaitOrFall()") RI(0) AB("tryToChangeStateJump()") RI(0) AB("tryToChangeStateWaterFloat()") RI(0)
NAT("Scn.Step.Hero.Guard.isGuard()const") RI(HO(1)->guard) NAT("Scn.Step.Hero.Guard.setGuard(bool)") { HO(0)->guard = a[1].w != 0; } NAT("Scn.Step.Hero.Guard.setDefaultAnimScript(int,int)") { HX *h = HO(0); h->seen[1] = a[1].i; h->seen[2] = a[2].i; } NAT("Scn.Step.Hero.Guard.setAnimScript(int,int)") { HX *h = HO(0); h->guard_scr[0] = a[1].i; h->guard_scr[1] = a[2].i; }
NAT("Scn.Step.Hero.Guard.animScriptMain()const") { HX *h = HO(1); RI(h->guard_scr[0] ? h->guard_scr[0] : h->seen[1]) } NAT("Scn.Step.Hero.Guard.animScriptEnd()const") { HX *h = HO(1); RI(h->guard_scr[1] ? h->guard_scr[1] : h->seen[2]) }
/* ---- sounds by their number */
NAT("Scn.Step.Hero.SECtrl.getLabel(int)const") { HX *h = HO(1); int k = a[2].w & 31; u32 *q = a[0].p; for (int i = 0; i < 8; i++) q[i] = h->on ? h->se[k][i] : 0; } NAT("Scn.Step.Hero.SECtrl.setLabel(int,const ref Snd.SeReqArg)") { HX *h = HO(0); m_cpy(h->se[a[1].w & 31], a[2].p, 32); }
/* ---- animation */
NAT("Scn.Step.Hero.Script.prevScriptIndex()const") RI(HO(1)->prev_script)
static int split_script(const char *n, char *c) {      /* "ParasolSwing": Scn.Step.Hero.Parasol.AnimScriptSwing; "Walk": Scn.Step.Hero.Common.AnimScriptWalk */
    cat(c, "Scn.Step.Hero.Common.AnimScript", n, 128); if (vm_cls(c)) return 1; cat(c, "Scn.Step.Hero.Damage.AnimScript", n, 128); if (vm_cls(c)) return 1; for (int k = 1; n[k]; k++) if (n[k] >= 'A' && n[k] <= 'Z') { char g[64]; cp(g, n, k + 1); cat(c, "Scn.Step.Hero.", g, 128); cat(c, c, ".AnimScript", 128); cat(c, c, n + k, 128); if (vm_cls(c)) return 1; } return 0; }
NAT("Scn.Step.Hero.Script.start(int)") { HX *h = HO(0); if (!h->on) return; Obj *o = h->me; h->prev_script = o->script; o->script = a[1].i; const char *n = vm_enum("Scn.Step.Hero.AnimScriptKind", a[1].i); char c[128], fn[96]; cp(fn, "Exec(Scn.Step.Hero.Obj)", 96); int ok = 0; const char *own = a[1].w < 655 ? h->script[a[1].w] : 0; if (own && own[0]) { static char told[655]; if (a[1].w < 655 && !told[a[1].w]) { told[a[1].w] = 1; vm_logf("hero: script %d is %s", a[1].i, own); } cp(c, own, 128); if (vm_cls(c)) ok = 1; else { int k = s_len(c); while (k && c[k] != '.') k--; cat(fn, c + k + 1, "(Scn.Step.Hero.Obj)", 96); c[k] = 0; ok = vm_cls(c) != 0; } } if (!ok && n) ok = split_script(n, c); if (!ok) { vm_logf("hero: no script %d %s", a[1].i, n ? n : ""); if (o->sf) o->sf->live = 0; return; }
    for (int k = 0; k < 2; k++) for (int b = 0; b < 8; b++) h->attack[k].atk[b].n = 0; m_set(o->trig, 0, sizeof o->trig); run_named(o, &o->sf, c, fn); o->sf_new = 1; if (t == o->sf) t->live = 0; abil(h, "onScriptChanged()"); }
static void look_(HX *h, Obj *o, const char *nme, const char *path) { o->anim_len = 1; o->anim_loop = 0; cp(o->anim_name, nme, 64); for (int i = 0; i < nai; i++) if (s_eq(ai[i].name, nme) && s_eq(ai[i].path, path)) { o->anim_len = ai[i].len; o->anim_loop = ai[i].loop; return; } vm_logf("hero: animation length not known: %s %s", path, nme); }
static const char *entry_(HX *h, int k) { if (k >= 0 && k < 640 && h->entry[k][0]) return h->entry[k]; const char *n = vm_enum("Scn.Step.Hero.AnimKind", k); return n ? n : ""; }
static void hero_look(Obj *o) { HX *h = hx(o); if (!h->on || !(o == h->me || o == &h->gear[1])) return; if (o == &h->gear[1]) { if (!h->gentry[o->anim >= 0 && o->anim < 40 ? o->anim : 0][0]) return; look_(h, o, o->anim >= 0 && o->anim < 40 ? h->gentry[o->anim] : "", o->anim_path); return; } look_(h, o, entry_(h, o->anim), o->anim_path); }
/* the mode: 0 once, 1 again and again, otherwise as the file says */
static void start_(Obj *o, int k, int mode, f32 blend) { play(o, k, blend); if (mode == 0) o->anim_loop = 0; if (mode == 1) o->anim_loop = 1; }
NAT("GObj.Anim.start(int)") { start_(O(0), a[1].i, -1, 0); } NAT("GObj.Anim.start(int,Util.AnimMode)") { start_(O(0), a[1].i, a[2].i, 0); } NAT("GObj.Anim.start(int,Util.AnimMode,float)") { start_(O(0), a[1].i, a[2].i, a[3].f); } NAT("GObj.Anim.changeAnimMode(Util.AnimMode)") { O(0)->anim_loop = a[1].i == 1; }
NAT("Scn.Step.Hero.Model.isAllEnd()") RI(O(1)->anim_end)
NAT("Scn.Step.Hero.SubAnimCtrl.set(int,int)") { HO(0)->sub[a[1].w & 7] = a[2].i + 1; }      /* 0: none, otherwise SubAnimScriptKind + 1 */ NAT("Scn.Step.Hero.SubAnimCtrl.clear(int)") { HO(0)->sub[a[1].w & 7] = 0; } NAT("Scn.Step.Hero.SubAnimCtrl.isEnabled(int)const") RI(HO(1)->sub[a[2].w & 7] != 0)
NAT("Scn.Step.Hero.ModelDesc.setAnimDataEntry(int,string)") { HX *h = HO(0); if (a[1].i >= 0 && a[1].i < 640) cp(h->entry[a[1].i], a[2].p, 28); } NAT("Scn.Step.Hero.ModelDesc.setAnimDataEntry(int,string,int)") { HX *h = HO(0); if (a[1].i >= 0 && a[1].i < 640) cp(h->entry[a[1].i], a[2].p, 28); }
#define SDE { HX *h = HO(0); if (a[1].w < 655) h->script[a[1].w] = a[2].p; }
NAT("Scn.Step.Hero.ModelDesc.setScriptDataEntry(int,string)") SDE NAT("Scn.Step.Hero.ModelDesc.setScriptDataEntry(int,string,int)") SDE NAT("Scn.Step.Hero.ModelDesc.setScriptDataEntry(int,string,int,int)") SDE
NAT("Scn.Step.Hero.ModelDesc.setModelPath(string)") { cp(O(0)->model_path, a[1].p, 96); } NAT("Scn.Step.Hero.ModelDesc.setAnimPath(int,string)") { if (has(a[2].p, "/Motion") && !has(a[2].p, "Parasol")) cp(O(0)->anim_path, a[2].p, 96); }
/* ---- what he wears and holds: hat, thing in the hand */
#define GE(n, k) NAT("Scn.Step.Hero.GearSet." n "()") { a[0].p = &HO(1)->gear[k]; }
GE("hat", 0) GE("top2", 1) GE("rightHand", 2) GE("floater", 3) GE("goggle", 4)
static HX *gear_for;
#define GR(n) NAT("Scn.Step.Hero.Gear." n)
static int gear_no(HX *h, Obj *g) { return (int)(g - h->gear) & 7; }
GR("set(int)") { HX *h = HO(0); Obj *g = O(0); int k = gear_no(h, g); g->live = 1; g->hero = 0; g->visible = 1; g->rate = 1; g->nplay++; h->gear_kind[k] = a[1].i; if (k == 1) { gear_for = h; Fn *f = vm_fn("Scn.Step.Hero.GearModelDescInit", "Exec(Scn.Step.Hero.GearModelDescRepos,int,int)"); Reg r[3] = {{.p = g}, {.i = a[1].i}, {.i = 0}}; if (f) vm_call(f, 3, r); gear_for = 0; g->hero = 1; cp(g->anim_path, "Common/Hero/Waddledee/Parasol", 96); cp(g->type, "Scn.Step.Hero.Parasol.Gear", 96); } } GR("clear()") { O(0)->live = 0; } GR("isValid()const") RI(O(1)->live) GR("setIsVisible(bool)") { O(0)->visible = a[1].w != 0; } GR("changeParentNode(uint)") { O(0)->sub[0] = a[1].i; }
GR("anim()") { a[0] = a[1]; }
/* the points of his body and of the parasol the scripts ask for, by the names in his model */
static Node node_(HX *h, Obj *o, int k) { int g = o >= h->gear && o < h->gear + 5; if (g) return (Node){o, -1, k >= 0 && k < 8 && h->gnode[k] ? bone_w(h->gnode[k]) : 0}; return (Node){h->me, -1, k >= 0 && k < 20 && h->node[k] ? bone_w(h->node[k]) : 0}; }
NAT("Scn.Step.Hero.Model.node(uint)") { *(Node *)a[0].p = node_(HO(1), O(1), a[2].i); } NAT("Scn.Step.Hero.Model.node(string)") { *(Node *)a[0].p = (Node){HO(1)->me, -1, bone_w(a[2].p)}; } GR("node(uint)") { *(Node *)a[0].p = node_(HO(1), O(1), a[2].i); }
NAT("Scn.Step.Hero.ModelDesc.setNodeName(int,string)") { HX *h = HO(0); if (a[1].w < 20) h->node[a[1].w] = a[2].p; }
/* the parasol's own list: names of its animations and points */
NAT("Scn.Step.Hero.GearModelDescRepos.getModelDesc(int)") { a[0].p = a[1].p; } NAT("Scn.Step.Hero.GearModelDesc.setAnimDataEntry(int,string)") { if (gear_for && a[1].w < 40) cp(gear_for->gentry[a[1].w], a[2].p, 28); } NAT("Scn.Step.Hero.GearModelDesc.setNodeName(int,string)") { if (gear_for && a[1].w < 8) gear_for->gnode[a[1].w] = a[2].p; } NAT("Scn.Step.Hero.GearModelDesc.setModelPath(string)") { if (gear_for) cp(gear_for->gear[1].model_path, a[1].p, 96); }
/* ---- where he hits: headbutts (attackAnim) and the ability (attackAbilityAnim, attackAbilityPerm) apart */
NAT("Scn.Step.Hero.ObjColl.attackAnim()") { a[0].p = &HO(1)->attack[0]; } NAT("Scn.Step.Hero.ObjColl.attackAbilityAnim()") { a[0].p = &HO(1)->attack[1]; } NAT("Scn.Step.Hero.ObjColl.attackAbilityPerm()") { a[0].p = &HO(1)->attack[1]; }
NAT("OColl.AttackData.setPower(const ref Util.Decimal)") { BD->power = (int)*(f32 *)a[1].p; } NAT("OColl.AttackData.element()const") RI(((Branch *)a[1].p)->elem) NAT("OColl.AttackData.addElement(uint)") { BD->elem |= a[1].i; } NAT("OColl.AttackData.setSerialHitFrame(int)") { BD->serial = a[1].i; } NAT("OColl.AttackData.setHitStopFrame(int)") { BD->stop1 = BD->stop2 = a[1].i; BD->set |= 2; } NAT("OColl.AttackData.setHitStopFrame(int,int)") { BD->stop1 = a[1].i; BD->stop2 = a[2].i; BD->set |= 2; }
NAT("OColl.AttackData.setBlowAngle(const ref Hel.Util.Angle,const ref Hel.Util.Angle)") { BD->angle = *(f32 *)a[1].p; BD->angle_r = *(f32 *)a[2].p; BD->set |= 1; } NAT("Scn.Step.OColl.AttackBranchProxy.addNode(const ref OColl.NodeRecipe,const ref G3D.NodeRef)") { add_box(BR(0), a[1].p); } NAT("Scn.Step.OColl.AttackBranchProxy.resetAttackData()") { BR(0)->power = 0; BR(0)->elem = 0; BR(0)->blow_frames = BR(0)->serial = BR(0)->set = BR(0)->blow_type = 0; BR(0)->blow_speed = 0; }
NAT("Scn.Step.Hero.Target.modelTarget()const") { a[0] = a[1]; }
/* numbers with one decimal place; here a plain float */
#define UD(n) NAT("Util.Decimal." n)
static int cmp_(f32 a, f32 b) { return a < b - .001f ? -1 : a > b + .001f; }
UD("this(float)") { DEC(0) = a[1].f; } UD("this(const ref Util.Decimal)") { DEC(0) = DEC(1); } UD("set(int)") { DEC(0) = (f32)a[1].i; } UD("set(float)") { DEC(0) = a[1].f; } UD("set(const ref Util.Decimal)") { DEC(0) = DEC(1); } UD("setTenfoldValue(int)") { DEC(0) = a[1].i * .1f; } UD("tenfoldValue()const") RI((int)(DEC(1) * 10 + .5f))
UD("add(int)") { DEC(0) += a[1].i; } UD("add(float)") { DEC(0) += a[1].f; } UD("add(const ref Util.Decimal)") { DEC(0) += DEC(1); } UD("mul(int)") { DEC(0) *= a[1].i; } UD("mul(float)") { DEC(0) *= a[1].f; } UD("mul(const ref Util.Decimal)") { DEC(0) *= DEC(1); }
UD("opCmp(int)const") RI(cmp_(DEC(1), (f32)a[2].i)) UD("opCmp(float)const") RI(cmp_(DEC(1), a[2].f)) UD("opCmp(const ref Util.Decimal)const") RI(cmp_(DEC(1), DEC(2))) UD("opEquals(int)const") RI(!cmp_(DEC(1), (f32)a[2].i)) UD("opEquals(float)const") RI(!cmp_(DEC(1), a[2].f)) UD("opEquals(const ref Util.Decimal)const") RI(!cmp_(DEC(1), DEC(2)))
UD("opAdd(const ref Util.Decimal)const") { f32 v = DEC(1) + DEC(2); DEC(0) = v; } UD("opSub(const ref Util.Decimal)const") { f32 v = DEC(1) - DEC(2); DEC(0) = v; } UD("opMul(const ref Util.Decimal)const") { f32 v = DEC(1) * DEC(2); DEC(0) = v; }
NAT("Scn.Step.Hero.Target.setIsRightDir(bool)") { O(0)->right = a[1].w != 0; }
/* seen or not: hide() gives a ticket, show(ticket) takes it back */
static u32 hx_hid[4]; static void hid_(Obj *o) { o->visible = !hx_hid[(o - heroes) & 3]; } static u32 hide_(Obj *o) { u32 *m = &hx_hid[(o - heroes) & 3]; for (int i = 0; i < 31; i++) if (!(*m >> i & 1)) { *m |= 1u << i; hid_(o); return i + 1; } return 0; }
NAT("Scn.Step.Hero.VisibilityCtrl.isVisible()const") RI(O(1)->visible) NAT("Scn.Step.Hero.VisibilityCtrl.hide()") { a[0].u = hide_(O(1)); } NAT("Scn.Step.Hero.VisibilityCtrl.hidePerm()") { a[0].u = hide_(O(1)); }
#define SHOW_ { Obj *o = O(0); if (a[1].w) hx_hid[(o - heroes) & 3] &= ~(1u << (a[1].w - 1)); hid_(o); }
NAT("Scn.Step.Hero.VisibilityCtrl.show(uint)") SHOW_ NAT("Scn.Step.Hero.VisibilityCtrl.showPerm(uint)") SHOW_ NAT("Scn.Step.Hero.VisibilityCtrl.setIsVisibleForce(bool)") { Obj *o = O(0); if (a[1].w) hx_hid[(o - heroes) & 3] = 0; hid_(o); }
NAT("Scn.Step.Hero.Script.isEnd()const") RI(!O(1)->sf || !O(1)->sf->live) NAT("Scn.Step.Hero.Script.currentScriptIndex()const") RI(O(1)->script)
/* his effect holders */
#define HFX(n, k) NAT("Scn.Step.Hero.Effect." n) { Obj *o = O(1); Fx *f = &hfx[(o - heroes) & 3][k]; f->o = o; f->kind = 10 + k; a[0].p = f; }
HFX("normal()", 0) HFX("normalNonStop()", 1) HFX("state()", 2) HFX("anim()", 3) HFX("anim2()", 4) HFX("anim3()", 5) HFX("animAbort()", 6) HFX("animNoHitStop()", 7) HFX("animFixedStripe()", 8) HFX("animFixedStripe2()", 9) HFX("ability()", 10) HFX("ability2()", 11) HFX("subAnimState()", 12) HFX("mighty()", 13) HFX("flow()", 14) HFX("abilityGet()", 15) HFX("damageOneShot()", 16) HFX("damageDurative()", 17) HFX("unionElement()", 18) HFX("unionElement2()", 19) HFX("unionElementGet()", 20) HFX("helperInfo()", 21) HFX("badStatus()", 22) HFX("pointStarGet()", 23)
#define V2N(n) NAT("Hel.Vector2." n)
#define V2_(i) ((V2 *)a[i].p)
static void rot2(V2 *v, f32 r) { f32 c = m_cos(r), s = m_sin(r), x = v->x * c - v->y * s, y = v->x * s + v->y * c; v->x = x; v->y = y; }
V2N("set(float,float)") { *V2_(0) = (V2){a[1].f, a[2].f}; } V2N("rotateDegAssign(float)") { rot2(V2_(0), a[1].f * PI / 180); } V2N("rotateRadAssign(float)") { rot2(V2_(0), a[1].f); } V2N("opMulAssign(float)") { V2_(0)->x *= a[1].f; V2_(0)->y *= a[1].f; } V2N("opDivAssign(float)") { V2_(0)->x /= a[1].f; V2_(0)->y /= a[1].f; }
V2N("opAddAssign(const ref Hel.Vector2)") { V2_(0)->x += V2_(1)->x; V2_(0)->y += V2_(1)->y; } V2N("opSubAssign(const ref Hel.Vector2)") { V2_(0)->x -= V2_(1)->x; V2_(0)->y -= V2_(1)->y; } V2N("opAdd(const ref Hel.Vector2)const") { V2 v = {V2_(1)->x + V2_(2)->x, V2_(1)->y + V2_(2)->y}; *V2_(0) = v; } V2N("opMul(float)const") { V2 v = {V2_(1)->x * a[2].f, V2_(1)->y * a[2].f}; *V2_(0) = v; } V2N("opNegative()const") { V2 v = {-V2_(1)->x, -V2_(1)->y}; *V2_(0) = v; }
static f32 len2_(f32 x, f32 y, f32 z) { return sq(x * x + y * y + z * z); } static void unit2_(V2 *v, f32 k) { f32 l = len2_(v->x, v->y, 0); if (l > 1e-8f) { v->x *= k / l; v->y *= k / l; } } static void unit3_(V3 *v, f32 k) { f32 l = len2_(v->x, v->y, v->z); if (l > 1e-8f) { v->x *= k / l; v->y *= k / l; v->z *= k / l; } }
static f32 dist2_(V2 *p, V2 *q) { return len2_(p->x - q->x, p->y - q->y, 0); }
V2N("distance(const ref Hel.Vector2)const") RF(dist2_(V2_(1), V2_(2))) V2N("length()const") RF(len2_(V2_(1)->x, V2_(1)->y, 0)) V2N("dot(const ref Hel.Vector2)const") RF(V2_(1)->x * V2_(2)->x + V2_(1)->y * V2_(2)->y) V2N("cross(const ref Hel.Vector2)const") RF(V2_(1)->x * V2_(2)->y - V2_(1)->y * V2_(2)->x)
V2N("isZero()const") RI(V2_(1)->x == 0 && V2_(1)->y == 0) V2N("isZeroStrict()const") RI(V2_(1)->x == 0 && V2_(1)->y == 0) V2N("opDiv(float)const") { V2 v = {V2_(1)->x / a[2].f, V2_(1)->y / a[2].f}; *V2_(0) = v; } V2N("toX0Y()const") { V3 v = {V2_(1)->x, 0, V2_(1)->y}; *V(0) = v; }
/* these four give back a value (the length it had), so the vector is the second one here */
#define L2 len2_(V2_(1)->x, V2_(1)->y, 0)
V2N("unitAssign()") { f32 l = L2; unit2_(V2_(1), 1); a[0].f = l; } V2N("permittedUnitAssign()") { f32 l = L2; unit2_(V2_(1), 1); a[0].f = l; } V2N("setLength(float)") { f32 l = L2; unit2_(V2_(1), a[2].f); a[0].f = l; } V2N("limitAssign(float)") { int big = L2 > a[2].f; if (big) unit2_(V2_(1), a[2].f); a[0].u = big; } V2N("unit()const") { V2 v = *V2_(1); unit2_(&v, 1); *V2_(0) = v; } V2N("squareLength()const") RF(V2_(1)->x * V2_(1)->x + V2_(1)->y * V2_(1)->y)
#define V3N(n) NAT("Hel.Vector3." n)
V3N("distance(const ref Hel.Vector3)const") RF(len2_(V(1)->x - V(2)->x, V(1)->y - V(2)->y, V(1)->z - V(2)->z)) V3N("squareLength()const") RF(V(1)->x * V(1)->x + V(1)->y * V(1)->y + V(1)->z * V(1)->z) V3N("dot(const ref Hel.Vector3)const") RF(V(1)->x * V(2)->x + V(1)->y * V(2)->y + V(1)->z * V(2)->z)
V3N("isZero()const") RI(V(1)->x == 0 && V(1)->y == 0 && V(1)->z == 0) V3N("isZeroStrict()const") RI(V(1)->x == 0 && V(1)->y == 0 && V(1)->z == 0) V3N("opDiv(float)const") { V3 v = {V(1)->x / a[2].f, V(1)->y / a[2].f, V(1)->z / a[2].f}; *V(0) = v; } V3N("set(float,float,float)") { *V(0) = (V3){a[1].f, a[2].f, a[3].f}; }
V3N("unit()const") { V3 v = *V(1); unit3_(&v, 1); *V(0) = v; } V3N("unitAssign()") { f32 l = len2_(V(1)->x, V(1)->y, V(1)->z); unit3_(V(1), 1); a[0].f = l; } V3N("permittedUnitAssign()") { f32 l = len2_(V(1)->x, V(1)->y, V(1)->z); unit3_(V(1), 1); a[0].f = l; } V3N("setLength(float)") { f32 l = len2_(V(1)->x, V(1)->y, V(1)->z); unit3_(V(1), a[2].f); a[0].f = l; } V3N("limitAssign(float)") { f32 l = len2_(V(1)->x, V(1)->y, V(1)->z); int big = l > a[2].f; if (big) unit3_(V(1), a[2].f); a[0].u = big; } V3N("opSubAssign(const ref Hel.Vector3)") { V(0)->x -= V(1)->x; V(0)->y -= V(1)->y; V(0)->z -= V(1)->z; } V3N("opDivAssign(float)") { V(0)->x /= a[1].f; V(0)->y /= a[1].f; V(0)->z /= a[1].f; }
V2N("isZeroLoose()const") RI(V2_(1)->x * V2_(1)->x + V2_(1)->y * V2_(1)->y < 1e-8f)
#define BXN(n) NAT("Hel.Geo.Aabb3." n)
BXN("width()const") RF(B3(1)->hi.x - B3(1)->lo.x) BXN("height()const") RF(B3(1)->hi.y - B3(1)->lo.y) BXN("depth()const") RF(B3(1)->hi.z - B3(1)->lo.z) BXN("min()const") { V3 v = B3(1)->lo; *V(0) = v; } BXN("max()const") { V3 v = B3(1)->hi; *V(0) = v; } BXN("center()const") { Box3 *b = B3(1); V3 v = {(b->lo.x + b->hi.x) / 2, (b->lo.y + b->hi.y) / 2, (b->lo.z + b->hi.z) / 2}; *V(0) = v; }
NAT("Hel.InterpUtil.HermiteMinToMin(float)") { f32 t_ = herm(a[1].f); RF(t_ * t_ * (3 - 2 * t_)) }
V2N("equalsLoose(const ref Hel.Vector2)const") RI(dist2_(V2_(1), V2_(2)) < 1e-4f) V2N("angle(const ref Hel.Vector2)const") RF(ab(m_atan2(V2_(1)->x * V2_(2)->y - V2_(1)->y * V2_(2)->x, V2_(1)->x * V2_(2)->x + V2_(1)->y * V2_(2)->y))) V2N("isFace(const ref Hel.Vector2)const") RI(V2_(1)->x * V2_(2)->x + V2_(1)->y * V2_(2)->y > 0)
static f32 d3_(V3 *p, V3 *q) { return len2_(p->x - q->x, p->y - q->y, p->z - q->z); } V3N("equalsLoose(const ref Hel.Vector3)const") RI(d3_(V(1), V(2)) < 1e-4f) V3N("equalsStrict(const ref Hel.Vector3)const") RI(V(1)->x == V(2)->x && V(1)->y == V(2)->y && V(1)->z == V(2)->z) V3N("opEquals(const ref Hel.Vector3)const") RI(V(1)->x == V(2)->x && V(1)->y == V(2)->y && V(1)->z == V(2)->z) V3N("squareDistance(const ref Hel.Vector3)const") { f32 d = d3_(V(1), V(2)); RF(d * d) }
BXN("isIntersects(const ref Hel.Geo.Aabb3)const") { Box3 *p = B3(1), *q = B3(2); RI(p->lo.x <= q->hi.x && p->hi.x >= q->lo.x && p->lo.y <= q->hi.y && p->hi.y >= q->lo.y && p->lo.z <= q->hi.z && p->hi.z >= q->lo.z) } NAT("Hel.Geo.Aabb2.height()const") RF(B2(1)->hi.y - B2(1)->lo.y) NAT("Hel.Geo.Aabb2.bottom()const") RF(B2(1)->lo.y) NAT("Hel.Geo.Aabb2.isIntersects(const ref Hel.Geo.Aabb2)const") { Box2 *p = B2(1), *q = B2(2); RI(p->lo.x <= q->hi.x && p->hi.x >= q->lo.x && p->lo.y <= q->hi.y && p->hi.y >= q->lo.y) }
/* his body: as big as Deluxe's players are counted here */
NAT("Scn.Step.Hero.BodyCollSizeCtrl.currentAmbit()const") { Obj *o = O(1); (void)o; *B3(0) = (Box3){{-.5f, 0, -.5f}, {.5f, 1, .5f}}; }
/* the world does not stop when a friend falls in a fight that others go on with; the countdown has no picture here */
NAT("Scn.Step.OStop.Requestor.isActive()") RI(1) NAT("Scn.Step.OStop.Requestor.request(int)") RI(1) NAT("Scn.Step.Info.ReviveCountDown.show()") { } NAT("Scn.Step.Info.ReviveCountDown.hide()") { }
NAT("Scn.Step.Hero.Obj.isMainPlayer()const") RI(O(1) == heroes)
/* the fallen: the game says who lies there (hx_down), the helper's own script does the rest (StateCureHelper, AnimScriptCureHelper) */
static int hx_down[4], hx_up[4];
static Obj *near_down(V3 p) { Obj *r = 0; f32 b = 1e9f; for (int i = 0; i < nhero; i++) if (hx_down[i]) { f32 x = heroes[i].pos.x - p.x, y = heroes[i].pos.y - p.y, d = x * x + y * y; if (d < b) { b = d; r = &heroes[i]; } } return r; }
NAT("Scn.Step.Hero.Manager.objNearestDeadAndRevivable(const ref Hel.Vector3)const") { Obj *r = near_down(*V(2)); *(Obj **)a[0].p = r; } NAT("Scn.Step.Hero.Manager.objFromObjId(uint)const") { Obj *r = 0; for (int i = 0; i < nhero; i++) if (heroes[i].id == a[2].i) r = &heroes[i]; *(Obj **)a[0].p = r; } NAT("Scn.Step.Hero.Obj.objId()const") RI(O(1)->id)
NAT("Scn.Step.Hero.ObjPtr.this(Scn.Step.Hero.Obj)") { *(Obj **)a[0].p = a[1].p; } NAT("Scn.Step.Hero.ObjPtr.isValid()const") RI(*(Obj **)a[1].p != 0) NAT("Scn.Step.Hero.ObjPtr.obj()const") { a[0].p = *(Obj **)a[1].p; }
static int hno(Obj *o) { return (int)(o - heroes) & 3; }
NAT("Scn.Step.Hero.Dead.isRevivable()const") RI(hx_down[hno(O(1))]) NAT("Scn.Step.Hero.Dead.isDead()const") RI(hx_down[hno(O(1))]) NAT("Scn.Step.Hero.Dead.isImmortal()const") RI(0) NAT("Scn.Step.Hero.Dead.isReviveAction()const") RI(rv_act[hno(O(1))]) NAT("Scn.Step.Hero.Dead.notifyReviveAction()") { rv_act[hno(O(0))] = 1; } NAT("Scn.Step.Hero.Dead.notifyExistReviver()") { }
/* what his own attack has just met, for ObjCollReact.OnAttackCollided */
typedef struct { Obj *o; V3 at; int power, stop, elem; } Hit; static Hit his_hit[4];
#define AI(n) NAT("Scn.Step.CharaUtil.AttackInfo." n)
#define HI (*(Hit **)a[1].p)
NAT("Scn.Step.Hero.Obj.attackInfoCtrl()const") { a[0] = a[1]; } NAT("Scn.Step.CharaUtil.AttackInfoCtrl.attackInfo()const") { *(Hit **)a[0].p = &his_hit[(int)(O(1) - heroes) & 3]; } NAT("Scn.Step.CharaUtil.AttackInfoCtrl.attackInfoRetained()const") { *(Hit **)a[0].p = &his_hit[(int)(O(1) - heroes) & 3]; }
AI("collidedPos()const") { *V(0) = HI->at; } AI("collidedPos(const ref Hel.Vector3)const") { *V(0) = HI->at; } AI("hitStopFrame()const") RI(HI->stop) AI("hitStopFrameExtra()const") RI(0) AI("attackPower()const") { DEC(0) = (f32)HI->power; }
AI("isValid()const") RI(1) AI("groupIndex()const") RI(0) AI("hitOwnerId()const") RI(HI->o ? HI->o->id : 0) AI("hitOwnerRootId()const") RI(HI->o ? HI->o->id : 0) AI("hitResistLv()const") RI(0) AI("isHitInvincible()const") RI(0) AI("invincibleEffectType()const") RI(0) AI("isHitBlock()const") RI(0) AI("hitBlockKind()const") RI(0) AI("isExistTag(string)const") RI(0)
NAT("GObj.HitStop.totalFrame()const") RI(O(1)->hitstop) NAT("GObj.HitStop.restFrame()const") RI(O(1)->hitstop) NAT("GObj.HitStop.isStopped()const") RI(O(1)->hitstop > 0) NAT("GObj.HitStop.resetStop()") { O(0)->hitstop = 0; }
/* every other engine function: by what it returns */
#include "hero_auto.h"
#define GV(n) static void g_v##n(Fiber *t, Reg *a) { if ((u64)a[0].p > 0x10000) m_set(a[0].p, 0, n); }
GV(4) GV(8) GV(12) GV(16) GV(24) GV(32) GV(36) GV(48) GV(128) static void g_none(Fiber *t, Reg *a) { } static void g_self(Fiber *t, Reg *a) { a[0] = a[1]; }
static NativeFn auto_(const char *n) { if (has(n, "Scn.Step.Hero.")) { static const char *in[] = {"Scn.Step.Chara.", "Scn.Step.CharaUtil.", "GObj."}; for (int k = 0; k < 3; k++) { char c[200]; cat(c, in[k], n + 14, 200); for (const NatRec *r = &nat_first; r < &nat_last; r++) if (r->n && s_eq(r->n, c)) return r->f; } }      /* the same thing under the name the enemies use */
    for (int i = 0; hero_auto[i].name; i++) if (s_eq(hero_auto[i].name, n)) switch (hero_auto[i].k) { case 's': return g_self; case 'z': return g_zero; case 'n': return g_none; default: { int z = hero_auto[i].n; return z == 4 ? g_v4 : z == 8 ? g_v8 : z == 12 ? g_v12 : z == 16 ? g_v16 : z == 24 ? g_v24 : z == 32 ? g_v32 : z == 36 ? g_v36 : z == 48 ? g_v48 : g_v128; } } return 0; }
/* ---- his life */
static void hero_on(int i, const char *type, int kind) {
    HX *h = &hxs[i]; Fiber *s = h->me ? h->me->sf : heroes[i].sf; m_set(h, 0, sizeof *h); Obj *o = h->me = &heroes[i]; h->on = 1; hx_hid[i & 3] = 0; h->kind = kind; cp(h->type, type, 64); cp(o->type, type, 96); o->sf = s; if (s) s->live = 0; o->state[0] = 0; o->has_next = 0; o->rate = 1; o->visible = 1; o->scale = o->scale_base = o->scale_model = o->scale_state = 1; o->use_map = 1; o->air = 1; o->anim_len = 1; o->center = (V3){0, .5f, 0}; o->radius = .5f; o->hero = 1;
    o->rh.o = o->rv.o = o->rd.o = o->rha.o = o; for (int k = 0; k < 2; k++) { h->attack[k].live = 1; h->attack[k].hero = 1; for (int b = 0; b < 8; b++) h->attack[k].atk[b].o = o; } for (int k = 0; k < 5; k++) h->gear[k].rate = 1;
    Reg r[2] = {{.p = o}, {.p = &W}}; char c[128]; Fn *f = vm_fn("Scn.Step.Hero.Common.ModelDescInit", "Exec(Scn.Step.Hero.ModelDesc)"); if (f) vm_call(f, 1, r); cat(c, type, ".ModelDescInit", 128); f = vm_fn(c, "Exec(Scn.Step.Hero.ModelDesc,const Scn.Step.ContextAccessor)"); if (f) vm_call(f, 2, r); else vm_logf("hero: no model setup");
    f = vm_fn("Scn.Step.Hero.SettingInitializer", "InitAfterCreateModule(Scn.Step.Hero.Obj)"); if (f) vm_call(f, 1, r); cat(c, type, ".Setting", 128); f = vm_fn(c, "InitAfterCreateModule(Scn.Step.Hero.Obj)"); if (f) vm_call(f, 1, r);
    cat(c, type, ".AbilityState", 128); f = vm_fn(c, "ChangeState(Scn.Step.Hero.Obj)"); if (f) vm_call(f, 1, r); else vm_logf("hero: no ability"); f = vm_fn("Scn.Step.Hero.SettingInitializer", "InitAfterSetAbility(Scn.Step.Hero.Obj)"); if (f) vm_call(f, 1, r);
    f = vm_fn("Scn.Step.Hero.StateInit", "ChangeState(Scn.Step.Hero.Obj)"); if (f) vm_call(f, 1, r); vm_logf("hero: %s is player %d, model %s, motion %s", type + 14, i + 1, o->model_path, o->anim_path); }
static void ab_change(HX *h) { int g = 0; while (h->ab_has && g++ < 4) { h->ab_has = 0; abil(h, "onEnd()"); h->acur ^= 1; cp(h->ab, h->ab_next, 128); abil(h, "onStart()"); abil(h, "setup()"); } }
static void hx_change(HX *h) { Obj *o = h->me; if (o->has_next) { for (int k = 0; k < 48; k++) { h->flag[k].prev = h->flag[k].on; h->flag[k].on = 0; } h->guard = 0; } change(o); }
static void hx_hits(HX *h);
static void hx_step(HX *h) {
    Obj *o = h->me; o->age++; h->life++; if (o->captor) { o->pos.x = o->captor->pos.x + o->cap_off.x; o->pos.y = o->captor->pos.y + o->cap_off.y; o->vel = (V3){0, 0, 0}; o->visible = 0; return; } if (o->hitstop > 0) { o->hitstop--; return; } o->state_age++; if (o->invincible > 0) o->invincible--;
    ab_change(h); hx_change(h); abil(h, "procAnim()"); o->sf_new = 0; if (o->sf && o->sf->live) vm_run(o->sf); st(o, "procAnim()"); if (o->sf_new && o->sf && o->sf->live) { o->sf_new = 0; vm_run(o->sf); } m_set(o->trig, 0, sizeof o->trig); if (o->has_next) { hx_change(h); if (o->sf_new && o->sf && o->sf->live) { o->sf_new = 0; vm_run(o->sf); } }
    Obj *an[2] = {o, &h->gear[1]}; for (int k = 0; k < 2; k++) { Obj *q = an[k]; q->looped = 0; q->frame += q->rate; if (q->frame >= q->anim_len) { q->anim_end = 1; if (q->anim_loop) { q->anim_end = 0; q->looped = 1; while (q->frame >= q->anim_len && q->anim_len > 0) q->frame -= q->anim_len; } else q->frame = q->anim_len; } }
    st(o, "procMove()"); abil(h, "procMove()"); o->wall = 0; if (o->pos.x < W.left + o->radius) { o->pos.x = W.left + o->radius; o->wall = 1; if (o->vel.x < 0) o->vel.x = 0; } if (o->pos.x > W.right - o->radius) { o->pos.x = W.right - o->radius; o->wall = 2; if (o->vel.x > 0) o->vel.x = 0; }
    o->land = 0; if (o->pos.y <= W.ground && o->vel.y <= 0) { o->pos.y = W.ground; o->land = o->air; o->air = 0; h->jumping = 0; h->hovers = 0; } else if (o->pos.y > W.ground + .001f) o->air = 1;
    st(o, "procFixPos()"); abil(h, "procFixPos()"); turn(&o->rh); turn(&o->rv); turn(&o->rd); turn(&o->rha); o->placed = 0; hx_hits(h); }
/* ---- where his attacks meet the boss and his things. The game (or the test) does what follows for the one that is hit */
static void (*hx_struck)(int who, Obj *t, int power, int elem, V3 at); static struct { int id, age; } met[4][2][8][96];
static int areas(Obj *t, u32 elem, Box3 *out) { int n = 0; V3 c = mid(t); for (int b = 0; b < 9; b++) { Branch *q = b < 8 ? &t->hit[b] : &t->root; if (b < 8 ? !q->active : !t->body_hits) continue; if (q->e_op == 3 || (q->e_op && ((elem & q->e_mask) == q->e_value) != (q->e_op == 1))) continue; for (int i = 0; i < q->n && n < 32; i++) { Box3 x = q->box[i]; x.lo.x += c.x; x.hi.x += c.x; x.lo.y += c.y; x.hi.y += c.y; out[n++] = x; } }
    if (!n && t->body_hits && !t->no_body) { f32 r = t->radius; out[n++] = (Box3){{c.x - r, c.y - r, 0}, {c.x + r, c.y + r, 0}}; } return n; }
static void hx_hits(HX *h) {
    int who = (int)(h - hxs); Obj *o = h->me; if (!h->on || o->captor || o->hp <= 0) return;
    for (int k = 0; k < 2; k++) for (int b = 0; b < 8; b++) { Branch *q = &h->attack[k].atk[b]; if (!q->active || !q->n || q->power <= 0) { for (int i = 0; i < 96; i++) met[who][k][b][i].id = 0; continue; }
        for (int i = 0; i < 96; i++) { Obj *t = &pool_o[i]; if (!t->live || t->dying || (t->hp <= 0 && !i) || has(t->type, "Kibidango")) continue; if (met[who][k][b][i].id == t->id && h->life - met[who][k][b][i].age < (q->serial ? q->serial : 60)) continue;
            static Box3 ar[32]; int n = areas(t, (u32)q->elem, ar), hit = 0; V3 at; f32 oy = o->pos.y + (k ? 0 : o->center.y);
            for (int j = 0; j < q->n && !hit; j++) for (int m = 0; m < n && !hit; m++) { f32 l = o->pos.x + q->box[j].lo.x, r = o->pos.x + q->box[j].hi.x, d = oy + q->box[j].lo.y, u = oy + q->box[j].hi.y; if (l < ar[m].hi.x && r > ar[m].lo.x && d < ar[m].hi.y && u > ar[m].lo.y) { hit = 1; if (l < ar[m].lo.x) l = ar[m].lo.x; if (r > ar[m].hi.x) r = ar[m].hi.x; if (d < ar[m].lo.y) d = ar[m].lo.y; if (u > ar[m].hi.y) u = ar[m].hi.y; at = (V3){(l + r) / 2, (d + u) / 2, 0}; } }
            if (!hit) continue; met[who][k][b][i].id = t->id; met[who][k][b][i].age = h->life; his_hit[who] = (Hit){t, at, q->power, q->set & 2 ? q->stop1 : 2, q->elem}; if (hx_struck) hx_struck(who, t, q->power, q->elem, at); if (!i) { Reg r = {.p = o}; Fn *f = vm_fn("Scn.Step.Hero.ObjCollReact", "OnAttackCollided(Scn.Step.Hero.Obj)"); if (f) vm_call(f, 1, &r); } } } }
#define BLOW_ANGLE 60.f
static Branch *blow_of(void *d);
#define DI(n) NAT("Scn.Step.CharaUtil.DamageInfo." n)
DI("speed()const") { Branch *q = blow_of(a[1].p); a[0].u = 0; a[0].f = q->blow_speed > 0 ? q->blow_speed : .2f; } DI("angle()const") { Branch *q = blow_of(a[1].p); a[0].u = 0; a[0].f = q->set & 1 ? q->angle * 180 / PI : BLOW_ANGLE; } DI("angleRandRange()const") { Branch *q = blow_of(a[1].p); a[0].u = 0; a[0].f = q->set & 1 ? q->angle_r * 180 / PI : 5; } DI("duration()const") { Branch *q = blow_of(a[1].p); a[0].u = 0; a[0].i = q->blow_frames ? q->blow_frames : 20; }
/* he is hit: the numbers of the attack, then his own script (ObjCollReact.OnDamaged) */
/* what an attack has that sets nothing else (OColl.AttackData as it is made): speed 0.2 at BLOW_ANGLE degrees give or take 5, 20 frames, pauses 2 and 8, again after 60 frames */
static Branch *blow_[4]; static Branch no_blow;
static int blow_now; static Branch *blow_of(void *d) { (void)d; return blow_[blow_now] ? blow_[blow_now] : &no_blow; }
static int hx_hurt(int who, Obj *by, Branch *q, V3 at) { if (!q) q = &no_blow; int power = q->power, elem = q->elem;
    HX *h = &hxs[who]; Obj *o = h->me; if (!h->on || o->hp <= 0 || o->invincible > 0 || o->captor) return 0; o->dmg.elem = elem ? elem : 1; o->dmg.blow = q->blow_type; o->dmg.stop = q->set & 2 ? q->stop2 : 8; blow_[who] = q; blow_now = who; o->dmg.power = power; o->dmg.at = at; int was = o->hp;
    Reg r = {.p = o}; Fn *f = vm_fn("Scn.Step.Hero.ObjCollReact", "OnDamaged(Scn.Step.Hero.Obj)"); if (f) vm_call(f, 1, &r); (void)by; vm_logf("hero: hurt for %d, %d of %d left, next %s", power, o->hp, was, o->has_next ? o->next + 14 : "no state"); return was != o->hp; }
static void hx_run(int who, const char *cls, const char *fn) { Reg r = {.p = &heroes[who]}; Fn *f = vm_fn(cls, fn); if (f) vm_call(f, 1, &r); else vm_logf("hero: no %s", cls); }
