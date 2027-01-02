/* A player who is a Star Allies character: his own scripts (states, ability, movement) run here for one of heroes[]. The numbers and rules are those of the
   Star Allies program: movement of CommonParam, double press within 12 frames to run, buttons by their number in ButtonShift */
typedef struct { int on, prev; } Flag; typedef struct { int v, max; } Charge;
typedef struct {
    int on, kind, slot; char type[64]; Obj *me; Flag flag[48]; Charge charge[16];
    u64 hold, trig, last, hist[32], twice, exl, exr; int since[48]; int nh;
    int tapl, tapr, run_held, air_run, ground_run, ground_left, run_off; u64 kl, kr, krun;
    char ab[128], ab_next[128]; u8 abuf[2][1024]; int acur, ab_has;
    int guard, guard_scr[2], hovers, jumping; f32 jump_y, jump0; int prev_script; u32 se[32][8]; int sub[8]; int life;
    char entry[700][28], apath[64][64]; u8 eslot[700]; int auto_slot; Obj attack[2], gear[5]; int gear_kind[5]; int seen[8]; f32 fall, fall_y; const char *node[20], *gnode[8]; char gentry[40][28]; int gbind; const char *script[655];
    /* what he carries: its place against the point it hangs on, a script's own matrix for one of its points (kept until taken back), and whether that is due after the picture */
    f32 rt[3][4], nrt[3][4]; int rt_on, nrt_on, fix_due; const char *nrt_at; int back, back_n; u32 back_who[8];
    /* his voices when he is hurt (voice.c), and how far his step was in the last animation of his feet */
    u32 vo[9][8]; int vo_n[9]; f32 foot; int foot_anim, run_dust;
    /* his upper body looks at the place of a scene (Hero.ModelUpperBodyRotCtrl): 1 looks, 2 goes back, for how long, and where it looked last */
    int look, look_n, look_life, look_up; V3 look_d;
    /* little health left (Hero.Pinch): the share of his health, now and before; who forbids that it shows (a bit each), and whether it showed */
    f32 part, part_was; u32 pinch_no; int pinch_on;
    /* how big his body is for blows (Hero.BodyCollSizeCtrl): the kind a state has asked for, and the one each state begins with */
    int body, body0;
} HX; static void demo_ask(HX *h); static void foot_step(HX *h);
static HX hxs[4]; static Fx hfx[4][40];
/* the same for a player who is the game's own (Kirby): the original's hero script has him only while it runs, and star_whispy.c carries place, pose and turning over to him */
static HX hxg[4]; static Obj ghosts[4]; static int ghost_drop[4];
static int is_ghost(Obj *o) { return o >= ghosts && o < ghosts + 4; } static int hidx(Obj *o) { return is_ghost(o) ? 4 + (int)(o - ghosts) : (int)(o - heroes) & 3; }
 static Obj *hx_of_part(Obj *o) { return o; }
static HX *hx(void *p) { for (int i = 0; i < 4; i++) { if (p == &ghosts[i] || ((u8 *)p >= (u8 *)&hxg[i] && (u8 *)p < (u8 *)(&hxg[i] + 1))) return &hxg[i]; if (p == &heroes[i]) return &hxs[i]; if ((u8 *)p >= (u8 *)&hxs[i] && (u8 *)p < (u8 *)(&hxs[i] + 1)) return &hxs[i]; } return &hxs[0]; }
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
/* 20d7e8: held for exactly the last n frames; 20d8ac: let go in this frame after n frames at most */
HID_("isTriggerContinue(const ref Scn.Step.Hero.ButtonMask,uint)const") { HX *h = HO(1); u64 m = BM(2); int n = a[3].i, ok = n > 0 && n + 1 <= h->nh; for (int i = 0; i < n && ok; i++) if (!(past(h, i) & m)) ok = 0; if (ok && past(h, n) & m) ok = 0; RI(ok) }
HID_("isQuickRelease(const ref Scn.Step.Hero.ButtonMask,uint)const") { HX *h = HO(1); u64 m = BM(2); int n = a[3].i, ok = 0; if (n > 0 && n + 2 <= h->nh && !(past(h, 0) & m) && past(h, 1) & m) for (int i = 2; i < n + 2 && !ok; i++) if (!(past(h, i) & m)) ok = 1; RI(ok) }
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
/* on the ship or at a switch he hangs on: the second core turns his eye away from nobody then (LastBoss.Core2nd.Custom) */
FL_(28, "gimmickRide") FL_(29, "canTrustControlInSpecificSituation")
#define FB_(k, n) NAT("Scn.Step.Hero.BasicActionChecker." n "()") { a[0].p = &HO(1)->flag[k]; } NAT("Scn.Step.Hero.BasicActionChecker." n "()const") { a[0].p = &HO(1)->flag[k]; }
FB_(23, "bigParasol") FB_(24, "bombDanger") FB_(25, "forbidJumpEnd") FB_(26, "forbidPassThroughLand") FB_(27, "haveBomb")
static int is_sflag(void *p); static int is_flag(void *p) { if (is_sflag(p)) return 1; for (int i = 0; i < 4; i++) if ((p >= (void *)hxg[i].flag && p < (void *)(hxg[i].flag + 48)) || (p >= (void *)hxs[i].flag && p < (void *)(hxs[i].flag + 48))) return 1; return 0; }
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
NAT("Scn.Step.CharaUtil.MapCollResult.isHitWallFront()const") RI(((int *)a[1].p)[1] == (((int *)a[1].p)[2] ? 2 : 1)) NAT("Scn.Step.CharaUtil.MapCollResult.isHitWallBack()const") RI(((int *)a[1].p)[1] == (((int *)a[1].p)[2] ? 1 : 2)) NAT("Scn.Step.CharaUtil.MapCollResult.isHitWallL()const") RI(((int *)a[1].p)[1] == 1) NAT("Scn.Step.CharaUtil.MapCollResult.isHitWallR()const") RI(((int *)a[1].p)[1] == 2) NAT("MColl.LandManager.gridWidth()const") RF(1) NAT("MColl.LandManager.isExistLand(const ref Hel.Vector2,int)const") RI(((V2 *)a[2].p)->y < W.ground)
NAT("GObj.HitPoint.set(const ref Util.Decimal)") { O(0)->hp = (int)*(f32 *)a[1].p; }
NAT("Scn.Step.ContextAccessor.isArena()const") RI(W.mode_arena)
/* ---- time the scripts count */
#define CH(i) ((Charge *)a[i].p)
NAT("Scn.Step.Hero.FrameChecker.charge(int)") { { Charge *q = &HO(1)->charge[a[2].w & 15]; if ((a[2].w & 15) == 7 && !q->max) q->max = 70; a[0].p = q; } } NAT("Scn.Step.Hero.FrameChecker.charge(int)const") { { Charge *q = &HO(1)->charge[a[2].w & 15]; if ((a[2].w & 15) == 7 && !q->max) q->max = 70; a[0].p = q; } }
NAT("Scn.Step.CharaUtil.ChargeFrame.init(int)") { CH(0)->v = 0; CH(0)->max = a[1].i; } NAT("Scn.Step.CharaUtil.ChargeFrame.charge()") { if (CH(0)->v < CH(0)->max) CH(0)->v++; } NAT("Scn.Step.CharaUtil.ChargeFrame.frame()const") RI(CH(1)->v) NAT("Scn.Step.CharaUtil.ChargeFrame.isFull()const") RI(CH(1)->v >= CH(1)->max) NAT("Scn.Step.CharaUtil.ChargeFrame.reset()") { CH(0)->v = 0; }
NAT("Hel.Util.FrameCounter.advance(int)") { Count *q = a[0].p; q->cur += a[1].i; if (q->cur > q->total) q->cur = q->total; }
/* ---- ability */
#define AB(n) NAT("Scn.Step.Hero.AbilityCtrl." n)
static int kind_of(HX *h); AB("kind()const") RI(kind_of(HO(1))) AB("setNextAbilityState(string,register)") { HX *h = HO(0); int n = vm_size(a[1].p); if (n > 1024) n = 1024; cp(h->ab_next, a[1].p, 128); m_cpy(h->abuf[h->acur ^ 1], a[2].p, n); h->ab_has = 1; }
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
static void hx_script_new(Obj *o); static void script_go(Fiber *t, HX *h, int kind); NAT("Scn.Step.Hero.Script.start(int)") { script_go(t, HO(0), a[1].i); }
static int hero_args(HX *h, int kind, const char **sig);
static void script_go(Fiber *t, HX *h, int kind) { Reg a[2] = {{.u = 0}, {.u = (u32)kind}}; if (!h->on) return; Obj *o = h->me; hx_script_new(o); h->prev_script = o->script; o->script = a[1].i; const char *n = vm_enum("Scn.Step.Hero.AnimScriptKind", a[1].i); char c[128], fn[96]; const char *sig; int with = hero_args(h, a[1].i, &sig); cat(fn, "Exec", sig, 96); int ok = 0; const char *own = a[1].w < 655 ? h->script[a[1].w] : 0; if (own && own[0]) { static char told[655]; if (a[1].w < 655 && !told[a[1].w]) { told[a[1].w] = 1; vm_logf("hero: script %d is %s", a[1].i, own); } cp(c, own, 128); if (vm_cls(c)) ok = 1; else { int k = s_len(c); while (k && c[k] != '.') k--; cat(fn, c + k + 1, sig, 96); c[k] = 0; ok = vm_cls(c) != 0; if (!ok) { char l[128]; cat(l, "Scn.Step.Hero.", c, 128); if (vm_cls(l)) { cp(c, l, 128); ok = 1; } } if (!ok) cat(fn, "Exec", sig, 96); } } if (!ok && n) ok = split_script(n, c); if (!ok) { vm_logf("hero: no script %d %s", a[1].i, n ? n : ""); if (o->sf) o->sf->live = 0; return; }
    for (int k = 0; k < 2; k++) for (int b = 0; b < 8; b++) h->attack[k].atk[b].n = 0; m_set(o->trig, 0, sizeof o->trig); run_named(o, &o->sf, c, fn); run_with[0] = 0; (void)with; o->sf_new = 1; if (t == o->sf) t->live = 0; abil(h, "onScriptChanged()"); }
/* a script given by its full name: what the boss does to a player (HeroAnimScriptBlowUp) */
static void ride_script(Obj *o, const char *s); NAT("Scn.Step.Hero.Script.startExt(string)") { HX *h = HO(0); if (!h->on) ride_script(O(0), a[1].p); if (!h->on || !a[1].p) return; Obj *o = h->me; char c[160], fn[96]; cp(c, a[1].p, 160); int e = 0; while (c[e] && c[e] != '(') e++; int k = e; while (k && c[k] != '.') k--; cp(fn, c + k + 1, 96); c[k] = 0;
    if (!vm_fn(c, fn)) { vm_logf("hero: no script %s %s", c, fn); return; } hx_script_new(o); h->prev_script = o->script; o->script = -1;
    for (int q = 0; q < 2; q++) for (int b = 0; b < 8; b++) h->attack[q].atk[b].n = 0; m_set(o->trig, 0, sizeof o->trig); run_named(o, &o->sf, c, fn); o->sf_new = 1; if (t == o->sf) t->live = 0; abil(h, "onScriptChanged()"); }
