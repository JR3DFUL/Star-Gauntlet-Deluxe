/* things an enemy holds in its hand (Star Allies: GearModelCtrl; here the staff of the stick enemy that Yggy drops), and what else its scripts ask of the engine */
typedef struct { Obj o, *by; int by_id, no; const char *hand; } Gear; static Gear gears[12]; typedef struct { Obj *by; int no; } GCtl; static GCtl gctl[96][4];      /* an enemy may hold several (gearModelCtrl(int)): the engine's handle for the second and further ones */
static int g_no(void *p) { return (u8 *)p >= (u8 *)gctl && (u8 *)p < (u8 *)(gctl + 96) ? ((GCtl *)p)->no : 0; } static Obj *g_by(void *p) { return (u8 *)p >= (u8 *)gctl && (u8 *)p < (u8 *)(gctl + 96) ? ((GCtl *)p)->by : p; }
static int gear_on(Gear *g) { return g->o.live && g->by && g->by->live && g->by->id == g->by_id; }
static Gear *gear_nth(Obj *by, int no) { for (int i = 0; i < 12; i++) if (gear_on(&gears[i]) && gears[i].by == by && gears[i].no == no) return &gears[i]; return 0; }
static Gear *gear_of(void *p) { return gear_nth(g_by(p), g_no(p)); }
static Gear *gear_is(void *o) { for (int i = 0; i < 12; i++) if (o == &gears[i].o) return &gears[i]; return 0; }
static Gear *gear_new(void *ctl, const char *path) { Obj *by = g_by(ctl); int no = g_no(ctl); Gear *g = gear_of(ctl); for (int i = 0; i < 12 && !g; i++) if (!gear_on(&gears[i])) g = &gears[i]; if (!g) { vm_logf("no room for what %s holds", by->type); return 0; }
    m_set(g, 0, sizeof *g); Obj *o = &g->o; o->live = 1; o->id = ++next_id; o->visible = 1; o->rate = 1; o->anim_len = 1; o->scale = o->scale_base = o->scale_model = o->scale_state = 1; rot_new(o); cp(o->type, "Scn.Step.Chara.GearModel", 96); cp(o->model_path, path, 96); cp(o->anim_path, path, 96); g->by = by; g->by_id = by->id; g->no = no; return g; }
static Obj *gear_by(Obj *o) { return gear_is(o)->by; } static int gear_obj(void *o) { return gear_is(o) != 0; } static int held_no(void *o) { return gear_is(o)->no; }
#define GM(n) NAT("Scn.Step.Chara.GearModelCtrl." n)
#define G0 Gear *g = gear_of(a[0].p);
#define G1 Gear *g = gear_of(a[1].p);
SELF("Scn.Step.Chara.Obj.gearModelCtrl()") NAT("Scn.Step.Chara.Obj.gearModelCtrl(int)") { int i = (int)(O(1) - pool_o), k = a[2].i; if (!k || i < 0 || i >= 96 || k < 0 || k > 3) { a[0].p = a[1].p; return; } gctl[i][k] = (GCtl){O(1), k}; a[0].p = &gctl[i][k]; }
static Obj no_gear; GM("model()") { G1 a[0].p = g ? &g->o : &no_gear; } SELF("G3D.StdModel.model()") NAT("G3D.StdModel.setFrame(float)") { Obj *o = O(0); if (o != &no_gear) o->frame = a[1].f; } NAT("G3D.StdModel.node(string)") { *(Node *)a[0].p = (Node){O(1), -1, bone_w(a[2].p)}; } NAT("G3D.StdModel.setParent(const ref G3D.NodeRef)") { Gear *g = gear_is(a[0].p); if (g) g->hand = node_name(*(Node *)a[1].p); }
GM("init(string)") { gear_new(a[0].p, a[1].p); } GM("initHeavy(string)") { gear_new(a[0].p, a[1].p); } GM("initHeavy(string,string)") { Gear *g = gear_new(a[0].p, a[1].p); if (g) cp(g->o.entry, a[2].p, sizeof g->o.entry); }
/* what is held lies on the bone it was given to (stands there with that bone's turn and size) */
static int gear_mtx(Obj *o, M34 *m) { Gear *g = gear_is(o); return g && gear_on(g) && node_mtx((Node){g->by, -1, bone_w(g->hand ? g->hand : "TopL")}, m); }
GM("initAnimPath(string)") { G0 if (g) cp(g->o.anim_path, a[1].p, 96); }
GM("setParent(const ref G3D.NodeRef)") { G0 if (g) g->hand = BONE(*(Node *)a[1].p); }
GM("setDefaultBindNode(string)") { } GM("setDefaultBindNode(const ref G3D.NodeRef)") { } GM("setParentScaleIgnore(G3D.ParentScaleIgnoreMode)") { }      /* the hands of those who hold are of size 1 all the time */
NAT("Scn.Step.Chara.Obj.gearModelCtrlCount()const") RI(4)
                    /* the bone its animations start from: AllL, which lies on the root in rest */
