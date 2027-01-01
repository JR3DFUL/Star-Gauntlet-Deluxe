/* sa_host2.c : the second half of sa_host.c, which includes it at its end (one file grew too long) */
#ifdef CULL_LOG      /* test: who of the boss's own scripts asks for a shake */
#define QUAKE_LOG(k) vm_logf("quake: his own, kind %d, asked for by %s (%s)", k, vm_from, vm_enum("Scn.Step.Camera.QuakeKind", k) ? vm_enum("Scn.Step.Camera.QuakeKind", k) : "?")
#else
#define QUAKE_LOG(k)
#endif
static V3 quake_up = {0, 1, 0};      /* which way up is for the next shake (184484 to 1845d8: its offset is laid along cross(up, z), up and z) */
static void quake_ask(int kind) { QUAKE_LOG(kind); ev(EV_QUAKE, 0, kind, 0, 0, NOP3, 1); const char *n = vm_enum("Scn.Step.Camera.QuakeKind", kind); char c[96]; if (!n) return; cat(c, "Scn.Step.Camera.QuakeScript.", n, 96); Fn *g = vm_fn(c, "Exec(Scn.Step.Camera.Quake)"); if (!g) { vm_logf("no shake %s", c); return; }
    for (int i = 0; i < 8; i++) if (!quakes[i].live) { Reg r = {.p = &quakes[i]}; quakes[i].off = (V3){0, 0, 0}; quakes[i].up = quake_up; quakes[i].live = 1; vm_start(&quakes[i].f, g, 1, &r); return; } }
NAT("Scn.Step.Camera.QuakeCtrl.request(int)") { quake_ask(a[1].i); }
static void shake(void) { W.quake = (V3){0, 0, 0}; for (int i = 0; i < 8; i++) if (quakes[i].live) { quakes[i].live = vm_run(&quakes[i].f); if (quakes[i].live) { V3 o = quakes[i].off, u = quakes[i].up; W.quake.x += u.y * o.x + u.x * o.y; W.quake.y += u.y * o.y - u.x * o.x; W.quake.z += o.z; } } } NAT("Scn.Step.Decor.Light.Manager.startAnimLegacy(string)") { ev(EV_LIGHT, 0, 0, 0, a[1].p, NOP3, 1); } NAT("Scn.Step.Info.BossPanel.appear(Scn.Step.Info.BossNameKind,bool)") { extern f32 pan_rate; pan_rate = 1; ev(EV_PANEL, 0, a[1].i, a[2].i, 0, NOP3, 1); } NAT("Scn.Step.Info.BossPanel.startAnimOut()") { ev(EV_PANEL, 0, -2, 0, 0, NOP3, 1); } NAT("Scn.Step.Info.BossPanel.startAnimIn()") { ev(EV_PANEL, 0, -3, 0, 0, NOP3, 1); } NAT("Scn.Step.Info.BossPanel.danger()") { ev(EV_PANEL, 0, -1, 0, 0, NOP3, 1); } NAT("Scn.Step.Core.SceneChanger.changeStageClear()") { ev(EV_CLEAR, 0, 0, 0, 0, NOP3, 1); }
static void dead_ask(Obj *o) { ev(EV_DEAD, o, 0, 0, 0, o->pos, 1); fx_dead(o); if (o->dead_se > 0) ev(EV_SE, 0, o->dead_se, 0, 0, o->pos, 1); if (o->dead_quake >= 0) quake_ask(o->dead_quake); }
static void demo_on(int boss); NAT("Scn.Step.Info.CinemaScope.start()") { if (has(vm_from, "StateAppear")) demo_on(1); /* the line before it is Hero.DemoUtil.DemoStart */ ev(EV_CINEMA, 0, 1, 0, 0, NOP3, 1); } /* a scene in the middle of the fight (Hyness when his hood falls and when he calls the three, Dedede when he changes: his state asks isDemoMode() and only then brings the bars, takes the bar and the HUD away and lets it be skipped): Hero.DemoUtil.DemoStart and DemoEnd themselves. The entrance and the end have their own way (above, heart.c) */
static int mid_scene; static void demo_off(void); NAT("Scn.Step.Hero.DemoUtil.DemoStart(Scn.Step.Component,bool,bool)") { if (has(vm_from, "Appear") || has(vm_from, "Dead") || !(has(vm_from, ".State") || has(vm_from, "AnimScriptMuscleChange") /* Dedede asks for it in the movement itself */)) return; mid_scene = 1; for (int i = 0; i < 4; i++) heroes[i].placed = 0; demo_on(a[2].w != 0); } NAT("Scn.Step.Hero.DemoUtil.DemoEnd(Scn.Step.Component)") { if (!mid_scene) return; mid_scene = 0; demo_off(); }
NAT("Scn.Step.Info.CinemaScope.startNoAnim()") { ev(EV_CINEMA, 0, 1, 1, 0, NOP3, 1); } NAT("Scn.Step.Info.CinemaScope.end()") { ev(EV_CINEMA, 0, 0, 0, 0, NOP3, 1); } NAT("Scn.Step.Info.CinemaScope.talkStart()") { ev(EV_CINEMA, 0, 1, 0, 0, NOP3, 1); } NAT("Scn.Step.Info.CinemaScope.talkEnd()") { ev(EV_CINEMA, 0, 0, 0, 0, NOP3, 1); } NAT("Scn.Step.Info.CinemaScope.endNoAnim()") { ev(EV_CINEMA, 0, 0, 1, 0, NOP3, 1); } static void shake_ask(Reg *a) { Obj *o = O(0); ev(EV_SHAKE, o, a[1].i, 0, 0, *V(2), 1); const char *n = vm_enum("Scn.Step.CharaUtil.ShakeKind", a[1].i); char c[96]; if (!n) return; cat(c, "Scn.Step.CharaUtil.ShakeScript.", n, 96); Fn *g = vm_fn(c, "Exec(Scn.Step.CharaUtil.Shake)"); if (!g) { vm_logf("no shake %s", c); return; } if (!o->shf) o->shf = vm_alloc(sizeof(Fiber)); o->shdir = *V(2); Reg r = {.p = o}; vm_start(o->shf, g, 1, &r); } NAT("Scn.Step.CharaUtil.Shake.request(int,const ref Hel.Vector3)") { shake_ask(a); } NAT("Scn.Step.CharaUtil.Shake.requestWithObjStop(int,const ref Hel.Vector3,int)") { shake_ask(a); }      /* the third number: which standstills it goes on through; a shake here goes on through all of them */
NAT("Scn.Step.CharaUtil.Shake.setOffset(float)") { Obj *o = O(0); f32 k = a[1].f; o->shk = (V3){o->shdir.x * k, o->shdir.y * k, o->shdir.z * k}; } NAT("Scn.Step.CharaUtil.Shake.isAnimEnd()const") RI(!(O(1)->shf && O(1)->shf->live)) NAT("Scn.Step.CharaUtil.Shake.clear()") { if (O(0)->shf) O(0)->shf->live = 0; O(0)->shk = (V3){0, 0, 0}; }
 NAT("Scn.Step.CharaUtil.DeadEffectCtrl.request()") { Obj *o = O(0); if (o->dead_asked) return; if (o->only_seen && (o->pos.x < W.view.lo.x - 1 || o->pos.x > W.view.hi.x + 1 || o->pos.y < W.view.lo.y - 1 || o->pos.y > W.view.hi.y + 1)) return; o->dead_asked = 1; dead_ask(o); }      /* once, and out of sight only if it may (1a2088) */ NAT("Scn.Step.OStop.Manager.requestStopPowerful(uint)") { if (a[1].i > W.stop) W.stop = a[1].i; ev(EV_STOP, 0, a[1].i, 0, 0, NOP3, 1); }