/* A player of Deluxe's own on the ship (ride.c). Which move it is stands in the original's list (Hero.Common.ModelDescInit); the lengths are those of the player he is. mv_name: what is to be seen now, mv_new: counts each time one begins */
const char *mv_name[4]; int mv_new[4], mv_kind[4]; f32 mv_blend[4];
static int rider(const Obj *o) { return o >= heroes && o < heroes + 4 ? (int)(o - heroes) : -1; }
static const char *const RIDER[4][2] = {{"Common/Twinklestar/Kirby", "Common/Hero/Kirby/Normal/Motion"}, {"Common/Twinklestar/Metaknight", "Common/Hero/Metaknight/Motion"}, {"Common/Twinklestar/Dedede", "Common/Hero/Dedede/Motion"}, {"Common/Twinklestar/Waddledee", "Common/Hero/Waddledee/Motion"}};
static void ride_look(Obj *o) {
    static const struct { int k; const char *n; int usual; } R[] = {{32, "Fall", 1}, {131, "Hover", 0}, {132, "Wait01", 0}, {133, "RideOn", 0}, {134, "RideOnGround", 0}, {135, "RideOffGround", 0}, {138, "DeathFall", 1}, {141, "DamageEtc", 1}};
    int w = rider(o); if (w < 0) return; const char *n = 0; int u = 0; for (int i = 0; i < 8; i++) if (R[i].k == o->anim) n = R[i].n, u = R[i].usual; if (o->anim == 47 && (s_eq(o->aname[47], "FirstDemo") || s_eq(o->aname[47], "TwinkleStarRide"))) n = o->aname[47], u = 2;
    mv_name[w] = n; if (!n) return; mv_new[w]++; mv_blend[w] = o->blend; const char *p = u < 2 ? RIDER[mv_kind[w] & 3][u] : s_eq(n, "FirstDemo") ? "Step/Enemy/LastBoss/FirstDemoCut03/Kirby" : "Step/Demo/LastCloseContest/TwinkleStarRideCut01/Kirby";
    for (int i = 0; i < nai; i++) if (s_eq(ai[i].name, n) && s_eq(ai[i].path, p)) { o->anim_len = ai[i].len; o->anim_loop = ai[i].loop; return; } vm_logf("ride: length not known: %s", n); }
/* model().script().startExt(<class>.Exec(Scn.Step.Hero.Obj)) for such a player: only the scripts of the ship */
static void ride_script(Obj *o, const char *s) { if (!s || rider(o) < 0 || !has(s, "TwinkleShip.HeroAnimScriptRide")) return; char c[160]; cp(c, s, 160); int e = 0; while (c[e] && c[e] != '(') e++; int k = e; while (k && c[k] != '.') k--; char fn[96]; cp(fn, c + k + 1, 96); c[k] = 0; run_named(o, &o->sf, c, fn); o->sf_new = 0; vm_logf("ride: player %d %s", rider(o) + 1, c + 45); }
static void ride_clock(Obj *o) { if (o->anim_len <= 0) return; o->looped = 0; o->frame += o->rate; if (o->frame >= o->anim_len) { if (o->anim_loop) o->frame -= o->anim_len, o->looped = 1; else o->frame = o->anim_len, o->anim_end = 1; } }
static void look_(HX *h, Obj *o, const char *nme, const char *path) { o->anim_len = 1; o->anim_loop = 0; cp(o->anim_name, nme, 64); for (int i = 0; i < nai; i++) if (s_eq(ai[i].name, nme) && s_eq(ai[i].path, path)) { o->anim_len = ai[i].len; o->anim_loop = ai[i].loop; return; } vm_logf("hero: animation length not known: %s %s", path, nme); }
static const char *entry_(HX *h, int k) { if (k >= 0 && k < 700 && h->entry[k][0]) return h->entry[k]; const char *n = vm_enum("Scn.Step.Hero.AnimKind", k); return n ? n : ""; }
static void hero_look(Obj *o) { HX *h = hx(o); if (!h->on) ride_look(o); if (!h->on || !(o == h->me || o == &h->gear[1])) return; if (o == &h->gear[1]) { if (!h->gentry[o->anim >= 0 && o->anim < 40 ? o->anim : 0][0]) return; look_(h, o, o->anim >= 0 && o->anim < 40 ? h->gentry[o->anim] : "", o->anim_path); return; } { int k = o->anim, s = k >= 0 && k < 700 && h->entry[k][0] ? h->eslot[k] : 0; look_(h, o, entry_(h, k), h->apath[s][0] ? h->apath[s] : o->anim_path); } }
/* the mode: 0 once, 1 again and again, otherwise as the file says */
static void start_(Obj *o, int k, int mode, f32 blend) { play(o, k, blend); if (mode == 0) o->anim_loop = 0; if (mode == 1) o->anim_loop = 1; }
NAT("GObj.Anim.start(int)") { start_(O(0), a[1].i, 0, 0); }      /* no mode given is mode 0, once (sa 5dd84) */
NAT("GObj.Anim.interpReset()") { O(0)->blend = 0; }      /* the change is not gradual after all (sa 5dd6c) */ NAT("GObj.Anim.isEntrySet(int)const") { Obj *o = O(1); int k = a[2].i; RI(o->hero && k >= 0 && k < 700 && hx(o)->entry[k][0]) }
 NAT("GObj.Anim.start(int,Util.AnimMode)") { start_(O(0), a[1].i, a[2].i, 0); } NAT("GObj.Anim.start(int,Util.AnimMode,float)") { start_(O(0), a[1].i, a[2].i, a[3].f); } NAT("GObj.Anim.changeAnimMode(Util.AnimMode)") { O(0)->anim_loop = a[1].i == 1; }
