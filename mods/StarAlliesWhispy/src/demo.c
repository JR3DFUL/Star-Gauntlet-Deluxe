/* demo.c : a scene the players only watch (Hero.DemoManager, Hero.DemoCtrl), the button that skips it (Cmn.Info.Skip) and the black picture (Cmn.Info.ScreenFadeCtrl). The number behind each is where
   its code stands in Star Allies' program (sa_main). A Star Allies friend goes by his own state for it, Hero.Common.StateDemoWait; for Deluxe's Kirby star_whispy.c does the same with Deluxe's own (Hero.BossDemoCtrl) */
typedef struct { V3 at, to; int use, busy, n, sig[8]; } Demo;
static struct { int on, watch, boss, ran; Demo p[4]; } DM;      /* watch: Deluxe's players stand and look too */
static struct { int able, asked, press, keys_set; u32 keys; int fade, fade_at, fade_len; f32 col[4]; int black, col_set; } SC;      /* fade: 1 a new colour, 2 off, 4 to the picture, 8 to black */
#define DO(i) (&DM.p[hno(O(i))])
static void demo_on(int boss) { if (DM.on) return; int ran = DM.ran; m_set(&DM, 0, sizeof DM); DM.ran = ran; DM.on = 1; DM.boss = boss; vm_logf("demo: the players watch"); }      /* 1ff168 */
static void demo_off(void) { if (DM.on) vm_logf("demo: over"); m_set(&DM, 0, sizeof DM); }
static void demo_say(int i, int v, int add) { Demo *d = &DM.p[i]; if (!add) d->n = 0; if (d->n < 8) d->sig[d->n++] = v; if (v == 18 && !DM.ran) { DM.ran = W.frame; vm_logf("demo: player %d runs after him first", i + 1); } }      /* 1fec38 replaces, pushSignal adds */
static int demo_next(int i) { Demo *d = &DM.p[i]; if (!d->n) return 0; int v = d->sig[0]; for (int k = 1; k < d->n; k++) d->sig[k - 1] = d->sig[k]; d->n--; return v; }      /* 1fe9ac */
static void demo_look(V3 at) { for (int i = 0; i < 4; i++) DM.p[i].at = at, DM.p[i].use = 1; }
#define HD(n) NAT("Scn.Step.Hero.DemoCtrl." n)
HD("isDemoMode()const") RI(DM.on && !is_ghost(O(1))) HD("isBossDemo()const") RI(DM.boss) HD("isUseInterest()const") RI(DO(1)->use) HD("isBusy()const") RI(DO(1)->busy) HD("setIsBusy()") { DO(0)->busy = 1; } HD("resetIsBusy()") { DO(0)->busy = 0; }
HD("interestPos()const") { *V(0) = DO(1)->at; } HD("targetPos()const") { *V(0) = DO(1)->to; } HD("setInterestPos(const ref Hel.Vector3)") { Demo *d = DO(0); d->at = *V(1); d->use = 1; } HD("setTargetPos(const ref Hel.Vector3)") { DO(0)->to = *V(1); }
HD("getSignal()const") { Demo *d = DO(1); RI(d->n ? d->sig[0] : 0) } HD("shiftSignal()") RI(demo_next(hno(O(1)))) HD("clearSignal()") { DO(0)->n = 0; } HD("sendSignal(int)") { demo_say(hno(O(0)), a[1].i, 0); } HD("pushSignal(int)") { demo_say(hno(O(0)), a[1].i, 1); }
NAT("Scn.Step.Hero.DemoManager.startDemoMode()") { demo_on(0); DM.watch = 1; } NAT("Scn.Step.Hero.DemoManager.endDemoMode()") { demo_off(); } NAT("Scn.Step.Hero.DemoManager.isDemoMode()const") RI(DM.on) NAT("Scn.Step.Hero.DemoManager.setInterestPos(const ref Hel.Vector3)") { demo_look(*V(1)); }
FL_(47, "demo")
/* Hero.GimmickReact asks this for every hero in every frame */
static void demo_ask(HX *h) { Obj *o = h->me; if (!DM.on || is_ghost(o) || o->captor || o->hp <= 0 || h->flag[47].on || o->has_next) return; Fn *f = vm_fn("Scn.Step.Hero.Common.StateDemoWait", "TryToChangeState(Scn.Step.Hero.Obj)"); Reg r[2] = {{0}, {.p = o}}; if (f) vm_call(f, 2, r); }

