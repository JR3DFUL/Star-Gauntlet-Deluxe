/* ship.c : the battle in space (Gimmick.LastBattleField): the engine functions that only it asks for. The battle itself, the ship, the giant, his weapons and the riders are Star Allies' own scripts.
   The number behind each function is its place in Star Allies' program */
/* ---- Gimmick.Script (1f05ac to 1f07d0): a script by its name, "<class>.<function>", in the owner's own space or, with a dot in front, anywhere. start runs the owner's listener first and then the
   new script up to its first wait; update runs it on */
static int down_now;      /* he lies there and waits to be flown into */
typedef struct { char space[96], kind[96], back[128], path[128]; void *me; Fiber *f[2]; int k; } GScr;
static Fn *gscr_fn(GScr *s, const char *path) {
    char c[200], n[200]; if (path[0] == '.') cp(c, path + 1, 200); else if (s->space[0]) { cat(c, s->space, ".", 200); cat(c, c, path, 200); } else cp(c, path, 200);
    int e = s_len(c); while (e && c[e] != '.') e--; cat(n, c + e + 1, "(", 200); cat(n, n, s->kind, 200); cat(n, n, ")", 200); c[e] = 0; Fn *f = vm_fn(c, n); static char told[8][200]; static int nt; if (!f) { int i = 0; while (i < nt && !s_eq(told[i], n)) i++; if (i == nt && nt < 8) { cp(told[nt++], n, 200); vm_logf("no script %s . %s", c, n); } } return f; }
NAT(GK("Script.New(Scn.Step.Component,string,string,register)")) { GScr *s = vm_alloc(sizeof *s); cp(s->space, a[2].p, 96); cp(s->kind, a[3].p, 96); s->me = a[4].p; a[0].p = s; }
NONE(GK("Script.Delete(Scn.Step.Gimmick.Script)")) NAT(GK("Script.setCallbackOnRequested(string)")) { cp(((GScr *)a[0].p)->back, a[1].p, 128); }
static void gscr_end(GScr *s) { if (s->f[s->k]) s->f[s->k]->live = 0; }
NAT(GK("Script.start(string)")) {
    GScr *s = a[0].p; char path[128]; cp(path, a[1].p, 128); if (has(s->kind, "Colossus")) down_now = has(path, "DownAfter"); gscr_end(s); cp(s->path, path, 128); static int told; if (!has(s->kind, "TwinkleShip") && told++ < 600) vm_logf("space: %d %s: %s", W.frame, s->space[0] ? s->space + 34 : s->kind + 34, path); Reg me = {.p = s->me}; Fn *b = s->back[0] ? gscr_fn(s, s->back) : 0; if (b) vm_call(b, 1, &me);
    Fn *f = gscr_fn(s, path); if (!f) return; s->k ^= 1;      /* a script may start the next one itself: that one gets a room of its own */ if (!s->f[s->k]) s->f[s->k] = vm_alloc(sizeof(Fiber)); vm_start(s->f[s->k], f, 1, &me); vm_run(s->f[s->k]); }