NAT("Scn.Step.Hero.Model.isAllEnd()") RI(O(1)->anim_end && (!O(1)->sf || !O(1)->sf->live))      /* sa 21988c: the animation and the script (2288dc) */
NAT("Scn.Step.Hero.SubAnimCtrl.set(int,int)") { HO(0)->sub[a[1].w & 7] = a[2].i + 1; }      /* 0: none, otherwise SubAnimScriptKind + 1 */ NAT("Scn.Step.Hero.SubAnimCtrl.clear(int)") { HO(0)->sub[a[1].w & 7] = 0; } NAT("Scn.Step.Hero.SubAnimCtrl.isEnabled(int)const") RI(HO(1)->sub[a[2].w & 7] != 0)
/* each animation belongs to one of the hero's motion files: setAnimPath names file n, and an entry takes the file that setAnimDataAutoSlot chose last, or the one it names itself */
NAT("Scn.Step.Hero.ModelDesc.setAnimDataAutoSlot(int)") { HO(0)->auto_slot = a[1].w < 64 ? a[1].i : 0; } NAT("Scn.Step.Hero.ModelDesc.setAnimDataEntry(int,string)") { HX *h = HO(0); if (a[1].i >= 0 && a[1].i < 700) cp(h->entry[a[1].i], a[2].p, 28), h->eslot[a[1].i] = (u8)h->auto_slot; } NAT("Scn.Step.Hero.ModelDesc.setAnimDataEntry(int,string,int)") { HX *h = HO(0); if (a[1].i >= 0 && a[1].i < 700) cp(h->entry[a[1].i], a[2].p, 28), h->eslot[a[1].i] = a[3].w < 64 ? (u8)a[3].i : 0; }
static struct { short v[2]; u8 n; } hero_arg[8][655];      /* the numbers an entry gives its script: hxs, then hxg */
static int hx_row(HX *h) { return h >= hxg && h < hxg + 4 ? 4 + (int)(h - hxg) : (int)(h - hxs) & 3; }
static int hero_args(HX *h, int kind, const char **sig) { static const char *const f[3] = {"(Scn.Step.Hero.Obj)", "(Scn.Step.Hero.Obj,int)", "(Scn.Step.Hero.Obj,int,int)"}; int n = kind >= 0 && kind < 655 ? hero_arg[hx_row(h)][kind].n : 0; *sig = f[n]; run_with[0] = n; run_with[1] = n ? hero_arg[hx_row(h)][kind].v[0] : 0; run_with[2] = n ? hero_arg[hx_row(h)][kind].v[1] : 0; return n; }
#define SDE(k) { HX *h = HO(0); if (a[1].w < 655) { int w = hx_row(h); h->script[a[1].w] = a[2].p; hero_arg[w][a[1].w].n = k; hero_arg[w][a[1].w].v[0] = k > 0 ? (short)a[3].i : 0; hero_arg[w][a[1].w].v[1] = k > 1 ? (short)a[4].i : 0; } }
NAT("Scn.Step.Hero.ModelDesc.setScriptDataEntry(int,string)") SDE(0) NAT("Scn.Step.Hero.ModelDesc.setScriptDataEntry(int,string,int)") SDE(1) NAT("Scn.Step.Hero.ModelDesc.setScriptDataEntry(int,string,int,int)") SDE(2)
NAT("Scn.Step.Hero.ModelDesc.setModelPath(string)") { cp(O(0)->model_path, a[1].p, 96); } NAT("Scn.Step.Hero.ModelDesc.setAnimPath(int,string)") { if (a[1].w < 64) cp(HO(0)->apath[a[1].w], a[2].p, 64); if (has(a[2].p, "/Motion") && !has(a[2].p, "Parasol")) cp(O(0)->anim_path, a[2].p, 96); }
/* ---- what he wears and holds: hat, thing in the hand */
#define GE(n, k) NAT("Scn.Step.Hero.GearSet." n "()") { a[0].p = &HO(1)->gear[k]; }
GE("hat", 0) GE("top2", 1) GE("rightHand", 2) GE("floater", 3) GE("goggle", 4)
static HX *gear_for;
#define GR(n) NAT("Scn.Step.Hero.Gear." n)
static int gear_no(HX *h, Obj *g) { return (int)(g - h->gear) & 7; }
GR("set(int)") { HX *h = HO(0); Obj *g = O(0); int k = gear_no(h, g); g->live = 1; g->hero = 0; g->visible = 1; g->rate = 1; g->nplay++; h->gear_kind[k] = a[1].i; if (k == 1) { gear_for = h; h->gbind = -1; g->anim_path[0] = g->model_path[0] = 0; m_set(h->gentry, 0, sizeof h->gentry); h->rt_on = h->nrt_on = 0; h->fix_due = 0; h->back = h->back_n = 0; Fn *f = vm_fn("Scn.Step.Hero.GearModelDescInit", "Exec(Scn.Step.Hero.GearModelDescRepos,int,int)"); Reg r[3] = {{.p = g}, {.i = 0}, {.i = a[1].i}}; /* the kind is the last one: as the second it was read as kind 0, the floater, and the parasol had no animations */ if (f) vm_call(f, 3, r); gear_for = 0; g->hero = 1; if (!g->anim_path[0]) cp(g->anim_path, g->model_path, 96); /* no file of their own named: the animations are in the model's (sa 2070c0) */ cp(g->type, "Scn.Step.Hero.Parasol.Gear", 96); } } GR("clear()") { O(0)->live = 0; } GR("isValid()const") RI(O(1)->live) GR("setIsVisible(bool)") { O(0)->visible = a[1].w != 0; } /* its place (sa 1090a8 -> 4bc28): world = the point it hangs on, with axes made one long, then this matrix */
GR("setModelRTMtx(const ref Hel.Matrix34)") { HX *h = HO(0); if (O(0) == &h->gear[1]) { m_cpy(h->rt, a[1].p, 48); h->rt_on = 1; } } GR("resetModelRTMtx()") { HX *h = HO(0); if (O(0) == &h->gear[1]) h->rt_on = 0; }
static int hero_gear(Obj *o) { for (int i = 0; i < 4; i++) if (hxs[i].on && o >= hxs[i].gear && o < hxs[i].gear + 5) return 1; return 0; }
static int gear_rt(Node *n, const M34 *m) { if (!n->o || !hero_gear(n->o)) return 0; HX *h = hx(n->o); if (n->o != &h->gear[1]) return 1; h->nrt_on = m != 0; if (m) { m_cpy(h->nrt, m, 48); h->nrt_at = BONE(*n); } return 1; }
/* Hero.WearBack (sa 22f064..22f48c): on his back while somebody asks for it. Of the engine's own reasons (riding, carrying, sitting on another) none exists in this fight */
static void abil(HX *h, const char *fn); static void back_set(HX *h, u32 who, int on) { int i = 0; while (i < h->back_n && h->back_who[i] != who) i++; if (on ? i < h->back_n || h->back_n >= 8 : i >= h->back_n) return; if (on) h->back_who[h->back_n++] = who; else h->back_who[i] = h->back_who[--h->back_n]; int now = h->back_n > 0; if (now != h->back) { h->back = now; abil(h, now ? "onWearBackStart()" : "onWearBackEnd()"); } }
#define WB(n) NAT("Scn.Step.Hero.WearBack." n)
WB("setForce()") { back_set(HO(0), 0, 1); } WB("setForce(uint)") { back_set(HO(0), a[1].w, 1); } WB("unsetForce()") { back_set(HO(0), 0, 0); } WB("unsetForce(uint)") { back_set(HO(0), a[1].w, 0); } WB("isBack()const") RI(HO(1)->back)
GR("changeParentNode(uint)") { O(0)->sub[0] = a[1].i; }
GR("anim()") { a[0] = a[1]; }
/* the points of his body and of the parasol the scripts ask for, by the names in his model */
static Node node_(HX *h, Obj *o, int k) { int g = o >= h->gear && o < h->gear + 5; if (g) return (Node){o, -1, k >= 0 && k < 8 && h->gnode[k] ? bone_w(h->gnode[k]) : 0}; return (Node){h->me, -1, k >= 0 && k < 20 && h->node[k] ? bone_w(h->node[k]) : 0}; }
NAT("Scn.Step.Hero.Model.node(uint)") { *(Node *)a[0].p = node_(HO(1), O(1), a[2].i); } NAT("Scn.Step.Hero.Model.node(string)") { *(Node *)a[0].p = (Node){HO(1)->me, -1, bone_w(a[2].p)}; } GR("node(uint)") { *(Node *)a[0].p = node_(HO(1), O(1), a[2].i); }
NAT("Scn.Step.Hero.ModelDesc.setNodeName(int,string)") { HX *h = HO(0); if (a[1].w < 20) h->node[a[1].w] = a[2].p; }
/* the parasol's own list: names of its animations and points */
NAT("Scn.Step.Hero.GearModelDescRepos.getModelDesc(int)") { a[0].p = a[1].p; } NAT("Scn.Step.Hero.GearModelDesc.setAnimDataEntry(int,string)") { if (gear_for && a[1].w < 40) cp(gear_for->gentry[a[1].w], a[2].p, 28); } NAT("Scn.Step.Hero.GearModelDesc.setNodeName(int,string)") { if (gear_for && a[1].w < 8) gear_for->gnode[a[1].w] = a[2].p; } NAT("Scn.Step.Hero.GearModelDesc.setAnimPath(string)") { if (gear_for) cp(gear_for->gear[1].anim_path, a[1].p, 96); } NAT("Scn.Step.Hero.GearModelDesc.setAnimDefaultBindNodeIndex(int)") { if (gear_for) gear_for->gbind = a[1].i; } NAT("Scn.Step.Hero.GearModelDesc.setModelPath(string)") { if (gear_for) cp(gear_for->gear[1].model_path, a[1].p, 96); }
/* ---- where he hits: headbutts (attackAnim) and the ability (attackAbilityAnim, attackAbilityPerm) apart */
NAT("Scn.Step.Hero.ObjColl.attackAnim()") { a[0].p = &HO(1)->attack[0]; } NAT("Scn.Step.Hero.ObjColl.attackAbilityAnim()") { a[0].p = &HO(1)->attack[1]; } NAT("Scn.Step.Hero.ObjColl.attackAbilityPerm()") { a[0].p = &HO(1)->attack[1]; }
NAT("OColl.AttackData.setPower(const ref Util.Decimal)") { BD->power = (int)*(f32 *)a[1].p; } NAT("OColl.AttackData.element()const") RI(((Branch *)a[1].p)->elem) NAT("OColl.AttackData.addElement(uint)") { BD->elem |= a[1].i; } NAT("OColl.AttackData.setSerialHitFrame(int)") { BD->serial = a[1].i; } NAT("OColl.AttackData.setHitStopFrame(int)") { BD->stop1 = BD->stop2 = a[1].i; BD->set |= 2; } NAT("OColl.AttackData.setHitStopFrame(int,int)") { BD->stop1 = a[1].i; BD->stop2 = a[2].i; BD->set |= 2; }
NAT("OColl.AttackData.setBlowAngle(const ref Hel.Util.Angle,const ref Hel.Util.Angle)") { BD->angle = *(f32 *)a[1].p; BD->angle_r = *(f32 *)a[2].p; BD->set |= 1; } NAT("Scn.Step.OColl.AttackBranchProxy.resetAttackData()") { if (to_root(BR(0))) return; BR(0)->power = 0; BR(0)->team_only = BR(0)->team_not = 0; BR(0)->elem = 0; BR(0)->break_lv = 0, BR(0)->cr = 0, BR(0)->combo = 0; BR(0)->blow_frames = BR(0)->serial = BR(0)->set = BR(0)->blow_type = BR(0)->effect = 0; BR(0)->blow_speed = 0; }
NAT("Scn.Step.Hero.Target.modelTarget()const") { a[0] = a[1]; }
/* numbers with one decimal place; here a plain float */
#define UD(n) NAT("Util.Decimal." n)
static int cmp_(f32 a, f32 b) { return a < b - .001f ? -1 : a > b + .001f; }
UD("this(float)") { DEC(0) = a[1].f; } UD("this(const ref Util.Decimal)") { DEC(0) = DEC(1); } UD("set(int)") { DEC(0) = (f32)a[1].i; } UD("set(float)") { DEC(0) = a[1].f; } UD("set(const ref Util.Decimal)") { DEC(0) = DEC(1); } UD("setTenfoldValue(int)") { DEC(0) = a[1].i * .1f; } UD("tenfoldValue()const") RI((int)(DEC(1) * 10 + .5f))
UD("add(int)") { DEC(0) += a[1].i; } UD("add(float)") { DEC(0) += a[1].f; } UD("add(const ref Util.Decimal)") { DEC(0) += DEC(1); } UD("mul(int)") { DEC(0) *= a[1].i; } UD("mul(float)") { DEC(0) *= a[1].f; } UD("mul(const ref Util.Decimal)") { DEC(0) *= DEC(1); }
UD("opCmp(int)const") RI(cmp_(DEC(1), (f32)a[2].i)) UD("opCmp(float)const") RI(cmp_(DEC(1), a[2].f)) UD("opCmp(const ref Util.Decimal)const") RI(cmp_(DEC(1), DEC(2))) UD("opEquals(int)const") RI(!cmp_(DEC(1), (f32)a[2].i)) UD("opEquals(float)const") RI(!cmp_(DEC(1), a[2].f)) UD("opEquals(const ref Util.Decimal)const") RI(!cmp_(DEC(1), DEC(2)))
UD("opAdd(const ref Util.Decimal)const") { f32 v = DEC(1) + DEC(2); DEC(0) = v; } UD("opSub(const ref Util.Decimal)const") { f32 v = DEC(1) - DEC(2); DEC(0) = v; } UD("opMul(const ref Util.Decimal)const") { f32 v = DEC(1) * DEC(2); DEC(0) = v; } UD("opMul(int)const") { f32 v = DEC(1) * (f32)a[2].i; DEC(0) = v; }
UD("opAdd(int)const") { f32 v = DEC(1) + (f32)a[2].i; DEC(0) = v; } UD("opAdd(float)const") { f32 v = DEC(1) + a[2].f; DEC(0) = v; } UD("opSub(int)const") { f32 v = DEC(1) - (f32)a[2].i; DEC(0) = v; } UD("opSub(float)const") { f32 v = DEC(1) - a[2].f; DEC(0) = v; }
/* 12ad78, 12adc4, 12ae0c: times one over it */ UD("opDiv(int)const") { f32 v = DEC(1) * (1.f / (f32)a[2].i); DEC(0) = v; } UD("opDiv(float)const") { f32 v = DEC(1) * (1.f / a[2].f); DEC(0) = v; } UD("opDiv(const ref Util.Decimal)const") { f32 v = DEC(1) * (1.f / DEC(2)); DEC(0) = v; }
/* the room's own track goes silent in 10 frames as his begins (Meta Knight StateAppear.changeBGM): his has the higher rank (2) and takes its place anyway */ NONE("Snd.BgmRequestor.setVolume(float,int)")
NAT("Scn.Step.Hero.Target.setIsRightDir(bool)") { O(0)->right = a[1].w != 0; }
/* seen or not: hide() gives a ticket, show(ticket) takes it back */
/* two lists of who hides him: a plain hide() holds until his next script (sa 228a24, called when one starts, calls 22e380), hidePerm() until it is taken back */
static u32 hx_hid[8]; static u32 hx_perm[8]; static void hid_(Obj *o) { o->visible = !hx_hid[hidx(o)]; } static void hides_over(Obj *o) { int i = hidx(o); hx_hid[i] &= hx_perm[i]; hid_(o); } static u32 hide_(Obj *o) { u32 *m = &hx_hid[hidx(o)]; for (int i = 0; i < 31; i++) if (!(*m >> i & 1)) { *m |= 1u << i; hid_(o); return i + 1; } return 0; }
NAT("Scn.Step.Hero.VisibilityCtrl.isVisible()const") RI(O(1)->visible) NAT("Scn.Step.Hero.VisibilityCtrl.hide()") { a[0].u = hide_(O(1)); } NAT("Scn.Step.Hero.VisibilityCtrl.hidePerm()") { Obj *o = O(1); u32 k = hide_(o); if (k) hx_perm[hidx(o)] |= 1u << (k - 1); a[0].u = k; }
#define SHOW_ { Obj *o = O(0); if (a[1].w) { hx_hid[hidx(o)] &= ~(1u << (a[1].w - 1)); hx_perm[hidx(o)] &= ~(1u << (a[1].w - 1)); } hid_(o); }
NAT("Scn.Step.Hero.VisibilityCtrl.show(uint)") SHOW_ NAT("Scn.Step.Hero.VisibilityCtrl.showPerm(uint)") SHOW_ NAT("Scn.Step.Hero.VisibilityCtrl.setIsVisibleForce(bool)") { Obj *o = O(0); if (a[1].w) hx_hid[hidx(o)] = 0; hid_(o); }
NAT("Scn.Step.Hero.Script.isEnd()const") RI(!O(1)->sf || !O(1)->sf->live) NAT("Scn.Step.Hero.Script.currentScriptIndex()const") RI(O(1)->script)
/* his effect holders */
#define HFX(n, k) NAT("Scn.Step.Hero.Effect." n) { Obj *o = O(1); Fx *f = &hfx[hidx(o) & 3][k]; f->o = o; f->kind = 10 + k; a[0].p = f; }
/* when they end by themselves. A new state: state() is left where it is and let go, its transform is as new (200394, from 22a6b8). A new script: the same for all seven of the scripts' own, anim() to
   animFixedStripe2(), and their transform (2003c8, from 228a24). The others last until a script ends them */
