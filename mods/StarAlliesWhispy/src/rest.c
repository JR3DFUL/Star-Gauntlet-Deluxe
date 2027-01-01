/* What was still answered by a guess and is really something in Star Allies' engine. The number behind each is where its code stands in the program (sa_main) */
/* all six turnings at once (1ac474, 1ac4bc, 1ac418): this port has four of them, the other two (rotVAfter, rotDAfter) belong to nobody here */
#define ALL_ROTS(what) { Obj *o_ = O(0); Rot *q_[6] = {&o_->rh, &o_->rv, &o_->rd, &o_->rha, &o_->rva, &o_->rda}; for (int i = 0; i < 6; i++) { Rot *r = q_[i]; what; } }
NAT("Scn.Step.CharaUtil.ModelRotCtrlSet.resetRot()") ALL_ROTS(r->target = r->target0; r->cur = r->target * r->sign) NAT("Scn.Step.CharaUtil.ModelRotCtrlSet.resetRotTarget()") ALL_ROTS(r->target = r->target0)
NAT("Scn.Step.CharaUtil.ModelRotCtrlSet.setIntoTarget()") ALL_ROTS(r->cur = r->target * r->sign)
/* the picture's edge: by how much it has just put him back (1b3a98; for a hero through 22fe50). ReflectWall asks it which way he bounces */
NAT("Scn.Step.CharaUtil.WorldCage.correctedDiff()const") { *(V2 *)a[0].p = O(1)->cdiff; } NAT("Scn.Step.Hero.WorldCage.correctedDiff()const") { *(V2 *)a[0].p = O(1)->cdiff; } NAT("Scn.Step.Hero.WorldCage.isCorrected()const") RI(O(1)->corrected)
/* may it be grabbed just now (1874d4), and what each new state starts with (1874e0, put back by 1874ec) */
NAT("Scn.Step.Capture.Receiver.setIsValid(bool)") { O(0)->can_capture = a[1].w != 0; } NAT("Scn.Step.Capture.Receiver.setIsValidDefault(bool)") { O(0)->can_capture0 = a[1].w != 0; }
/* his body lets everything through and strikes nobody (246a74): while he makes his entrance and once he is beaten; the other three states undo it (246938, 246988, 246af0) */
static void body_state(Obj *o, int attacks, int lv, int through) { o->body_hits = 1; o->body_attacks = attacks; o->invincible = lv; o->through = through; }
NAT("Scn.Step.OColl.BodyColl.setStateNormal()") { body_state(O(0), 1, 0, 0); } NAT("Scn.Step.OColl.BodyColl.setStateHitOnly()") { body_state(O(0), 0, 0, 0); } NAT("Scn.Step.OColl.BodyColl.setStateInvincible(int)") { body_state(O(0), 1, a[1].i, 0); } NAT("Scn.Step.OColl.BodyColl.setStateXlu(int)") { body_state(O(0), 0, a[1].i, 1); }
/* health to begin with (602e8): a friend's own by Hero.SettingUtil.SetMaxHP, less in the arena's upper difficulties. 45 is the program's (26cc04) */
NAT("Storage.Data.StepHeroConstantUtil.HitPointMax()") RI(45) NAT("GObj.HitPoint.reset(int)") { Obj *o = O(0); o->hp = o->hp_max = a[1].i; o->hp_min = o->hp_part = 0; }
/* the arena's difficulty (1b6108). Its own lists of bosses (170f60) have Whispy Woods in the first five and Yggy Woods from the sixth on: the first that has him */
#ifdef YGGY
#define DIFFICULTY 5
#else
#define DIFFICULTY 0
#endif
NAT("Scn.Step.ContextAccessor.arenaDifficultyKind()const") RI(W.mode_arena ? DIFFICULTY : 0)
/* little health left (226cac: 0.3 of it or less): he is safe longer after a hit. The game's own player has his health in heroes[] */
NAT("Scn.Step.Hero.Pinch.isPinch()") { Obj *o = O(1), *k = &heroes[hidx(o) & 3]; RI(k->hp_max > 0 && k->hp <= .3f * k->hp_max) }
/* how far he has fallen since he last stood or rose (201d2c), added up in hx_step: from 3.75 on he goes down head first (StatePlancha) */
NAT("Scn.Step.Hero.FlightCtrl.fallDist()const") RF(HO(1)->fall)
/* a hero's middle (10dea8, 21237c), the place his effects stand at (10df70) */
NAT("Scn.Step.Hero.Location.toCenter()const") { *V(0) = O(1)->center; } NAT("Scn.Step.Hero.Location.effectLocation()") { a[0].p = a[1].p; }
/* nobody dies while this holds (1fe83c; the next state lifts it, 22a7e8): in his mouth and on the way out of it (CapturedUtil.CommonStateStart, StateReleasedWhispywoods, ...Break). See dead_check and mouth */
NAT("Scn.Step.Hero.Dead.suspend()") { O(0)->no_death = 1; }
static int cannot_die(int i) { return heroes[i].captor || (hxg[i].on && ghosts[i].no_death) || (hxs[i].on && heroes[i].no_death); }
NAT("Storage.Data.StepAbilityKindUtil.IsHelper(int)") RI(a[1].i > 31) NAT("Storage.Data.StepAbilityKindUtil.IsDroppable(int)") RI(a[1].i != 1 && a[1].i < 32)      /* 26c7ec, 26cb28 */
/* the depth blur off and on (24ff5c): it is on to begin with (24fe6c), off from the end of his long entrance, on again as he dies */
NAT("Scn.Step.PostEffect.Dof.isValid()const") RI(sa_blur)      /* sa_host.c */
/* who has lost to him before (18a040, 1c16ec, 1c17a8). In the story every lost fight against the same boss counts until he is beaten (RetryCountManagerProc.NotifyDead, NotifyStageClear):
   he then has less health, waits longer between his attacks and wakes without the long entrance. In the arena lost fights are not counted and he has three quarters of his health; but the arena has a count of its own
   (17680c, asked at 18a0e4): 1 in room 261 = Etc/Arena/Boss09, Pon & Con's, 0 in every other one. It goes into the health and the wait, not into whether he was fought before.
   The two tables are the scripts' own (Chara.BossHandicapParam) */