NAT(GK("Script.update()")) { GScr *s = a[0].p; if (s->f[s->k]) vm_run(s->f[s->k]); } NAT(GK("Script.stop()")) { gscr_end(a[0].p); } NAT(GK("Script.clear()")) { gscr_end(a[0].p); ((GScr *)a[0].p)->path[0] = 0; }
NAT(GK("Script.isEnd()")) { GScr *s = a[1].p; { u32 q_ = (u32)(!s->f[s->k] || !s->f[s->k]->live); a[0].u = q_; } } NAT(GK("Script.currentPath()const")) { a[0].p = ((GScr *)a[1].p)->path; }
/* ---- the picture: 1280 to 720 of the layouts' own steps (88518), what is seen in between by the camera's place, direction and opening (183db0, 23a40c, 88578) */
static V3 cam_axes(V3 *ax) { V3 e = eye_(), z = {e.x - W.cam_target.x, e.y - W.cam_target.y, e.z - W.cam_target.z}, u = W.cam_up; if (none3(u)) u = (V3){0, 1, 0}; ax[0] = cross1(u, z); ax[1] = cross1(z, ax[0]); f32 n = sq(SQ3(z)); ax[2] = n > 0 ? (V3){z.x / n, z.y / n, z.z / n} : (V3){0, 0, 1}; return e; }
static f32 dot_(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
NAT("Scn.Step.Camera.Manager.baseViewMatrix()const") { V3 x[3], e = cam_axes(x); M34 m; for (int i = 0; i < 3; i++) m.m[i][0] = x[i].x, m.m[i][1] = x[i].y, m.m[i][2] = x[i].z, m.m[i][3] = -dot_(x[i], e); *(M34 *)a[0].p = m; }
NAT("Scn.Step.Camera.Manager.aspect()const") RF(16.f / 9) NAT("Lyt.ScreenUtil.SWBaseScreenHalfWidth()") RF(640) NAT("Lyt.ScreenUtil.SWBaseScreenHalfHeight()") RF(360)
#ifndef SIGHTED
#define SIGHTED(at, p)      /* a test can see what the sights look at */
#endif
NAT("Scn.Step.Info.Utility.ToLayoutPos(Scn.Step.Component,const ref Hel.Vector3,bool)") {
    V3 x[3], e = cam_axes(x), p = *V(2), d = {p.x - e.x, p.y - e.y, p.z - e.z}; f32 o = (W.cam_open > 0 ? W.cam_open : 20) * PI / 360, k = m_cos(o) / m_sin(o), w = -dot_(d, x[2]); if (w == 0) w = 1e-6f; *V(0) = (V3){dot_(d, x[0]) * k * 9 / 16 / w * 640, dot_(d, x[1]) * k / w * 360, 1}; SIGHTED(*V(0), p); }
NAT("Hel.Axis3.restructLeftFront()") { Ax3 *x = a[0].p; V3 u = cross1(x->v[0], x->v[2]); int no = none3(u); if (!no) x->v[1] = u; x->v[0] = cross1(x->v[2], x->v[1]); if (no) x->v[1] = cross1(x->v[0], x->v[2]); }      /* c14b4 */
NAT("Hel.Util.Angle.limitAssign(const ref Hel.Util.Angle)") { f32 *v = a[1].p, m = *(f32 *)a[2].p; int r = *v > m || *v < -m; if (*v > m) *v = m; else if (*v < -m) *v = -m; { u32 q_ = (u32)(r); a[0].u = q_; } }      /* 7471c */
/* ---- the controllers as the console gives them */
static struct { u64 b; int x, y, rx, ry, seen; } pads[8];
/* HIDConvDataInit, the usual layout: A jump, B attack, X help, Y put away, L R ZL ZR guard; in space ZR shoots, ZL jumps, L and R dash; the stick by its angle (60, 35 and 45 degrees to each side) */
static u64 friend_buttons(int id) {
    u64 b = pads[id].b, m = 0; f32 x = pads[id].x / 32767.f, y = pads[id].y / 32767.f, l = x * x + y * y; if (b & 1) m |= 1 << 4; if (b & 2) m |= 1 << 5; if (b & 4) m |= 1 << 11; if (b & 8) m |= 1 << 7 | 1 << 12 | 1 << 14 | 1 << 9; if (b & 0x3c0) m |= 1 << 6; if (b & 0x40) m |= 1ull << 25 | 1ull << 29; if (b & 0x80) m |= 1ull << 26 | 1ull << 30; if (b & 0x100) m |= 1ull << 28; if (b & 0x200) m |= 1ull << 27 | 1ull << 30;
    if (b & 0x1000) m |= 1 | 1 << 16 | 1 << 20; if (b & 0x4000) m |= 2 | 1 << 17 | 1 << 21; if (b & 0x8000) m |= 4 | 1 << 18 | 1 << 22; if (b & 0x2000) m |= 8 | 1 << 19 | 1 << 23;
    if (l > .04f) { f32 k = 1 / sq(l); x *= k; y *= k; l = 1 / k; f32 v[4] = {-x, x, -y, y}; for (int i = 0; i < 4; i++) { if (v[i] >= .5f) m |= 1ull << i; if (l > .6f && v[i] >= .7071f) m |= 1ull << (20 + i); if (l > .95f && v[i] >= .8192f) m |= 1ull << (16 + i); } }
    return m; }
/* ---- the sticks as they are (20d14c); the left one is the cross when it is not touched */
static void stick_(Reg *a, int right) { HX *h = HO(1); int id = (int)(h >= hxg && h < hxg + 4 ? h - hxg : h - hxs); f32 x, y; x = (right ? pads[id].rx : pads[id].x) / 32767.f; y = (right ? pads[id].ry : pads[id].y) / 32767.f; if (!right && x == 0 && y == 0) { u64 b = pads[id].b; x = !!(b & 0x4000) - !!(b & 0x1000); y = !!(b & 0x2000) - !!(b & 0x8000); f32 l = sq(x * x + y * y); if (l > 0) x /= l, y /= l; } ((V2 *)a[0].p)->x = x; ((V2 *)a[0].p)->y = y; }
NAT("Scn.Step.Hero.HID.stickVec()const") { stick_(a, 0); } NAT("Scn.Step.Hero.HID.stickRightVec()const") { stick_(a, 1); }
NAT("Storage.Data.StepAbilityKindUtil.IsKirby(int)") RI(a[1].i < 32)      /* 26cb1c */
/* where a player sits (Hero.Model.customMtxCtrl) */
typedef struct { int on; M34 m; } Seat; static Seat seats[4]; int ship_lost;      /* the ship has gone down and the scene of it is over (SceneChanger.changeDead): now the players may die Deluxe's own way */
NAT("Scn.Step.Core.SceneChanger.changeDead(bool)") { if (!ship_lost) { ship_lost = 1; vm_logf("the ship is lost"); } }
static Seat *seat_of(void *p) { Obj *o = p; return o >= heroes && o < heroes + 4 ? &seats[o - heroes] : 0; }
SELF("Scn.Step.Hero.Model.customMtxCtrl()") NAT("Scn.Step.CharaUtil.ModelCustomMtxCtrl.set(const ref Hel.Matrix34)") { Seat *s = seat_of(a[0].p); if (s) s->on = 1, s->m = *(M34 *)a[1].p; } NAT("Scn.Step.CharaUtil.ModelCustomMtxCtrl.reset()") { Seat *s = seat_of(a[0].p); if (s) s->on = 0; }
/* the element of the ship's shots: that of the player who leads (Hero.TwinkleShotElementCtrl, one number, 0 when he enters: 22ccd8). In the original every ability writes its own when an attack with it begins
   (AbilityStateBase.onStart). A friend's scripts do that here too; a player of Deluxe has the number of the ability in his hands. Numbers: the scripts' own; what the original has no number for stays 0 */
int sa_ability[4]; static int shot_elem[4]; static int shot_of(int i) { if (hxs[i].on) return shot_elem[i];
    static const u8 e[39] = {[1] = 7, [2] = 7, [4] = 1, [5] = 2, [7] = 4, [9] = 8, [12] = 5, [15] = 9, [17] = 8, [18] = 3, [19] = 6, [20] = 7, [28] = 7, [29] = 2, [30] = 4, [31] = 8, [32] = 3, [35] = 7, [36] = 8, [37] = 7};      /* Sword, Cutter, Whip, Fire, Beam, Stone, Water, Bomb, Hammer, Ice, Wing, Ninja, the five super ones, Meta, Dedede, Dee */
    int k = sa_ability[i]; return k >= 0 && k < 39 ? e[k] : 0; }
int sa_ship_element(int i) { return shot_of(i & 3); }
static void shot_reset(void) { for (int i = 0; i < 4; i++) shot_elem[i] = 0; }
/* out of the fight for good, in the arena (Hero.Damage.StateExcluded): no seat on the ship for him */
int sa_out[4]; NAT("Scn.Step.Hero.Dead.isArenaDeadHide()const") { Obj *o = a[1].p; a[0].w = W.mode_arena && o >= heroes && o < heroes + 4 && sa_out[o - heroes]; }
SELF("Scn.Step.Hero.Obj.twinkleShotElementCtrl()") NAT("Scn.Step.Hero.TwinkleShotElementCtrl.setElement(int)") { Obj *o = a[0].p; if (o >= heroes && o < heroes + 4) shot_elem[o - heroes] = a[1].i; }
NAT("Scn.Step.Hero.TwinkleShotElementCtrl.element()const") { Obj *o = a[1].p; a[0].i = o >= heroes && o < heroes + 4 ? shot_of((int)(o - heroes)) : 0; }
/* a player on the ship: his own body stands still, only his buttons count */
static int on_ship(int i) { return i >= 0 && i < 4 && heroes[i].live && has(heroes[i].state, "TwinkleShip.HeroStateRide"); }
#ifdef TEST_SHIP      /* a pilot for test games: round him and shooting, and into him when he lies there */
static void test_pilot(void) { int in = down_now; pads[0].seen = 1; pads[0].b = W.frame % 20 < 10 ? 0x200 : 0; pads[0].x = in ? 0 : 20000; pads[0].y = in ? 32767 : 0; }
#else
#define test_pilot()
#endif
static void ship_pads(void) { lyt_step(); if (on_ship(0)) test_pilot(); for (int i = 0; i < nhero && i < 4; i++) if (on_ship(i) && !hxs[i].on) { if (!hxs[i].me) hxs[i].me = &heroes[i]; buttons(&hxs[i], DM.on ? 0 : friend_buttons(i)); } }
/* ---- a point on its way against a ball (70a84): the first moment of the way it is in it, and where */
typedef struct { V3 c; f32 r, v[3]; } Ball; typedef struct { V3 at; u32 yes; f32 t; } BallHit; _Static_assert(sizeof(Ball) == 28 && sizeof(BallHit) == 20, "Hel.Geo");
NAT("Hel.Geo.Sphere3.this(const ref Hel.Vector3,float)") { Ball *b = a[0].p; b->c = *V(1); b->r = a[2].f; b->v[0] = b->v[1] = b->v[2] = 0; }
NAT("Hel.Geo.Intersection3.Query(const ref Hel.Vector3,const ref Hel.Vector3,const ref Hel.Geo.Sphere3)") { BallHit *h = a[0].p; V3 p = *V(1), v = *V(2); Ball *b = a[3].p; V3 d = {p.x - b->c.x, p.y - b->c.y, p.z - b->c.z}; m_set(h, 0, sizeof *h); f32 A = dot_(v, v), C = dot_(d, d) - b->r * b->r, H = dot_(d, v);
    if (C <= 0) { h->at = p; h->yes = 1; return; } if (A == 0) return; f32 q = H * H - A * C; if (q < 0) return; q = sq(q); f32 t0 = (-H - q) / A, u = (-H + q) / A; if ((t0 < 0 && u < 0) || (t0 > 1 && u > 1)) return; if (t0 <= 0 || u <= 0) { h->at = p; h->yes = 1; return; } h->t = t0; h->yes = 1; h->at = (V3){p.x + v.x * t0, p.y + v.y * t0, p.z + v.z * t0}; }
NAT("Hel.Geo.TimeIntersectionResult3.isIntersect()const") RI(((BallHit *)a[1].p)->yes) NAT("Hel.Geo.TimeIntersectionResult3.time()const") RF(((BallHit *)a[1].p)->t) NAT("Hel.Vector3.isFace(const ref Hel.Vector3)const") RI(dot_(*V(1), *V(2)) < 0)
NAT("Util.StringUtil.IsEndOf(string,string)") { const char *s = a[1].p, *e = a[2].p; int n = s_len(s), m = s_len(e); u32 q = n >= m && s_eq(s + n - m, e); a[0].u = q; }
NAT("Mint.Array.isExist(register)const") { Arr *r = AR(1); int w = r->sz >= 8 ? 8 : 4; u64 v = w == 4 ? (u32)a[2].w : a[2].w; u32 q = 0; for (int i = 0; i < r->n && !q; i++) q = v == (w == 8 ? *(u64 *)(r->d + i * r->sz) : *(u32 *)(r->d + i * r->sz)); a[0].u = q; }