static void hx_let(Obj *o, int k) { FxReq *q = fx_ask(2, 0, 0, o->pos, 1); q->o = o; q->holder = 10 + k; q->once = 1; }
static void hx_fx_state(Obj *o) { hx_let(o, 2); move_reset(move_of(3 * (hidx(o) & 3))); }
static void hx_fx_script(Obj *o) { for (int k = 3; k < 10; k++) hx_let(o, k); HX *h = &hxs[hidx(o) & 3]; for (int i = 0; i < 5; i++) if (h->gear[i].live) { FxReq *q = fx_ask(2, 0, 0, o->pos, 1); q->o = &h->gear[i]; q->holder = 41; q->once = 1; }      /* 2066c0 */
    move_reset(move_of(3 * (hidx(o) & 3) + 1)); }
/* a script begins: one that still runs is broken off, animAbort()'s effects are gone at once (6585c -> 228b7c -> 200474); then all of the above, and a plain hide() is over (228a24) */
static void hx_script_off(Obj *o) { if (!o->sf || !o->sf->live) return; FxReq *q = fx_ask(3, 0, 0, o->pos, 1); q->o = o; q->holder = 16; }
static void hx_look_end(HX *h) { if (h->look == 1) h->look = 2, h->look_n = 0; }      /* 21ba90, the last thing 228a24 does */
static void hx_script_new(Obj *o) { hx_script_off(o); hx_fx_script(o); hides_over(o); hx_look_end(hx(o)); }
/* the upper body (sa 21b554, 21b668, 21b678): friend.c turns it, when the bones are where the animation has them */
#define UB(n) NAT("Scn.Step.Hero.ModelUpperBodyRotCtrl." n)
UB("setup(ref G3D.NodeRef)") { HO(0)->look_up = 1; } UB("startLookDemoInterestPos()") { HX *h = HO(0); if (!is_ghost(O(0))) { h->look = 1; vm_logf("hero %d: his upper body looks at the scene", hidx(O(0)) + 1); } } UB("endLookDemoInterestPos()") { hx_look_end(HO(0)); }
#define HMV(n, k) NAT("Scn.Step.Hero.Effect." n) { a[0].p = move_of(3 * (hidx(O(1)) & 3) + k); }
HMV("transformState()", 0) HMV("transformAnim()", 1) HMV("transformAbility()", 2)
/* and those of what he carries */
static Fx gfx[4][8][2];
#define GFX(n, k) NAT("Scn.Step.Hero.GearEffect." n) { Obj *g = O(1); int w = 0, s = 0; for (int i = 0; i < 4; i++) if (g >= hxs[i].gear && g < hxs[i].gear + 5) w = i, s = (int)(g - hxs[i].gear); Fx *f = &gfx[w][s][k]; f->o = g; f->kind = 40 + k; a[0].p = f; }
GFX("normal()", 0) GFX("anim()", 1)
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
/* which teams an attack part reaches (Rising has one part for stage things only and one for everything else) */
NAT("OColl.AttackData.setTargetTeam(uint)") { BD->team_only = a[1].w; BD->team_not = 0; } NAT("OColl.AttackData.removeTargetTeam(uint)") { BD->team_not |= a[1].w; }
static int team_ok(Branch *q, Obj *t) { u32 b = 1u << ((t->team ? t->team : t == &pool_o[0] ? 8 : 7) & 31); return !(q->team_not & b) && (!q->team_only || (q->team_only & b)); }
#define BXN(n) NAT("Hel.Geo.Aabb3." n)
BXN("width()const") RF(B3(1)->hi.x - B3(1)->lo.x) BXN("height()const") RF(B3(1)->hi.y - B3(1)->lo.y) BXN("depth()const") RF(B3(1)->hi.z - B3(1)->lo.z) BXN("min()const") { V3 v = B3(1)->lo; *V(0) = v; } BXN("max()const") { V3 v = B3(1)->hi; *V(0) = v; } BXN("center()const") { Box3 *b = B3(1); V3 v = {(b->lo.x + b->hi.x) / 2, (b->lo.y + b->hi.y) / 2, (b->lo.z + b->hi.z) / 2}; *V(0) = v; }
NAT("Hel.InterpUtil.HermiteMinToMin(float)") { f32 t_ = a[1].f; RF(t_ * t_ * (3 - 2 * t_)) }      /* sa 73144 */
V2N("equalsLoose(const ref Hel.Vector2)const") RI(dist2_(V2_(1), V2_(2)) < 1e-4f) V2N("angle(const ref Hel.Vector2)const") RF(ab(m_atan2(V2_(1)->x * V2_(2)->y - V2_(1)->y * V2_(2)->x, V2_(1)->x * V2_(2)->x + V2_(1)->y * V2_(2)->y))) V2N("isFace(const ref Hel.Vector2)const") RI(V2_(1)->x * V2_(2)->x + V2_(1)->y * V2_(2)->y < 0)      /* c5a84: face to face, the directions are against each other */
static f32 d3_(V3 *p, V3 *q) { return len2_(p->x - q->x, p->y - q->y, p->z - q->z); } V3N("isParallel(const ref Hel.Vector3)const") { V3 *p = V(1), *q = V(2); f32 l = sq((p->x * p->x + p->y * p->y + p->z * p->z) * (q->x * q->x + q->y * q->y + q->z * q->z)), k = l > 0 ? (p->x * q->x + p->y * q->y + p->z * q->z) / l : 0; RI(ab(k + 1) < 1e-4f || ab(k - 1) < 1e-4f) } /* sa c6f9c */ V3N("equalsLoose(const ref Hel.Vector3)const") RI(d3_(V(1), V(2)) < 1e-4f) V3N("equalsStrict(const ref Hel.Vector3)const") RI(V(1)->x == V(2)->x && V(1)->y == V(2)->y && V(1)->z == V(2)->z) V3N("opEquals(const ref Hel.Vector3)const") RI(V(1)->x == V(2)->x && V(1)->y == V(2)->y && V(1)->z == V(2)->z) V3N("squareDistance(const ref Hel.Vector3)const") { f32 d = d3_(V(1), V(2)); RF(d * d) }
BXN("isIntersects(const ref Hel.Geo.Aabb3)const") { Box3 *p = B3(1), *q = B3(2); RI(p->lo.x <= q->hi.x && p->hi.x >= q->lo.x && p->lo.y <= q->hi.y && p->hi.y >= q->lo.y && p->lo.z <= q->hi.z && p->hi.z >= q->lo.z) } NAT("Hel.Geo.Aabb2.height()const") RF(B2(1)->hi.y - B2(1)->lo.y) NAT("Hel.Geo.Aabb2.bottom()const") RF(B2(1)->lo.y) NAT("Hel.Geo.Aabb2.isIntersects(const ref Hel.Geo.Aabb2)const") { Box2 *p = B2(1), *q = B2(2); RI(p->lo.x <= q->hi.x && p->hi.x >= q->lo.x && p->lo.y <= q->hi.y && p->hi.y >= q->lo.y) }
/* a player's body for blows, from the feet: middle, width and height of each kind (Scn.Step.Hero.BodyCollSizeSetting.Exec): 0 as he stands, 1 ducking and sliding, 2, 4 charging and wrapped up, 3 none.
   A state asks for one (1f8d80), the next state begins with the usual one again (22a78c) */
static Box3 body_box(int kind) { static const struct { f32 y, w, h; } k[5] = {{.45f, .7f, .7f}, {.125f, .6f, .2f}, {.8f, .7f, 1.2f}, {0, 0, 0}, {.6f, 1.2f, 1.4f}}; int i = kind >= 0 && kind < 5 ? kind : 0; return (Box3){{-k[i].w / 2, k[i].y - k[i].h / 2, -.5f}, {k[i].w / 2, k[i].y + k[i].h / 2, .5f}}; }
#define BSC(n) NAT("Scn.Step.Hero.BodyCollSizeCtrl." n)
BSC("set(int)") { HO(0)->body = a[1].i; } BSC("reset()") { HO(0)->body = HO(0)->body0; } BSC("setDefault(int)") { HO(0)->body0 = a[1].i; } BSC("sizeKind()const") RI(HO(1)->body) BSC("currentAmbit()const") { *B3(0) = body_box(HO(1)->body); }
/* does box q of an attack reach a body of that kind whose feet are there? */
static int edge_in(f32 px, f32 py, f32 qx, f32 qy, f32 x0, f32 y0, f32 x1, f32 y1) { f32 a = 0, b = 1, p[4] = {px - qx, qx - px, py - qy, qy - py}, r[4] = {px - x0, x1 - px, py - y0, y1 - py}; for (int i = 0; i < 4; i++) { if (p[i] == 0) { if (r[i] < 0) return 0; continue; } f32 t = r[i] / p[i]; if (p[i] < 0) { if (t > a) a = t; } else if (t < b) b = t; } return a <= b; }
static int ring_meets(f32 cx, f32 cy, f32 r, f32 x, f32 y, int kind) { Box3 k = body_box(kind); if (k.hi.x <= k.lo.x) return 0; f32 x0 = x + k.lo.x, x1 = x + k.hi.x, y0 = y + k.lo.y, y1 = y + k.hi.y, dx = cx < x0 ? x0 - cx : cx > x1 ? cx - x1 : 0, dy = cy < y0 ? y0 - cy : cy > y1 ? cy - y1 : 0; return dx * dx + dy * dy < r * r; }
static int body_meets(Obj *o, Branch *t, int q, f32 x, f32 y, int kind) {
    Box3 k = body_box(kind), *b = &t->box[q]; if (k.hi.x <= k.lo.x) return 0; f32 cx = BOX_X(o, t, q), cy = BOX_Y(o, t, q);
    if (t->round >> q & 1) return ring_meets(cx + (b->lo.x + b->hi.x) / 2, cy + (b->lo.y + b->hi.y) / 2, (b->hi.x - b->lo.x) / 2, x, y, kind);
    f32 x0 = x + k.lo.x - cx, x1 = x + k.hi.x - cx, y0 = y + k.lo.y - cy, y1 = y + k.hi.y - cy;
    if (t->poly >> q & 1) { if (poly_near(t, x0, y0) == 0 || poly_near(t, x1, y0) == 0 || poly_near(t, x0, y1) == 0 || poly_near(t, x1, y1) == 0) return 1; for (int i = 0; i < t->nquad; i++) { V2 m = t->quad[i], n = t->quad[(i + 1) % t->nquad]; if (edge_in(m.x, m.y, n.x, n.y, x0, y0, x1, y1)) return 1; } return 0; }
    return x0 < b->hi.x && x1 > b->lo.x && y0 < b->hi.y && y1 > b->lo.y; }