GM("node(string)") { G1 *(Node *)a[0].p = g ? (Node){&g->o, -1, bone_w(a[2].p)} : (Node){g_by(a[1].p), -1, 0}; }
GM("setIsVisible(bool)") { G0 if (g) g->o.visible = a[1].w != 0; } GM("isVisible()const") { G1 RI(g && g->o.visible) } GM("isValid()const") { G1 RI(g != 0) } GM("setFrameRate(float)") { G0 if (g) g->o.rate = a[1].f; }
static void gear_play(void *by, const char *n, f32 blend) { Gear *g = gear_of(by); if (!g || !n) return; Obj *o = &g->o; o->blend = blend; o->nplay++; o->frame = 0; o->anim_end = 0; o->rate = 1; o->anim_len = 1; o->anim_loop = 0; cp(o->anim_name, n, 64);
    for (int i = 0; i < nai; i++) if (s_eq(ai[i].name, n) && s_eq(ai[i].path, o->anim_path)) { o->anim_len = ai[i].len; o->anim_loop = ai[i].loop; return; } vm_logf("animation length not known: %s %s", o->anim_path, n); }
GM("tryToPlay(string)") { Gear *g = gear_of(a[1].p); const char *n = a[2].p; int yes = 0; for (int i = 0; g && i < nai && !yes; i++) yes = s_eq(ai[i].name, n) && s_eq(ai[i].path, g->o.anim_path); if (yes) gear_play(a[1].p, n, 0); RI(yes) }      /* only if its file has one of that name */
GM("currentAnimName()const") { G1 a[0].p = g ? g->o.anim_name : ""; } GM("play(string)") { gear_play(a[0].p, a[1].p, 0); } GM("play(string,float)") { gear_play(a[0].p, a[1].p, a[2].f); }
static void gears_clear(Obj *by) { for (int i = 0; i < 12; i++) if (gears[i].o.live && gears[i].by == by && gear_on(&gears[i])) { Obj *o = &gears[i].o; o->anim_name[0] = 0; o->anim_loop = 0; o->frame = 0; o->anim_len = 0; } }
static void gears_step(void) { for (int i = 0; i < 12; i++) { Gear *g = &gears[i]; Obj *o = &g->o; if (!o->live) continue; if (!gear_on(g)) { o->live = 0; continue; } o->age++; o->pos = g->by->pos; if (g->by->hitstop > 0) continue;
    o->frame += o->rate; if (o->frame >= o->anim_len) { o->anim_end = 1; if (o->anim_loop && o->anim_len > 0) while (o->frame >= o->anim_len) o->frame -= o->anim_len; else o->frame = o->anim_len; } } }
/* how it was made, whether the ground counts for it; how big it is: 1 for size kind 0 (sa 1996a0), the others come from the map's own big enemies, nothing in this fight sets one */
NAT("Scn.Step.Chara.Obj.level()const") RI(O(1)->level) NAT("Scn.Step.Chara.SizeUtil.GetModelScaleBySizeType(const Scn.Step.Chara.Obj)") RF(1) NAT("Scn.Step.Chara.MapColl.isValid()const") RI(O(1)->use_map)
/* Hero.Manager.objNearestAlive (sa 214a48; ...Player: sa 214bcc): not dead, inside the camera's rectangle, the smallest distance in all three directions, compared squared with 99999 to begin with; the second one leaves out the helpers */
static int hx_on(int who); static Obj *near_alive(V3 p, int player) { Obj *r = 0; f32 d = 99999; for (int i = 0; i < nhero; i++) { Obj *o = &heroes[i]; if (!o->live || o->hp <= 0 || (player && hx_on(i)) || o->pos.x < W.view.lo.x || o->pos.x > W.view.hi.x || o->pos.y < W.view.lo.y || o->pos.y > W.view.hi.y) continue; f32 x = o->pos.x - p.x, y = o->pos.y - p.y, z = o->pos.z - p.z, k = x * x + y * y + z * z; if (k < d) d = k, r = o; } return r; }
NAT("Scn.Step.Hero.Manager.objNearestAlive(const ref Hel.Vector3)const") { Obj *r = near_alive(*V(2), 0); *(Ptr *)a[0].p = r ? (Ptr){r, r->id} : (Ptr){0}; } NAT("Scn.Step.Hero.Manager.objNearestAlivePlayer(const ref Hel.Vector3)const") { Obj *r = near_alive(*V(2), 1); *(Ptr *)a[0].p = r ? (Ptr){r, r->id} : (Ptr){0}; }
/* CharaUtil.MoveLimitManager (sa 1ae4f4, 1ae5fc, 1ae69c, 1ae7a0): two kinds of limit. While somebody has locked it to the picture (his CameraFilterMain does) it is the camera's rectangle,
   else the room without its edge: 5 cells left and right, 2.5 below, 3 above (sa 1ae6d8; this room has 127 by 22 cells) */