NAT("Scn.Step.Camera.Manager.viewRect()const") { *B2(0) = W.view; } NAT("Scn.Step.Camera.ViewRectCtrl.viewRectBeforeStabilizer()const") { *B2(0) = W.cage; }
#define FL(i) ((Filter *)a[i].p)
NAT("Scn.Step.Camera.FilterCtrl.addFilter(string,register,int)") { Filter *f = 0; for (int i = 0; i < FILTS; i++) if (!W.filt[i].live && !W.filt[i].started) { f = &W.filt[i]; break; } if (!f) { static int t; vm_logf("no room for one more camera %s", a[2].p); if (!t++) for (int i = 0; i < FILTS; i++) vm_logf("camera %d %s live %d ending %d", i, W.filt[i].cls, W.filt[i].live, W.filt[i].ending); return; } m_set(f, 0, sizeof *f); int n = vm_size(a[2].p); m_cpy(f->buf, a[3].p, n > 1024 ? 1024 : n); cp(f->cls, a[2].p, 128); f->prio = a[4].i; f->rate = 1; f->seq = ++W.cam_seq; f->live = 1; f->target = W.cam_target; f->height = W.cam_height; f->front = (V3){0, 0, -1}; f->up = (V3){0, 1, 0}; RI(f->seq) }
NAT("Scn.Step.Camera.FilterCtrl.filterById(int)") { int k = a[2].i; a[0].u = 0; for (int i = 0; i < FILTS; i++) if (W.filt[i].live && W.filt[i].seq == k) a[0].p = &W.filt[i]; }      /* the number addFilter gave */
NAT("Scn.Step.Camera.FilterCtrl.removeFilter(int)") { for (int i = 0; i < FILTS; i++) if (W.filt[i].live && W.filt[i].seq == a[1].i) W.filt[i].live = 0; }
NAT("Scn.Step.Camera.FilterCtrl.removeFilterByPriority(int)") { for (int i = 0; i < FILTS; i++) if (W.filt[i].live && W.filt[i].prio == a[1].i) W.filt[i].live = 0; }
NAT("Scn.Step.Camera.Filter.setHeight(float)") { FL(0)->height = a[1].f; } NAT("Scn.Step.Camera.Filter.setTargetPos(const ref Hel.Vector3)") { FL(0)->target = *V(1); } NAT("Scn.Step.Camera.Filter.targetPos()const") { *V(0) = FL(1)->target; } NAT("Scn.Step.Camera.Filter.setCamFront(const ref Hel.Vector3)") { FL(0)->front = *V(1); } /* engine 1811c4, 181384: the way it looks turned about its left side, about its up */ static void cam_turn(V3 *p, V3 k, f32 g) { V3 v = *p; f32 c = m_cos(g), s = m_sin(g), d = DOT3(k, v) * (1 - c); *p = (V3){v.x * c + (k.y * v.z - k.z * v.y) * s + k.x * d, v.y * c + (k.z * v.x - k.x * v.z) * s + k.y * d, v.z * c + (k.x * v.y - k.y * v.x) * s + k.z * d}; }
/* yaw (181384) goes around the camera's own up; pitch (1811c4) around up x front, and up is made anew from the two (75e6c: a cross product of length 1, or nothing) */
static int cam_side(V3 a, V3 b, V3 *o) { V3 r = {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; f32 n = sq(SQ3(r)); if (!(n > 0)) return 0; *o = (V3){r.x / n, r.y / n, r.z / n}; return 1; }
NAT("Scn.Step.Camera.Filter.pitch(const ref Hel.Util.Angle)") { Filter *f = FL(0); V3 l = {1, 0, 0}; cam_side(f->up, f->front, &l); cam_turn(&f->front, l, *(f32 *)a[1].p); cam_side(f->front, l, &f->up); } NAT("Scn.Step.Camera.Filter.yaw(const ref Hel.Util.Angle)") { cam_turn(&FL(0)->front, FL(0)->up, *(f32 *)a[1].p); }
NAT("Scn.Step.Camera.Filter.camFront()const") { *V(0) = FL(1)->front; } NAT("Scn.Step.Camera.Filter.targetRect()const") { Filter *f = FL(1); f32 h = f->height / 2, w = h * 16 / 9; *B2(0) = (Box2){{f->target.x - w, f->target.y - h}, {f->target.x + w, f->target.y + h}}; } NAT("Scn.Step.Camera.Utility.CalcAspect()") RF(16.f / 9)
/* 184cb8: a view put inside another: not larger than it, then moved until nothing stands out */
NAT("Scn.Step.Camera.Utility.TransInternal(const ref Hel.Geo.Aabb2,const ref Hel.Geo.Aabb2)") { Box2 q = *B2(1), b = *B2(2); f32 d; if (q.hi.x - q.lo.x > b.hi.x - b.lo.x) q.lo.x = b.lo.x, q.hi.x = b.hi.x; if (q.hi.y - q.lo.y > b.hi.y - b.lo.y) q.lo.y = b.lo.y, q.hi.y = b.hi.y;
    if ((d = q.hi.y - b.hi.y) > 0) q.lo.y -= d, q.hi.y -= d; if ((d = q.lo.y - b.lo.y) < 0) q.lo.y -= d, q.hi.y -= d; if ((d = q.lo.x - b.lo.x) < 0) q.lo.x -= d, q.hi.x -= d; if ((d = q.hi.x - b.hi.x) > 0) q.lo.x -= d, q.hi.x -= d; *B2(0) = q; }
NAT("Scn.Step.Camera.Filter.camUp()const") { *V(0) = FL(1)->up; } NAT("Scn.Step.Camera.Filter.setCamUp(const ref Hel.Vector3)") { FL(0)->up = *V(1); } NAT("Scn.Step.Camera.Filter.firstBlend(int)") { FL(0)->blend = a[1].i; } NAT("Scn.Step.Camera.Filter.end()") { FL(0)->live = 0; } NAT("Scn.Step.Camera.Filter.end(int)") { Filter *f = FL(0); if (a[1].i < 1) f->live = 0; else if (!f->ending) { f->ending = f->left = a[1].i; } } NAT("Scn.Step.Camera.Filter.setIsNeedAdjust(bool)") { FL(0)->adj = a[1].w & 1; } static f32 cam_rate; static int cam_new;
/* the boss rush, from start to end. Star Allies: Whispywoods.LightCtrl.playLightAnim leaves at once in arena mode, so the light stays as it is when he gets angry */
static int arena_now(void) { if (W.mode_arena && has(vm_from, "Whispywoods.StateDead")) for (int i = 0; i < 96; i++) if (pool_o[i].live && has(pool_o[i].type, "Whispywoods.Whispywoods") && pool_o[i].variation == 1) return 0; return W.mode_arena; }      /* he dies by his long script in the arena too, so that he can be befriended there */
NAT("Scn.Step.Arena.Manager.isArenaMode()const") RI(arena_now())
/* 176704: is this the last fight of the run? Then the entrance has the dotted picture and his name also there. Who starts the fight says it (STAR_LAST, gift.c) */
int sa_last; NAT("Scn.Step.Arena.Manager.isDifficultyLastBoss()const") RI(sa_last && arena_now())


SELF("#c776bb7f")
SELF("#c8d72d50") ZERO("#818bc9ec")                  /* surroundings of an object; under water: never here */
typedef struct { int hit; V2 at; } Ray; static int ray_hit(V2 p, V2 d, int both, V2 *at); extern int land_real;
NAT("Scn.Step.CharaUtil.RayChecker.CheckGround(Scn.Step.Component,const ref Hel.Vector2,float,bool)") { V2 p = *(V2 *)a[2].p; f32 l = a[3].f; Ray *r = a[0].p; f32 gr = ground_of(p.y); r->hit = p.y >= gr - .01f && p.y - l <= gr; r->at = (V2){p.x, gr}; V2 at; if (land_real && ray_hit(p, (V2){0, -l}, 0, &at)) r->hit = 1, r->at = at; }
/* names below that start with # are engine functions whose name is not recovered; their use is clear from the calls */
NAT("Scn.Step.Gimmick.DoorMulti.HeroStateEnterDoorSub.isCarried()const") { f32 d = a[3].f - a[2].f, k = d ? (a[1].f - a[2].f) / d : 0; k = k < 0 ? 0 : k > 1 ? 1 : k; RF(a[4].f + (a[5].f - a[4].f) * k) }   /* number moved from one range to another */
/* (sa 19863c, 1987d8, 1989a0) up, down, then two numbers along the way it looks, in either order; the edges count. One asks about the first player, the other about anybody */
static int near(Reg *a, int all) { Obj *o = O(1); f32 k = o->right ? 1.f : -1.f, p = a[4].f * k, q = a[5].f * k; if (p > q) { f32 t = p; p = q; q = t; } for (int i = 0; i < (all ? nhero : 1); i++) if (heroes[i].live && (all || heroes[i].hp > 0)) { f32 x = heroes[i].pos.x - o->pos.x, y = heroes[i].pos.y - o->pos.y; if (x >= p && x <= q && y >= a[3].f && y <= a[2].f) return 1; } return 0; }
NAT("Scn.Step.Chara.PursuitCtrl.isHeroInRange(float,float,float,float)") RI(near(a, 0)) NAT("Scn.Step.Chara.PursuitCtrl.isAnyHeroInRange(float,float,float,float)") RI(near(a, 1))
NAT("#a8f5cc4c") RI(8)
SELF("#58382323") ZERO("#3bd5d4f1") NONE("#c83daadf") NONE("#0c2e854a") NONE("#7eb18e62") NONE("#b0c5660b") NONE("#92c24cc5") NONE("#40522d8a") NONE("#f9a07e1c") NONE("#7c9f5dd9") NONE("#6cca8df0") ZERO("Scn.Step.Hero.TwinkleStarChecker.isRide()const")

/* hits taken: the amount is already taken off when his own reaction script runs */
NAT("Scn.Step.CharaUtil.DamageInfoCtrl.damageInfo()const") { m_cpy(a[0].p, &O(1)->dmg, sizeof(Dmg)); } NAT("Scn.Step.CharaUtil.DamageInfo.element()const") RI(((Dmg *)a[1].p)->elem) NAT("Scn.Step.CharaUtil.DamageInfo.blowType()const") RI(((Dmg *)a[1].p)->blow) NAT("Scn.Step.CharaUtil.DamageInfo.collidedPos()const") { *V(0) = ((Dmg *)a[1].p)->at; } NAT("Scn.Step.CharaUtil.DamageInfo.isValid()const") RI(((Dmg *)a[1].p)->valid) NAT("Scn.Step.CharaUtil.DamageInfoCtrl.damageInfoRetained()const") { m_cpy(a[0].p, &O(1)->kept, sizeof(Dmg)); }
int sa_hitter;       /* which player did it: he burns only when two or more of them use fire */
int sa_break;        /* how strong a body the last hit breaks (OColl.AttackData.setInvincibleBreakLv; without it 0) */
int sa_element;      /* Scn.Step.OColl.Element of the last hit: 1 = plain, 4 = fire */
#define DG(i) ((Dmg *)a[i].p)
#define DEC(i) (*(f32 *)a[i].p)
NAT("OColl.AttackData.setComboHitFrame(int)") { ((Branch *)a[0].p)->combo = a[1].i; } NAT("OColl.AttackData.setComboReducePower(float,float)") { Branch *q = a[0].p; q->cr = a[1].f; q->cmin = a[2].f; }
/* the strength of a repeated hit, in tenths as the original counts it (152bd8 to 152d94): rounded, and at least one tenth */
f32 sa_tenth(int power, f32 rate) { if (rate == 1) return (f32)power; int t = (int)((f32)(power * 10) * rate + .5f); return (f32)(t > 0 ? t : 1) / 10.f; }
NAT("Scn.Step.CharaUtil.DamageInfo.power()const") { f32 p = DG(1)->pass; DEC(0) = p <= 0 ? 0 : DG(1)->rate > 0 ? sa_tenth(DG(1)->power, DG(1)->rate * p) : p != 1 ? sa_tenth(DG(1)->power, p) : (f32)DG(1)->power; } NAT("Scn.Step.CharaUtil.DamageInfo.hitStopFrame()const") RI(DG(1)->stop) NAT("Scn.Step.CharaUtil.DamageInfo.attackOwnerRootId()const") RI(DG(1)->root) NAT("Scn.Step.CharaUtil.DamageInfo.attackOwnerId()const") RI(DG(1)->owner) NAT("Scn.Step.CharaUtil.DamageInfo.attackId()const") RI(DG(1)->atk) NAT("Scn.Step.CharaUtil.DamageInfo.effectType()const") RI(DG(1)->effect) ZERO("Scn.Step.CharaUtil.DamageInfo.isHitInvincible()const")      /* a body that cannot be hurt is left out before (sa_hit) */ NAT("Scn.Step.CharaUtil.DamageInfo.comboCount()const") RI(1)
NAT("Scn.Step.CharaUtil.DamageInfo.attackCenter()const") { *V(0) = DG(1)->from; } NAT("Scn.Step.CharaUtil.DamageInfo.collidedPos(const ref Hel.Vector3)const") { *V(0) = DG(1)->at; } NAT("Scn.Step.CharaUtil.DamageInfo.isExistTag(string)const") RI(0)
static Obj subs[96];
NAT("Scn.Step.OColl.Hit.createAttackRootOwnerIdListWithElementAny(uint)const") { Obj *u = O(1); int sub = u >= subs && u < subs + 96; ((int *)a[0].p)[0] = (a[2].w & (u32)(sub ? u->dmg.valid ? u->dmg.elem : 0 : sa_element)) != 0; ((int *)a[0].p)[1] = heroes[(sub ? u->dmg.root : sa_hitter) & 3].id; } NAT("Scn.Step.OColl.OwnerIdList.count()const") RI(((int *)a[1].p)[0]) NAT("Scn.Step.OColl.OwnerIdList.id(int)const") RI(((int *)a[1].p)[1]) NAT("Scn.Step.OColl.OwnerIdList.id(int)") RI(((int *)a[1].p)[1])
 NAT("Scn.Step.CharaUtil.DamageInfo.passRate()const") RF(DG(1)->pass) NAT("Scn.Step.CharaUtil.DamageInfo.denudeLv()const") RI(DG(1)->denude)
NAT("Util.Decimal.isZero()const") RI(DEC(1) == 0) NAT("Util.Decimal.get()const") RF(DEC(1)) /* what gets through his guard (engine 190090): the rate of the guard his state has set, the rate for the number of players who are up, and the rest; in tenths, rounded, a tenth at least. Both tables are Chara.GuardSettingInit's, in the arena ExecForArena's: there only half of what is taken off for more players */
static int hx_down[4]; static f32 guard_calc(Obj *o, f32 p, f32 rest) { static const f32 by_type[8] = {1, .7f, .5f, .4f, .3f, .2f, .2f, 0}, by_count[5] = {1, 1, .75f, .6f, .5f}; int t = o->guard_type & 7, n = 0; if (by_type[t] <= 0) return 0; for (int i = 0; i < nhero && i < 4; i++) n += heroes[i].live && !hx_down[i]; f32 c = by_count[n]; if (W.mode_arena) c = 1 - (1 - c) * .5f;
    /* the rest of 190090: a guard that wears off, and the pace of the fight: a line that sinks with the time (190044, 1902fc); while his health is below it, less gets through */
    f32 g = by_type[t] * c * (1 - o->gp_deg * o->gp_deg_rate), under = (o->hp_max > 0 ? (f32)(o->hp * 10 - o->hp_part) / (f32)(o->hp_max * 10) : 0) - o->gp_line, off = under < -.2f ? .75f : under < -.1f ? .5f : under < 0 ? .25f : 0; g *= 1 - off * o->gp_eff;
    int k = (int)((f32)(int)(p * 10 + .001f) * g * rest + .5f); if (k < 1) k = 1; vm_logf("%s: guard %d, %d up: %d of %d tenths", o->type + 15, t, n, k, (int)(p * 10 + .001f)); return (f32)k * .1f; }
NAT("Scn.Step.Chara.GuardCtrl.calcDamage(const ref Util.Decimal,float)const") { DEC(0) = guard_calc(O(1), DEC(2), a[3].f); } NAT("Scn.Step.Chara.GuardCtrl.calcDamage(const ref Util.Decimal)const") { DEC(0) = guard_calc(O(1), DEC(2), 1); }
NAT("Scn.Step.Chara.GuardCtrl.setDegradationGuard(float)") { O(0)->gp_deg = a[1].f; O(0)->gp_deg_rate = 1; } NAT("Scn.Step.Chara.GuardCtrl.reduceDegradationGuard(float)") { f32 v = O(0)->gp_deg_rate - a[1].f; O(0)->gp_deg_rate = v > 1 ? 1 : v < 0 ? 0 : v; }
NAT("Scn.Step.Chara.GuardCtrl.setBattleProgressHpLine(float)") { Obj *o = O(0); o->gp_line = o->gp_to = a[1].f; o->gp_less = 0; } NAT("Scn.Step.Chara.GuardCtrl.setBattleProgressHpLineReduce(float,int)") { Obj *o = O(0); f32 v = a[1].f; o->gp_to = v; if (a[2].i) o->gp_less = (o->gp_line - v) / (f32)a[2].i; else o->gp_line = v, o->gp_less = 0; }
NAT("Scn.Step.Chara.GuardCtrl.setBattleProgressHpLineEffectiveRate(float)") { O(0)->gp_eff = a[1].f; } NAT("Scn.Step.Chara.GuardCtrl.setIsSuspendBattleProgressHpLineReduce(bool)") { O(0)->gp_hold = a[1].w & 1; }
NAT("Scn.Step.Chara.GuardCtrl.setType(int)") { O(0)->guard_type = a[1].i; } NAT("Scn.Step.Chara.GuardCtrl.resetType()") { O(0)->guard_type = 0; } NAT("Scn.Step.Chara.GuardCtrl.type()const") RI(O(1)->guard_type)

/* the stop after a blow (engine 1a9450): while he stands still for one of the players, and for four frames after it, the blow of another one does not make him stand still anew; it hurts him all the same */
static int own_hero(Obj *o); static void ship_blow(Obj *o, f32 k); NAT("Scn.Step.CharaUtil.HitStop.setStop(int,int)") { Obj *o = O(0); if (o->hs_by == a[2].i || !o->hs_wait) { o->hitstop = a[1].i; o->hs_by = a[2].i; o->hs_wait = 4; } } NAT("GObj.HitPoint.dec(const ref Util.Decimal)") { if (is_corpse(a[0].p)) { int *q = a[0].p, k = (int)(DEC(1) * 10 + .5f) + q[1]; q[0] -= k / 10; q[1] = k % 10; if (q[0] < 0) q[0] = 0; return; } Obj *o = O(0); if (o >= heroes && o < heroes + 4 && !own_hero(o) && has(o->state, "TwinkleShip.HeroStateRide")) { ship_blow(o, DEC(1)); return; } int k_ = (int)(DEC(1) * 10 + .5f) + o->hp_part; o->hp -= k_ / 10; o->hp_part = k_ % 10; if (o->hp < o->hp_min) o->hp = o->hp_min; if (o->hp < 0) o->hp = 0; } NAT("GObj.HitPoint.rate()const") RF(O(1)->hp_max ? (f32)O(1)->hp / O(1)->hp_max : 0)
/* he gets his health back (engine 230e78, 2303c4): the bar climbs by an eightieth a frame, with a sound (star_whispy.c: counter) */
static int bar_cure; f32 pan_rate = 1; NAT("Scn.Step.Info.BossPanel.cure(float)") { bar_cure = 1; pan_rate = a[1].f; } NAT("Scn.Step.Info.BossPanel.damage(float)") { pan_rate = a[1].f; } NONE("Scn.Step.Info.BossPanel.disappear()") P("hateCtrl()")
/* the hit's own burst and sound come from Kirby's side, that is Deluxe */
NAT("Scn.Step.CharaUtil.DamageEffectCtrl.request(const ref Scn.Step.CharaUtil.DamageInfo)") { no_se = 1; }
/* colours: Star Allies' FlashScript says how strong in each frame */
typedef struct { f32 r, g, b, a; } Col;
static void flash_go(Obj *o, const char *what, Col *k, f32 rate) { char c[96]; cat(c, "Scn.Step.CharaUtil.FlashScript.", what, 96); Fn *g = vm_fn(c, "Exec(Scn.Step.CharaUtil.FlashScript.Obj)"); if (!g) { vm_logf("no flash %s", c); return; } if (!o->flash.f) o->flash.f = vm_alloc(sizeof(Fiber)); o->flash.r = k->r; o->flash.g = k->g; o->flash.b = k->b; o->flash.a = 0; o->flash.rate = rate; o->flash.live = 1; Reg r = {.p = o}; vm_start(o->flash.f, g, 1, &r); }
typedef struct { Obj *o; const char *what; } Fl; static Fl fl_dmg, fl_fin, fl_atk, fl_dead, fl_guard, fl_inv, fl_end;
P("flash()") NAT("Scn.Step.Chara.Obj.isAvailableFlash()const") RI(1)
NAT("Scn.Step.CharaUtil.FlashCtrl.damage()") { fl_dmg = (Fl){O(1), "DamageFlash"}; a[0].p = &fl_dmg; } NAT("Scn.Step.CharaUtil.FlashCtrl.deadFinish()") { fl_fin = (Fl){O(1), "DeadFinishFlash"}; a[0].p = &fl_fin; } NAT("Scn.Step.CharaUtil.FlashCtrl.attackStart()") { fl_atk = (Fl){O(1), "AttackStartFlash"}; a[0].p = &fl_atk; } NAT("Scn.Step.CharaUtil.FlashCtrl.dead()") { fl_dead = (Fl){O(1), "DeadFlash"}; a[0].p = &fl_dead; }
NAT("Scn.Step.CharaUtil.FlashCtrl.setParent(Scn.Step.CharaUtil.FlashCtrl)") { O(0)->flash_of = O(1); } NAT("Scn.Step.CharaUtil.FlashCtrl.unsetParent()") { O(0)->flash_of = 0; }
NAT("Scn.Step.CharaUtil.FlashCtrl.guard()") { fl_guard = (Fl){O(1), "GuardFlash"}; a[0].p = &fl_guard; } NAT("Scn.Step.CharaUtil.FlashCtrl.invincible()") { fl_inv = (Fl){O(1), "InvincibleFlash"}; a[0].p = &fl_inv; } NAT("Scn.Step.CharaUtil.FlashCtrl.attackEnd()") { fl_end = (Fl){O(1), "AttackEndFlash"}; a[0].p = &fl_end; }
NAT("Hel.Util.Color4.this(float,float,float,float)") { *(Col *)a[0].p = (Col){a[1].f, a[2].f, a[3].f, a[4].f}; } NAT("Scn.Step.CharaUtil.DamageEffectCtrl.flashColor(const ref Scn.Step.CharaUtil.DamageInfo)const") { *(Col *)a[0].p = (Col){1, .9f, .9f, 1}; }     /* Scn.Step.CharaUtil.DamageEffectSetting, its default entry */
NAT("Scn.Step.CharaUtil.FlashDetail.start(const ref Hel.Util.Color4)") { Fl *q = a[0].p; flash_go(q->o, q->what, a[1].p, 1); } NAT("Scn.Step.CharaUtil.FlashDetail.start(const ref Hel.Util.Color4,float)") { Fl *q = a[0].p; flash_go(q->o, q->what, a[1].p, a[2].f); } NAT("Scn.Step.CharaUtil.FlashDetail.cancel()") { Obj *o = ((Fl *)a[0].p)->o; o->flash.live = 0; }
NONE("Scn.Step.CharaUtil.FlashScript.Obj.setOperation(GObj.ColorAnimOp)") NAT("Scn.Step.CharaUtil.FlashScript.Obj.setA(float)") { O(0)->flash.a = a[1].f; } NAT("Scn.Step.CharaUtil.FlashScript.Obj.setColor(const ref Hel.Util.Color4)") { Col *k = a[1].p; O(0)->flash.r = k->r; O(0)->flash.g = k->g; O(0)->flash.b = k->b; O(0)->flash.a = k->a; } NAT("Scn.Step.CharaUtil.FlashScript.Obj.setBlendRate(float)") { O(0)->flash.rate = a[1].f; }
CE("constraintAway()") { fx_ask(11, FX(0), 0, NOP3, 0); } SELF("Scn.Step.Core.PermEffect.nonStop()") NAT("Scn.Step.Core.PermEffectDetail.requestPD(int,const ref Hel.Vector3,const ref Hel.Axis3)") { FxReq *q = fx_ask(1, 0, a[1].i, *V(2), 1); fx_turn(q, a[3].p); } NAT("Scn.Step.Core.PermEffectDetail.requestP(int,const ref Hel.Vector3)") { fx_ask(1, 0, a[1].i, *V(2), 1); }
SELF("Scn.Step.Hero.Obj.dead()") 
int sa_safe; NAT("Scn.Step.Hero.Dead.setIsImmortal(bool)") { if (a[1].w & 1) sa_safe = 1; }      /* BossStagingUtil.SetMainHeroImmortal: his scripts call it when he is beaten for good (see won_) */

/* the white picture and the blur when he is beaten */
SELF("Scn.Step.Component.sfxManager()") SELF("Scn.Step.Sfx.Manager.screenFlash()") NAT("Scn.Step.Sfx.ScreenFlash.start(int,float)") { W.white = a[2].f; W.white_down = a[1].i > 0 ? a[2].f / a[1].i : 1; vm_logf("white picture, %d frames, %f", a[1].i, (double)a[2].f); }
#include "blur_table.h"
int beats_; /* the steps the game has made */ int sa_blur_kind, sa_blur_end = -1, sa_blur_from; static int blur_named(const char *n) { for (int i = 0; i < NBLUR; i++) if (s_eq(BLURS[i].name, n)) return i; vm_logf("blur not known: %s", n); return 0; } SELF("Scn.Step.Component.postEffectManager()") SELF("Scn.Step.PostEffect.Manager.radialBlur()") NAT("Scn.Step.PostEffect.RadialBlur.play(string,const ref Hel.Vector3,Util.AnimMode)") { W.blur = 1; W.blur_at = *V(2); sa_blur_kind = blur_named(a[1].p); sa_blur_end = -1; vm_logf("blur %s", a[1].p); } NAT("Scn.Step.PostEffect.RadialBlur.clear(int)") { sa_blur_end = a[1].i < 0 ? 0 : a[1].i; sa_blur_from = beats_; }
static void split_run(Obj *o, Fiber **f, const char *full) { char c[128], fn[96]; cp(c, full, 128); int k = s_len(c); while (k && c[k] != '.') k--; cat(fn, c + k + 1, "(Scn.Step.Chara.Obj)", 96); c[k] = 0; run_named(o, f, c, fn); }
static void angry_brain(Obj *o) { if (o->angry_fn[o->angry][0]) split_run(o, &o->bf, o->angry_fn[o->angry]); }
NAT("Scn.Step.Chara.AngryCtrl.check()") { Obj *o = O(1); int g = o->angry < o->angry_max && o->hp > 0 && o->hp <= o->angry_rate[o->angry + 1] * o->hp_max; if (g) { o->angry++; angry_brain(o); } RI(g) } NAT("Scn.Step.Chara.AngryCtrl.setAngry(int)") { Obj *o = O(0); int k = a[1].i > o->angry_max ? o->angry_max : a[1].i; if (k > o->angry) { o->angry = k; angry_brain(o); } }
void sa_attacked(Obj *o) { if (!o->live || !o->on_atk[0]) return; char c[128], fn[96]; cp(c, o->on_atk, 128); int k = s_len(c); while (k && c[k] != '.') k--; cat(fn, c + k + 1, "(Scn.Step.Chara.Obj)", 96); c[k] = 0; Reg r = {.p = o}; vm_call(vm_fn(c, fn), 1, &r); }
int sa_pause;      /* how long the hit makes them both pause */
/* a hit reaches one of the things (engine 1a1d64): of several in one frame the strongest counts. What the attack does not say itself has the values of the program: OColl.AttackData as it is made (1531b8):
   20 frames, 60 degrees give or take 5, speed 0.2, the one who is hit pauses 8; blow type 3 and burst 1 as Hero.SettingInitializer gives a player's abilities. Whispy answers at once, his pause is the game's */
static void ask_script(Obj *o, const char *full) { char c[128], fn[96]; cp(c, full, 128); int k = s_len(c); while (k && c[k] != '.') k--; cat(fn, c + k + 1, "(Scn.Step.Chara.Obj)", 96); c[k] = 0; Fn *f = vm_fn(c, fn); if (!f) { vm_logf("no script %s", full); return; } Reg r[2] = {{0}, {.p = o}}; const char *v = "void "; int k0 = 0; while (k0 < 5 && f->name[k0] == v[k0]) k0++; int gives = k0 < 5; /* a value comes back: its slot is first (LastBoss.Spell) */ vm_call(f, 1 + gives, r + 1 - gives); }
f32 sa_rate = 1;      /* how much this blow counts, being one of a series (set by the one who strikes, for the next sa_hit only) */
static Dmg dmg_of(const Branch *q, int power, V3 at, V3 from) {
    Dmg d = {.valid = 1, .elem = sa_element ? sa_element : 1, .blow = 3, .stop = 8, .power = power, .effect = 1, .frames = 20, .at = at, .from = from, .speed = .2f, .pass = 1, .angle = 60, .angle_r = 5}; if (!q) return d;
    if (q->blow_type) d.blow = q->blow_type; if (q->effect) d.effect = q->effect - 1; if (q->set & 2) d.stop = q->stop2; if (q->blow_frames) d.frames = q->blow_frames; if (q->blow_speed > 0) d.speed = q->blow_speed; if (q->set & 1) d.angle = q->angle * 180 / PI, d.angle_r = q->angle_r * 180 / PI; return d; }
Dmg sa_dmg(const Branch *q, int power, V3 at) { return dmg_of(q, power, at, at); }
/* may this attack strike this player again? One attack strikes the same one only every so many frames (OColl.AttackData: 60 unless it says otherwise), and how much a repeated hit counts: reduction to the power of the hits
   before it, as long as no more than 90 frames (or setComboHitFrame's) lie between two (154b90, 156050; the count 156008). A renewed attack is a new one */
int sa_again(int who, Obj *by, const Branch *q, f32 *rate) {
    static struct { int id, renewed, n, last, wait; } met[4][8]; if (!by) { *rate = 1; return 1; } int k = -1, old = 0; for (int i = 0; i < 8; i++) { if (met[who][i].id == by->id && met[who][i].renewed == by->renewed && met[who][i].n) k = i; if (met[who][i].last < met[who][old].last) old = i; }
    int t = W.frame; if (k >= 0 && t < met[who][k].last) met[who][k].n = 0; if (k >= 0 && met[who][k].n && t - met[who][k].last < met[who][k].wait) return 0;
    if (k < 0) { k = old; met[who][k].id = by->id; met[who][k].renewed = by->renewed; met[who][k].n = 0; } if (t - met[who][k].last >= (q->combo ? q->combo : 90)) met[who][k].n = 0;
    *rate = 1; if (q->cr > 0 && met[who][k].n) { for (int i = 0; i < met[who][k].n; i++) *rate *= q->cr; if (*rate < q->cmin) *rate = q->cmin; } met[who][k].n++; met[who][k].last = t; met[who][k].wait = q->serial ? q->serial : 60; return 1; }
void sa_hit(Obj *o, int power, V3 at, V3 from, const Branch *q, int player) {
    f32 rate = sa_rate; sa_rate = 1; if (!o->live || o->dying || o->invincible > sa_break) return; Dmg d = dmg_of(q, power, at, from); d.owner = d.root = 96 + (player & 3); d.atk = 1; d.rate = rate == 1 ? 0 : rate;
    if (has(o->type, "Whispywoods.Whispywoods")) { if (o->hp <= 0) return; d.blow = 3; d.stop = sa_pause; d.root = heroes[0].id; o->dmg = o->kept = d; st(o, "procObjCollReact()"); ev(EV_HURT, o, power, o->hp, 0, at, 1); if (o->on_dmg[0]) ask_script(o, o->on_dmg); o->dmg.valid = 0; return; }
#ifdef SA_BOSS
    if (!q && IS_BODY(o)) d.stop = sa_pause;
#endif
    if (!o->cand.valid || sa_tenth(d.power, rate) > sa_tenth(o->cand.power, o->cand.rate > 0 ? o->cand.rate : 1)) o->cand = d; }
void sa_damage(Obj *o, int power, V3 at) { sa_hit(o, power, at, at, 0, 0); }
/* and is answered once a frame (engine 197978, 19804c): by the script it has named itself, else by ObjCollReact.OnDamaged, which the program gives to every character (string 38e525, put in at 193c28). It is asked whether or not there is
   health left: the health is taken off by the script, and so is what follows (DamageChangeState: knocked away, then DeadUtil.DeadWithEffect, which asks for food). A new state begins in the same frame, before the pause */
static void change(Obj *o);
/* the last part of a frame, after everything has moved: the state is asked what it touched and what struck it (sa 1977c4, 1977d4), before the answer to the blow (197800) */
/* the second set of boxes a thing can be struck in (Chara.ObjColl.subHit, sa e5188): crossed swords, the cook's pot. It is a hit of its own, with its own damage info, takes nothing off and is told again each frame */
NAT("Scn.Step.Chara.ObjColl.subHit()") { Obj *o = O(1); a[0].p = o >= pool_o && o < pool_o + 96 ? &subs[o - pool_o] : o; }
static void sub_struck(Obj *t, int power, u32 elem, V3 at, V3 from, const Branch *q, int player) { Dmg d = dmg_of(q, power, at, from); d.elem = (int)elem; d.owner = d.root = 96 + (player & 3); d.atk = 1; subs[t - pool_o].dmg = d; }
static void touched(Obj *o) { if (!o->live || o->dying) return; if (o->cand.valid) o->dmg = o->kept = o->cand; st(o, "procObjCollReact()"); change(o); if (o->custom && !o->dying) method(o->custom, o->custom_cls, "onProcObjCollReact()", (Reg){0}, 1); change(o); }
static void answer(Obj *o) { if (!o->cand.valid) return; Dmg d = o->cand; o->cand.valid = 0; if (!o->live || o->dying) return; o->dmg = o->kept = d; int was = o->hp; ask_script(o, o->on_dmg[0] ? o->on_dmg : "Scn.Step.Chara.ObjCollReact.OnDamaged");
    static int n; if (n++ < 200) vm_logf("%s %d hit for %d, blow %d: health %d to %d, %s", o->type + 15, o->id, d.power, d.blow, was, o->hp, o->has_next ? o->next + 15 : "same state"); if (!o->dying) { start_now = 1; change(o); start_now = 0; } o->dmg.valid = 0; }
static void answers(int all) { for (int i = 0; i < 96; i++) { Obj *o = &pool_o[i]; if (!o->live) continue; if (o->cand.valid || (all && o->hitstop <= 0)) touched(o); answer(o); if (all) subs[i].dmg.valid = 0; } }
static int pool_part(void *p, u64 at) { u8 *q = p; return q >= (u8 *)pool_o && q < (u8 *)(pool_o + 96) && (u64)(q - (u8 *)pool_o) % sizeof(Obj) == at; }
static int is_corpse(void *p) { return pool_part(p, __builtin_offsetof(Obj, corpse)); } static int is_sflag(void *p) { return pool_part(p, __builtin_offsetof(Obj, sflag)) || pool_part(p, __builtin_offsetof(Obj, sflag) + 8); }
NAT("Scn.Step.Chara.Obj.hitPointCorpse()") { a[0].p = &O(1)->corpse; } NAT(SD("setHitPointCorpse(int)")) { O(0)->corpse.hp = a[1].i; O(0)->corpse.part = 0; }
NAT("Scn.Step.Chara.StateChecker.damageState()") { a[0].p = &O(1)->sflag[0]; } NAT("Scn.Step.Chara.StateChecker.iceCubeState()") { a[0].p = &O(1)->sflag[1]; }
NAT("Scn.Step.Chara.Obj.isAvailableModel()const") RI(1) NAT("Scn.Step.Chara.Obj.isAvailableCaptureReceiver()const") RI(O(1)->can_capture) NAT("Scn.Step.Capture.Receiver.ignoreFlagMask()const") RI(O(1)->cap_ignore) NAT("Scn.Step.Capture.Receiver.setIgnoreFlagMask(int)") { O(0)->cap_ignore = a[1].i; }
P("objStop()") ZERO("Scn.Step.Chara.ObjStop.isStopped()const") P("carriable()") ZERO("Scn.Step.CarryItem.Carriable.isValid()const") ZERO("Scn.Step.CarryItem.Carriable.isCarried()const")      /* nothing here stops one alone or can be carried */
P("waterCtrl()") ZERO("Scn.Step.CharaUtil.WaterCtrl.isInWater()const") P("moveRateCtrl()") NONE("Scn.Step.Chara.MoveRateCtrl.setState(float)")      /* no water in his woods: the rate asked for is always 1 */
NONE("Scn.Step.OColl.Hit.setCorpse()")      /* sets the kind that attacks may leave out (247360); no attack of this fight leaves it out: AttackData starts with all of them */

/* characters that stand in each other push each other softly apart (Chara.NururiCtrl; engine 150e20, 150e54, 150fc8, 1947f4): each is a disc, half his size high above his feet; each that receives
   goes half of what the two overlap, the mean over all he touches, along x only (mode 0), y only (1) or both. A new state brings the settings back (194998), the disc stays */
#define NU(n) "Scn.Step.Chara.NururiCtrl." n
NAT(NU("setIsValid(bool)")) { O(0)->nu.on[0] = a[1].i & 1; } NAT(NU("setIsSendValid(bool)")) { O(0)->nu.on[1] = a[1].i & 1; } NAT(NU("setIsReceiveValid(bool)")) { O(0)->nu.on[2] = a[1].i & 1; }
NAT(NU("setIsValidDefault(bool)")) { O(0)->nu.def[0] = a[1].i & 1; } NAT(NU("setIsSendValidDefault(bool)")) { O(0)->nu.def[1] = a[1].i & 1; } NAT(NU("setIsReceiveValidDefault(bool)")) { O(0)->nu.def[2] = a[1].i & 1; }
static void nu_reset(Obj *o) { for (int i = 0; i < 3; i++) o->nu.on[i] = o->nu.def[i]; } NAT(NU("resetToDefault()")) { nu_reset(O(0)); }
NAT(NU("changeSetting(Nururi.Mode)")) { O(0)->nu.mode = a[1].i; } NAT(NU("changeSetting(const ref Hel.Vector3,float,Nururi.Mode)")) { Obj *o = O(0); o->nu.off = *V(1); o->nu.r = a[2].f; o->nu.mode = a[3].i; o->nu.set = 1; }
NAT(NU("getNururiDir()const")) { *(V2 *)a[0].p = O(1)->nu.dir; }
static void nururi(void) { static int ids; Obj *l[96]; V3 at[96]; int n = 0;
    for (int i = 0; i < 96; i++) { Obj *o = &pool_o[i]; if (!o->live) continue; o->nu.dir = (V2){0, 0}; if (!o->nu.on[0] || o->dying) continue; if (!o->nu.id) o->nu.id = ++ids; if (!o->nu.set) { o->nu.set = 1; o->nu.r = (o->scale_base > 0 ? o->scale_base : 1) * .5f; }
        at[n] = (V3){o->pos.x + o->nu.off.x, o->pos.y + o->nu.off.y + o->nu.r, o->pos.z + o->nu.off.z}; o->nu.sum = (V2){0, 0}; o->nu.n = 0; l[n++] = o; }
    for (int i = 0; i < n; i++) { Obj *o = l[i]; if (!o->nu.on[2]) continue;
        for (int k = 0; k < n; k++) { Obj *q = l[k]; if (k == i || !q->nu.on[1] || at[i].z - o->nu.r > at[k].z + q->nu.r || at[i].z + o->nu.r < at[k].z - q->nu.r) continue;
            f32 x = at[i].x - at[k].x, y = at[i].y - at[k].y, r = o->nu.r + q->nu.r, d2 = x * x + y * y; if (d2 > r * r) continue; o->nu.n++;
            if (ab(x) < 1e-4f && ab(y) < 1e-4f) { o->nu.sum.x += o->nu.id < q->nu.id ? -o->nu.r : o->nu.r; continue; }
            f32 d = sq(d2), h = (r - d) * .5f; o->nu.sum.x += x / d * h; o->nu.sum.y += y / d * h; } }
    for (int i = 0; i < n; i++) { Obj *o = l[i]; if (!o->nu.n || !o->nu.on[2]) continue; V2 s = {o->nu.sum.x / o->nu.n, o->nu.sum.y / o->nu.n}; if (o->nu.mode == 0) s.y = 0; else if (o->nu.mode == 1) s.x = 0;
        if (ab(s.x) < 1e-4f && ab(s.y) < 1e-4f) continue; o->pos.x += s.x; o->pos.y += s.y; f32 d = sq(s.x * s.x + s.y * s.y); o->nu.dir = (V2){s.x / d, s.y / d}; boxes_follow(o);
        static int told; if (told++ < 40) vm_logf("%s pushed %d thousandths aside", o->type + 15, (int)(s.x * 1000)); } } ZERO("Scn.Step.CharaUtil.MapCollResult.isHitRoof()const")
NAT("Scn.Step.Chara.ObjCollReactor.isPopCopySourceFromTinkleDamage()const") RI(1) ZERO("Scn.Step.Chara.ObjCollReactor.isCreateDropStarWhenHitCookGather()const")      /* as the engine starts them; asked only for the Star Rod's and the cook's attacks, which nobody has here */
/* GObj.Target.getAxis3 (bf814, tables 6d9f0 and 6da08): front, up, left of the side it faces */
NAT("GObj.Target.getAxis3()const") { f32 g = O(1)->right ? 1.f : -1.f; *(Ax3 *)a[0].p = (Ax3){{{g, 0, 0}, {0, 1, 0}, {0, 0, -g}}}; }
NAT("Scn.Step.Camera.Filter.roll(const ref Hel.Util.Angle)") { Filter *f = a[0].p; V3 k = f->front, v = f->up; f32 g = *(f32 *)a[1].p, c = m_cos(g), s = m_sin(g), d = (k.x * v.x + k.y * v.y + k.z * v.z) * (1 - c); f->up = (V3){v.x * c + (k.y * v.z - k.z * v.y) * s + k.x * d, v.y * c + (k.z * v.x - k.x * v.z) * s + k.y * d, v.z * c + (k.x * v.y - k.y * v.x) * s + k.z * d}; }      /* 18139c: what is up goes around what is in front */
NAT("Hel.Vector3.rotateAssign(const ref Hel.Vector3,const ref Hel.Util.Angle)") { V3 *p = V(0), k = *V(1), v = *p; f32 g = *(f32 *)a[2].p, c = m_cos(g), s = m_sin(g), d = (k.x * v.x + k.y * v.y + k.z * v.z) * (1 - c); *p = (V3){v.x * c + (k.y * v.z - k.z * v.y) * s + k.x * d, v.y * c + (k.z * v.x - k.x * v.z) * s + k.y * d, v.z * c + (k.x * v.y - k.y * v.x) * s + k.z * d}; }

DE("setSound(const ref Snd.SeReqArg)") { O(0)->dead_se = *(u32 *)a[1].p; } DE("setEffectScale(float)") { O(0)->dead_fxs = a[1].f; } DE("setEffect(int)") { O(0)->dead_fx = a[1].i; } DE("setIsOnlyInScreen(bool)") { O(0)->only_seen = a[1].w != 0; }
/* the pieces of solid ground he carries with him */
int land_n; struct Land { int x, y, a, b, shape, off; } land[32]; V2 land_at; int land_off = 1;
/* land that moves (MColl.MoveGridManager, 9af3c to 9b29c): up to 64 groups of cells, each with a place of its own; the first free number is given. land[] above: the last one made, for the ground a tree carries */
typedef struct { int used, off, ver, x, y, w, h, n; V2 at, was; int moved; struct Land c[12]; } LandG; LandG lg[16]; int land_real;
static LandG *lg_(int i) { static LandG none; if (i < 0 || i >= 16) { m_set(&none, 0, sizeof none); none.off = 1; return &none; } return &lg[i]; }
static void lg_add(LandG *g, Reg *a) { struct Land q = {a[2].i, a[3].i, a[4].i, a[5].i, a[6].i}; if (g->n >= 12) return; if (!g->n) g->x = q.x, g->y = q.y, g->w = q.a, g->h = q.b; else { int r = g->x + g->w, t = g->y + g->h; if (q.x < g->x) g->x = q.x; if (q.y < g->y) g->y = q.y; if (q.x + q.a > r) r = q.x + q.a; if (q.y + q.b > t) t = q.y + q.b; g->w = r - g->x; g->h = t - g->y; } g->c[g->n++] = q; g->ver++; }
NAT("MColl.MoveGridManager.addGroupNewCreate(int,int,uint,uint,const MColl.LandGridShapeKind)") { land_n = 0; land_off = 0; land_at = (V2){0, 0}; if (land_n < 32) land[land_n++] = (struct Land){a[2].i, a[3].i, a[4].i, a[5].i, a[6].i}; int i = 0; while (i < 16 && lg[i].used) i++; if (i >= 16) { *(int *)a[0].p = -1; return; } int v = lg[i].ver; m_set(&lg[i], 0, sizeof lg[i]); lg[i].ver = v; lg[i].used = 1; lg_add(&lg[i], a); *(int *)a[0].p = i; }
NAT("MColl.MoveGridManager.addGrid(const ref MColl.MoveGridGroupId,int,int,uint,uint,const MColl.LandGridShapeKind)") { if (land_n < 32) land[land_n++] = (struct Land){a[2].i, a[3].i, a[4].i, a[5].i, a[6].i}; LandG *g = lg_(*(int *)a[1].p); if (g->used) lg_add(g, a); }
NAT("MColl.MoveGridManager.moveGridGroup(const ref MColl.MoveGridGroupId)") { a[0].p = lg_(*(int *)a[2].p); }
#define LG(n) NAT("MColl.MoveGridGroup." n)
#define G0 ((LandG *)a[0].p)
#define G1 ((LandG *)a[1].p)
LG("setOffsetAndDelta(const ref Hel.Vector2)") { V2 v = *(V2 *)a[1].p; land_at = v; if (!G0->used) return; if (G0->moved != 2) G0->was = G0->at; G0->at = v; G0->moved = 2; } LG("setOffsetWithoutDelta(const ref Hel.Vector2)") { land_at = *(V2 *)a[1].p; if (!G0->used) return; G0->was = G0->at = land_at; G0->moved = 1; }
LG("setIsDisable(bool)") { land_off = a[1].w; G0->off = a[1].w & 1; } LG("isDisable()const") RI(G1->off) LG("isValid()const") RI(G1->used) LG("getOffset()const") { *(V2 *)a[0].p = G1->at; } LG("getDelta()const") { V2 p = G1->at, q = G1->was; *(V2 *)a[0].p = (V2){p.x - q.x, p.y - q.y}; }
LG("width()const") RI(G1->w) LG("height()const") RI(G1->h) LG("initPos()const") { *(V2 *)a[0].p = (V2){(f32)G1->x, (f32)G1->y}; } LG("area()const") { LandG *g = G1; f32 x = g->x + g->at.x, y = g->y + g->at.y; *B2(0) = (Box2){{x, y}, {x + g->w, y + g->h}}; }
#define LI(n) NAT("MColl.MoveGridGroupId." n)
LI("isValid()const") RI(*(int *)a[1].p != -1) LI("no()const") RI(*(int *)a[1].p) LI("index()const") RI(*(int *)a[1].p) LI("CreateWithNo(uint)") { *(int *)a[0].p = a[1].i; } LI("CreateInvalid()") { *(int *)a[0].p = -1; }
/* for those who move here and not in the game: the highest top under the feet, and the sides (the cells of the lower row slope inwards: they are the underside only) */
/* lands one can pass from below (shapes 26 to 51) hold only who comes from above; of these the ones open to both sides (26 to 38) let everybody through who asked for it (setPassThroughLandBoth, 193850) */
static int land_thru; static f32 land_feet; static f32 land_floor(V3 p) { f32 r = ground_of(p.y); if (land_real) for (int i = 0; i < 16; i++) { LandG *g = &lg[i]; if (!g->used || g->off) continue; for (int k = 0; k < g->n; k++) { struct Land *q = &g->c[k]; f32 x = q->x + g->at.x, t = q->y + q->b + g->at.y; if (q->shape == 1 && p.x > x && p.x < x + q->a && t > r && t <= p.y + .35f) r = t; if (q->shape >= 26 && !(land_thru && q->shape <= 38) && p.x > x && p.x < x + q->a && t > r && t <= p.y - land_feet + .02f) r = t; } } return r; }
static int ray_hit(V2 p, V2 d, int both, V2 *at) { f32 best = 2; V2 e = {p.x + d.x, p.y + d.y}; f32 gr = ground_of(p.y); if (d.y < 0 && p.y >= gr && e.y <= gr) best = (p.y - gr) / -d.y;
    if (land_real) for (int i = 0; i < 16; i++) { LandG *g = &lg[i]; if (!g->used || g->off) continue; for (int k = 0; k < g->n; k++) { struct Land *q = &g->c[k]; f32 x0 = q->x + g->at.x, y0 = q->y + g->at.y, x1 = x0 + q->a, y1 = y0 + q->b;
        if (q->shape >= 26) { if (both && q->shape <= 38) continue; if (d.y >= 0 || p.y < y1 || e.y > y1) continue; f32 t = (p.y - y1) / -d.y, x = p.x + d.x * t; if (x > x0 && x < x1 && t < best) best = t; continue; }
        if (q->shape != 1) continue; f32 lo = 0, hi = 1; for (int s = 0; s < 2; s++) { f32 f = s ? p.y : p.x, v = s ? d.y : d.x, a0 = s ? y0 : x0, a1 = s ? y1 : x1; if (ab(v) < 1e-6f) { if (f <= a0 || f >= a1) hi = -1; continue; } f32 t0 = (a0 - f) / v, t1 = (a1 - f) / v; if (t0 > t1) { f32 z = t0; t0 = t1; t1 = z; } if (t0 > lo) lo = t0; if (t1 < hi) hi = t1; } if (lo <= hi && lo < best) best = lo; } }
    if (best > 1) return 0; *at = (V2){p.x + d.x * best, p.y + d.y * best}; return 1; }
static void ray_(Reg *a, V2 d, int both) { Ray *r = a[0].p; m_set(r, 0, 36); r->hit = ray_hit(*(V2 *)a[2].p, d, both, &r->at); }
NAT("Scn.Step.CharaUtil.RayChecker.Check(Scn.Step.Component,const ref Hel.Vector2,const ref Hel.Vector2,bool)") { ray_(a, *(V2 *)a[3].p, 0); } NAT("Scn.Step.CharaUtil.RayChecker.CheckPassThroughLandBoth(Scn.Step.Component,const ref Hel.Vector2,const ref Hel.Vector2)") { ray_(a, *(V2 *)a[3].p, 1); }
NAT("MColl.LandManager.isExistBothWayThroughLand(const ref Hel.Vector2,int)const") { V2 p = *(V2 *)a[2].p; int r = 0; if (land_real) for (int i = 0; i < 16; i++) { LandG *g = &lg[i]; if (!g->used || g->off) continue; for (int k = 0; k < g->n; k++) { struct Land *q = &g->c[k]; f32 x = q->x + g->at.x, y = q->y + g->at.y; r |= q->shape >= 26 && q->shape <= 38 && p.x >= x && p.x < x + q->a && p.y >= y && p.y < y + q->b; } } a[0].w = r; }
NAT("Scn.Step.Chara.MapColl.setPassThroughLandBoth()") { O(0)->thru = 1; } NAT("Scn.Step.Chara.MapColl.unsetPassThroughLandBoth()") { O(0)->thru = 0; }
NAT("Hel.Geo.Aabb2.extend(float)const") { Box2 b = *B2(1); f32 f = a[2].f; Box2 r = {{b.lo.x - f, b.lo.y - f}, {b.hi.x + f, b.hi.y + f}}; if (r.hi.x < r.lo.x) r.lo.x = r.hi.x = (b.lo.x + b.hi.x) * .5f; if (r.hi.y < r.lo.y) r.lo.y = r.hi.y = (b.lo.y + b.hi.y) * .5f; *B2(0) = r; }
NAT("Scn.Step.Chara.Finder.countObjFromKindVariationWithoutDamage(int,int,int)const") { fset = 1u << ((Find *)a[1].p)->cat; int n = 0; for (int k = 0; k < 96; k++) { Obj *o = &pool_o[k]; n += o->live && !o->dying && (o->sets & fset) && o->category == a[2].i && o->kind == a[3].i && o->variation == a[4].i && !o->sflag[0].on; } a[0].i = n; }
static void land_sides(Obj *o, f32 rad) { if (!land_real) return; for (int i = 0; i < 16; i++) { LandG *g = &lg[i]; if (!g->used || g->off) continue; for (int k = 0; k < g->n; k++) { struct Land *q = &g->c[k]; f32 x0 = q->x + g->at.x - rad, x1 = q->x + q->a + g->at.x + rad, y0 = q->y + g->at.y, y1 = y0 + q->b; if (q->shape != 1 || o->pos.y >= y1 - .35f || o->pos.y + 2 * rad <= y0 || o->pos.x <= x0 || o->pos.x >= x1) continue; int left = o->pos.x - x0 < x1 - o->pos.x; o->pos.x = left ? x0 : x1; o->wall = left ? 2 : 1; } } }

static void gone(Obj *me, u32 sets) { for (int i = 0; i < 96; i++) { Obj *o = &pool_o[i]; if (o->live && !o->dying && o != me && o->sets & sets) { o->dying = 1; dead_ask(o); } } }
NAT("Scn.Step.Chara.BossStagingUtil.ReqDeadAllWeapon(Scn.Step.Chara.Obj)") { gone(O(0), 1u << 5); } NAT("Scn.Step.Chara.BossStagingUtil.ReqDeadAllEnemyWeapon(Scn.Step.Chara.Obj)") { gone(O(0), 1u << 3 | 1u << 5); } NAT("Scn.Step.Chara.BossStagingUtil.ReqDeadAllEnemy(Scn.Step.Chara.Obj)") { gone(O(0), 1u << 1); }
NONE("Scn.Step.Hero.DemoUtil.BreakPiggyBack(Scn.Step.Component)") NONE("Scn.Step.Chara.EnemyCommon.DropStar.Utility.UpdateColor(Scn.Step.Chara.Obj)")  SELF("#a24dcdee") NONE("#8e449c9d") SELF("#daea2a69") 

/* wind: places where everything is pushed along */
Wind winds[8];
/* water that a script lets rise and fall (1b8488: up to 8, a number counting up): Deluxe is told of it where it asks for water (star_whispy.c: wet_) */
static struct { int id; Box3 box; f32 out; int hold; } waters[8]; static int water_no;
static int in_water(f32 x, f32 y) { for (int i = 0; i < 8; i++) if (waters[i].id && x >= waters[i].box.lo.x && x <= waters[i].box.hi.x && y >= waters[i].box.lo.y && y <= waters[i].box.hi.y) return 1; return 0; }
#define WAT(n) for (int i = 0; i < 8; i++) if (waters[i].id && waters[i].id == a[1].i) { n; }
NAT("Scn.Step.Core.AreaOperation.createWaterArea(const ref Hel.Geo.Aabb3)") { int i = 0; while (i < 8 && waters[i].id) i++; water_no++; if (i < 8) { waters[i].id = water_no; waters[i].box = *B3(2); waters[i].out = 0; waters[i].hold = 0; } a[0].i = water_no; }
NAT("Scn.Step.Core.AreaOperation.setWaterArea(int,const ref Hel.Geo.Aabb3)") { WAT(waters[i].box = *B3(2)) } NAT("Scn.Step.Core.AreaOperation.removeWaterArea(int)") { WAT(waters[i].id = 0) } NAT("Scn.Step.Core.AreaOperation.clearAllWaterArea()") { for (int i = 0; i < 8; i++) waters[i].id = 0; }
NAT("Scn.Step.Core.AreaOperation.setWaterAreaWaterOutSpeedOffs(int,float)") { WAT(waters[i].out = a[2].f) } NAT("Scn.Step.Core.AreaOperation.setWaterAreaWaterOutHoldFrameOffs(int,int)") { WAT(waters[i].hold = a[2].i) }
NAT("Scn.Step.Core.AreaOperation.createAdditionalVelocity(const ref Hel.Geo.Aabb3,uint)") { int i = 0; while (i < 7 && winds[i].used) i++; winds[i].used = 1; winds[i].box = *B3(2); winds[i].v = (V3){0, 0, 0}; RI(i + 1) }
NAT("Scn.Step.Core.AreaOperation.setAdditionalVelocity(int,const ref Hel.Vector3)") { if (a[1].i > 0 && a[1].i <= 8) winds[a[1].i - 1].v = *V(2); }
NAT("Scn.Step.Core.AreaOperation.clearAllAdditionalVelocity()") { for (int i = 0; i < 8; i++) winds[i].used = 0; } NAT("Scn.Step.Core.AreaOperation.removeAdditionalVelocity(int)") { if (a[1].i > 0 && a[1].i <= 8) winds[a[1].i - 1].used = 0; }   NONE("Scn.Step.Chara.DeadUtil.StartDeadShortWipeAndWait(Scn.Step.Chara.Obj)")


/* the inhale: heroes inside the box are held */
/* (CaptureAttacker.chkCapture; the players' own side of it is in grab.c) */
/* who is caught (sa 186c34, and 19c204: no more than the number asked for, which is 1 in StateVacuum, whoever he already holds counted in): of all whose own box (Hero.CaptureReceiverSetting: 0.7 by 0.7
   about 0.05 under the middle; crouching 0.6 by 0.2 at 0.375 under it) touches his, the one whose common part with it lies nearest to its middle. Nobody who cannot be hurt just now (sa 21001c: invincibleLv) */
static int hero_safe(int i), hero_low(int i), hero_body(int i);
static int boss_catch(Obj *o, Box3 b, int count, int kind) { Obj *best = 0; f32 bd = 0; for (int i = 0; i < nhero; i++) if (heroes[i].captor == o) count--; if (count < 1) return 0;
    for (int i = 0; i < nhero; i++) { Obj *h = &heroes[i]; if (!h->live || h->hp <= 0 || h->captor || hero_safe(i)) continue; int low = hero_low(i); V3 c = mid(h); c.y -= low ? .375f : .05f; f32 w = low ? .3f : .35f, v = low ? .1f : .35f;
        f32 x0 = c.x - w > b.lo.x ? c.x - w : b.lo.x, x1 = c.x + w < b.hi.x ? c.x + w : b.hi.x, y0 = c.y - v > b.lo.y ? c.y - v : b.lo.y, y1 = c.y + v < b.hi.y ? c.y + v : b.hi.y; if (x0 > x1 || y0 > y1) continue;
        
#ifdef PAD2
        vm_logf("catch: player %d at %d %d, crouching %d, box %d to %d, his %d to %d and %d to %d", i + 1, (int)((h->pos.x) * 1000), (int)((h->pos.y) * 1000), low, (int)((c.y - v) * 1000), (int)((c.y + v) * 1000), (int)((b.lo.x) * 1000), (int)((b.hi.x) * 1000), (int)((b.lo.y) * 1000), (int)((b.hi.y) * 1000));
#endif
        f32 dx = (x0 + x1 - b.lo.x - b.hi.x) * .5f, dy = (y0 + y1 - b.lo.y - b.hi.y) * .5f, d = dx * dx + dy * dy; if (!best || d < bd) { best = h; bd = d; } }
    if (!best) return 0; Obj *h = best; h->captor = o; h->cap_sig = 0; h->resist = 0; h->cap_res = h->cap_try = h->cap_set = h->cap_on = 0; h->cap_off = h->cap_po = (V3){0, 0, 0}; h->cap_kind = kind; h->cap_nset = h->cap_ndon = 0; h->cap_ix = 0; for (int i = 0; i < nhero; i++) if (&heroes[i] != h && heroes[i].captor == o && heroes[i].cap_ix >= h->cap_ix) h->cap_ix = heroes[i].cap_ix + 1; ev(EV_CAPTURE, h, (int)(h - heroes), 0, 0, h->pos, 1); return 1; }
static Obj ghosts[4];
#define EACH(o) for (Obj *h = heroes; h < heroes + 4; h++) if (h->captor == (o))
static void let_go(Obj *o) { EACH(o) { ev(EV_RELEASE, h, (int)(h - heroes), h->cap_sig, 0, h->pos, 1); h->captor = 0; h->chewed = 0; } }      /* what held a player is gone: its holder lets go as it is taken down (sa 185ea8: 186074). Francisca's ice on the ground never does it itself */
NAT("Scn.Step.CharaUtil.CaptureAttacker.setConstraintOffset(const ref Hel.Vector3)") { V3 q = *V(1); if (!O(0)->right) q.x = -q.x, q.z = -q.z; EACH(O(0)) { h->cap_off = q; h->cap_set = 1; } }      /* until this comes he is held at no place at all (sa 1864b8: +192), and stays where he was caught: the 40 frames of the pull start from there. Left and right by the way the holder faces */ NAT("Scn.Step.CharaUtil.CaptureAttacker.setSignal(uint)") { u32 q = a[1].w; EACH(O(0)) { h->cap_sig = h->signal = ghosts[h - heroes].signal = q; } }
static void gr_release(int w); static int gr_who(void *p), gr_held(int w); static void gr_step(void);
/* several held at once, each by its number (ExecutiveFire's skewer: StateBbqJump, AnimScriptBbqAttack): how many, a bone each hangs on, how it goes on for him, let go */
NAT("Scn.Step.CharaUtil.CaptureAttacker.captureCount()const") { int w = gr_who(a[1].p), n = 0; if (w >= 0) n = gr_held(w); else EACH(O(1)) n++; a[0].i = n; }
NAT("Scn.Step.CharaUtil.CaptureAttacker.receiverPos()const") { *V(0) = (V3){0, 0, 0}; EACH(O(1)) if (h->cap_ix == 0) { *V(0) = h->pos; return; } } NAT("Scn.Step.CharaUtil.CaptureAttacker.receiverPos(int)const") { int k = a[2].i; *V(0) = (V3){0, 0, 0}; EACH(O(1)) if (h->cap_ix == k) { *V(0) = h->pos; return; } }
NAT("Scn.Step.CharaUtil.CaptureAttacker.capturedCenterPos(int)const") { int k = a[2].i; *V(0) = O(1)->pos; EACH(O(1)) if (h->cap_ix == k) { *V(0) = (V3){h->pos.x, h->pos.y + .5f, h->pos.z}; return; } }
NAT("Scn.Step.CharaUtil.CaptureAttacker.setConstraintMatrix(int,const ref Hel.Matrix34)") { int k = a[1].i; M34 *m = a[2].p; if (gr_who(a[0].p) < 0) EACH(O(0)) if (h->cap_ix == k) { m_cpy(h->cap_mx, m, 48); h->cap_mon = 1; h->cap_ndon = 0; h->cap_set = 1; } }
NAT("Scn.Step.CharaUtil.CaptureAttacker.setConstraintNode(int,const ref G3D.NodeRef)") { Node n = *(Node *)a[2].p; int k = a[1].i; if (gr_who(a[0].p) < 0) EACH(O(0)) if (h->cap_ix == k) { h->cap_nd.o = n.o; h->cap_nd.i = n.i; h->cap_nd.w = n.w; h->cap_ndon = n.o != 0; h->cap_set = 1; } }
NAT("Scn.Step.CharaUtil.CaptureAttacker.setConstraintNode(const ref G3D.NodeRef)") { Node n = *(Node *)a[1].p; if (gr_who(a[0].p) < 0) EACH(O(0)) { h->cap_nd.o = n.o; h->cap_nd.i = n.i; h->cap_nd.w = n.w; h->cap_ndon = n.o != 0; h->cap_set = 1; } }
NAT("Scn.Step.CharaUtil.CaptureAttacker.releaseCapture(int)") { int k = a[1].i; if (gr_who(a[0].p) < 0) EACH(O(0)) if (h->cap_ix == k) { ev(EV_RELEASE, h, (int)(h - heroes), h->cap_sig, 0, h->pos, 1); h->captor = 0; h->chewed = 0; h->cap_ndon = 0; } }
NAT("Scn.Step.CharaUtil.CaptureAttacker.releaseCapture()") { { int w = gr_who(a[0].p); if (w >= 0) { gr_release(w); return; } } EACH(O(0)) { ev(EV_RELEASE, h, (int)(h - heroes), h->cap_sig, 0, h->pos, 1); h->captor = 0; h->chewed = 0; } } NAT("Scn.Step.CharaUtil.CaptureAttacker.resistPower()const") { u32 q = 0; EACH(O(1)) { q = (u32)h->resist; break; } RI(q) }      /* a whole number (sa e85cc): what the one he holds has got to by struggling */
NAT("Hel.Axis3.this(const ref Hel.Vector3,const ref Hel.Vector3,const ref Hel.Vector3)") { Ax3 x = {{*V(1), *V(2), *V(3)}}; *(Ax3 *)a[0].p = x; } NAT("#5014e3c4") { Ax3 x = {{*V(1), *V(2), *V(3)}}; *(Ax3 *)a[0].p = x; }
/* the way he faces as three directions, front, up and left (sa 65e74 -> 6d9f0, 6da08) */

NAT("Scn.Step.Chara.Obj.changeVariation(int)") { O(0)->variation = a[1].i; } NAT("Scn.Step.Chara.Obj.isAvailableScript()const") RI(1)

/* apples and cherries are drawn many at once: the scripts hand over one matrix per fruit and frame */
NAT("App.PerformanceControllerUtil.IsNeedToUpdateForDraw()") RI(1)
/* how an object is turned, as in Star Allies' own code: H about its up axis, then V about the way it faces (rolling on screen when it faces the
   camera), then D about its side, then H again (rotHAfter). e = where its side, up and front point */
void sa_turned(Obj *o, V3 e[3]) {
    if (o->rot_age && o->age + 2 - o->rot_age <= 1) { for (int i = 0; i < 3; i++) e[i] = o->rot_m[i]; return; }      /* a script turns the whole model by a matrix (GObj.Model.setRotateMtx), every frame while it lasts */
    f32 h = o->rh.cur + o->rh.off, v = o->rv.cur + o->rv.off, d = o->rd.cur + o->rd.off, k = o->rha.cur + o->rha.off, va = o->rva.cur + o->rva.off, da = o->rda.cur + o->rda.off, c, s;      /* engine 1ac668: H, V, D, then H, V, D again, each about the axes as they are by then */
    for (int i = 0; i < 3; i++) { V3 q = {i == 0, i == 1, i == 2};
        if (da != 0) { c = m_cos(da); s = m_sin(da); q = (V3){q.x, q.y * c - q.z * s, q.y * s + q.z * c}; } if (va != 0) { c = m_cos(va); s = m_sin(va); q = (V3){q.x * c - q.y * s, q.x * s + q.y * c, q.z}; }
        c = m_cos(k); s = m_sin(k); q = (V3){q.x * c + q.z * s, q.y, -q.x * s + q.z * c}; c = m_cos(d); s = m_sin(d); q = (V3){q.x, q.y * c - q.z * s, q.y * s + q.z * c};
        c = m_cos(v); s = m_sin(v); q = (V3){q.x * c - q.y * s, q.x * s + q.y * c, q.z}; c = m_cos(h); s = m_sin(h); e[i] = (V3){q.x * c + q.z * s, q.y, -q.x * s + q.z * c}; } }
/* the engine's own arithmetic: a direction turned towards another by so much at most (765ac); the last one takes the axis itself when the two are opposite (76878). The answer: there */
static int v_toward(V3 *p, V3 q, f32 deg, const V3 *ax) {
    V3 v = *p; f32 n = sq(SQ3(v)) * sq(SQ3(q)), w = n != 0 ? DOT3(v, q) / n : 1, lim = deg * PI / 180; if (n != 0) { if (w > 1) w = 1; if (w < -1) w = -1; } f32 g = n != 0 ? m_atan2(sq(1 - w * w), w) : 0; if (g <= lim) { *p = q; return 1; }
    V3 k = {v.y * q.z - v.z * q.y, v.z * q.x - v.x * q.z, v.x * q.y - v.y * q.x}; if (ax && k.x == 0 && k.y == 0 && k.z == 0) k = (V3){q.y * ax->z - q.z * ax->y, q.z * ax->x - q.x * ax->z, q.x * ax->y - q.y * ax->x};
    f32 l = sq(SQ3(k)); if (l > 0) { k.x /= l; k.y /= l; k.z /= l; cam_turn(&v, k, lim); } l = sq(SQ3(v)); if (l > 0) { v.x /= l; v.y /= l; v.z /= l; } *p = v; return 0; }
NAT("Hel.Vector3.rotateBySpeedDegAssign(const ref Hel.Vector3,float)") { v_toward(V(0), *V(1), a[2].f, 0); } NAT("Hel.Vector3.rotateBySpeedChangeDestDegAssign(const ref Hel.Vector3,float,const ref Hel.Vector3)") RI(v_toward(V(1), *V(2), a[3].f, V(4)))
NAT("Hel.Matrix34.CreateRotXYZDeg(const ref Hel.Vector3)") { V3 g = *V(1); f32 k = PI / 180, sx = m_sin(g.x * k), cx = m_cos(g.x * k), sy = m_sin(g.y * k), cy = m_cos(g.y * k), sz = m_sin(g.z * k), cz = m_cos(g.z * k);      /* 714cc */
    *(M34 *)a[0].p = (M34){{{cy * cz, sy * sx * cz - sz * cx, sx * sz + sy * cx * cz, 0}, {sz * cy, sy * sx * sz + cx * cz, sy * sz * cx - sx * cz, 0}, {-sy, sx * cy, cx * cy, 0}}}; }
NAT("GObj.Model.rotateMtx()const") { V3 e[3]; M34 r; sa_turned(O(1), e); for (int j = 0; j < 3; j++) { r.m[0][j] = e[j].x; r.m[1][j] = e[j].y; r.m[2][j] = e[j].z; r.m[j][3] = 0; } *(M34 *)a[0].p = r; }
NAT("Hel.Util.Angle.isZero()const") RI(*(f32 *)a[1].p == 0)
NAT("Scn.Step.Chara.SettingData.setBaseScale(float)") { O(0)->scale_base = a[1].f; }
NAT("Scn.Step.Vacuum.Receiver.setEatWeight(int)") { O(0)->eat_weight = a[1].i; }
/* where the camera stands: the height it shows is what it sees at the players' distance (Deluxe's and Star Allies' angle and distance are the same, star_whispy.c: view_) */
static f32 tan_half(f32 deg) { f32 r = deg * PI / 360; return m_sin(r) / m_cos(r); }
static f32 cam_far(void) { return W.cam_height * .5f / tan_half(W.cam_open > 0 ? W.cam_open : 20); }      /* 184f90: half the height by the tangent of half the opening, 20 degrees if no filter opens it further */
NAT("Scn.Step.Camera.Manager.targetPos()const") { *V(0) = W.cam_target; } static V3 eye_(void) { V3 q = W.cam_target, f = W.cam_front; f32 d = cam_far(), n = sq(SQ3(f)); if (n < .01f) f = (V3){0, 0, -1}, n = 1; d /= n; return (V3){q.x - f.x * d, q.y - f.y * d, q.z - f.z * d}; } NAT("Scn.Step.Camera.Manager.eyePos()const") { *V(0) = eye_(); }
/* everybody is turned about the upright towards the place the camera stands at, so that he is seen there as in the middle of the picture (CharaUtil.BillboardWalkCtrl, 19b874 to 19be64): on for every character (195544) until a script says no;
   the change may take some frames, along a cosine (19b8bc). It turns the whole model, after all its own turns (1aaa10), and with it the bones. setExceptY, the usual thing: only to the sides */
static void bb_set(Obj *o, int off, int n) { f32 s = o->bb.i >= o->bb.n ? 1 : (f32)o->bb.i / o->bb.n; if (o->bb.off == off && o->bb.n == n) return; if (o->bb.off != off) s = 1 - s; o->bb.n = n; o->bb.i = (int)(n * s); o->bb.off = off; }
#define BW(n) NAT("Scn.Step.CharaUtil.BillboardWalkCtrl." n)
BW("setIsValid(bool)") { bb_set(O(0), !(a[1].w & 1), 0); } BW("setIsValid(bool,int)") { bb_set(O(0), !(a[1].w & 1), a[2].i); } BW("isValid()") RI(!O(1)->bb.off) BW("setExceptY()") { O(0)->bb.y = 0; } BW("unsetExceptY()") { O(0)->bb.y = 1; } BW("setIsValidDefault(bool)") { O(0)->bb.def_off = !(a[1].w & 1); } BW("resetToDefault()") { bb_set(O(0), O(0)->bb.def_off, O(0)->bb.n); }
void sa_seen(Obj *o, V3 e[3]) { sa_turned(o, e); f32 s = o->bb.i >= o->bb.n ? 1 : (f32)o->bb.i / o->bb.n; s = (1 - m_cos(PI * s)) * .5f; if (o->bb.off) s = 1 - s; if (s <= 0) return;
    V3 c = eye_(), p = {o->pos.x + o->view_off.x, o->pos.y + o->view_off.y, o->pos.z + o->view_off.z}, d = {c.x - p.x, o->bb.y ? c.y - p.y : 0, c.z - p.z}; f32 l = sq(SQ3(d)); if (l < 1e-5f) return; d = (V3){d.x / l * s, d.y / l * s, 1 + (d.z / l - 1) * s}; l = sq(SQ3(d)); if (l < 1e-5f) return; d = (V3){d.x / l, d.y / l, d.z / l};
    V3 x = {d.z, 0, -d.x}; l = sq(SQ3(x)); if (l < 1e-5f) return; x.x /= l; x.z /= l; V3 y = {d.y * x.z - d.z * x.y, d.z * x.x - d.x * x.z, d.x * x.y - d.y * x.x}; for (int i = 0; i < 3; i++) { V3 q = e[i]; e[i] = (V3){x.x * q.x + y.x * q.y + d.x * q.z, x.y * q.x + y.y * q.y + d.y * q.z, x.z * q.x + y.z * q.y + d.z * q.z}; } }
NAT("GObj.Model.setRotateMtx(const ref Hel.Matrix34)") { Obj *o = O(0); M34 *m = a[1].p; for (int i = 0; i < 3; i++) o->rot_m[i] = (V3){m->m[0][i], m->m[1][i], m->m[2][i]}; o->rot_age = o->age + 2; }
NAT("Scn.Step.CharaUtil.ModelRotCtrlSet.calcDirection()const") { V3 e[3]; sa_turned(O(1), e); Ax3 x = {{e[2], e[1], e[0]}}; *(Ax3 *)a[0].p = x; }      /* front, up, left */
/* turn about a point, the same way */
NAT("Scn.Step.CharaUtil.ModelRotCtrlSet.calcRotMatrix(const ref Hel.Vector3)const") {
    Obj *o = O(1); V3 p = *V(2), e[3]; M34 r; sa_turned(o, e); for (int j = 0; j < 3; j++) { r.m[0][j] = e[j].x; r.m[1][j] = e[j].y; r.m[2][j] = e[j].z; }
    r.m[0][3] = p.x - (r.m[0][0] * p.x + r.m[0][1] * p.y + r.m[0][2] * p.z); r.m[1][3] = p.y - (r.m[1][0] * p.x + r.m[1][1] * p.y + r.m[1][2] * p.z); r.m[2][3] = p.z - (r.m[2][0] * p.x + r.m[2][1] * p.y + r.m[2][2] * p.z); *(M34 *)a[0].p = r; }
/* animations every enemy has: the shared list's name looked up in his own list */
static int own_anim(Obj *o, int k) { const char *n = vm_enum("Scn.Step.Chara.CommonAnimKind", k); char c[128]; if (!n) return -1; cat(c, o->type, ".AnimKind", 128); for (int v = 0; v < 80; v++) { const char *m = vm_enum(c, v); if (m && s_eq(m, n)) return v; } return -1; }
SELF("#17a37e83") NAT("#c9de016b") RI(own_anim(O(1), a[2].i) >= 0) NAT("#e1482fd7") RI(own_anim(O(1), a[2].i))
NAT("Scn.Step.Chara.Whispywoods.Apple.Utility.AddInstance(Scn.Step.Chara.Obj,const ref Hel.Matrix34)") { m_cpy(O(0)->mtx, a[1].p, 48); O(0)->mtx_age = O(0)->age; O(0)->inst = 1; O(0)->mtx_sc = 1; }
/* Yggy's saw blades are drawn as a group the same way: place, turn about the middle, size */
NAT("Scn.Step.Chara.Whispywoods.Blado.Utility.ProcFixPosWhileInstancing(Scn.Step.Chara.Obj)") { Obj *o = O(0); V3 e[3], p = o->center; sa_turned(o, e); f32 q[3] = {p.x, p.y, p.z}, w[3] = {o->pos.x, o->pos.y, o->pos.z};
    for (int i = 0; i < 3; i++) { f32 *x = (f32 *)&e[0]; for (int j = 0; j < 3; j++) o->mtx[i][j] = x[3 * j + i]; o->mtx[i][3] = w[i] + q[i] - (o->mtx[i][0] * q[0] + o->mtx[i][1] * q[1] + o->mtx[i][2] * q[2]); }
    o->mtx_sc = o->scale * o->scale_model * o->scale_base; o->mtx_age = o->age; o->inst = 1; }


NAT("Scn.Step.Chara.BossStagingUtil.IsCanChangeBGM(Scn.Step.Chara.Obj)") RI(1)
/* an object asked for by number: Scn.Step.Chara.<category>.<kind> */
#ifdef TENTEST      /* test builds only: how his last junior was made */
static struct { int cat, kind, var, x3, right; V3 pos, target; } ten_jr;
#endif
Obj *sa_create(int cat_, int kind, int var, int x3, int right, V3 pos, V3 target) {
    const char *c = vm_enum("Scn.Step.Chara.Category", cat_); if (!c) return 0; char b[128], k[128]; cat(b, "Scn.Step.Chara.", c, 128); cat(k, b, ".Kind", 128); const char *n = vm_enum(k, kind); if (!n) return 0;
    cat(b, b, ".", 128); cat(b, b, n, 128); char q[128]; cat(q, b, ".ModelKind", 128); const char *mk = vm_enum(q, x3); cat(q, b, ".ModelDesc", 128); char w[128]; cat(w, "Init", mk, 128); cat(w, w, "(Scn.Step.CharaUtil.ModelDesc,Scn.Step.Component)", 128); if (!mk || !vm_fn(q, w)) mk = "";
    extern void sp_set(int, int, V3); sp_set(cat_, kind, target); Obj *o = sa_spawn(b, mk, var, x3, pos, right); ev(EV_CREATE, o, cat_, kind, b + 15, pos, (f32)var);
#ifdef TENTEST
    if (has(b, "PonKonJr")) ten_jr.cat = cat_, ten_jr.kind = kind, ten_jr.var = var, ten_jr.x3 = x3, ten_jr.right = right, ten_jr.pos = pos, ten_jr.target = target;
#endif
    if (!o) return 0; return o;
}

static int culled(Obj *o); static Box2 view_less(Box2 v, f32 m);
#include "boss_host.c"
#include "cam_anim.c"
/* friends' help, tips, score, credits, rumble: not part of this fight; they get an empty answer */
static int has(const char *s, const char *w) { for (; *s; s++) { int i = 0; while (w[i] && s[i] == w[i]) i++; if (!w[i]) return 1; } return 0; }
/* is this kind of object (Scn.Step.Chara.<name>) one of those names (a|b), the whole name */
static int whole(const char *type, const char *names) { int k = 0; for (const char *q = "Scn.Step.Chara."; *q; q++, k++) if (type[k] != *q) return 0; for (;;) { int i = 0; while (names[i] && names[i] != '|' && names[i] == type[k + i]) i++; if (!type[k + i] && (!names[i] || names[i] == '|')) return 1; while (*names && *names != '|') names++; if (!*names++) return 0; } }
static u64 nothing[512];
static void g_part(Fiber *t, Reg *a) { if ((u8 *)a[0].p >= t->stk && (u8 *)a[0].p < t->stk + NSTK) return; a[0].p = nothing; }
static void g_zero(Fiber *t, Reg *a) { a[0].u = 0; }
static NativeFn auto_(const char *n); static NativeFn guess(const char *n) {
    NativeFn same = other_name(n); if (same) return same;
    static const char *out[] = {"Kibidango", "HelperAI", "AIManager", "AIOrder", "App.", "Resident", "Ui.", "HelperGo", "ScoreManager", "Credit", "Hid.", "PauseCtrl", "BossHandicap", "GimmickReact", "BillboardWalk", "Nururi", "PressDead", 0};
    const char *l = n; for (const char *p = n; *p && *p != '('; p++) if (*p == '.') l = p + 1; int q = (l[0] == 'i' && l[1] == 's') || (l[0] == 'h' && l[1] == 'a' && l[2] == 's') || (l[0] == 'c' && l[1] == 'a' && l[2] == 'n') || (l[0] == 'c' && l[1] == 'o' && l[2] == 'u');
    for (int i = 0; out[i]; i++) if (has(n, out[i])) return q ? g_zero : g_part; return auto_(n);
}

/* the fight's clock */
static const char *skip[] = {"Scn.Step.Hero.HelperAI", "Scn.Step.Chara.HelperAI", "Scn.Step.Chara.KibidangoReact", "Scn.Step.CreditUtil", "Scn.Step.Hero.DemoUtil", "Scn.Step.Hero.FriendCopy", 0};
void sa_register(void) { vm_guess = guess; vm_skip = skip; for (const NatRec *r = &nat_first; r < &nat_last; r++) if (r->n) vm_native(r->n, r->f); static const struct { const char *n; int o; } FD[] = {{"Hel.Vector2.x", 0}, {"Hel.Vector2.y", 4}, {"Hel.Vector2i.x", 0}, {"Hel.Vector2i.y", 4}, {"Hel.Vector3.x", 0}, {"Hel.Vector3.y", 4}, {"Hel.Vector3.z", 8}, {"Hel.Axis3.front", 0}, {"Hel.Axis3.up", 12}, {"Hel.Axis3.left", 24}, {"#663ac8f0", 4}, {"#df896231", 0}, {"#80524450", 4}, {"#78a7cfd7", 12}, {"#7ba9fb4c", 0}, {"#3e4a104f", 0}, {"#332b741d", 0}, {"#bf6702a3", 4}, {"#409457c6", 100}, {"#4d0e516a", 104}, {"#049f2d42", 96}};
    for (int i = 0; i < (int)(sizeof FD / sizeof *FD); i++) vm_field(FD[i].n, FD[i].o); if (!W.seed) W.seed = 12345; W.cam_height = 12; }
static void method(void *self, const char *cls, const char *fn, Reg x, int n) { Fn *f = vm_fn(cls, fn); if (!f) return; Reg a[2] = {{.p = self}, x}; vm_call(f, n, a); }
static void st(Obj *o, const char *fn) { if (o->state[0]) method(o->sbuf[o->cur], o->state, fn, (Reg){0}, 1); }
static void state_flags(Obj *o); static void hx_fx_state(Obj *o); static void gears_clear(Obj *o);
static void script_reset(Obj *o) { Rot *q[6] = {&o->rh, &o->rv, &o->rd, &o->rha, &o->rva, &o->rda}; for (int i = 0; i < 6; i++) q[i]->target = q[i]->target0, q[i]->rate = q[i]->rate0, q[i]->off = 0; bb_set(o, o->bb.def_off, o->bb.n);
    o->renewed++; for (int i = 0; i < 8; i++) o->atk[i].n = 0, o->atk[i].break_lv = 0, o->atk[i].cr = 0; gears_clear(o); if (o->custom) method(o->custom, o->custom_cls, "onScriptChanged()", (Reg){0}, 1); }
static void change(Obj *o) { int guard = 0; while (o->has_next && guard++ < 8) { o->has_next = 0; char nx[128]; cp(nx, o->next, 128); st(o, "onEnd()"); if (o->has_next) continue; o->cur ^= 1; cp(o->state, nx, 128); o->state_age = 0; o->guard_type = 0; for (int i = 0; i < 2; i++) o->sflag[i].prev = o->sflag[i].on, o->sflag[i].on = 0; o->can_capture = o->can_capture0; o->no_death = 0; nu_reset(o); state_flags(o); if (o->hero) hx_fx_state(o); o->brain_on = 0; if (o->custom) method(o->custom, o->custom_cls, "onStateChanged()", (Reg){0}, 1); st(o, "onStart()"); } }
static void cage(Obj *o); static void gears_step(void); static Obj *gear_by(Obj *o); static int gear_obj(void *o);
static void turn(Rot *r) { f32 d = r->target * r->sign - r->cur; if (!(d > -1000 && d < 1000)) { r->target = r->target0; r->cur = r->target * r->sign; return; } r->cur = half(r->cur + half(d) * r->rate); }
static void turns(Obj *o) { if (o->bb.i < o->bb.n) o->bb.i++; if (o->rot_off) return; /* 1ac398 */ o->rh.sign = o->right ? 1.f : -1.f; turn(&o->rh); turn(&o->rv); turn(&o->rd); turn(&o->rha); turn(&o->rva); turn(&o->rda); }
/* the effects his animations start by themselves (kept in his motion file); his own script may rename or refuse each one first */
#ifdef FX_ANIM
#include FX_ANIM
#else
#include "fx_anim.h"
#endif
typedef struct { char name[64]; int no; } AutoFx;
NAT("Eft.AutoRequestInfoAccessor.effectName()const") { a[0].p = ((AutoFx *)a[1].p)->name; } NAT("Eft.AutoRequestInfoAccessor.setEffectName(string)") { cp(((AutoFx *)a[0].p)->name, a[1].p, 64); } NAT("Eft.AutoRequestInfoAccessor.cancel()") { ((AutoFx *)a[0].p)->no = 1; }
#ifdef FX_ANIM
static int fxa_his(Obj *o, int i) { return fx_anim[i].path && s_eq(fx_anim[i].path, o->apath ? o->apath : o->anim_path[0] ? o->anim_path : o->model_path); }
static int fxa_any(Obj *o) { for (int i = 0; i < (int)(sizeof fx_anim / sizeof *fx_anim); i++) if (fxa_his(o, i)) return 1; return 0; }
#else
#define fxa_his(o, i) 1
static int fxa_any(Obj *o) { return has(o->type, "Whispywoods.Whispywoods"); }
#endif
static void anim_effects_end(Obj *o) { if (!fxa_any(o)) return; FxReq *q = fx_ask(2, 0, 0, o->pos, 1); q->o = o; q->holder = 10; q->once = 1; }
static void anim_effects(Obj *o, f32 from, f32 to) {
    if (!fxa_any(o)) return;
    for (int i = 0; i < (int)(sizeof fx_anim / sizeof *fx_anim); i++) if (fxa_his(o, i) && ((fx_anim[i].frame >= from && fx_anim[i].frame < to) || (fx_anim[i].frame < 0 && from <= 0)) && s_eq(fx_anim[i].anim, o->anim_name)) {
        AutoFx x = {{0}, 0}; cp(x.name, fx_anim[i].set, 64); char c[128]; cat(c, o->type, ".AutoRequestCheck", 128); Fn *f = vm_fn(c, "Exec(Scn.Step.Chara.Obj,Eft.AutoRequestInfoAccessor)"); Reg r[2] = {{.p = o}, {.p = &x}}; if (f) vm_call(f, 2, r); if (x.no) continue;
        const char *set = 0; for (int k = 0; k < (int)(sizeof fx_anim / sizeof *fx_anim); k++) if (fx_anim[k].set && s_eq(fx_anim[k].set, x.name)) set = fx_anim[k].set; if (!set) continue;
        FxReq *q = fx_ask(1, 0, 0, o->pos, 1); q->o = o; q->holder = 10; q->node = -1; q->name = fx_anim[i].bone; q->set = set; q->once = fx_anim[i].once; } }
/* a model of the room: the same lists; an animation out of a scene's own file is kept as <the scene's folder>:<name> */
static int fxa_room(GModel *g, int i) {
#ifdef FX_ANIM
    const char *p = fx_anim[i].path, *n = g->anim, *f = fx_anim[i].anim; if (!p) return 0; int k = 0, e = s_len(p), b; for (; n[k] && n[k] != ':'; k++) ; if (!n[k]) return (s_eq(p, g->motion) || s_eq(p, g->path)) && s_eq(f, n);
    if (!s_eq(f, n + k + 1)) return 0; while (e && p[e] != '/') e--; b = e; while (b && p[b - 1] != '/') b--; if (e - b != k) return 0; for (int j = 0; j < k; j++) if (p[b + j] != n[j]) return 0; return 1;
#else
    return 0;
#endif
}
static void gm_effects(GModel *g, f32 from, f32 to) {
    for (int i = 0; i < (int)(sizeof fx_anim / sizeof *fx_anim); i++) if (fxa_room(g, i) && ((fx_anim[i].frame >= from && fx_anim[i].frame < to) || (fx_anim[i].frame < 0 && from <= 0))) {
        Obj *o = thing_of(g); o->pos = (V3){g->m[0][3], g->m[1][3], g->m[2][3]}; M34 m; V3 at = o->pos; const char *bn = fx_anim[i].bone; if (bn && bn[0] && node_mtx((Node){(Obj *)g, -1, bone_w(bn)}, &m)) at = (V3){m.m[0][3], m.m[1][3], m.m[2][3]};      /* the bone's place now, for a model that is bones only (Void's VacumeDemoCut01) */
        FxReq *q = fx_ask(1, 0, 0, at, 1); q->o = o; q->holder = 10; q->node = -1; q->name = fx_anim[i].bone; q->set = fx_anim[i].set; q->once = fx_anim[i].once; o->renewed = 1; } }
static void gm_effects_end(GModel *g, int what) { if (!g->of || !g->of->renewed) return; FxReq *q = fx_ask(what, 0, 0, g->of->pos, 1); q->o = g->of; q->holder = 10; q->once = what == 2; g->of->renewed = 0; }
static void coloured(Obj *o) { if (o->shf && o->shf->live && !vm_run(o->shf)) o->shk = (V3){0, 0, 0}; if (o->flash.live && o->flash.f && !vm_run(o->flash.f)) o->flash.live = 0; /* a player's has no fiber here: hero_flashes runs his */ }
static void new_script(Obj *o) { if (o->sf_new && o->sf && o->sf->live) { o->sf_new = 0; vm_run(o->sf); } }
/* the order of the engine's own steps (sa 1969d8, 197608, 197764): after every call of a script function a state that has been asked for begins at once (1b1e18) */
static void tied(Obj *o);
static void step(Obj *o) { if (o->stepped == W.frame) return; o->stepped = W.frame; o->prev = o->pos;
    o->age++; o->state_age++; coloured(o); if (o->hs_wait) o->hs_wait--; if (o->hitstop > 0) { o->hs_wait = 4; o->hitstop--; if (o->custom) method(o->custom, o->custom_cls, "onProcAnimDuringHitStop()", (Reg){0}, 1); return; }
    change(o); if (o->brain_new && o->brain_on) { char c[128]; o->brain_new = 0; cat(c, o->type, ".Brain", 128); if (o->angry && o->angry_fn[o->angry][0]) split_run(o, &o->bf, o->angry_fn[o->angry]); else if (vm_fn(c, "Exec(Scn.Step.Chara.Obj)")) run_named(o, &o->bf, c, "Exec(Scn.Step.Chara.Obj)"); }
    if (o->brain_on && o->bf && o->bf->live) { vm_run(o->bf); change(o); }
    o->sf_new = 0; if (o->sf && o->sf->live) vm_run(o->sf);
    st(o, "procAnim()"); change(o); if (o->custom) method(o->custom, o->custom_cls, "onProcAnim()", (Reg){0}, 1); change(o); o->signal = 0xffffffffu; /* 196b1c: a signal lasts until the end of the receiver's next turn */ m_set(o->trig, 0, sizeof o->trig); /* 196aac: a script's trigger counts for one frame. Kept, it would start his second apple rain and his second breath too early */ if (o->sf_new && o->sf && o->sf->live) { o->sf_new = 0; vm_run(o->sf); }      /* a script the state has just started begins in the same frame, before a pause it asked for */
    anim_effects(o, o->frame, o->frame + o->rate); o->looped = 0; /* one frame only (27194c) */ o->frame += o->rate; o->anim_age++; if (o->rate < 0) { /* backwards (sa 2719a8, 271990) */ if (o->anim_loop) { while (o->frame < 0 && o->anim_len > 0) { o->frame += o->anim_len; o->looped = 1; } } else if (o->frame <= 0) o->anim_end = 1; } else if (o->frame >= o->anim_len) { o->anim_end = 1; if (o->anim_loop) { o->looped = 1; while (o->frame >= o->anim_len && o->anim_len > 0) o->frame -= o->anim_len; } else o->frame = o->anim_len; }
    if (o->eye.on && !o->eye.end) { o->eye.frame += o->eye_rate; if (o->eye.frame >= o->eye.len) { if (o->eye.loop && o->eye.len > 0) o->eye.frame -= o->eye.len; else o->eye.frame = o->eye.len, o->eye.end = 1; } }      /* the animation on some of his bones is stepped together with the other one (5d8d0) */ eye2_step(o);
    if (!o->gp_hold) { f32 n = o->gp_line - o->gp_less; o->gp_line = o->gp_to > n ? o->gp_to : n; }
    st(o, "procMove()"); change(o); if (o->custom) method(o->custom, o->custom_cls, "onProcMove()", (Reg){0}, 1); change(o); new_script(o); o->land = o->wall = 0; cage(o);
    if (o->use_map) { land_sides(o, o->radius); land_thru = o->thru; land_feet = o->center.y > 0 ? 0 : o->radius; f32 low = land_floor(o->prev); land_thru = 0; land_feet = 0; low += (o->center.y > 0 ? 0 : o->radius); if (o->pos.y <= low && o->vel.y <= 0) { o->pos.y = low; o->land = 1; o->air = 0; } else if (o->pos.y > low) o->air = 1; }
    st(o, "procFixPos()"); change(o); if (o->custom) method(o->custom, o->custom_cls, "onProcFixPos()", (Reg){0}, 1); change(o); new_script(o); turns(o); tied(o); boxes_follow(o);
}
/* one that is tied to a bone or a place is moved there at the end of its turn, itself and not only its picture (sa 1aa67c: 19e3d8, 61724) */
static void obj_mtx(Obj *o, M34 *m, int depth);
static void tied(Obj *o) { if (!o->con_on || o->hero) return; if (o->con_on == 1 && !(o->con_to && o->con_to->live && o->con_to->id == o->con_id)) return; V3 off = o->view_off; M34 q; o->view_off = (V3){0, 0, 0}; obj_mtx(o, &q, 0); o->view_off = off; o->pos = (V3){q.m[0][3], q.m[1][3], q.m[2][3]}; }
/* a thing that hangs on another has that one's turn done first (sa 197548) */
NAT("Scn.Step.Chara.Obj.proc()") { Obj *o = O(0); if (o->live && !o->dying && !o->hero) step(o); }
/* a player in the hands of one of his scripts (thrown into the sky): Star Allies' own state for the player, run here */
static int own_hero(Obj *o); int sa_ghosts; Fn *sa_thrown[4];
NAT("Scn.Step.Hero.DemoCtrl.setSpecialState(string)") { Obj *h = O(0); char c[160], fn[96]; cp(c, a[1].p, 160); int e = 0; while (c[e] && c[e] != '(') e++; int k = e; while (k && c[k] != '.') k--; cp(fn, c + k + 1, 96); c[k] = 0; Fn *f = vm_fn(c, fn); vm_logf("player state %s %s%s", c, fn, f ? "" : " NOT FOUND"); if (!f || h->hp <= 0) return; if (sa_ghosts && !own_hero(h) && has(c, "HeroStateBlowUp")) { sa_thrown[(int)(h - heroes) & 3] = f; return; }      /* thrown out of a breaking hall: the original's own body runs it (star_whispy.c: mouth) */ Reg r = {.p = h}; vm_call(f, 1, &r); }
NONE("Scn.Step.Hero.DemoManager.unsetSpecialState()") NONE("Scn.Step.Hero.DemoManager.requestCancelUncommonMove()")
static int own_hero(Obj *o); static void own_run(Obj *o, const char *c, const char *f); static void hero_done(Obj *o) { if (own_hero(o)) { own_run(o, "Scn.Step.Hero.StateUtil", "ChangeStateWaitOrFall(Scn.Step.Hero.Obj)"); return; } o->next[0] = 0; o->has_next = 1; }
NAT("Scn.Step.Hero.StateUtil.ChangeStateWaitOrFall(Scn.Step.Hero.Obj)") { hero_done(O(0)); } NAT("Scn.Step.Hero.StateUtil.void ChangeStateWaitOrFall(Scn.Step.Hero.Obj)") { hero_done(O(0)); }
static int own_hero(Obj *o); static void own_run(Obj *o, const char *c, const char *f) { Fn *g = vm_fn(c, f); Reg r = {.p = o}; if (g) vm_call(g, 1, &r); }      /* a Star Allies player runs the script itself */
#define BRAKE { if (own_hero(O(0))) own_run(O(0), "Scn.Step.Hero.MoveUtil", "DefaultBrake(Scn.Step.Hero.Obj)"); }
NAT("Scn.Step.Hero.MoveUtil.DefaultBrake(Scn.Step.Hero.Obj)") BRAKE NAT("Scn.Step.Hero.MoveUtil.void DefaultBrake(Scn.Step.Hero.Obj)") BRAKE NAT("Scn.Step.Hero.MapColl.setIsValid(bool)") { O(0)->use_map = a[1].w != 0; } NAT("Scn.Step.Hero.WorldCage.setIsValid(bool)") { O(0)->uncaged = !a[1].w; } NONE("Scn.Step.Hero.GimmickReactCtrl.setIsValid(bool)") NONE("Scn.Step.Hero.ItemCatcher.setIsValid(bool)") NONE("Scn.Step.Hero.Invincible.setDemoState()") NONE("Scn.Step.Hero.PlayerNumberCtrl.appearOnce()")
static void hx_step_of(Obj *o); static int revived_(Obj *o); static void ride_clock(Obj *o); static void hero_step(Obj *o) { if (o->has_next && !own_hero(o) && has(o->next, "Damage.StateReviveHelper2")) { o->has_next = 0; if (revived_(o)) return; } if (own_hero(o)) { if (o->live) hx_step_of(o); return; } if (o->has_next && has(o->next, "Common.StateSlidingHit")) return; /* thrown back by crossed swords: the original's own body runs it (star_whispy.c: mouth) */ if (!o->live || (!o->state[0] && !o->has_next)) return; if (o->hitstop > 0) { o->hitstop--; return; } change(o); if (!o->state[0]) return; int ship_ = has(o->state, "TwinkleShip.HeroStateRide"); if (!ship_ && o->sf) o->sf->live = 0; if (ship_ && o->sf && o->sf->live) vm_run(o->sf); if (ship_) ride_clock(o); st(o, "procAnim()"); change(o); if (!o->state[0]) return; st(o, "procMove()"); o->land = !o->placed && o->pos.y <= ground_of(o->pos.y) + .05f; st(o, "procFixPos()"); }
static int sp_cat, sp_kind; static V3 sp_target;
static void ht_new(Obj *o); static void ht_box(Obj *o); static void handicap_set(Obj *o);
Obj *sa_spawn(const char *type, const char *minit, int variation, int model_kind, V3 pos, int right) {
    Obj *o = 0; for (int i = 0; i < 96; i++) if (!pool_o[i].live) { o = &pool_o[i]; break; } if (!o) return 0;
    Fiber *s = o->sf, *b = o->bf, *sh = o->shf, *ff = o->flash.f; mat_forget(o); m_set(&subs[o - pool_o], 0, sizeof *o); m_set(o, 0, sizeof *o); o->sf = s; o->bf = b; o->shf = sh; o->flash.f = ff; o->dead_quake = -1; if (sh) sh->live = 0; if (s) s->live = 0; if (b) b->live = 0; cp(o->type, type, 96); o->live = 1; o->id = ++next_id; o->owner = sp_owner; o->root1 = sp_root; o->parent1 = sp_parent; o->category = sp_cat; o->kind = sp_kind; o->target_at = sp_target; o->variation = variation; o->level = sp_level; sp_level = 0; o->dir_type = sp_dir; sp_dir = 0; o->eye_rate = 1; o->model_kind = model_kind; o->pos = o->base = pos; o->vel = sp_vel; sp_vel = (V3){0, 0, 0}; o->right = right; o->hp = o->hp_max = 1; o->gp_deg_rate = o->gp_eff = 1; o->cage_x = o->cage_y = .05f; o->visible = 1; o->scale = o->scale_base = o->scale_model = o->scale_state = 1; o->rate = 1; o->use_map = 1; o->body_hits = o->body_attacks = 1; o->crect = (Box2){{-3, -3}, {3, 3}}; /* 19e54c, 19e594 */ o->radius = .1f; /* SettingData as the program makes it, 198d74; whoever needs another sets it */ o->air = 1; o->anim_len = 1; o->signal = 0xffffffffu;
    for (int i = 0; i < 10; i++) o->fx[i] = (Fx){o, i < 4 ? i : 46 + i};      /* 50 and up: the holders after the first four; 9 to 49 are taken */ rot_new(o); ht_new(o);
    char c[128]; Reg r = {.p = o}; Reg md[2] = {{.p = o}, {.p = &W}}; char g[128]; cat(c, type, ".ModelDesc", 128); cat(g, "Init", minit ? minit : "", 60); cat(g, g, "(Scn.Step.CharaUtil.ModelDesc,Scn.Step.Component)", 128); Fn *f = vm_fn(c, g); if (f) vm_call(f, 2, md); else if (!has(type, "RestFire") && !has(type, "RestIce") && !has(type, "Kibidango") && !has(type, "AbilityFighter.") && !has(type, ".MoonShot")) vm_logf("no model setup for %s %s", type, g);      /* a burning fruit's last fire is an effect alone, a heart is drawn by gift.c, a moon shot is its effect alone: the original has no ModelDesc for it */
    cat(c, type, ".Setting", 128); f = vm_fn(c, "Init(Scn.Step.Chara.SettingData)"); if (f) vm_call(f, 1, &r); ht_box(o); handicap_set(o); f = vm_fn(c, "InitAfterCreateModule(Scn.Step.Chara.Obj)"); if (f) vm_call(f, 1, &r);
    cat(c, type, ".Brain", 128); run_named(o, &o->bf, vm_fn(c, "Exec(Scn.Step.Chara.Obj)") ? c : "", "Exec(Scn.Step.Chara.Obj)");
    cat(c, type, ".StateInit", 128); f = vm_fn(c, "ChangeState(Scn.Step.Chara.Obj)"); if (f) vm_call(f, 1, &r); return o;
}
/* the camera filters lie on one another, by priority, then by age: each starts from the view of those below it (his grown view asks for that view and moves it),
   fades in over the frames of firstBlend and out over those of end */
static V3 cam_mix(V3 p, V3 q, f32 k) { return (V3){p.x + (q.x - p.x) * k, p.y + (q.y - p.y) * k, p.z + (q.z - p.z) * k}; }
/* the way it looks is turned, not mixed (76b84): by the angle between the two; if they are opposite, by way of the side */
static V3 cam_slerp(V3 p, V3 q, f32 k) {
    f32 d = p.x * q.x + p.y * q.y + p.z * q.z, u = 1 - k, w = k; V3 r;
    if (d + 1 <= 1e-4f) { V3 s = {-p.y, p.x, 0}; if (k < .5f) u = m_sin((1 - 2 * k) * PI / 2), w = m_sin(2 * k * PI / 2), q = s; else { f32 j = 2 * (k - .5f); u = m_sin((1 - j) * PI / 2); w = m_sin(j * PI / 2); p = s; } }
    else if (1 - d > 1e-4f) { f32 g = m_atan2(sq(1 - d * d), d), s = m_sin(g); u = m_sin((1 - k) * g) / s; w = m_sin(k * g) / s; }
    r = (V3){p.x * u + q.x * w, p.y * u + q.y * w, p.z * u + q.z * w}; f32 n = sq(SQ3(r)); return n > 0 ? (V3){r.x / n, r.y / n, r.z / n} : r; }
static V3 cam_cross(V3 p, V3 q) { V3 r = {p.y * q.z - p.z * q.y, p.z * q.x - p.x * q.z, p.x * q.y - p.y * q.x}; f32 n = sq(SQ3(r)); return n > 0 ? (V3){r.x / n, r.y / n, r.z / n} : (V3){0, 0, 0}; }
static void filters_over(void);
/* a filter's share comes and goes along 3 t^2 - 2 t^3 (180254) */
#include "fade.c"
#include "wipe_nat.c"
int sa_land = 1; NAT("Scn.Step.Decor.DecoManager.setIsDrawLand(bool)") { sa_land = a[1].w & 1; }
static f32 cam_soft(f32 t) { return t <= 0 ? 0 : t >= 1 ? 1 : t * t * (3 - 2 * t); }
/* cam_box (left, low, right, high in the script's world; tools/boss_box.py reads it from the room's own file): the room's camera as the original has it. The view stays inside the room, 5 from its sides, 2.5 from below and 3 from above (1820ec): each filter that does not
   say setIsNeedAdjust(0) gets the height that fits (182838) and then the place (1825c0); what one says holds for those above it. The room's own view looks 3.5 degrees down (Camera.FilterScript.MainFilter). And the whole camera
   goes only a fifth of the way to where it should be in each step (1807e0: 181970, 1818fc), unless a filter asks for another share: 1 in the cameras of the scenes and, for two steps, wherever there is a cut (NoInterpOneShotFilter) */
f32 cam_box[4]; int cam_box_on;
static void cam_fit(V3 *t, f32 *h) { const f32 *q = cam_box; if (!cam_box_on) return; f32 m = q[3] - q[1], k = (q[2] - q[0]) * 9 / 16; if (k < m) m = k; if (*h > m) *h = m; f32 y = *h / 2, x = *h * 8 / 9; if (t->x < q[0] + x) t->x = q[0] + x; if (t->x > q[2] - x) t->x = q[2] - x; if (t->y < q[1] + y) t->y = q[1] + y; if (t->y > q[3] - y) t->y = q[3] - y; }
static Box2 view_box(V3 t, f32 height) { f32 h = height / 2, w = h * 16 / 9; return (Box2){{t.x - w, t.y - h}, {t.x + w, t.y + h}}; }
static void targets_step(void), cam_setup(void), cam_first(V3 *t, f32 *h);      /* cam_base.c */
static void camera(void) { fade_step(); filters_over(); if (W.stop <= 0) targets_step(); cam_rate = cam_box_on ? .2f : 1; V3 t1 = W.cam_target, d1 = W.cam_front, u1 = W.cam_up; f32 h1 = W.cam_height, o1 = W.cam_open, n1 = W.cam_near, r1 = W.cam_far; int adj = 1;
    if (!W.cam_set) { W.cam_set = 1; cam_new = 2; W.cam_base = W.cam_target; W.cam_base_h = W.cam_height; }
    V3 t = W.cam_base, d = cam_box_on ? (V3){0, -.06104854f, -.99813480f} : (V3){0, 0, -1}, u = {0, 1, 0}; f32 h0 = W.cam_base_h, o0 = 20, n0 = 1, r0 = 4500 /* 182a2c, 182a34 */; int done[FILTS] = {0}; V3 ct = t; f32 ch = h0;
    for (;;) {
        Filter *f = 0; int at = 0; for (int i = 0; i < FILTS; i++) { Filter *g = &W.filt[i]; if (g->live && !done[i] && (!f || g->prio < f->prio || (g->prio == f->prio && g->seq < f->seq))) f = g, at = i; } if (!f) break; done[at] = 1; Reg r = {.p = f};
        if (f->started && !f->ending && f->age < 1 << 20) f->age++; else if (f->ending) f->age++;
        if (!f->ending) { V3 ot = f->target, od = f->front, ou = f->up; f32 oh = f->height, oo = f->open, on = f->near, or = f->far; int oa = f->adj, had = f->started; f->adj = adj; f->near = n0; f->far = r0; f->open = o0; f->target = t; f->height = h0; f->front = d; f->up = u; if (!f->started) { f->started = 1; method(f->buf, f->cls, "onStart(Scn.Step.Camera.Filter)", r, 2); f->target = t; f->height = h0; f->front = d; f->up = u; } method(f->buf, f->cls, "update(Scn.Step.Camera.Filter)", r, 2); if (!f->live) continue;
            if (f->ending && had) f->target = ot, f->front = od, f->up = ou, f->height = oh, f->open = oo, f->near = on, f->far = or, f->adj = oa; }      /* a filter that ends in this step fades out from what it was in the last one (1801a0) */
        f32 k = f->w = f->rate * (f->blend > 0 ? cam_soft((f32)f->age / f->blend) : 1);      /* 180254 */
        if (f->ending) { k *= cam_soft((f32)f->left / f->ending); if (--f->left < 0) { f->live = 0; continue; } }
        V3 ft = f->target; f32 fh = f->height; if (f->adj) cam_fit(&ft, &fh);
        W.cam_prio = f->prio; if (k <= 1e-4f) continue;
        if (k > 1 - 1e-4f) { adj = f->adj; t = ft; d = f->front; u = f->up; h0 = fh; o0 = f->open; n0 = f->near; r0 = f->far; if (f->prio <= CAGE_LAYER) ct = t, ch = h0; continue; }      /* 181444: all of it, as it is */
        adj = f->adj; t = cam_mix(t, ft, k); d = cam_slerp(d, f->front, k); u = cam_slerp(u, f->up, k); V3 s = cam_cross(u, d); if (s.x == 0 && s.y == 0 && s.z == 0) s = (V3){1, 0, 0}; u = cam_cross(d, s); h0 += (fh - h0) * k; o0 += (f->open - o0) * k; n0 += (f->near - n0) * k; r0 += (f->far - r0) * k; if (f->prio <= CAGE_LAYER) ct = t, ch = h0; }
    { static V3 ct1; static f32 ch1; f32 k = cam_new > 0 ? 1 : cam_rate; W.cage = view_box(cam_mix(ct1, ct, k), ch1 + (ch - ch1) * k); ct1 = ct; ch1 = ch; }      /* every layer is smoothed by itself: its own last step and this one (181b08) */
    if (cam_new > 0) cam_new--; else if (cam_rate < 1 - 1e-4f) { f32 k = cam_rate; if (k <= 1e-4f) t = t1, d = d1, u = u1, h0 = h1, o0 = o1, n0 = n1, r0 = r1; else { t = cam_mix(t1, t, k); d = cam_slerp(d1, d, k); u = cam_slerp(u1, u, k); V3 s = cam_cross(u, d); if (s.x == 0 && s.y == 0 && s.z == 0) s = (V3){1, 0, 0}; u = cam_cross(d, s); h0 = h1 + (h0 - h1) * k; o0 = o1 + (o0 - o1) * k; n0 = n1 + (n0 - n1) * k; r0 = r1 + (r0 - r1) * k; } }
    W.cam_target = t; W.cam_height = h0; W.cam_front = d; W.cam_up = u; W.cam_open = o0; W.cam_near = n0; W.cam_far = r0;
    W.view = view_box(t, h0);
}
void sp_set(int c, int k, V3 t) { sp_cat = c; sp_kind = k; sp_target = t; }
/* a new fight: nothing of the last one stays */
/* which of Star Allies' rooms this is (Storage.Data.StepMapKind: the rooms of the levels in order, then map/Step/Etc). His long entrance and its end (AnimScriptAppear.ExecCore 200 to 215, StateAppear.onEnd) put the
   depth blur out in 21 = Level1/Stage4/Step03, Whispy's own room, and 253 = Etc/Arena/Boss01; his fall (AnimScriptDead.. 168) puts it on again. Yggy's are 164 = Level4/Stage11/Step09 and 256 = Etc/Arena/Boss04: never put out there */
#ifdef YGGY
NAT("Scn.Step.ContextAccessor.stepMapKind()const") RI(W.mode_arena ? 256 : 164)
#else
NAT("Scn.Step.ContextAccessor.stepMapKind()const") RI(W.mode_arena ? 253 : 21)
#endif
/* the plane the picture is sharp in (182084); depth.c: sharp where the line of sight goes through it (181f28), at once (rate 1, 181eb4) */
f32 sa_focus_z; NAT("Scn.Step.Camera.FocusCtrl.setFocusZPos(float)") { sa_focus_z = a[1].f; } NAT("Scn.Step.Camera.FocusCtrl.focusZPos()const") RF(sa_focus_z)
int sa_blur = 1; NAT("Scn.Step.PostEffect.Dof.setIsValid(bool)") { sa_blur = a[1].w != 0; }
static void shot_reset(void); static void limits_reset(void); static void lyt_reset(void); static void lyt_step(void), half_step(void), half_reset(void); void sa_reset(void) { for (int i = 0; i < 8; i++) cam_run[i].live = 0; m_set(mv, 0, sizeof mv); nmv = 0;      /* camera moves and colours that scripts of the last room had not given back */ sa_focus_z = 0; fade_reset(); sa_wipe.on = 0; sa_land = 1; half_reset(); shot_reset(); sa_blur = 1; lyt_reset(); { extern int ship_lost; ship_lost = 0; } limits_reset(); gim_reset(); for (int i = 0; i < 96; i++) pool_o[i].live = 0; for (int i = 0; i < 8; i++) quakes[i].live = 0, winds[i].used = 0, waters[i].id = 0; land_n = 0; land_off = 1; land_at = (V2){0, 0}; for (int i = 0; i < 16; i++) { int v = lg[i].ver; m_set(&lg[i], 0, sizeof lg[i]); lg[i].ver = v + 1; } u8 *w = (u8 *)&W; for (u64 i = 0; i < sizeof W; i++) w[i] = 0; }
/* Hero.NururiSender (21f054, 21eed0) and what a player does with it (21e2c0, mode 2): where the sender's box and the player's (1 by 1.4 by 0.8 around his middle, Hero.BodySizeSetting) overlap, he goes half of
   the overlap's width a frame, at most what the sender allows (left, right), away from its middle; up and down likewise by its height */
#define HS(n) NAT("Scn.Step.Hero.NururiSender." n)
SELF("Scn.Step.Chara.NururiCtrl.heroSender()") HS("setIsValid(bool)") { O(0)->hs.on = a[1].w & 1; } HS("clearAmbit()") { O(0)->hs.n = 0; }
HS("addAmbit(const ref Hel.Geo.Aabb3,float,float,float,float)") { Obj *o = O(0); if (o->hs.n >= 4) return; int k = o->hs.n++; o->hs.a[k].b = *B3(1); for (int i = 0; i < 4; i++) o->hs.a[k].f[i] = a[2 + i].f; }
static f32 lesser(f32 p, f32 q) { return p < q ? p : q; }
static void hero_push(void) { for (int w = 0; w < nhero && w < 4; w++) { Obj *h = &heroes[w]; W.hero_push[w] = (V2){0, 0}; if (!h->live || h->captor || h->hp <= 0) continue; V2 s = {0, 0}; V3 m = {h->pos.x, h->pos.y + .5f, h->pos.z}; Box3 p = {{m.x - .5f, m.y - .7f, m.z - .4f}, {m.x + .5f, m.y + .7f, m.z + .4f}};
    for (int i = 0; i < 96; i++) { Obj *o = &pool_o[i]; if (!o->live || o->dying || !o->hs.on) continue; for (int k = 0; k < o->hs.n; k++) { Box3 b = o->hs.a[k].b; f32 *f = o->hs.a[k].f; b.lo.x += o->pos.x; b.hi.x += o->pos.x; b.lo.y += o->pos.y; b.hi.y += o->pos.y; b.lo.z += o->pos.z; b.hi.z += o->pos.z;
        if (b.lo.x > p.hi.x || b.hi.x < p.lo.x || b.lo.y > p.hi.y || b.hi.y < p.lo.y || b.lo.z > p.hi.z || b.hi.z < p.lo.z) continue; f32 wd = (lesser(b.hi.x, p.hi.x) - (b.lo.x > p.lo.x ? b.lo.x : p.lo.x)) * .5f, ht_ = lesser(b.hi.y, p.hi.y) - (b.lo.y > p.lo.y ? b.lo.y : p.lo.y), dx = m.x - (b.lo.x + b.hi.x) / 2, dy = m.y - (b.lo.y + b.hi.y) / 2;
        int no_up = ab(f[1]) < 1e-6f, no_dn = ab(f[0]) < 1e-6f, no_l = ab(f[2]) < 1e-6f, no_r = ab(f[3]) < 1e-6f; s.y += no_dn ? -lesser(ht_, f[1]) : no_up ? lesser(ht_, f[0]) : dy > 0 ? lesser(ht_, f[0]) : -lesser(ht_, f[1]); s.x += no_l ? lesser(wd, f[3]) : no_r ? -lesser(wd, f[2]) : dx >= 0 ? lesser(wd, f[3]) : -lesser(wd, f[2]); } }
    if (s.x == 0 && s.y == 0) continue; static int told; if (told++ < 30) vm_logf("player %d is pushed %d thousandths out of the way", w + 1, (int)(s.x * 1000)); if (own_hero(h)) { h->pos.x += s.x; h->pos.y += s.y; } else W.hero_push[w] = s; } }
/* whoever is outside the picture with all of the rectangle round him ends without a sound, as with dead() (197884, the same calls as 197c14). The picture at his depth (185038), one tile lower at the bottom (19fcec), 19ee74;
   whoever may be outside switches it off in his own setting. The second rectangle (19f3f0) is only for those a generator put there */
static int culled(Obj *o) { if (o->nocull) return 0; Box2 v = view_less(W.view, o->pos.z), r = o->crect; v.lo.y -= 1; return r.lo.x + o->pos.x > v.hi.x || r.lo.y + o->pos.y > v.hi.y || v.lo.x > r.hi.x + o->pos.x || v.lo.y > r.hi.y + o->pos.y; }
#ifdef CULL_LOG      /* test: who ends outside the picture, how old, where, and the picture then */
static int cull_note(Obj *o) { Box2 v = view_less(W.view, o->pos.z); vm_logf("outside: %s age %d at %d %d %d, picture %d %d to %d %d, height %d", o->type + 15, o->age, (int)(o->pos.x * 1000), (int)(o->pos.y * 1000), (int)(o->pos.z * 1000), (int)(v.lo.x * 1000), (int)(v.lo.y * 1000), (int)(v.hi.x * 1000), (int)(v.hi.y * 1000), (int)(W.cam_height * 1000)); return 1; }
#define CULL_NOTE(o) cull_note(o)
#else
#define CULL_NOTE(o) 1
#endif
static int rv_act[4]; static void ship_pads(void); static void rec_step(void); void sa_frame(void) { W.nev = 0; if (W.white > 0) { W.white -= W.white_down; if (W.white < 0) W.white = 0; } if (W.blur && ++W.blur > 150) W.blur = 0; if (W.stop > 0) { W.stop--; rec_step(); gr_step(); camera(); shake(); half_step(); return; } W.frame++; ship_pads(); answers(0); /* those the game itself has struck since the last frame */ for (int i = 0; i < 96; i++) if (pool_o[i].live) { step(&pool_o[i]); if (pool_o[i].dying || (!stays(&pool_o[i]) && culled(&pool_o[i]) && CULL_NOTE(&pool_o[i]))) { pool_o[i].live = 0; let_go(&pool_o[i]); } } nururi(); hero_push(); gimmicks(); gears_step(); for (int i = 0; i < 4; i++) rv_act[i] = 0; for (int i = 0; i < nhero; i++) hero_step(&heroes[i]); answers(1); gr_step(); camera(); shake(); half_step(); }

#include "hero_host.c"
#include "demo.c"
#include "voice.c"
#include "stick.c"
#include "heart.c"
#include "recover.c"
static void ht_new(Obj *o); static int own_hero(Obj *o) { return is_ghost(o) || (o >= heroes && o < heroes + 4 && hxs[o - heroes].on); } static void hx_step_of(Obj *o) { hx_step(hx(o)); } static int revived_(Obj *o) { hx_up[o - heroes] = 1; return 1; }
static int is_obj(void *o); static int root_no(Obj *o) { return o->root1 ? o->root1 - 1 : (int)(o - pool_o); } static int own_no(void *p) { return side_of(p) | (p && is_obj(p) && (Obj *)p >= pool_o && (Obj *)p < pool_o + 96 ? (root_no(p) + 1) << 8 | ((int)((Obj *)p - pool_o) + 1) << 16 : 0); }
static int is_obj(void *o); static int side_of(void *p) { for (int i = 0; i < 4; i++) if (p == &heroes[i]) return i + 1; return p && is_obj(p) ? ((Obj *)p)->owner : 0; }
#include "cam_base.c"
#include "grab.c"
#include "rest.c"
#include "lyt.c"
#include "halftone.c"
#include "swing.c"
#include "shade.c"
#include "ship.c"
static int is_obj(void *o) { if (gear_obj(o)) return 1; u8 *p = o; if (p >= (u8 *)pool_o && p < (u8 *)(pool_o + 96)) return (p - (u8 *)pool_o) % sizeof(Obj) == 0; if (p >= (u8 *)heroes && p < (u8 *)(heroes + 4)) return (p - (u8 *)heroes) % sizeof(Obj) == 0;
    if (p >= (u8 *)ghosts && p < (u8 *)(ghosts + 4)) return (p - (u8 *)ghosts) % sizeof(Obj) == 0;
    for (int i = 0; i < 4; i++) { for (int k = 0; k < 2; k++) if (p == (u8 *)&hxs[i].attack[k] || p == (u8 *)&hxg[i].attack[k]) return 1; for (int k = 0; k < 5; k++) if (p == (u8 *)&hxs[i].gear[k] || p == (u8 *)&hxg[i].gear[k]) return 1; } return 0; }