/* the world does not stop when a friend falls in a fight that others go on with; the countdown has no picture here */
NAT("Scn.Step.Info.ReviveCountDown.show()") { } NAT("Scn.Step.Info.ReviveCountDown.hide()") { }
NAT("Scn.Step.Hero.Obj.isMainPlayer()const") RI(O(1) == heroes)
/* the fallen: the game says who lies there (hx_down), the helper's own script does the rest (StateCureHelper, AnimScriptCureHelper) */
static int hx_down[4], hx_up[4];
static Obj *near_down(V3 p) { Obj *r = 0; f32 b = 1e9f; for (int i = 0; i < nhero; i++) if (hx_down[i]) { f32 x = heroes[i].pos.x - p.x, y = heroes[i].pos.y - p.y, d = x * x + y * y; if (d < b) { b = d; r = &heroes[i]; } } return r; }
NAT("Scn.Step.Hero.Manager.objNearestDeadAndRevivable(const ref Hel.Vector3)const") { Obj *r = near_down(*V(2)); *(Obj **)a[0].p = r; } NAT("Scn.Step.Hero.Manager.objFromObjId(uint)const") { Obj *r = 0; for (int i = 0; i < nhero; i++) if (heroes[i].id == a[2].i) r = &heroes[i]; *(Obj **)a[0].p = r; } NAT("Scn.Step.Hero.Obj.objId()const") RI(O(1)->id)
NAT("Scn.Step.Hero.ObjPtr.this(Scn.Step.Hero.Obj)") { *(Obj **)a[0].p = a[1].p; } NAT("Scn.Step.Hero.ObjPtr.isValid()const") RI(*(Obj **)a[1].p != 0) NAT("Scn.Step.Hero.ObjPtr.obj()const") { a[0].p = *(Obj **)a[1].p; }
static int hno(Obj *o) { return hidx(o) & 3; }
NAT("Scn.Step.Hero.Dead.isRevivable()const") RI(hx_down[hno(O(1))]) NAT("Scn.Step.Hero.Dead.isDead()const") RI(hx_down[hno(O(1))]) NAT("Scn.Step.Hero.Dead.isImmortal()const") RI(0) NAT("Scn.Step.Hero.Dead.isReviveAction()const") RI(rv_act[hno(O(1))]) NAT("Scn.Step.Hero.Dead.notifyReviveAction()") { rv_act[hno(O(0))] = 1; } NAT("Scn.Step.Hero.Dead.notifyExistReviver()") { }
/* what his own attack has just met, for ObjCollReact.OnAttackCollided */
typedef struct { Obj *o; V3 at; int power, stop, elem, resist; } Hit; static Hit his_hit[4], his_last[4];      /* this frame's, and the last one there was */
#define AI(n) NAT("Scn.Step.CharaUtil.AttackInfo." n)
#define HI (*(Hit **)a[1].p)
NAT("Scn.Step.Hero.Obj.attackInfoCtrl()const") { a[0] = a[1]; } NAT("Scn.Step.CharaUtil.AttackInfoCtrl.attackInfo()const") { *(Hit **)a[0].p = &his_hit[hidx(O(1)) & 3]; } NAT("Scn.Step.CharaUtil.AttackInfoCtrl.attackInfoRetained()const") { *(Hit **)a[0].p = &his_last[hidx(O(1)) & 3]; }
AI("collidedPos()const") { *V(0) = HI->at; } AI("collidedPos(const ref Hel.Vector3)const") { *V(0) = HI->at; } AI("hitStopFrame()const") RI(HI->stop) AI("hitStopFrameExtra()const") RI(0) AI("attackPower()const") { DEC(0) = (f32)HI->power; }
AI("isValid()const") RI(HI->o != 0) AI("groupIndex()const") RI(0) AI("hitOwnerId()const") RI(HI->o ? HI->o->id : 0) AI("hitOwnerRootId()const") RI(HI->o ? HI->o->id : 0) AI("hitResistLv()const") RI(HI->o ? HI->resist : 0) /* what his body or his thing has touched in this frame, hurt or not (246074), and how firm that is: a dive (StatePlancha) bounces off what cannot be moved */ NAT("Scn.Step.OColl.Attack.isCollide()const") RI(O(1) >= heroes && O(1) < heroes + 4 && his_hit[O(1) - heroes].o) NAT("Scn.Step.OColl.Attack.collidedHitResistLv()const") RI(O(1) >= heroes && O(1) < heroes + 4 && his_hit[O(1) - heroes].o ? his_hit[O(1) - heroes].resist : 0) AI("isHitInvincible()const") RI(0) AI("invincibleEffectType()const") RI(0) AI("isHitBlock()const") RI(0) AI("hitBlockKind()const") RI(0) AI("isExistTag(string)const") RI(0)
NAT("GObj.HitStop.totalFrame()const") RI(O(1)->hitstop) NAT("GObj.HitStop.restFrame()const") RI(O(1)->hitstop) NAT("GObj.HitStop.isStopped()const") RI(O(1)->hitstop > 0) NAT("GObj.HitStop.resetStop()") { O(0)->hitstop = 0; }
/* every other engine function: by what it returns */
#include "hero_auto.h"
#define GV(n) static void g_v##n(Fiber *t, Reg *a) { if ((u64)a[0].p > 0x10000) m_set(a[0].p, 0, n); }
GV(4) GV(8) GV(12) GV(16) GV(24) GV(32) GV(36) GV(48) GV(128) static void g_none(Fiber *t, Reg *a) { } static void g_self(Fiber *t, Reg *a) { a[0] = a[1]; }
#ifndef STUB
#define STUB(n)          /* a test can list the calls that nothing answers */
#endif
static NativeFn auto_(const char *n) { STUB(n); if (has(n, "Scn.Step.Hero.")) { static const char *in[] = {"Scn.Step.Chara.", "Scn.Step.CharaUtil.", "GObj."}; for (int k = 0; k < 3; k++) { char c[200]; cat(c, in[k], n + 14, 200); for (const NatRec *r = &nat_first; r < &nat_last; r++) if (r->n && s_eq(r->n, c)) return r->f; } }      /* the same thing under the name the enemies use */
    for (int i = 0; hero_auto[i].name; i++) if (s_eq(hero_auto[i].name, n)) switch (hero_auto[i].k) { case 's': return g_self; case 'z': return g_zero; case 'n': return g_none; default: { int z = hero_auto[i].n; return z == 4 ? g_v4 : z == 8 ? g_v8 : z == 12 ? g_v12 : z == 16 ? g_v16 : z == 24 ? g_v24 : z == 32 ? g_v32 : z == 36 ? g_v36 : z == 48 ? g_v48 : g_v128; } } return 0; }
/* ---- held by somebody (CaptureReceiver, ConstraintCtrl) */
NAT("Scn.Step.Hero.CaptureReceiver.wasSetNextStateKind()const") RI(O(1)->cap_nset) NAT("Scn.Step.Hero.CaptureReceiver.nextStateKind()const") RI(O(1)->cap_next) NAT("Scn.Step.Hero.CaptureReceiver.clearNextStateKind()") { O(0)->cap_nset = 0; } NAT("Scn.Step.Hero.CaptureReceiver.isCaptured()const") RI(O(1)->captor != 0) NAT("Scn.Step.Hero.CaptureReceiver.isAttackerRightDir()const") RI(O(1)->captor && O(1)->captor->right)
NAT("Scn.Step.CharaUtil.ConstraintCtrl.wasSet()const") RI(O(1)->captor != 0 && O(1)->cap_set) NAT("Scn.Step.CharaUtil.ConstraintCtrl.trans()const") { V3 q = O(1)->cap_at; *V(0) = q; }
NAT("Scn.Step.CharaUtil.ConstraintCtrl.setPosOffset(const ref Hel.Vector3)") { Obj *o = O(0); if (!o->hero) { o->con_off = *V(1); return; } o->cap_po = *V(1); o->cap_on = 1; o->pos = (V3){o->cap_at.x + o->cap_po.x, o->cap_at.y + o->cap_po.y, o->cap_at.z + o->cap_po.z}; }      /* the offset stays: the model puts him at holder + offset on every frame (sa 218bbc to 218bf0, 19e3d8), so he goes along with the mouth while it chews */
/* flattened (sa 21b0c4, 21acc4): for n frames by the sine of a quarter turn along the line given, and 0.4 of that wider */
NAT("Scn.Step.Hero.ModelSquashCtrl.start(const ref Hel.Vector3,float,uint)") { Obj *o = O(0); o->sq_amt = a[2].f; o->sq_n = a[3].i; o->sq_i = 0; }
/* what a hit costs him besides health: a player of the game's own loses his ability the game's way */
NAT("Scn.Step.Hero.AbilityUtil.DiscardByDamage(Scn.Step.Hero.Obj)") { Obj *o = O(1); if (is_ghost(o)) ghost_drop[o - ghosts] = 1; *(u64 *)a[0].p = 0; } NAT("Scn.Step.Hero.AbilityUtil.Scn.Step.Chara.ObjPtr DiscardByDamage(Scn.Step.Hero.Obj)") { Obj *o = O(1); if (is_ghost(o)) ghost_drop[o - ghosts] = 1; *(u64 *)a[0].p = 0; }
/* ---- his life */
static void hero_on(int i, const char *type, int kind) {      /* i from 4: only the body for his scripts, see ghosts[] */
    int gh = i >= 4; HX *h = gh ? &hxg[i - 4] : &hxs[i]; Obj *me = gh ? &ghosts[i - 4] : &heroes[i]; Fiber *s = h->me ? h->me->sf : me->sf; m_set(h, 0, sizeof *h); if (gh) m_set(me, 0, sizeof *me); Obj *o = h->me = me; h->on = 1; hx_hid[i] = hx_perm[i] = 0; o->live = 1; o->signal = 0xffffffffu; h->kind = kind; cp(h->type, type, 64); cp(o->type, type, 96); o->sf = s; if (s) s->live = 0; o->state[0] = 0; o->has_next = 0; o->rate = 1; o->visible = 1; o->scale = o->scale_base = o->scale_model = o->scale_state = 1; o->use_map = 1; o->air = 1; o->anim_len = 1; o->center = (V3){0, .5f, 0}; o->radius = .5f; o->hero = 1;
    rot_new(o); for (int k = 0; k < 2; k++) { h->attack[k].live = 1; h->attack[k].hero = 1; for (int b = 0; b < 8; b++) h->attack[k].atk[b].o = o; } for (int k = 0; k < 5; k++) h->gear[k].rate = 1;
    Reg r[2] = {{.p = o}, {.p = &W}}; char c[128]; Fn *f = vm_fn("Scn.Step.Hero.Common.ModelDescInit", "Exec(Scn.Step.Hero.ModelDesc)"); if (f) vm_call(f, 1, r); f = vm_fn("Scn.Step.Hero.Captured.ModelDescInit", "Exec(Scn.Step.Hero.ModelDesc)"); if (f) vm_call(f, 1, r); cat(c, type, ".ModelDescInit", 128); f = vm_fn(c, "Exec(Scn.Step.Hero.ModelDesc,const Scn.Step.ContextAccessor)"); if (f) vm_call(f, 2, r); else vm_logf("hero: no model setup");
    f = vm_fn("Scn.Step.Hero.SettingInitializer", "InitAfterCreateModule(Scn.Step.Hero.Obj)"); if (f) vm_call(f, 1, r); cat(c, type, ".Setting", 128); f = vm_fn(c, "InitAfterCreateModule(Scn.Step.Hero.Obj)"); if (f) vm_call(f, 1, r);
    if (gh) return;
    cat(c, type, ".AbilityState", 128); f = vm_fn(c, "ChangeState(Scn.Step.Hero.Obj)"); if (f) vm_call(f, 1, r); else vm_logf("hero: no ability"); f = vm_fn("Scn.Step.Hero.SettingInitializer", "InitAfterSetAbility(Scn.Step.Hero.Obj)"); if (f) vm_call(f, 1, r);
    f = vm_fn("Scn.Step.Hero.StateInit", "ChangeState(Scn.Step.Hero.Obj)"); if (f) vm_call(f, 1, r); vm_logf("hero: %s is player %d, model %s, motion %s", type + 14, i + 1, o->model_path, o->anim_path); }