static int locked_[2]; f32 stage_w = 127, stage_h = 22;      /* the whole room, script units */
 static f32 out_margin = .5f; static Box2 limit(int k) { return (unsigned)k < 2 && locked_[k] > 0 && !W.scene ? W.cage : cam_box_on ? (Box2){{cam_box[0], cam_box[1]}, {cam_box[2], cam_box[3]}} : (Box2){{5, 2.5f}, {stage_w - 5, stage_h - 3}}; }
/* what holds a player who is at this place, his margins taken off. In a scene of layer 9 the original's players stand and watch and only the room's limits count; ours may still walk in some of them, so whoever is inside the fight's view does not leave it either */
Box2 player_box(V3 at) {
    Box2 v = W.cage; v.lo.x += CAGE_SIDE; v.hi.x -= CAGE_SIDE; v.hi.y -= CAGE_TOP; if (!W.scene) return v;
    Box2 r = limit(0); r.lo.x += CAGE_SIDE; r.hi.x -= CAGE_SIDE; r.hi.y -= CAGE_TOP; f32 e = .1f;
    if (at.x > v.lo.x - e && at.x < v.hi.x + e) { if (v.lo.x > r.lo.x) r.lo.x = v.lo.x; if (v.hi.x < r.hi.x) r.hi.x = v.hi.x; }
    if (at.y < v.hi.y + e && v.hi.y < r.hi.y) r.hi.y = v.hi.y;
    return r;
}
static void limits_reset(void) { locked_[0] = locked_[1] = 0; out_margin = .5f; }
#define ML(n) NAT("Scn.Step.CharaUtil.MoveLimitManager." n)
ML("setOnlyOutCheckMargin(float)") { out_margin = a[1].f; } ML("resetOnlyOutCheckMargin()") { out_margin = .5f; } ML("addLockCameraView()") { locked_[0]++; locked_[1]++; } ML("addLockCameraView(Scn.Step.CharaUtil.WorldCageLimitKind)") { if (a[1].w < 2) locked_[a[1].w]++; } ML("removeLockCameraView()") { locked_[0]--; locked_[1]--; } ML("removeLockCameraView(Scn.Step.CharaUtil.WorldCageLimitKind)") { if (a[1].w < 2) locked_[a[1].w]--; }
ML("isLockedCameraView(Scn.Step.CharaUtil.WorldCageLimitKind)const") RI(a[2].w < 2 && locked_[a[2].w] > 0 && !W.scene) ML("limitRect(Scn.Step.CharaUtil.WorldCageLimitKind)const") { *B2(0) = limit(a[2].i); }
/* CharaUtil.WorldCage (sa 1b378c, 1b39cc): holds what is in it left, right and below the top. 0.05 is what Chara.SettingData starts with (sa 198da8); only the middle bosses' setting changes it */
static Box2 cage_rect(Obj *o) { Box2 b = o->cage_tv ? W.cage : limit(0); b.lo.x += o->cage_x; b.hi.x -= o->cage_x; b.hi.y -= o->cage_y; return b; }
NAT("Scn.Step.CharaUtil.WorldCage.setIsTargetViewRect(bool)") { O(0)->cage_tv = a[1].w & 1; } NAT("Scn.Step.CharaUtil.WorldCage.isTargetViewRect()const") RI(O(1)->cage_tv) NAT("Scn.Step.CharaUtil.WorldCage.changePadding(float,float)") { O(0)->cage_x = a[1].f; O(0)->cage_y = a[2].f; } NAT("Scn.Step.CharaUtil.WorldCage.padding()const") { *(V2 *)a[0].p = (V2){O(1)->cage_x, O(1)->cage_y}; }
NAT("Scn.Step.Chara.SettingData.setWorldCagePaddingH(float)") { O(0)->cage_x = a[1].f; } NAT("Scn.Step.Chara.SettingData.setWorldCagePaddingV(float)") { O(0)->cage_y = a[1].f; }      /* Hyness as a ball turns back at the edge with his own radius (sa e65f8, e660c) */
NAT("Scn.Step.CharaUtil.WorldCage.calcLimitRect()const") { *B2(0) = cage_rect(O(1)); }
NAT("Scn.Step.CharaUtil.WorldCage.setIsValid(bool)") { O(0)->caged = a[1].w != 0; } NAT("Scn.Step.CharaUtil.WorldCage.isCorrected()const") RI(O(1)->corrected)
static void cage(Obj *o) { V3 was = o->pos; o->corrected = 0; o->cdiff = (V2){0, 0}; if (!o->caged || W.cage.hi.x - W.cage.lo.x < 4) return; Box2 b = cage_rect(o); if (o->pos.x < b.lo.x) o->pos.x = b.lo.x, o->corrected = 1; if (o->pos.x > b.hi.x) o->pos.x = b.hi.x, o->corrected = 1; if (o->pos.y > b.hi.y) o->pos.y = b.hi.y, o->corrected = 1; o->cdiff = (V2){o->pos.x - was.x, o->pos.y - was.y}; }
/* the spider's thread: his scripts put its bones where they belong (each measured from the one before it) and hide it when it is cut */
NAT("G3D.NodeRef.editorSetTrans(const ref Hel.Vector3)const") { Node *n = a[0].p; if (n->o && n->i > 0 && n->i < 9) n->o->bone_t[n->i] = *V(1), n->o->bone_on |= 1 << n->i; else if (edit_by(*n)) { BoneEdit *e = edit_n(*n); if (e) e->t = *V(1); } }      /* asked for by its name: the ends of beams and vines */
/* Chara.BodyCollStateCtrl (sa 189c04 to 189f7c): a list of {key, strength, kind}, strongest first, of equal ones the one that lets everything through; the first one counts.
   Kinds: 1 can be hit but does not hit, 2 cannot be hurt, 3 lets blows through and does not hit; nothing in the list: normal. It stays until it is taken out again */