#ifndef TEST_LOST
#define TEST_LOST 0      /* test only: as if he had been lost to that often */
#endif
static int lost_to[64] = {[0 ... 63] = TEST_LOST}; static int which_boss(Obj *o) { return o->retry_kind & 63; }
static f32 handicap(const char *sig, Reg p, Reg q, Reg r, int whole) { Fn *f = vm_fn("Scn.Step.Chara.BossHandicapParam", sig); Reg v[4] = {{0}, p, q, r}; if (!f) { vm_logf("no handicap script %s", sig); return whole ? 0 : 1; } Reg x = vm_call(f, whole ? 2 : 4, v); return whole ? (f32)x.i : x.f; }
#ifndef ARENA_COUNT
#define ARENA_COUNT 0
#endif
NAT("Scn.Step.Arena.Manager.getRetryCountForHandicap()const") RI(W.mode_arena ? ARENA_COUNT : 0)
static void handicap_set(Obj *o) {
    o->hp_full = o->hp_max; if (!o->retry_kind) return; Reg t = {0}, n = {0}, b = {0}; o->lost = W.mode_arena ? 0 : lost_to[which_boss(o)]; t.i = o->handicap; n.i = W.mode_arena ? ARENA_COUNT : o->lost; b.w = W.mode_arena != 0;
    f32 k = handicap("HpRate(Scn.Step.Chara.HandicapType,int,bool)", t, n, b, 0); o->wait_more = (int)handicap("WaitFrame(int)", n, b, b, 1); o->hp_rate = k; int was = o->hp; o->hp = o->hp_max = (int)((f32)o->hp * k); vm_logf("lost to him %d times: health %d of %d, waits %d longer", n.i, o->hp, was, o->wait_more); }
NAT(SD("setRetryCountKind(int)")) { O(0)->retry_kind = a[1].i; } NAT(SD("setHandicapType(int)")) { O(0)->handicap = a[1].i; }
#define BH(n) NAT("Scn.Step.Chara.BossHandicapCtrl." n)
BH("hpRate()const") RF(O(1)->hp_rate) BH("waitFrame()const") RI(O(1)->wait_more) BH("isRetryOnGame()const") RI(O(1)->lost > 0) BH("setIsRegisterRetryCountKind(bool)") { O(0)->no_count = !a[1].w; } BH("setDead()") { O(0)->no_count = 1; }
static int stage_lost = TEST_LOST; static void lost_fight(void) { stage_lost++; for (int i = 0; i < 96; i++) { Obj *o = &pool_o[i]; if (o->live && o->retry_kind && !o->no_count && !W.mode_arena) { lost_to[which_boss(o)]++; vm_logf("the fight is lost, %d times now", lost_to[which_boss(o)]); } } }
static void won_fight(void) { for (int i = 0; i < 64; i++) lost_to[i] = 0; stage_lost = 0; }
NAT("Scn.Step.RetryCountUtil.GetStageRetryCount(Scn.Step.Component)") RI(W.mode_arena ? 0 : stage_lost)      /* 251394, counted by 1c1ec8 whoever the boss is, never in the arena (1c0f08) */