/* the sound of a hit by its kind (DamageEffectCtrl, sa 1a0984), for hits that go straight to the health, like one on the ship. The numbers are those Hero.SettingInitializer enters for every hero; the body for the scripts is made for it if there was none yet */
static i32 hurt_se[32]; static u8 hurt_all, hurt_known;
NAT("Scn.Step.CharaUtil.DamageEffectCtrl.registerEffectAll(int,int,const ref Snd.SeReqArg,const ref Hel.Util.Color4)") { Obj *o = O(0); if (o && o->hero) { for (int k = 0; k < 32; k++) hurt_se[k] = *(i32 *)a[3].p; hurt_all = 1; } col_put(o, -1, a[4].p); }
NAT("Scn.Step.CharaUtil.DamageEffectCtrl.registerEffect(int,int,int,const ref Snd.SeReqArg,const ref Hel.Util.Color4)") { Obj *o = O(0); if (o && o->hero && a[1].w < 32) hurt_se[a[1].w] = *(i32 *)a[4].p; if (a[1].w < KINDS) col_put(o, a[1].i, a[5].p); }
NAT("Scn.Step.CharaUtil.DamageEffectCtrl.requestSE(int)") { Obj *o = O(0); int k = a[1].i & 31; if (!o || !o->hero) return; if (!hurt_all) { int i = is_ghost(o) ? (int)(o - ghosts) : (int)(o - heroes) & 3; if (!hxg[i].on) { hero_on(4 + i, "Scn.Step.Hero.Kirby", 0); hxg[i].on = 0; } }
    if (!hurt_known) { hurt_known = 1; vm_logf("the sound of a hit of kind %d: %d%s", k, hurt_se[k], hurt_all ? "" : ", the numbers are missing"); } if (hurt_all && hurt_se[k] != -1 && hurt_se[k] != 0x7fffffff) ev(EV_SE, 0, hurt_se[k], 1, 0, o->pos, 1); }
static void ab_change(HX *h) { int g = 0; while (h->ab_has && g++ < 4) { h->ab_has = 0; abil(h, "onEnd()"); h->acur ^= 1; cp(h->ab, h->ab_next, 128); abil(h, "onStart()"); abil(h, "setup()"); } }
static int hx_on(int who) { return hxs[who].on; }
/* when nothing can hurt him (Scn.Step.Hero.Invincible, sa 210634..210b84): one slot for each reason. -1: until his state (or, 17 to 19, his animation) changes, else that many frames.
   The time after a hit (12) waits until he is out of the damage itself. How strong each is and which of them flash: Scn.Step.Hero.SetupInvincible */
static const u8 safe_lv[22] = {15, 15, 12, 12, 11, 14, 13, 13, 15, 15, 3, 3, 4, 4, 7, 6, 5, 5, 5, 5, 5, 5}, safe_fl[22] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 0, 1, 1, 0};
static int safe_now(Obj *o) { int l = 0; for (int i = 0; i < 22; i++) if (o->safe[i] && !(i == 12 && o->safe_wait) && safe_lv[i] > l) l = safe_lv[i]; return l; }
static void safe_state(Obj *o) { static const u8 st_[] = {0, 4, 5, 6, 8, 9, 10, 11, 13, 14, 15, 20, 21}; for (int i = 0; i < 13; i++) o->safe[st_[i]] = 0; o->safe_wait = 0; }
/* the heroes' own colouring (Hero.Flash, sa 201750): each reason has its script, the first one that runs in their order counts: a blow once, a blow for as long as he flies, the safe time */
static void hero_flash(Obj *o, int k, const char *cls, const char *fn, Col *q) { char c[96], n[96]; cat(c, "Scn.Step.Hero.", cls, 96); cat(n, fn, "(Scn.Step.Hero.FlashScript)", 96); Fn *g = vm_fn(c, n); if (!g) { vm_logf("no flash %s.%s", c, fn); return; } Hflash *f = &o->hf[k]; if (!f->f) f->f = vm_alloc(sizeof(Fiber)); f->r = f->g = f->b = 1; f->a = 0; f->rate = 1; if (q) f->r = q->r, f->g = q->g, f->b = q->b, f->a = q->a; f->live = 1; Reg r = {.p = f}; vm_start(f->f, g, 1, &r); }
static void hero_flashes(Obj *o) { static const u8 order[] = {5 /* tempt.c */, 0, 2, 1, 3, 4}; o->flash.live = 0; for (int i = 0; i < 6; i++) if (o->hf[i].live && !vm_run(o->hf[i].f)) o->hf[i].live = 0; for (int i = 0; i < 6; i++) { Hflash *f = &o->hf[order[i]]; if (f->live) { o->flash.live = 1; o->flash.f = 0; o->flash.r = f->r; o->flash.g = f->g; o->flash.b = f->b; o->flash.a = f->a; o->flash.rate = f->rate; break; } } }
#define HF ((Hflash *)a[0].p)
#define FS(n) NAT("Scn.Step.Hero.FlashScript." n)
FS("setColor(const ref Hel.Util.Color4)") { Col *k = a[1].p; HF->r = k->r; HF->g = k->g; HF->b = k->b; HF->a = k->a; } FS("setR(float)") { HF->r = a[1].f; } FS("setG(float)") { HF->g = a[1].f; } FS("setB(float)") { HF->b = a[1].f; } FS("setA(float)") { HF->a = a[1].f; } FS("setBlendRate(float)") { HF->rate = a[1].f; }
NAT("Scn.Step.Hero.Flash.startDamageOneShot(const ref Hel.Util.Color4)") { hero_flash(O(0), 0, "Damage.FlashScriptDamage", "ExecOneShot", a[1].p); } NAT("Scn.Step.Hero.Flash.stopDamageOneShot()") { O(0)->hf[0].live = 0; }
NAT("Scn.Step.Hero.Flash.startDamageLoop(const ref Hel.Util.Color4)") { hero_flash(O(0), 2, "Damage.FlashScriptDamage", "ExecLoop", a[1].p); } NAT("Scn.Step.Hero.Flash.stopDamageLoop()") { O(0)->hf[2].live = 0; }
static void safe_step(Obj *o) { for (int i = 0; i < 22; i++) if (o->safe[i] > 0 && !(i == 12 && o->safe_wait)) o->safe[i]--; int f = 0; for (int i = 0; i < 22; i++) f |= o->safe[i] && !(i == 12 && o->safe_wait) && safe_fl[i];
    if (f != o->safe_flash) { o->safe_flash = f; if (f) hero_flash(o, 1, "Common.FlashScriptInvincible", "Exec", 0); else o->hf[1].live = 0; } }
/* little health left (Hero.Pinch, sa 226a58): from 0.3 of it down he flashes, from half of that down in the other way as well (it comes first, see hero_flashes), unless a script forbids it. He is told
   only when he goes over the line or when it is allowed again */
static void pinch_step(HX *h) {
    Obj *o = h->me; f32 lim = .3f; int on = !h->pinch_no, was = h->pinch_on; h->part_was = h->part; h->part = o->hp_max > 0 ? (f32)o->hp / (f32)o->hp_max : 1; h->pinch_on = on;
    for (int k = 3; k < 5; k++) { f32 l = k == 3 ? lim * .5f : lim; int low = h->part <= l, op = !on ? (was ? 2 : 0) : !was ? low : low && h->part_was > l ? 1 : !low && h->part_was <= l ? 2 : 0;
        if (op == 1) hero_flash(o, k, k == 3 ? "Common.FlashScriptCritical" : "Common.FlashScriptPinch", "Exec", 0); else if (op == 2) o->hf[k].live = 0;
#ifdef ALL_DUMP
        if (op) vm_logf("low health: %s %s at %d of %d", k == 3 ? "critical" : "pinch", op == 1 ? "on" : "off", o->hp, o->hp_max);
#endif
    } }
NAT("Scn.Step.Hero.Pinch.setIsValidNotifyHero(bool,int)") { u32 b = 1u << (a[2].i & 31); HX *h = HO(0); h->pinch_no = a[1].w ? h->pinch_no & ~b : h->pinch_no | b; } NAT("Scn.Step.Hero.Pinch.isValidNotifyHero()const") RI(!HO(1)->pinch_no)      /* 226d54, 226cfc */
#define SAFE(n, k) NAT("Scn.Step.Hero.Invincible.set" n "()") { O(0)->safe[k] = -1; } NAT("Scn.Step.Hero.Invincible.unset" n "()") { O(0)->safe[k] = 0; }
#define SAFE_T(n, k) NAT("Scn.Step.Hero.Invincible.set" n "(int)") { O(0)->safe[k] = a[1].i > 0 ? a[1].i : 0; }
SAFE("DemoState", 0) SAFE("Mighty", 3) SAFE("GimmickDemoState", 5) SAFE("GimmickActionState", 6) SAFE("CaptureReleaseState", 13) SAFE("SpringHopperState", 14) SAFE_T("GimmickAfterActionOneShot", 7) NAT("Scn.Step.Hero.Invincible.setDamageHideState()") { O(0)->safe[8] = -1; } NAT("Scn.Step.Hero.Invincible.setHyper()") { O(0)->safe[2] = -1; }
SAFE("AttackAnim", 17) SAFE("AttackAnimNoFlash", 18) SAFE("AttackAnimNoThrough", 19) SAFE("AttackState", 20) SAFE("AttackStateNoFlash", 21) SAFE("AvoidState", 15) SAFE("VanishState", 4)
SAFE_T("AfterDemoOneShot", 1) SAFE_T("AttackOneShot", 16) SAFE_T("AfterDamageOneShot", 12)
NAT("Scn.Step.Hero.Invincible.setHeavyDamageState()") { O(0)->safe[9] = -1; } NAT("Scn.Step.Hero.Invincible.setDamageState()") { O(0)->safe[10] = -1; O(0)->safe_wait = 1; } NAT("Scn.Step.Hero.Invincible.setDamageThroughState()") { O(0)->safe[11] = -1; O(0)->safe_wait = 1; } NAT("Scn.Step.Hero.Invincible.invincibleLv()const") RI(safe_now(O(1)))
/* a state's flags hold until its onEnd is through (StateRun.onEnd asks for its own run flag), then they are cleared for the next one */
static void state_flags(Obj *o) { safe_state(o); if (o->hero) { o->st_was = o->scale_state; o->st3_was = o->st3; o->scale_state = 1; o->st3 = (V3){0, 0, 0}; } /* sa 22a804 -> 1ad2d0 */ for (int i = 0; i < 4; i++) if (o == &heroes[i] && hxs[i].on) { HX *h = &hxs[i]; for (int k = 0; k < 48; k++) { h->flag[k].prev = h->flag[k].on; h->flag[k].on = 0; } h->guard = 0; h->body = h->body0; } }
static void hx_change(HX *h) {
#ifdef PAD2      /* test: what the friend is doing */
    static char was[128]; Obj *o = h->me; if (!is_ghost(o) && o->has_next && !s_eq(o->next, was)) { static int n; cp(was, o->next, 128); if (n++ < 200) vm_logf("player %d goes into %s, at %d %d", hno(o) + 1, was + 9, (int)(o->pos.x * 1000), (int)(o->pos.y * 1000)); }
#endif
    change(h->me); }