/* Info.GameStatus.skip(): Deluxe has the same thing (Cmn.Info.Skip, Boss.Utility.SetIsAbleToSkip and IsSkipped) with its own picture for it; star_whispy.c asks that one */
NAT("Cmn.Info.Skip.setIsValid(bool)") { SC.able = a[1].w != 0; SC.asked = 1; /* ac3a4 */ } NAT("Cmn.Info.Skip.setKeyReceiveMask(uint)") { SC.keys = (u32)a[1].w; SC.keys_set = 1; /* ac390, 15280: the buttons that skip */ } NAT("Cmn.Info.Skip.isRequested()const") RI(SC.able && SC.press) /* ac35c */ NAT("Cmn.Info.Skip.resetPhase()") { SC.press = 0; /* 15248 */ }
/* the black picture before and after such a scene: the first number is how long it waits, the second how long it takes */
#define SF(n) NAT("Cmn.Info.ScreenFadeCtrl." n)
SF("resetFade()") { SC.fade = 2; } SF("setColor(const ref Hel.Util.Color4)") { m_cpy(SC.col, a[1].p, 16); SC.fade |= 1; SC.col_set = 1; } SF("startFadeIn(int,int)") { SC.fade = (SC.fade & 3) | 4; SC.fade_at = a[1].i; SC.fade_len = a[2].i; } NONE("Scn.Step.Info.GameStatus.startAnimOutForSoul()")      /* the player's part of the screen goes away: here it does with the bars (stage_) */
NAT("Scn.Step.Info.Manager.screenFadeInWhite(uint,uint)") { SC.col[0] = SC.col[1] = SC.col[2] = SC.col[3] = 1; SC.col_set = 1; SC.fade = 1 | 4; SC.fade_at = a[1].i; SC.fade_len = a[2].i; }      /* 234ae8 */
SF("startFadeOut(int,int)") { if (!SC.col_set) { SC.col[0] = SC.col[1] = SC.col[2] = 0; SC.col[3] = 1; SC.fade |= 1; SC.col_set = 1; } /* it is black unless somebody asks for another colour (14a10) */ SC.fade = (SC.fade & 3) | 8; SC.fade_at = a[1].i; SC.fade_len = a[2].i; SC.black = W.frame + a[1].i + a[2].i; }
/* the picture card after the first stages' bosses (Cmn.EndCut.Master) is there in the story; the way his farewell ends depends on it (a dark picture instead of the camera running on) */
NAT("Ui.System.isExistMaster()") RI(!W.mode_arena && has(vm_from, "AnimScriptEscape"))
NONE("Cmn.Info.ScreenFadeManager.update()")      /* OnSkipped wants the black at once; Deluxe's part does its step by itself */
/* the picture that closes a scene (Resident.SceneSwitchSfx): it waits, then goes into its colour; a recipe is 40 bytes: 1, wait, length (16c410), the colour is noted in its last word here */
static void close_recipe(int *r, int wait, int len, int white) { for (int i = 0; i < 10; i++) r[i] = 0; r[0] = 1; r[1] = wait; r[2] = len; r[9] = white; }
#define SR "Resident.SceneSwitchSfxAnimRecipe."
NAT(SR "CreateWhiteFadeCustom(int,int)") { close_recipe(a[0].p, a[1].i, a[2].i, 1); } NAT(SR "CreateWhiteFadeCustom(int)") { close_recipe(a[0].p, 10, a[1].i, 1); }
NAT(SR "CreateBlackFadeCustom(int,int)") { close_recipe(a[0].p, a[1].i, a[2].i, 0); } NAT(SR "CreateBlackFadeCustom(int)") { close_recipe(a[0].p, 10, a[1].i, 0); }
SELF("App.Application.sceneSwitchSfx()") NAT("Resident.SceneSwitchSfx.startSceneCloseAnim(const ref Resident.SceneSwitchSfxAnimRecipe)") { const int *r = a[1].p; SC.col[0] = SC.col[1] = SC.col[2] = (f32)r[9]; SC.col[3] = 1; SC.col_set = 1; SC.fade |= 1 | 8; SC.fade_at = r[1]; SC.fade_len = r[2]; SC.black = W.frame + r[1] + r[2]; }
NAT("Resident.SceneSwitchSfx.isSceneCloseAnimEnd()const") RI(SC.black && W.frame >= SC.black)
NAT("Scn.Step.Core.SceneChanger.changeDoor(int,uint,const ref Hel.Vector2)") { ev(EV_CLEAR, 0, 0, 0, 0, (V3){0, 0, 0}, 1); }      /* the last boss ends his fight this way himself */
/* the colours of the whole picture change (24ec98 to 24eee0): the frame a change began, 1 = again and again; graded.c shows it */
char grade_name[32]; int grade_from, grade_loop;
NAT("Scn.Step.PostEffect.ColorGradingAnim.play(string,Util.AnimMode)") { cp(grade_name, a[1].p, 32); grade_from = W.frame; grade_loop = a[2].i == 1; vm_logf("the picture's colours: %s", grade_name); } NAT("Scn.Step.PostEffect.ColorGradingAnim.stop()") { grade_name[0] = 0; } NONE("Scn.Step.PostEffect.ColorGradingAnim.setCanExecAfterCopyOut(bool)")
static void demo_reset(void) { grade_name[0] = 0; m_set(&DM, 0, sizeof DM); m_set(&SC, 0, sizeof SC); }