static void coll_apply(Obj *o) { int n = o->ncoll; for (int i = 0; i < n - 1; i++) for (int j = n - 1; j > i; j--) { int *p = o->coll[j - 1], *q = o->coll[j]; if (p[1] < q[1] || (p[1] == q[1] && q[2] == 3)) for (int k = 0; k < 3; k++) { int t = p[k]; p[k] = q[k]; q[k] = t; } }
    int kind = n ? o->coll[0][2] : 0, lv = n ? o->coll[0][1] : 0; if (kind == o->coll_now[0] && lv == o->coll_now[1]) return; o->coll_now[0] = kind; o->coll_now[1] = lv;
    o->body_hits = 1; o->body_attacks = kind == 0 || kind == 2; o->invincible = kind >= 2 ? lv : 0; o->through = kind == 3; }
static void coll_set(Obj *o, int key, int lv, int kind) { for (int i = 0; i < o->ncoll; i++) if (o->coll[i][0] == key) { o->coll[i][1] = lv; o->coll[i][2] = kind; coll_apply(o); return; } if (o->ncoll < 8) { int *p = o->coll[o->ncoll++]; p[0] = key; p[1] = lv; p[2] = kind; } coll_apply(o); }
#define CS(n) NAT("Scn.Step.Chara.BodyCollStateCtrl." n)
CS("setInvincible(int,int)") { coll_set(O(0), a[1].i, a[2].i, 2); } CS("setThrough(int,int)") { coll_set(O(0), a[1].i, a[2].i, 3); } CS("setHitOnly(int)") { coll_set(O(0), a[1].i, 0, 1); } CS("invincibleLv()const") RI(O(1)->coll_now[1])
CS("unset(int)") { Obj *o = O(0); for (int i = o->ncoll - 1; i >= 0; i--) if (o->coll[i][0] == a[1].i) { for (int j = i; j < o->ncoll - 1; j++) for (int k = 0; k < 3; k++) o->coll[j][k] = o->coll[j + 1][k]; o->ncoll--; } coll_apply(o); }
NAT("Scn.Step.CharaUtil.Model.setIsMeshVisible(string,bool)") { O(0)->mesh_off = !a[2].w; } NAT("Scn.Step.CharaUtil.Model.isMeshVisible(string)const") RI(!O(1)->mesh_off)
/* lengths of their moves, from Star Allies' own files: path, name, frames, repeats */
static const char folk_anims[] =
    "Step/Enemy/Gordo\tWait\t80\t1\n"
    "Common/Hero/Como/Motion\tEnemyWait\t60\t1\n"
    "Common/Hero/Como/Motion\tEnemyMove\t40\t1\n"
    "Common/Hero/Como/Motion\tEnemyMoveRot\t40\t0\n"
    "Common/Hero/Como/Motion\tEnemyDamage\t20\t0\n"
    "Common/Hero/Como/Motion\tEnemyDamage2\t2\t1\n"
    "Common/Hero/Como/Motion\tEnemyDamageEtc\t40\t1\n"
    "Common/Hero/StickEnemy/Motion\tWait\t60\t1\n"
    "Common/Hero/StickEnemy/Motion\tWalk\t38\t1\n"
    "Common/Hero/StickEnemy/Motion\tFall\t20\t1\n"
    "Common/Hero/StickEnemy/Motion\tLanding\t16\t0\n"
    "Common/Hero/StickEnemy/Motion\tDamage\t22\t0\n"
    "Common/Hero/StickEnemy/Motion\tDamageEtc\t60\t1\n"
    "Common/Hero/StickEnemy/Motion\tEnemyStickAttackFrontStart\t14\t0\n"
    "Common/Hero/StickEnemy/Motion\tEnemyStickAttackFront\t8\t0\n"
    "Common/Hero/StickEnemy/Motion\tEnemyStickAttackFrontEnd\t6\t0\n"
    "Common/Hero/StickEnemy/EnemyStick\tEnemyStickAttackFrontStart\t14\t0\n"
    "Common/Hero/StickEnemy/EnemyStick\tEnemyStickAttackFront\t8\t0\n"
    "Common/Hero/StickEnemy/EnemyStick\tEnemyStickAttackFrontEnd\t6\t0\n"
    "Common/Hero/BurningLeo/Motion\tWait\t60\t1\n"
    "Common/Hero/BurningLeo/Motion\tWalk\t38\t1\n"
    "Common/Hero/BurningLeo/Motion\tFall\t20\t1\n"
    "Common/Hero/BurningLeo/Motion\tLanding\t16\t0\n"
    "Common/Hero/BurningLeo/Motion\tDamage\t22\t0\n"
    "Common/Hero/BurningLeo/Motion\tDamageEtc\t60\t1\n"
    "Common/Hero/BurningLeo/Motion\tEnemyWait\t60\t1\n"
    "Common/Hero/BurningLeo/Motion\tEnemyMove\t70\t1\n"
    "Common/Hero/BurningLeo/Motion\tEnemyBackMove\t70\t1\n"
    "Common/Hero/BurningLeo/Motion\tEnemyAttackFarEnd\t43\t0\n"
    "Common/Hero/BurningLeo/Motion\tEnemyAttackFarStart\t48\t0\n"
    "Common/Hero/BurningLeo/Motion\tEnemyAttackNear\t20\t1\n"
    "Common/Hero/BurningLeo/Motion\tEnemyAttackNearStart\t60\t0\n"
    "Common/Hero/BurningLeo/Motion\tEnemyAttackNearEnd\t30\t0\n"
    "Common/Hero/WaterEnemy/Motion\tWait\t60\t1\n"
    "Common/Hero/WaterEnemy/Motion\tWalk\t38\t1\n"
    "Common/Hero/WaterEnemy/Motion\tFall\t20\t1\n"
    "Common/Hero/WaterEnemy/Motion\tLanding\t16\t0\n"
    "Common/Hero/WaterEnemy/Motion\tDamage\t22\t0\n"
    "Common/Hero/WaterEnemy/Motion\tDamageEtc\t60\t1\n"
    "Common/Hero/WaterEnemy/Motion\tSquatStart\t6\t0\n"
    "Common/Hero/WaterEnemy/Motion\tWaterRide\t80\t1\n"
    "Common/Hero/WaterEnemy/Motion\tEnemyAttackStart\t50\t0\n"
    "Common/Hero/WaterEnemy/Motion\tEnemyAttack\t20\t0\n";