static void hx_hits(HX *h); static void shots_hit(HX *h);
static int hx_dance[4];      /* the animation of the victory dance he does now, + 1: his states stand still meanwhile */
#include "wink.c"
/* struggling in somebody's hold (sa 1fad24): a press of any direction, jump, attack or guard (Hero.CaptureReceiverSetting: masks 0 to 6) counts 30, every other frame takes 3 off; the most it got to is the power
   StateVite asks for: past 600 he lets go before he spits. Only while the holder allows it (setIsResistible, Attacker +245), otherwise it is back to nothing. (Shaking the controller, 10 a frame, is not there: no motion comes in here) */
static void struggle(HX *h) { Obj *o = h->me; if (!o->captor || !o->cap_res) { o->cap_try = 0; o->resist = 0; return; } if (h->trig & 0x7f) o->cap_try += 30; else if (o->cap_try) o->cap_try -= 3; if (o->cap_try > o->resist) o->resist = (f32)o->cap_try;
#ifdef SUCK_LOG
    if (h->life % 8 == 0) vm_logf("suck: struggling, got to %d\n", (int)o->resist);
#endif
}
/* who is caught goes into the state the holder's number names (Capture.CapturedStateKind) */
static const char *held_state(int kind) { switch (kind) { case 104: return "Scn.Step.Hero.Captured.StateExecutiveFireBbqHold"; case 98: return "Scn.Step.Hero.Captured.StateExecutiveIceFrozenGelatoHold"; case 103: return "Scn.Step.Hero.Captured.StateExecutiveIceSherbetHold"; case 79: return "Scn.Step.Hero.Captured.StateMisterfrostyCatch"; case 82: return "Scn.Step.Hero.Captured.StateBugzzyHold";
    case 93: return "Scn.Step.Hero.Captured.StateDededeVacuum"; case 95: return "Scn.Step.Hero.Captured.StateMetaKnightForceHoldings"; case 96: return "Scn.Step.Hero.Captured.StateMetaKnightUpperCalibur"; case 109: return "Scn.Step.Hero.Captured.StateChefKawasakiHold"; case 112: return "Scn.Step.Hero.Captured.StateLastBossMiniCoreVacuum"; } return "Scn.Step.Hero.Captured.StateWhispywoodsVacuum"; }
static int rec_want;      /* recover.c: whose states run just now */
static void hx_step(HX *h) {
    rec_want = (hidx(h->me) & 3) + 1; struggle(h);
    Obj *o = h->me; o->prev = o->pos; o->age++; h->life++; if (!is_ghost(o)) wink_step(h); if (o->shf && o->shf->live && !vm_run(o->shf)) o->shk = (V3){0, 0, 0}; if (o->captor) { if (o->cap_set) o->cap_at = (V3){o->captor->pos.x + o->cap_off.x, o->captor->pos.y + o->cap_off.y, o->captor->pos.z + o->cap_off.z}; if (o->cap_mon) { o->cap_at = (V3){o->cap_mx[0][3], o->cap_mx[1][3], o->cap_mx[2][3]}; o->cap_po = (V3){0, 0, 0}; o->cap_on = 1; } if (o->cap_ndon) { M34 q; Node nd = {o->cap_nd.o, o->cap_nd.i, o->cap_nd.w}; if (node_mtx(nd, &q)) { o->cap_at = (V3){q.m[0][3], q.m[1][3], q.m[2][3]}; o->cap_po = (V3){0, 0, 0}; o->cap_on = 1; } } if (!has(o->state, "Captured.") && !(o->has_next && has(o->next, "Captured."))) { Reg r = {.p = o}; Fn *f = vm_fn(held_state(o->cap_kind), "ChangeState(Scn.Step.Hero.Obj)"); if (f) vm_call(f, 1, &r); else vm_logf("hero: no state for his mouth"); } } if (o->sq_n && ++o->sq_i >= o->sq_n) o->sq_n = 0; safe_step(o); if (!is_ghost(o)) pinch_step(h); hero_flashes(o); if (o->hitstop > 0) { o->hitstop--; return; } o->state_age++;
    { int i = hidx(o) & 3, k = is_ghost(o) ? 0 : hx_dance[i]; if (h->gear[1].live) back_set(h, 999, k != 0); if (k) { o->pos.y = ground_of(o->pos.y); o->air = 0; o->vel = (V3){0, 0, 0}; o->rh.target = 0; turn(&o->rh); if (o->anim != k - 1) play(o, k - 1, 8); o->frame += o->rate; if (o->frame >= o->anim_len) { o->frame = o->anim_len; o->anim_end = 1; } return; } }
    demo_ask(h); ab_change(h); hx_change(h); abil(h, "procAnim()"); o->sf_new = 0; if (o->sf && o->sf->live) vm_run(o->sf); st(o, "procAnim()"); if (o->sf_new && o->sf && o->sf->live) { o->sf_new = 0; vm_run(o->sf); } m_set(o->trig, 0, sizeof o->trig); if (o->has_next) { hx_change(h); if (o->sf_new && o->sf && o->sf->live) { o->sf_new = 0; vm_run(o->sf); } }
    Obj *an[2] = {o, &h->gear[1]}; for (int k = 0; k < 2; k++) { Obj *q = an[k]; q->looped = 0; q->frame += q->rate; if (q->rate < 0) { /* backwards (sa 2719a8, 271990) */ if (q->anim_loop) { while (q->frame < 0 && q->anim_len > 0) { q->frame += q->anim_len; q->looped = 1; } } else if (q->frame <= 0) q->anim_end = 1; } else if (q->frame >= q->anim_len) { q->anim_end = 1; if (q->anim_loop) { q->anim_end = 0; q->looped = 1; while (q->frame >= q->anim_len && q->anim_len > 0) q->frame -= q->anim_len; } else q->frame = q->anim_len; } }
    foot_step(h); st(o, "procMove()"); abil(h, "procMove()"); if (!o->captor) o->cap_on = 0; else if (o->cap_on || o->cap_set) /* as soon as he is held at a place (sa 218bcc: 19e430) */ o->pos = (V3){o->cap_at.x + o->cap_po.x, o->cap_at.y + o->cap_po.y, o->cap_at.z + o->cap_po.z}; o->wall = 0; o->corrected = 0; o->cdiff = (V2){0, 0}; if (!o->uncaged) { V3 at_ = o->pos; Box2 pb = player_box(o->pos); f32 lo = pb.lo.x, hi = pb.hi.x, top = pb.hi.y; if (o->pos.x < lo) o->pos.x = lo; if (o->pos.x > hi) o->pos.x = hi; if (o->pos.y > top) o->pos.y = top; o->cdiff = (V2){o->pos.x - at_.x, o->pos.y - at_.y}; o->corrected = o->cdiff.x != 0 || o->cdiff.y != 0; }
    o->land = 0; if (o->use_map) land_sides(o, .5f); f32 gr_ = land_floor((V3){o->pos.x, o->pos.y - (o->vel.y < 0 ? o->vel.y : 0), 0}); if (o->use_map && o->pos.y <= gr_ && o->vel.y <= 0) { o->pos.y = gr_; o->land = o->air; o->air = 0; h->jumping = 0; h->hovers = 0; } else if (o->pos.y > gr_ + .001f) o->air = 1;
    st(o, "procFixPos()"); if (o->hero && sa_world && h->gear[1].live && !is_ghost(o)) h->fix_due = 1; /* it asks where his points are now: after the picture (friend_draw) */ else abil(h, "procFixPos()"); if (o->air && o->pos.y < h->fall_y) h->fall += h->fall_y - o->pos.y; else if (o->vel.y >= 0) h->fall = 0; h->fall_y = o->pos.y; /* 201d2c */ turns(o); o->placed = 0; int w = hidx(o) & 3; if (!is_ghost(o)) { his_hit[w].o = 0; hx_hits(h); shots_hit(h); if (his_hit[w].o) his_last[w] = his_hit[w]; } st(o, "procObjCollReact()"); }      /* the state hears in the same frame that it has struck something */
/* ---- where his attacks meet the boss and his things. The game (or the test) does what follows for the one that is hit */
static void (*hx_struck)(int who, Obj *t, int power, int elem, V3 at, const Branch *q);
/* what lets blows through is not touched at all by one that does not break its level (sa 1582e0 to 1582f0): a held enemy, for one (CapturedUtil.CommonStateStart) */
static int passes(Obj *t, Branch *q) { return t->through && t->invincible > q->break_lv; }
static int firm(Obj *t) { int r = t->root.resist; for (int b = 0; b < 8; b++) if (t->hit[b].active && t->hit[b].resist > r) r = t->hit[b].resist; return r; }
static int sub_areas(Obj *t, u32 elem, Box3 *out) { int n = 0; for (int b = 0; b < 8; b++) { Branch *q = &subs[t - pool_o].hit[b]; if (!q->active || q->e_op == 3 || (q->e_op && ((elem & q->e_mask) == q->e_value) != (q->e_op == 1))) continue; for (int i = 0; i < q->n && n < 32; i++) { Box3 x = q->box[i]; f32 bx = BOX_X(t, q, i), by = BOX_Y(t, q, i); x.lo.x += bx; x.hi.x += bx; x.lo.y += by; x.hi.y += by; out[n++] = x; } } return n; }
/* a player's attack against that second set: whether it meets it now, whatever it has met before */
static void sub_meet(Obj *t, const Branch *q, f32 cx, f32 cy, V3 off, V3 from, int who) { static Box3 ar[32]; int n = sub_areas(t, (u32)q->elem, ar); for (int j = 0; j < q->n; j++) for (int m = 0; m < n; m++) { f32 ox = q->hang[j].on ? 0 : off.x, oy = q->hang[j].on ? 0 : off.y, l = cx - ox + q->box[j].lo.x, r = cx - ox + q->box[j].hi.x, d = cy - oy + q->box[j].lo.y, u = cy - oy + q->box[j].hi.y; if (l > ar[m].hi.x || r < ar[m].lo.x || d > ar[m].hi.y || u < ar[m].lo.y) continue; if (l < ar[m].lo.x) l = ar[m].lo.x; if (r > ar[m].hi.x) r = ar[m].hi.x; if (d < ar[m].lo.y) d = ar[m].lo.y; if (u > ar[m].hi.y) u = ar[m].hi.y; sub_struck(t, q->power, (u32)q->elem, (V3){(l + r) / 2, (d + u) / 2, 0}, from, q, who); return; } }
/* a body the script has switched off (Hit.setIsActive, sa 1564c8: the whole receiver with all its branches) cannot be struck at all */
static int areas(Obj *t, u32 elem, Box3 *out) { int n = 0; if (!t->body_hits) return 0; V3 c = mid(t); for (int b = 0; b < 9; b++) { Branch *q = b < 8 ? &t->hit[b] : &t->root; if (b < 8 ? !q->active : !t->body_hits) continue; if (q->e_op == 3 || (q->e_op && ((elem & q->e_mask) == q->e_value) != (q->e_op == 1))) continue; for (int i = 0; i < q->n && n < 32; i++) { Box3 x = q->box[i]; f32 bx = BOX_X(t, q, i), by = BOX_Y(t, q, i); x.lo.x += bx; x.hi.x += bx; x.lo.y += by; x.hi.y += by; out[n++] = x; } }
    if (!n && t->body_hits && !t->no_body) { f32 r = t->radius; out[n++] = (Box3){{c.x - r, c.y - r, 0}, {c.x + r, c.y + r, 0}}; } return n; }
/* is there anything in this box that an attack of this element would hit (120994): Moonsault asks before it starts */
NAT("Scn.Step.OColl.CheckUtil.CheckHitExist(Scn.Step.Component,int,const ref Hel.Geo.Aabb3,uint,uint,int,int)") {
    Box3 q = *B3(3); u32 elem = a[4].w; int yes = 0; for (int i = 0; i < 96 && !yes; i++) { Obj *t = &pool_o[i]; if (!t->live || t->dying || t->owner || t->hp <= 0 || has(t->type, "Kibidango")) continue;
        static Box3 ar[32]; int n = areas(t, elem, ar); for (int m = 0; m < n; m++) if (q.lo.x <= ar[m].hi.x && q.hi.x >= ar[m].lo.x && q.lo.y <= ar[m].hi.y && q.hi.y >= ar[m].lo.y) yes = 1; }
    RI(yes) }
/* what a victim remembers of the strokes that have reached it (sa Hit +72: stroke and how long it cannot strike again; +352: series, how long it lasts, how many so far). Every frame counts one off */
static struct { int id; struct { int id, till; } s[32]; struct { int id, till, n; } c[8]; } led[96];
static int led_shut(int i, Obj *t, Obj *by) { attack_ids(by); if (led[i].id != t->id) { m_set(&led[i], 0, sizeof led[i]); led[i].id = t->id; } for (int k = 0; k < 32; k++) if (led[i].s[k].id == by->aid && W.frame < led[i].s[k].till) return 1; return 0; }
static f32 led_rate(int i, Obj *by, const Branch *q) { int n = 0; for (int k = 0; k < 8; k++) if (led[i].c[k].id == by->cid && W.frame < led[i].c[k].till) n = led[i].c[k].n; if (n < 1 || q->cr <= 0 || q->cr == 1) return 1; f32 r = 1; while (n--) r *= q->cr; return r > q->cmin ? r : q->cmin; }
static void led_note(int i, Obj *by, int shut, int combo) {
    int o = 0; for (int k = 0; k < 32; k++) { if (led[i].s[k].till < led[i].s[o].till) o = k; } led[i].s[o].id = by->aid; led[i].s[o].till = W.frame + shut;
    int m = -1; o = 0; for (int k = 0; k < 8; k++) { if (led[i].c[k].id == by->cid && W.frame < led[i].c[k].till) m = k; if (led[i].c[k].till < led[i].c[o].till) o = k; } if (m < 0) m = o, led[i].c[m].id = by->cid, led[i].c[m].n = 0; led[i].c[m].till = W.frame + combo; led[i].c[m].n++; }
/* one attack against one victim: of its branches that touch in this frame the one that takes most counts, the longest of their two times is kept (154bc0, 156084) */
static int led_strike(int who, int i, Obj *t, Obj *by, f32 cx, f32 cy, Hit *note) {
    if (led_shut(i, t, by)) return 0; V3 off = by >= pool_o && by < pool_o + 96 ? by->center : *no3; Branch *best = 0; f32 most = -1, rate = 1; int shut = 0, combo = 0; V3 at = {0}; static Box3 ar[32];
    for (int b = 0; b < 8; b++) { Branch *q = &by->atk[b]; if (!q->active || !q->n || q->power <= 0 || passes(t, q) || !team_ok(q, t)) continue; int n = areas(t, (u32)q->elem, ar), hit = 0; V3 p = {0};
        for (int j = 0; j < q->n && !hit; j++) for (int m = 0; m < n && !hit; m++) { f32 ox = q->hang[j].on ? 0 : off.x, oy = q->hang[j].on ? 0 : off.y, l = cx - ox + q->box[j].lo.x, r = cx - ox + q->box[j].hi.x, d = cy - oy + q->box[j].lo.y, u = cy - oy + q->box[j].hi.y; if (l <= ar[m].hi.x && r >= ar[m].lo.x && d <= ar[m].hi.y && u >= ar[m].lo.y /* 6f080: touching counts */) { hit = 1; if (l < ar[m].lo.x) l = ar[m].lo.x; if (r > ar[m].hi.x) r = ar[m].hi.x; if (d < ar[m].lo.y) d = ar[m].lo.y; if (u > ar[m].hi.y) u = ar[m].hi.y; p = (V3){(l + r) / 2, (d + u) / 2, 0}; } }
        if (!hit) continue; int s_ = q->serial ? q->serial : 60, c_ = q->combo ? q->combo : 90; if (s_ > shut) shut = s_; if (c_ > combo) combo = c_; f32 k = led_rate(i, by, q), w = sa_tenth(q->power, k); if (w > most) most = w, best = q, rate = k, at = p; }
    if (!best) return 0; led_note(i, by, shut, combo); if (note) *note = (Hit){t, at, best->power, best->set & 2 ? best->stop1 : 2, best->elem, firm(t)};
#ifdef SERIES_LOG
    { int n = 0; for (int k = 0; k < 8; k++) if (led[i].c[k].id == by->cid) n = led[i].c[k].n; vm_logf("series: %d player %d stroke %d series %d hit %d on %s: %d of %d tenths, shut %d", W.frame, who + 1, by->aid, by->cid, n, t->type + 15, (int)(most * 10 + .5f), best->power * 10, shut); }
#endif
    if (hx_struck) sa_break = best->break_lv, sa_rate = rate, hx_struck(who, t, best->power, best->elem, at, best), sa_rate = 1; return 1; }
static int tempt_on(int i);      /* tempt.c: who is turned against the others strikes only them */
static void hx_hits(HX *h) {
    int who = (int)(h - hxs); Obj *o = h->me; if (is_ghost(o) || tempt_on(who) || !h->on || o->captor || o->hp <= 0) return;
    for (int k = 0; k < 2; k++) for (int i = 0; i < 96; i++) { Obj *t = &pool_o[i], *by = &h->attack[k]; if (!t->live || t->dying || t->owner || (t->hp <= 0 && !i) || has(t->type, "Kibidango")) continue; f32 cy = o->pos.y + (k ? 0 : o->center.y);
        for (int b = 0; b < 8; b++) { Branch *q = &by->atk[b]; if (q->active && q->n && q->power > 0 && !passes(t, q) && team_ok(q, t)) sub_meet(t, q, o->pos.x, cy, *no3, mid(o), who); }
        if (led_strike(who, i, t, by, o->pos.x, cy, &his_hit[who]) && !i) { Reg r = {.p = o}; Fn *f = vm_fn("Scn.Step.Hero.ObjCollReact", "OnAttackCollided(Scn.Step.Hero.Obj)"); if (f) vm_call(f, 1, &r); } } }
/* what he has thrown or shot: each of its boxes against the boss and his things, and then its own script (it bursts, or flies on) */
static void shots_hit(HX *h) {
    if (is_ghost(h->me)) return; int who = (int)(h - hxs); if (tempt_on(who)) return; for (int s = 0; s < 96; s++) { Obj *o = &pool_o[s]; if (!o->live || o->dying || o->owner != who + 1) continue; f32 cx = o->pos.x + o->center.x, cy = o->pos.y + o->center.y;
        for (int i = 0; i < 96 && o->live && !o->dying; i++) { Obj *t = &pool_o[i]; if (!t->live || t->dying || t->owner || (t->hp <= 0 && !i) || has(t->type, "Kibidango")) continue;
            for (int b = 0; b < 8; b++) { Branch *q = &o->atk[b]; if (q->active && q->n && q->power > 0 && !passes(t, q) && team_ok(q, t)) sub_meet(t, q, cx, cy, o->center, mid(o), who); }
            if (led_strike(who, i, t, o, cx, cy, 0)) sa_attacked(o); } } }
/* what the scripts ask of a hit: the numbers of that hit; of one that was never hit, those of an attack that sets nothing */
#define DI(n) NAT("Scn.Step.CharaUtil.DamageInfo." n)
DI("speed()const") RF(DG(1)->valid ? DG(1)->speed : .2f) DI("angle()const") RF(DG(1)->valid ? DG(1)->angle : 60) DI("angleRandRange()const") RF(DG(1)->valid ? DG(1)->angle_r : 5) DI("duration()const") RI(DG(1)->valid ? DG(1)->frames : 20)
/* he is hit: the numbers of the attack, then his own script (ObjCollReact.OnDamaged) */
static Branch no_blow;
static int hx_hurt(int who, Obj *by, Branch *q, V3 at) { if (!q) q = &no_blow; int power = q->power, elem = q->elem;
    HX *h = &hxs[who]; Obj *o = h->me; if (!h->on || o->hp <= 0 || safe_now(o) > q->break_lv || o->captor) return 0; f32 rate = 1;
#ifdef REACTIONS
    if (!sa_again(who, by, q, &rate)) return 0;
#endif
    Dmg d = dmg_of(q, power, at, at); d.rate = rate; if (h->guard) d.pass = q->gbreak; d.denude = q->denude; d.elem = elem ? elem : 1; d.blow = q->blow_type; d.root = heroes[0].id; o->dmg = o->kept = d; int was = o->hp;
    Reg r = {.p = o}; Fn *f = vm_fn("Scn.Step.Hero.ObjCollReact", "OnDamaged(Scn.Step.Hero.Obj)"); if (f) vm_call(f, 1, &r); (void)by; vm_logf("hero: hurt for %d, %d of %d left, next %s", power, o->hp, was, o->has_next ? o->next + 14 : "no state"); return was != o->hp; }
static void hx_run(int who, const char *cls, const char *fn) { Reg r = {.p = &heroes[who]}; Fn *f = vm_fn(cls, fn); if (f) vm_call(f, 1, &r); else vm_logf("hero: no %s", cls); }
