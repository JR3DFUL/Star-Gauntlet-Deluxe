#ifdef NO_BLEND
#define NOBLEND 0 *
#else
#define NOBLEND
#endif
#include "sa_host.h"
World W; Obj pool_o[96]; Obj heroes[4]; int nhero = 1; static int next_id = 1;
static void cp(char *d, const char *s, int n) { int i = 0; if (s) for (; s[i] && i < n - 1; i++) d[i] = s[i]; d[i] = 0; }
static void cat(char *d, const char *a, const char *b, int n) { if (d != a) cp(d, a, n); int k = s_len(d); cp(d + k, b, n - k); }
#include <xmmintrin.h>
static f32 sq(f32 v) { return v <= 0 ? 0 : _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(v))); }
 static f32 ab(f32 v) { return v < 0 ? -v : v; }
#define PI 3.14159265f
static Obj *gear_by(Obj *o); static int held_no(void *o); static int gear_obj(void *o);
f32 m_sin(f32 x) { x *= 1 / (2 * PI); x -= (f32)(i32)x; if (x > .5f) x -= 1; if (x < -.5f) x += 1; if (x > .25f) x = .5f - x; if (x < -.25f) x = -.5f - x; f32 a = x * 2 * PI, q = a * a; return a * (1 - q / 6 * (1 - q / 20 * (1 - q / 42 * (1 - q / 72)))); }
f32 m_cos(f32 x) { return m_sin(x + PI / 2); }
static f32 at1(f32 z) { f32 q = z * z; return z * (0.99997726f + q * (-0.33262347f + q * (0.19354346f + q * (-0.11643287f + q * (0.05265332f - q * 0.01172120f))))); }
f32 m_atan2(f32 y, f32 x) { if (x == 0 && y == 0) return 0; f32 r = ab(x) >= ab(y) ? at1(y / x) : (y / x > 0 ? 1 : -1) * PI / 2 - at1(x / y); if (ab(x) >= ab(y)) { if (x < 0) r += y < 0 ? -PI : PI; return r; } f32 g = PI / 2 - at1(ab(x) / ab(y)); if (x < 0) g = PI - g; return y < 0 ? -g : g; }
static u32 rnd(void) { W.seed = W.seed * 1664525u + 1013904223u; return W.seed >> 8; } static f32 rnf(void) { return (f32)(rnd() & 0xffff) / 65536.f; }
extern const char *vm_last, *vm_from; static int is_obj(void *o); void (*ev_bad)(int, const char *, const char *);
static void ev(int what, Obj *o, int a, int b, const char *name, V3 p, f32 s) { if (o && !is_obj(o)) { if (ev_bad) ev_bad(what, vm_last, vm_from); o = 0; } if (W.nev < 0) W.nev = 0; if (W.nev >= 256) return; typeof(&W.ev[0]) e = &W.ev[W.nev++]; e->what = what; e->o = o; e->a = a; e->b = b; e->x = p.x; e->y = p.y; e->z = p.z; e->s = s; cp(e->name, name, 64); }
#define NOP3 ((V3){0, 0, 0})

/* one line per engine function: NAT(tag, "name as the scripts know it") { a[0].. } */
typedef struct { const char *n; NativeFn f; } NatRec;
#pragma section("nat$a", read)
#pragma section("nat$m", read)
#pragma section("nat$z", read)
__attribute__((section("nat$a"), used)) static const NatRec nat_first = {0, 0};
__attribute__((section("nat$z"), used)) static const NatRec nat_last = {0, 0};
#define CC(a, b) a##b
#define C2(a, b) CC(a, b)
#define NAT_(k, name) static void C2(f_, k)(Fiber *t, Reg *a); __attribute__((section("nat$m"), used)) static const NatRec C2(r_, k) = {name, C2(f_, k)}; static void C2(f_, k)(Fiber *t, Reg *a)
#define NAT(name) NAT_(__COUNTER__, name)
#define SELF(name) NAT(name) { a[0] = a[1]; }            /* a part of an object: the object itself stands for it */
#define NONE(name) NAT(name) { }                          /* carried out elsewhere or without effect on the fight */
#define ZERO(name) NAT(name) { a[0].u = 0; }
#define O(i) ((Obj *)a[i].p)
#define V(i) ((V3 *)a[i].p)
#define RF(v) { f32 q_ = (v); a[0].u = 0; a[0].f = q_; }
#define RI(v) { u32 q_ = (u32)(v); a[0].u = q_; }
#define A3 "const ref Hel.Vector3"

/* numbers */
NAT("Hel.Math.Abs(float)") RF(ab(a[1].f))
NAT("Hel.Math.Clamp(float,float,float)") RF(a[1].f < a[2].f ? a[2].f : a[1].f > a[3].f ? a[3].f : a[1].f)
NAT("Hel.Math.Clamp(int,int,int)") RI(a[1].i < a[2].i ? a[2].i : a[1].i > a[3].i ? a[3].i : a[1].i)
NAT("Hel.Math.DegToRad(float)") RF(a[1].f * PI / 180)
NAT("Hel.Math.RadToDeg(float)") RF(a[1].f * 180 / PI)
NAT("Hel.Math.IsZero(float)") RI(ab(a[1].f) < 1e-6f)
NAT("Hel.Math.NonZeroSign(float)") RF(a[1].f < 0 ? -1.f : 1.f)
NAT("Hel.Math.SinDeg(float)") RF(m_sin(a[1].f * PI / 180))
/* the rest of the numbers: nobody may get a quiet zero from these */
static f32 flo(f32 x) { f32 r = (f32)(i32)x; return r > x ? r - 1 : r; } static f32 m_asin(f32 x) { x = x > 1 ? 1 : x < -1 ? -1 : x; return m_atan2(x, sq(1 - x * x)); }
NAT("Hel.Math.Sqrt(float)") RF(sq(a[1].f)) NAT("Hel.Math.ArcTan2Deg(float,float)") RF(m_atan2(a[1].f, a[2].f) * 180 / PI) NAT("Hel.Math.ArcTan2Rad(float,float)") RF(m_atan2(a[1].f, a[2].f)) NAT("Hel.Math.CosDeg(float)") RF(m_cos(a[1].f * PI / 180)) NAT("Hel.Math.CosRad(float)") RF(m_cos(a[1].f)) NAT("Hel.Math.SinRad(float)") RF(m_sin(a[1].f))
NAT("Hel.Math.TanRad(float)") RF(m_sin(a[1].f) / m_cos(a[1].f)) NAT("Hel.Math.TanDeg(float)") RF(m_sin(a[1].f * PI / 180) / m_cos(a[1].f * PI / 180)) NAT("Hel.Math.ArcSinRad(float)") RF(m_asin(a[1].f)) NAT("Hel.Math.ArcSinDeg(float)") RF(m_asin(a[1].f) * 180 / PI) NAT("Hel.Math.ArcCosRad(float)") RF(PI / 2 - m_asin(a[1].f)) NAT("Hel.Math.ArcCosDeg(float)") RF(90 - m_asin(a[1].f) * 180 / PI)
NAT("Hel.Math.Floor(float)") RF(flo(a[1].f)) NAT("Hel.Math.Ceil(float)") RF(-flo(-a[1].f)) NAT("Hel.Math.PI()") RF(PI) NAT("Hel.Math.EPSILON()") RF(1e-5f) NAT("Hel.Math.Abs(int)") RI(a[1].i < 0 ? -a[1].i : a[1].i) NAT("Hel.Math.Sign(float)") RF(a[1].f > 0 ? 1 : a[1].f < 0 ? -1 : 0) NAT("Hel.Math.Sign(int)") RI(a[1].i > 0 ? 1 : a[1].i < 0 ? -1 : 0) NAT("Hel.Math.NonZeroSign(int)") RI(a[1].i < 0 ? -1 : 1)
NAT("Hel.Math.Equals(float,float)") RI(ab(a[1].f - a[2].f) < 1e-5f) NAT("Hel.Math.Equals(float,float,float)") RI(ab(a[1].f - a[2].f) <= a[3].f) NAT("Hel.Math.IsZero(float,float)") RI(ab(a[1].f) <= a[2].f) NAT("Hel.Math.Repeat(float,float)") RF(a[2].f > 0 ? a[1].f - flo(a[1].f / a[2].f) * a[2].f : 0) NAT("Hel.Math.Clamp(uint,uint,uint)") { a[0].w = a[1].w < a[2].w ? a[2].w : a[1].w > a[3].w ? a[3].w : a[1].w; }
static f32 herm(f32 t) { t = t < 0 ? 0 : t > 1 ? 1 : t; return t; }
NAT("Hel.InterpUtil.HermiteMaxToMin(float)") { f32 t_ = herm(a[1].f); RF(t_ * (2 - t_)) }      /* fast start, slow end */
NAT("Hel.InterpUtil.HermiteMinToMax(float)") { f32 t_ = herm(a[1].f); RF(t_ * t_) }             /* slow start, fast end */
NAT("Hel.InterpUtil.Linear(const ref Hel.Util.Angle,const ref Hel.Util.Angle,float)") { f32 p = *(f32 *)a[1].p, q = *(f32 *)a[2].p; *(f32 *)a[0].p = p + (q - p) * a[3].f; }
NAT("Hel.InterpUtil.Linear(float,float,float)") RF(a[1].f + (a[2].f - a[1].f) * a[3].f)
NAT("Hel.InterpUtil.Linear(const ref Hel.Vector2,const ref Hel.Vector2,float)") { V2 *r = a[0].p, p = *(V2 *)a[1].p, q = *(V2 *)a[2].p; f32 k = a[3].f; *r = (V2){p.x + (q.x - p.x) * k, p.y + (q.y - p.y) * k}; }
NAT("Hel.InterpUtil.Linear(const ref Hel.Vector3,const ref Hel.Vector3,float)") { V3 *r = a[0].p, p = *V(1), q = *V(2); f32 k = a[3].f; *r = (V3){p.x + (q.x - p.x) * k, p.y + (q.y - p.y) * k, p.z + (q.z - p.z) * k}; }
NAT("Hel.Util.Angle.FromDeg(float)") { *(f32 *)a[0].p = a[1].f * PI / 180; }
NAT("Hel.Util.Angle.FromRad(float)") { *(f32 *)a[0].p = a[1].f; }
NAT("Hel.Util.Angle.Zero()") { *(f32 *)a[0].p = 0; }
NAT("Hel.Util.Angle.deg()const") RF(*(f32 *)a[1].p * 180 / PI)
NAT("Hel.Util.Angle.rad()const") RF(*(f32 *)a[1].p)
NAT("Hel.Util.Angle.opAddAssign(const ref Hel.Util.Angle)") { *(f32 *)a[0].p += *(f32 *)a[1].p; }
NAT("Hel.Util.Angle.opAdd(const ref Hel.Util.Angle)const") { *(f32 *)a[0].p = *(f32 *)a[1].p + *(f32 *)a[2].p; }
NAT("Hel.Util.Angle.opMulAssign(float)") { *(f32 *)a[0].p *= a[1].f; } NAT("Hel.Util.Angle.isZeroLoose()const") { f32 v = *(f32 *)a[1].p; RI(v < 1e-4f && v > -1e-4f) } NAT("Hel.Util.Angle.opMul(float)const") { *(f32 *)a[0].p = *(f32 *)a[1].p * a[2].f; }
NAT("Hel.Util.Angle.opSub(const ref Hel.Util.Angle)const") { *(f32 *)a[0].p = *(f32 *)a[1].p - *(f32 *)a[2].p; }
NAT("Scn.Step.Chara.AbilitySpider.Web.AnimScriptKind.opSub(const ref Hel.Util.Angle)const") { *(f32 *)a[0].p = *(f32 *)a[1].p - *(f32 *)a[2].p; }
/* vectors */
NAT("Hel.Vector3.this(float,float,float)") { *V(0) = (V3){a[1].f, a[2].f, a[3].f}; }
NAT("Hel.Vector2.this(float,float)") { *(V2 *)a[0].p = (V2){a[1].f, a[2].f}; }
NAT("Hel.Vector3.opAdd(const ref Hel.Vector3)const") { V3 p = *V(1), q = *V(2); *V(0) = (V3){p.x + q.x, p.y + q.y, p.z + q.z}; }
NAT("Hel.Vector3.opSub(const ref Hel.Vector3)const") { V3 p = *V(1), q = *V(2); *V(0) = (V3){p.x - q.x, p.y - q.y, p.z - q.z}; }
NAT("Hel.Vector3.opMul(float)const") { V3 p = *V(1); f32 k = a[2].f; *V(0) = (V3){p.x * k, p.y * k, p.z * k}; }
NAT("Hel.Vector3.opNegative()const") { V3 p = *V(1); *V(0) = (V3){-p.x, -p.y, -p.z}; }
NAT("Hel.Vector3.opAddAssign(const ref Hel.Vector3)") { V3 *p = V(0), q = *V(1); p->x += q.x; p->y += q.y; p->z += q.z; }
NAT("Hel.Vector3.opMulAssign(float)") { V3 *p = V(0); f32 k = a[1].f; p->x *= k; p->y *= k; p->z *= k; }
NAT("Hel.Vector3.scaleAssign(const ref Hel.Vector3)") { V3 *p = V(0), q = *V(1); p->x *= q.x; p->y *= q.y; p->z *= q.z; }
NAT("Hel.Vector3.length()const") { V3 p = *V(1); RF(sq(p.x * p.x + p.y * p.y + p.z * p.z)) }
NAT("Hel.Vector3.isZeroLoose()const") { V3 p = *V(1); RI(ab(p.x) < 1e-4f && ab(p.y) < 1e-4f && ab(p.z) < 1e-4f) }
NAT("Hel.Vector3.toXZ()const") { V3 p = *V(1); *(V2 *)a[0].p = (V2){p.x, p.z}; } NAT("Hel.Vector3.toXY()const") { V3 p = *V(1); *(V2 *)a[0].p = (V2){p.x, p.y}; }
NAT("Hel.Vector3.angle(const ref Hel.Vector3)const") { V3 p = *V(1), q = *V(2); V3 c = {p.y * q.z - p.z * q.y, p.z * q.x - p.x * q.z, p.x * q.y - p.y * q.x}; RF(m_atan2(sq(c.x * c.x + c.y * c.y + c.z * c.z), p.x * q.x + p.y * q.y + p.z * q.z)) }
NAT("Hel.Vector3.rotateDegAssign(const ref Hel.Vector3,float)") { V3 *p = V(0), k = *V(1), v = *p; f32 g = a[2].f * PI / 180, c = m_cos(g), s = m_sin(g), d = (k.x * v.x + k.y * v.y + k.z * v.z) * (1 - c); *p = (V3){v.x * c + (k.y * v.z - k.z * v.y) * s + k.x * d, v.y * c + (k.z * v.x - k.x * v.z) * s + k.y * d, v.z * c + (k.x * v.y - k.y * v.x) * s + k.z * d}; }
NAT("Hel.Vector2.opSub(const ref Hel.Vector2)const") { V2 p = *(V2 *)a[1].p, q = *(V2 *)a[2].p; *(V2 *)a[0].p = (V2){p.x - q.x, p.y - q.y}; }
NAT("Hel.Vector2.signedAngle(const ref Hel.Vector2)const") { V2 p = *(V2 *)a[1].p, q = *(V2 *)a[2].p; RF(m_atan2(p.x * q.y - p.y * q.x, p.x * q.x + p.y * q.y)) }
NAT("Hel.Vector2.squareLength()const") { V2 p = *(V2 *)a[1].p; RF(p.x * p.x + p.y * p.y) }
NAT("Hel.Vector2.toXY0()const") { V2 p = *(V2 *)a[1].p; *V(0) = (V3){p.x, p.y, 0}; }
NAT("Hel.Vector2.unit()const") { V2 p = *(V2 *)a[1].p; f32 l = sq(p.x * p.x + p.y * p.y); *(V2 *)a[0].p = l > 0 ? (V2){p.x / l, p.y / l} : p; }
#define B2(i) ((Box2 *)a[i].p)
static Box2 aabb(V2 p, V2 q) { return (Box2){{p.x < q.x ? p.x : q.x, p.y < q.y ? p.y : q.y}, {p.x < q.x ? q.x : p.x, p.y < q.y ? q.y : p.y}}; } static Box2 aabb_wh(V2 c, f32 w, f32 h) { return aabb((V2){c.x - w / 2, c.y - h / 2}, (V2){c.x + w / 2, c.y + h / 2}); }
#define B3(i) ((Box3 *)a[i].p)
NAT("Hel.Geo.Aabb2.center()const") { Box2 b = *B2(1); *(V2 *)a[0].p = (V2){(b.lo.x + b.hi.x) / 2, (b.lo.y + b.hi.y) / 2}; }
NAT("#e04acd96") { *(V2 *)a[0].p = B2(1)->lo; } NAT("#6f2a4e96") { *(V2 *)a[0].p = B2(1)->hi; }        /* lower left and upper right corner */
NAT("Hel.Geo.Aabb2.extendAssign(float)") { Box2 *b = B2(0); f32 k = a[1].f; b->lo.x -= k; b->lo.y -= k; b->hi.x += k; b->hi.y += k; }
NAT("Hel.Geo.Aabb2.isContains(const ref Hel.Vector2)const") { Box2 b = *B2(1); V2 p = *(V2 *)a[2].p; RI(p.x >= b.lo.x && p.x <= b.hi.x && p.y >= b.lo.y && p.y <= b.hi.y) }
NAT("Hel.Geo.Aabb2.this(const ref Hel.Vector2)") { V2 p = *(V2 *)a[1].p; *B2(0) = (Box2){p, p}; }
NAT("Hel.Geo.Aabb2.this(const ref Hel.Vector2,const ref Hel.Vector2)") { *B2(0) = aabb(*(V2 *)a[1].p, *(V2 *)a[2].p); } NAT("Hel.Geo.Aabb2.this(const ref Hel.Vector2,float,float)") { *B2(0) = aabb_wh(*(V2 *)a[1].p, a[2].f, a[3].f); }
NAT("Hel.Geo.Aabb2.min()const") { *(V2 *)a[0].p = B2(1)->lo; } NAT("Hel.Geo.Aabb2.max()const") { *(V2 *)a[0].p = B2(1)->hi; } NAT("Hel.Geo.Aabb2.posLB()const") { *(V2 *)a[0].p = B2(1)->lo; } NAT("Hel.Geo.Aabb2.posRT()const") { *(V2 *)a[0].p = B2(1)->hi; } NAT("Hel.Geo.Aabb2.posRB()const") { Box2 b = *B2(1); *(V2 *)a[0].p = (V2){b.hi.x, b.lo.y}; } NAT("Hel.Geo.Aabb2.posLT()const") { Box2 b = *B2(1); *(V2 *)a[0].p = (V2){b.lo.x, b.hi.y}; }
NAT("Hel.Geo.Aabb2.size()const") { Box2 b = *B2(1); *(V2 *)a[0].p = (V2){b.hi.x - b.lo.x, b.hi.y - b.lo.y}; } NAT("Hel.Geo.Aabb2.halfSize()const") { Box2 b = *B2(1); *(V2 *)a[0].p = (V2){(b.hi.x - b.lo.x) / 2, (b.hi.y - b.lo.y) / 2}; }
NAT("Hel.Geo.Aabb2.opAdd(const ref Hel.Vector2)const") { Box2 b = *B2(1); V2 p = *(V2 *)a[2].p; *B2(0) = (Box2){{b.lo.x + p.x, b.lo.y + p.y}, {b.hi.x + p.x, b.hi.y + p.y}}; } NAT("Hel.Geo.Aabb2.opSub(const ref Hel.Vector2)const") { Box2 b = *B2(1); V2 p = *(V2 *)a[2].p; *B2(0) = (Box2){{b.lo.x - p.x, b.lo.y - p.y}, {b.hi.x - p.x, b.hi.y - p.y}}; }
NAT("Hel.Geo.Aabb2.opMul(float)") { Box2 b = *B2(1); f32 k = a[2].f; *B2(0) = (Box2){{b.lo.x * k, b.lo.y * k}, {b.hi.x * k, b.hi.y * k}}; }
NAT("Hel.Geo.Aabb2.merge(const ref Hel.Geo.Aabb2)const") { Box2 b = *B2(1), q = *B2(2); *B2(0) = (Box2){{b.lo.x < q.lo.x ? b.lo.x : q.lo.x, b.lo.y < q.lo.y ? b.lo.y : q.lo.y}, {b.hi.x > q.hi.x ? b.hi.x : q.hi.x, b.hi.y > q.hi.y ? b.hi.y : q.hi.y}}; }
NAT("Hel.Geo.Aabb2.intersect(const ref Hel.Geo.Aabb2)const") { Box2 b = *B2(1), q = *B2(2); *B2(0) = (Box2){{b.lo.x > q.lo.x ? b.lo.x : q.lo.x, b.lo.y > q.lo.y ? b.lo.y : q.lo.y}, {b.hi.x < q.hi.x ? b.hi.x : q.hi.x, b.hi.y < q.hi.y ? b.hi.y : q.hi.y}}; }
NAT("Hel.Geo.Aabb2.left()const") RF(B2(1)->lo.x)
NAT("Hel.Geo.Aabb2.right()const") RF(B2(1)->hi.x)
NAT("Hel.Geo.Aabb2.top()const") RF(B2(1)->hi.y)
NAT("Hel.Geo.Aabb2.width()const") RF(B2(1)->hi.x - B2(1)->lo.x)
NAT("Hel.Geo.Aabb3.isContains(const ref Hel.Vector3)const") { Box3 b = *B3(1); V3 p = *V(2); RI(p.x >= b.lo.x && p.x <= b.hi.x && p.y >= b.lo.y && p.y <= b.hi.y && p.z >= b.lo.z && p.z <= b.hi.z) }
NAT("Hel.Geo.Aabb3.opAdd(const ref Hel.Vector3)const") { Box3 b = *B3(1); V3 q = *V(2); *B3(0) = (Box3){{b.lo.x + q.x, b.lo.y + q.y, b.lo.z + q.z}, {b.hi.x + q.x, b.hi.y + q.y, b.hi.z + q.z}}; }
NAT("Hel.Geo.Aabb3.opSub(const ref Hel.Vector3)const") { Box3 b = *B3(1); V3 q = *V(2); *B3(0) = (Box3){{b.lo.x - q.x, b.lo.y - q.y, b.lo.z - q.z}, {b.hi.x - q.x, b.hi.y - q.y, b.hi.z - q.z}}; }
NAT("Hel.Geo.Aabb3.this(const ref Hel.Vector3)") { Box3 b = {*V(1), *V(1)}; *B3(0) = b; } NAT("Hel.Geo.Aabb3.mergeAssign(const ref Hel.Vector3)") { Box3 *b = B3(0); V3 p = *V(1); if (p.x < b->lo.x) b->lo.x = p.x; if (p.y < b->lo.y) b->lo.y = p.y; if (p.z < b->lo.z) b->lo.z = p.z; if (p.x > b->hi.x) b->hi.x = p.x; if (p.y > b->hi.y) b->hi.y = p.y; if (p.z > b->hi.z) b->hi.z = p.z; }
NAT("Hel.Geo.Aabb3.this(const ref Hel.Vector3,const ref Hel.Vector3)") { Box3 b = {*V(1), *V(2)}; *B3(0) = b; }
NAT("Hel.Geo.Aabb3.this(const ref Hel.Vector3,float,float,float)") { V3 c = *V(1); f32 w = a[2].f / 2, h = a[3].f / 2, d = a[4].f / 2; *B3(0) = (Box3){{c.x - w, c.y - h, c.z - d}, {c.x + w, c.y + h, c.z + d}}; }
/* matrices: 3 rows of 4 */
typedef struct { f32 m[3][4]; } M34; typedef struct { V3 v[3]; } Ax3;
NAT("Hel.Matrix34.CreateScale(const ref Hel.Vector3)") { V3 s; if (a[1].u >> 32) s = *V(1); else s = (V3){a[1].f, a[1].f, a[1].f}; *(M34 *)a[0].p = (M34){{{s.x}, {0, s.y}, {0, 0, s.z}}}; }
NAT("Hel.Matrix34.CreateTrans(const ref Hel.Vector3)") { V3 s = *V(1); *(M34 *)a[0].p = (M34){{{1, 0, 0, s.x}, {0, 1, 0, s.y}, {0, 0, 1, s.z}}}; }
NAT("Hel.Matrix34.opMul(const ref Hel.Matrix34)const") { M34 p = *(M34 *)a[1].p, q = *(M34 *)a[2].p, r; for (int i = 0; i < 3; i++) for (int j = 0; j < 4; j++) r.m[i][j] = p.m[i][0] * q.m[0][j] + p.m[i][1] * q.m[1][j] + p.m[i][2] * q.m[2][j] + (j == 3 ? p.m[i][3] : 0); *(M34 *)a[0].p = r; }
NAT("Hel.Matrix34.this(const ref Hel.Axis3,const ref Hel.Vector3)") { Ax3 x = *(Ax3 *)a[1].p; V3 q = *V(2); *(M34 *)a[0].p = (M34){{{x.v[2].x, x.v[1].x, x.v[0].x, q.x}, {x.v[2].y, x.v[1].y, x.v[0].y, q.y}, {x.v[2].z, x.v[1].z, x.v[0].z, q.z}}}; }      /* front, up, left (0xc21b8) */
static V3 cross1(V3 p, V3 q) { V3 r = {p.y * q.z - p.z * q.y, p.z * q.x - p.x * q.z, p.x * q.y - p.y * q.x}; f32 l = sq(r.x * r.x + r.y * r.y + r.z * r.z); return l > 0 ? (V3){r.x / l, r.y / l, r.z / l} : (V3){0, 0, 0}; }
/* (sa c12a0, c1564) front, up, left: the third one from the two named, then the second one square to the first */
NAT("Hel.Axis3.restructFrontLeft()") { Ax3 *x = a[0].p; x->v[1] = cross1(x->v[0], x->v[2]); x->v[2] = cross1(x->v[1], x->v[0]); } NAT("Hel.Axis3.restructLeftUp()") { Ax3 *x = a[0].p; x->v[0] = cross1(x->v[2], x->v[1]); x->v[1] = cross1(x->v[0], x->v[2]); }
static M34 m34_mul(M34 p, M34 q) { M34 r; for (int i = 0; i < 3; i++) for (int j = 0; j < 4; j++) r.m[i][j] = p.m[i][0] * q.m[0][j] + p.m[i][1] * q.m[1][j] + p.m[i][2] * q.m[2][j] + (j == 3 ? p.m[i][3] : 0); return r; }
static const M34 m34_one = {{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}}};
static M34 m34_inv(M34 p) { f32 (*m)[4] = p.m, d; M34 r; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { int k = (j + 1) % 3, l = (j + 2) % 3, u = (i + 1) % 3, v = (i + 2) % 3; r.m[i][j] = m[k][u] * m[l][v] - m[k][v] * m[l][u]; }
    d = m[0][0] * r.m[0][0] + m[0][1] * r.m[1][0] + m[0][2] * r.m[2][0]; if (d == 0) return m34_one; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r.m[i][j] /= d; for (int i = 0; i < 3; i++) r.m[i][3] = -(r.m[i][0] * m[0][3] + r.m[i][1] * m[1][3] + r.m[i][2] * m[2][3]); return r; }
#define MX(i) ((M34 *)a[i].p)
NAT("Hel.Matrix34.inverse()const") { M34 r = m34_inv(*MX(1)); *MX(0) = r; } NAT("Hel.Matrix34.inverseAssign()") { *MX(0) = m34_inv(*MX(0)); } NAT("Hel.Matrix34.setT(const ref Hel.Vector3)") { V3 q = *V(1); MX(0)->m[0][3] = q.x; MX(0)->m[1][3] = q.y; MX(0)->m[2][3] = q.z; }
NAT("Hel.Matrix34.t()const") { M34 *p = MX(1); V3 q = {p->m[0][3], p->m[1][3], p->m[2][3]}; *V(0) = q; } NAT("Hel.Matrix34.pos()const") { M34 *p = MX(1); V3 q = {p->m[0][3], p->m[1][3], p->m[2][3]}; *V(0) = q; }
NAT("Hel.Matrix34.dir()const") { M34 p = *MX(1); Ax3 x; for (int k = 0; k < 3; k++) { V3 q = {p.m[0][2 - k], p.m[1][2 - k], p.m[2][2 - k]}; f32 l = sq(q.x * q.x + q.y * q.y + q.z * q.z); if (l > 0) q.x /= l, q.y /= l, q.z /= l; x.v[k] = q; } *(Ax3 *)a[0].p = x; }      /* (sa c24a0) each made one long */
/* counters */
#define CT(i) ((Count *)a[i].p)
NAT("Hel.Util.FrameCounter.this(int)") { *CT(0) = (Count){0, a[1].i}; }
NAT("Hel.Util.FrameCounter.reset(int)") { *CT(0) = (Count){0, a[1].i}; }
NAT("Hel.Util.FrameCounter.reset()") { CT(0)->cur = 0; }
NAT("Hel.Util.FrameCounter.advance()") { if (CT(0)->cur < CT(0)->total) CT(0)->cur++; }
NAT("Hel.Util.FrameCounter.advanceTrigger()") { Count *c = CT(1); int g = c->cur < c->total; if (g) c->cur++; RI(g && c->cur >= c->total) }
NAT("Hel.Util.FrameCounter.isEnd()const") RI(CT(1)->cur >= CT(1)->total)
NAT("Hel.Util.FrameCounter.frame()const") RI(CT(1)->cur)
NAT("Hel.Util.FrameCounter.totalFrame()const") RI(CT(1)->total)
NAT("Hel.Util.FrameCounter.restFrame()const") RI(CT(1)->total - CT(1)->cur)
NAT("Hel.Util.FrameCounter.rateFrame()const") RF(CT(1)->total > 0 ? (f32)CT(1)->cur / CT(1)->total : 1)
NAT("Hel.Util.FrameCounter.invRateFrame()const") RF(CT(1)->total > 0 ? 1 - (f32)CT(1)->cur / CT(1)->total : 0)
NAT("Hel.Util.FrameCounter.toEnd()") { CT(0)->cur = CT(0)->total; }
NAT("Hel.Util.FrameCounter.toRestFrame(int)") { CT(0)->cur = CT(0)->total - a[1].i; }
/* lists: a header, then items of the size the type word names */
typedef struct { u8 *d; int n, cap, sz, ref; } Arr;
#define AR(i) ((Arr *)a[i].p)
static void grow(Arr *r, int n) { if (n <= r->cap) return; int c = r->cap ? r->cap * 2 : 8; if (c < n) c = n; u8 *d = vm_alloc(c * (r->sz ? r->sz : 8)); if (r->d) { m_cpy(d, r->d, r->n * r->sz); vm_free(r->d); } r->d = d; r->cap = c; }
static void set_item(Arr *r, int i, Reg v) { if (r->ref) m_cpy(r->d + i * r->sz, v.p, r->sz); else if (r->sz == 8) *(u64 *)(r->d + i * 8) = v.u; else *(u32 *)(r->d + i * r->sz) = v.w; }
NAT("Mint.Array.Generic()") { Arr *r = vm_alloc(sizeof *r); int k = a[1].u ? vm_item(a[1].w) : 0; r->ref = k != 0; r->sz = k ? k : 8; a[0].p = r; }   /* type word and size, or no type for plain values */
NAT("Mint.Array.Generic(int)") { Arr *r = vm_alloc(sizeof *r); int k = a[1].u ? vm_item(a[1].w) : 0; r->ref = k != 0; r->sz = k ? k : 8; a[0].p = r; }      /* the number is only how much room to begin with */
NAT("Mint.Array.count()const") RI(AR(1)->n)
NAT("Mint.Array.isEmpty()const") RI(!AR(1)->n)
NAT("Mint.Array.clear()") { AR(0)->n = 0; }
NAT("Mint.Array.add(register)") { Arr *r = AR(0); grow(r, r->n + 1); set_item(r, r->n++, a[1]); }
NAT("Mint.Array.insert(int,register)") { Arr *r = AR(0); int i = a[1].i; grow(r, r->n + 1); for (int k = r->n * r->sz - 1; k >= i * r->sz; k--) r->d[k + r->sz] = r->d[k]; r->n++; set_item(r, i, a[2]); }
NAT("Mint.Array.opIndexSet(int,register)") { Arr *r = AR(0); if (a[1].i < r->n) set_item(r, a[1].i, a[2]); }
static void at_index(Reg *a); NAT("Mint.Array.first()") { a[2].i = 0; at_index(a); } NAT("Mint.Array.remove(register)") { Arr *r = AR(0); u64 v = a[1].w; int w = r->sz >= 8 ? 8 : 4; if (w == 4) v = (u32)v; for (int i = 0; i < r->n; i++) { u64 x = w == 8 ? *(u64 *)(r->d + i * r->sz) : *(u32 *)(r->d + i * r->sz); if (x == v) { m_cpy(r->d + i * r->sz, r->d + (i + 1) * r->sz, (r->n - i - 1) * r->sz); r->n--; return; } } }
NAT("Mint.Array.last()") { int k = AR(1)->n - 1; a[2].i = k < 0 ? 0 : k; at_index(a); } NAT("Mint.Array.opIndexGet(int)const") { at_index(a); } NAT("Mint.Array.opIndexGet(int)") { at_index(a); } static void at_index(Reg *a) { Arr *r = AR(1); int i = a[2].i; if ((u64)r < 0x10000 || (u64)r >> 47) { static int n; if (n++ < 20) vm_logf("not a list, asked by %s", vm_from); a[0].u = 0; vm_errors++; return; } if (i < 0 || i >= r->n) { vm_logf("list place %d of %d", i, r->n); a[0].u = 0; vm_errors++; return; } u8 *p = r->d + i * r->sz; if (r->ref) { if (a[0].p) m_cpy(a[0].p, p, r->sz); } else if (r->sz == 8) a[0].u = *(u64 *)p; else a[0].u = *(u32 *)p; }
NAT("Mint.Array.removeAtIndex(int)") { Arr *r = AR(0); int i = a[1].i; if (i < r->n) { m_cpy(r->d + i * r->sz, r->d + (i + 1) * r->sz, (r->n - i - 1) * r->sz); r->n--; } }
NONE("Mint.VM.MonitorEnter(object)") NONE("Mint.VM.MonitorExit(object)")
/* (sa d87e0, 170edc, table 39af70) in the arena everybody has less health at the higher levels */
NAT("Scn.Arena.Constant.MaxHitPointRate(Storage.Data.ScoreGame.DifficultyKind)") { static const f32 rate[4] = {0.8f, 0.8f, 0.8f, 0.7f}; int k = a[1].i - 4; a[0].u = 0; a[0].f = k >= 0 && k < 4 ? rate[k] : 1; }
NAT("Mint.FixedString.readPtr()const") { a[0] = a[1]; }
/* a text of at most 160 letters held in the script's own place (sa 138278 to 13874c): the names of Kirby's animations and scripts for an ability are chosen by how they begin (Hero.ModelDescUtil) */
static int s_begins(const char *a, const char *b) { while (*b) if (*a++ != *b++) return 0; return 1; }
static void s_part(char *d, const char *q, int from, int n) { int len = s_len(q); if (from < 0) from = 0; if (from > len) from = len; if (n < 0 || n > len - from) n = len - from; if (n > 159) n = 159; for (int i = 0; i < n; i++) d[i] = q[from + i]; d[n] = 0; }
#define FS(n) NAT("Mint.FixedString." n)
FS("this(string)") { if (a[1].p) s_part(a[0].p, a[1].p, 0, 159); else *(char *)a[0].p = 0; } FS("length()const") RI(s_len(a[1].p))
FS("startsWith(const ref Mint.FixedString)const") RI(s_begins(a[1].p, a[2].p)) FS("startsWith(string)const") RI(s_begins(a[1].p, a[2].p))
FS("endsWith(const ref Mint.FixedString)const") { int x = s_len(a[1].p), y = s_len(a[2].p); a[0].u = x >= y && s_begins((char *)a[1].p + x - y, a[2].p); } FS("endsWith(string)const") { int x = s_len(a[1].p), y = s_len(a[2].p); a[0].u = x >= y && s_begins((char *)a[1].p + x - y, a[2].p); }
FS("opEquals(const ref Mint.FixedString)const") RI(s_eq(a[1].p, a[2].p)) FS("opEquals(string)const") RI(s_eq(a[1].p, a[2].p))
static int s_find(const char *q, const char *w) { for (int i = 0; q[i]; i++) if (s_begins(q + i, w)) return i; return -1; }
FS("find(string)const") RI(s_find(a[1].p, a[2].p)) FS("find(const ref Mint.FixedString)const") RI(s_find(a[1].p, a[2].p))
FS("substr(int)const") { s_part(a[0].p, a[1].p, a[2].i, -1); } FS("substr(int,int)const") { s_part(a[0].p, a[1].p, a[2].i, a[3].i); } FS("append(string)") { char *d = a[0].p; int n = s_len(d); const char *q = a[1].p; while (q && *q && n < 159) d[n++] = *q++; d[n] = 0; }
/* (sa 27355c) a negative count, or one past the end: the rest of the text */
NAT("Util.StringUtil.Substr(string,int,int)") { char *d = a[0].p; const char *q = a[1].p; int from = a[2].i, n = a[3].i, len = q ? s_len(q) : 0; if (n < 0 || len - from < n) n = len - from; if (n > 127) n = 127; for (int i = 0; i < n; i++) d[i] = q[from + i]; d[n > 0 ? n : 0] = 0; }
NAT("Mint.FixedString.FromFormat(string,...)") { char *d = a[0].p; const char *q = a[1].p; int n = 0, k = 2; for (; *q && n < 127; q++) { if (*q != '%') { d[n++] = *q; continue; } if (!*++q) break; if (*q == 's') { const char *w = a[k++].p; while (w && *w && n < 127) d[n++] = *w++; } else { while ((*q >= '0' && *q <= '9') || *q == '.') q++; int v = a[k++].i, g = 0; char b[12]; if (v < 0) { d[n++] = '-'; v = -v; } do b[g++] = '0' + v % 10; while (v /= 10); while (g && n < 127) d[n++] = b[--g]; } } d[n] = 0; }
NAT("Util.Decimal.this(int)") { *(f32 *)a[0].p = (f32)a[1].i; }
NAT("Util.Decimal.opMul(float)const") { *(f32 *)a[0].p = *(f32 *)a[1].p * a[2].f; }
/* random */
NAT("Scn.Step.Core.Random.rand(int)") RI(a[2].i > 0 ? rnd() % a[2].w : 0)
NAT("Scn.Step.Core.Random.rand(int,int)") RI(a[2].i + (i32)(a[3].i > a[2].i ? rnd() % (u32)(a[3].i - a[2].i) : 0))   /* the second number itself is never drawn */
NAT("Scn.Step.Core.Random.randAF()") RF(rnf())
NAT("Scn.Step.Core.Random.randNF()") RF(rnf() * 2 - 1)
NAT("Scn.Step.Core.Random.randF(float,float)") RF(a[2].f + (a[3].f - a[2].f) * rnf())
NAT("Scn.Step.Core.Random.randBool(float)") RI(rnf() < a[2].f)

/* parts of an object */
#define P(n) SELF("Scn.Step.Chara.Obj." n)
P("angryCtrl()") P("basePosCtrl()") P("bodyCollStateCtrl()") P("bodyRadiusCtrl()") P("bossHandicapCtrl()") P("brainCtrl()") P("captureAttacker()") P("captureReceiver()") P("damageEffectCtrl()") P("damageInfoCtrl()") P("deadEffectCtrl()") P("effect()") P("footState()") P("groundChecker()") P("guardCtrl()") P("helperAICtrl()") P("hitPoint()") P("hitStop()") P("itemPopCtrl()") P("kibidangoTarget()") P("location()") P("mapColl()") P("model()") P("move()") P("nururiCtrl()") P("objColl()") P("objCollReactor()") P("ogenGeneratedObj()") P("proc()") P("pursuitCtrl()") P("scriptTrigger()") P("shadow()") P("signalCtrl()") P("soundBGM()") P("soundSE()") P("stateChanger()") P("stateChecker()") P("target()") P("vacuumReceiver()") P("worldCage()") P("attackInfoCtrl()const") P("custom()")
#define H(n) SELF("Scn.Step.Hero.Obj." n)
H("commonParam()") H("dead()") H("demoCtrl()") H("effect()") H("footState()") H("gimmickReactCtrl()") H("hitStop()") H("invincible()") H("itemCatcher()") H("location()") H("mapColl()") H("model()") H("move()") H("playerNumberCtrl()") H("seCtrl()") H("soundBGM()") H("soundSE()") H("stateChanger()") H("stateChecker()") H("subAnimCtrl()") H("target()") H("twinkleStarChecker()") H("worldCage()")
#define M(n) SELF("Scn.Step.CharaUtil.Model." n)
M("anim()") M("billboardWalkCtrl()") M("model()") M("scaleCtrl()") M("script()") M("shake()") M("rotCtrl()")
SELF("Scn.Step.Hero.Model.anim()") SELF("Scn.Step.Hero.Model.rotCtrl()") SELF("Scn.Step.Hero.Model.script()") SELF("Scn.Step.Hero.SoundSE.normal()") SELF("Scn.Step.Hero.SoundSE.voice()") SELF("Scn.Step.Hero.Target.modelTarget()") SELF("Scn.Step.Hero.Target.moveTarget()") SELF("Scn.Step.Hero.Effect.normal()") SELF("Scn.Step.Hero.StateChecker.demo()")
SELF("Scn.Step.Chara.SoundSE.voice()") SELF("Scn.Step.Chara.SoundSE.nonStop()") SELF("Scn.Step.Chara.SoundSE.normal()") SELF("Scn.Step.Chara.SoundSE.state()") SELF("GObj.Model.g3dModel()") SELF("Scn.Step.Chara.ObjColl.bodyColl()") SELF("Scn.Step.Chara.ObjColl.owner()") SELF("Scn.Step.OColl.Owner.centerSpot()") SELF("Scn.Step.OColl.BodyColl.attack()") SELF("Scn.Step.OColl.BodyColl.hit()") SELF("Scn.Step.Chara.StateChecker.vacuumedState()") SELF("Scn.Step.OGen.GeneratedObj.generator()")
NAT("Scn.Step.Chara.Obj.comp()") { a[0].p = &W; } H("captureReceiver()") NAT("Scn.Step.Hero.Obj.comp()") { a[0].p = &W; }
NAT("Scn.Step.Chara.Obj.random()") { a[0].p = &W; } NAT("Scn.Step.Hero.Obj.random()") { a[0].p = &W; }
#define G(n) NAT(n) { a[0].p = &W; }
#define GC(n) G("Scn.Step.Component." n)
GC("areaOperation()") GC("arenaManager()") GC("cameraManager()") GC("charaManager()") GC("contextAccessor()const") GC("decorationManager()") GC("g3dScene()") GC("gimmickManagerHolder()") GC("helperGoManager()") GC("heroManager()") GC("infoManager()") GC("itemManager()") GC("mapBGMReq()") GC("mapLandManager()") GC("moveLimitManager()") GC("objStopManager()") GC("pauseCtrl()") GC("permEffect()") GC("permSoundSE()") GC("postEffectManager()") GC("pressDeadExecCtrl()") GC("sceneChanger()") GC("sfxManager()") GC("uiSystem()")
G("Scn.Step.Camera.Manager.filterCtrl()") G("Scn.Step.Camera.Manager.quakeCtrl()") G("Scn.Step.Camera.Manager.viewRectCtrl()") G("Scn.Step.Info.Manager.gameStatus()") G("Scn.Step.Info.GameStatus.bossPanel()") G("Scn.Step.Info.GameStatus.cinemaScope()") G("Scn.Step.Chara.Manager.finderSet()") G("Scn.Step.Decor.Manager.impl()") G("Scn.Step.Decor.DecoManager.lightManager()") G("Scn.Step.Hero.Manager.demoManager()") G("Scn.Step.Hero.Manager.aiManager()") G("Scn.Step.Hero.Manager.gimmickReactSetting()") G("Scn.Step.Core.PermEffect.normal()") G("Scn.Step.PostEffect.Manager.dof()") G("Scn.Step.Core.G3DScene.halftone()") G("Scn.Step.Sfx.Manager.halftoneBg()") G("Scn.Step.Map.LandManager.native()") G("MColl.LandManager.moveGridManager()") G("Scn.Step.Arena.Manager.scoreManager()") G("Scn.Step.Camera.Filter.comp()")

NAT("Scn.Step.Chara.Obj.kind()const") RI(O(1)->kind) NAT("Scn.Step.Chara.Obj.variation()const") RI(O(1)->variation) NAT("Scn.Step.Chara.Obj.modelKind()const") RI(O(1)->model_kind) NAT("Scn.Step.Chara.Obj.category()const") RI(O(1)->category)
static int has(const char *s, const char *w); NAT("Scn.Step.Chara.Obj.isDead()const") RI(O(1)->dying || (O(1)->hp <= 0 && has(O(1)->type, "Whispywoods.Whispywoods")))      /* set by Obj.dead(), not by having no health: what is knocked away is not dead yet */
NAT("Scn.Step.Chara.Obj.dead()") { O(0)->dying = 1; }
static V3 mid(Obj *o) { return (V3){o->pos.x + o->center.x, o->pos.y + o->center.y, o->pos.z + o->center.z}; }
NAT("Scn.Step.Chara.Obj.targetPos()const") { *V(0) = O(1)->target_at; }
#define LOC(c) NAT(c ".pos()const") { *V(0) = O(1)->pos; } NAT(c ".prevPos()const") { *V(0) = O(1)->prev; } NAT(c ".centerPos()const") { *V(0) = mid(O(1)); } NAT(c ".setPos(const ref Hel.Vector3)") { O(0)->pos = *V(1); O(0)->placed = 1; }
LOC("GObj.Location") LOC("Scn.Step.Hero.Location")
NAT("GObj.Location.toCenter()const") { *V(0) = O(1)->center; } NAT("GObj.Location.setToCenter(const ref Hel.Vector3)") { O(0)->center = *V(1); }
NAT("Scn.Step.Chara.BasePosCtrl.pos()const") { *V(0) = O(1)->base; } NAT("Scn.Step.Chara.BasePosCtrl.setPos(const ref Hel.Vector3)") { O(0)->base = *V(1); }
NAT("GObj.Target.getSign()const") RF(O(1)->right ? 1.f : -1.f) NAT("GObj.Target.isRightDir()const") RI(O(1)->right) NAT("GObj.Target.setIsRightDir(bool)") { O(0)->right = a[1].w != 0; } NAT("GObj.Target.invert()") { O(0)->right ^= 1; }
/* movement */
/* as the engine does it: (top speed, acceleration, braking when over the top speed); every one of these also moves the object by its speed */
typedef struct { f32 max, a, dec; } Par;
NAT("GObj.MoveParamAccel.Create(float,float,float)") { *(Par *)a[0].p = (Par){a[1].f, a[2].f, a[3].f}; } NAT("GObj.MoveParamFall.Create(float,float,float)") { *(Par *)a[0].p = (Par){a[1].f, a[2].f, a[3].f}; }
NAT("GObj.MoveParamDecel.Create(float)") { *(Par *)a[0].p = (Par){a[1].f}; } NAT("GObj.MoveParamDecel.Zero()") { *(Par *)a[0].p = (Par){0}; }
static f32 to(f32 v, f32 g, f32 k) { return v < g ? (v + k > g ? g : v + k) : (v - k < g ? g : v - k); }
static void fall(Obj *o, Par p) { f32 lim = -p.max; o->vel.y = o->vel.y >= lim ? (o->vel.y - p.a < lim ? lim : o->vel.y - p.a) : to(o->vel.y, lim, p.dec); }
static void go(Obj *o) { o->pos.x += o->vel.x; o->pos.y += o->vel.y; o->pos.z += o->vel.z; }
static void accel(Obj *o, int right, Par p) { f32 v = o->vel.x, s = v < 0 ? -v : v; if (s > p.max) { s = s - p.dec < p.max ? p.max : s - p.dec; v = v < 0 ? -s : s; } v += right ? p.a : -p.a; if (s <= p.max) v = v > p.max ? p.max : v < -p.max ? -p.max : v; o->vel.x = v; }
/* engine 62630: faster than max loses dec (never below max); not yet at max, or going the other way, gains a along the wanted direction (as it is
   handed over, not made one long); if it then goes with the direction it is held to max */
static void vlen(V3 *v, f32 to_) { f32 s = sq(v->x * v->x + v->y * v->y + v->z * v->z); if (s > 0) { s = to_ / s; v->x *= s; v->y *= s; v->z *= s; } }
#define SQ3(v) ((v).x * (v).x + (v).y * (v).y + (v).z * (v).z)
#define DOT3(p, q) ((p).x * (q).x + (p).y * (q).y + (p).z * (q).z)
NAT("GObj.Move.accel(const ref Hel.Vector3,const ref GObj.MoveParamAccel)") { Obj *o = O(0); V3 d = *V(1), v = o->vel; Par p = *(Par *)a[2].p;
    if (SQ3(v) > p.max * p.max) { f32 l = sq(SQ3(v)) - p.dec; vlen(&v, l < p.max ? p.max : l); }
    if (DOT3(v, d) < 0 || SQ3(v) < p.max * p.max) { v.x += d.x * p.a; v.y += d.y * p.a; v.z += d.z * p.a; if (DOT3(v, d) >= 0 && SQ3(v) > p.max * p.max) vlen(&v, p.max); }
    o->vel = v; go(o); }
/* engine 62838: only the part along the wanted direction is made faster, what goes across it loses its own braking */
NAT("GObj.Move.accel(const ref Hel.Vector3,const ref GObj.MoveParamAccel,const ref GObj.MoveParamDecel)") { Obj *o = O(0); V3 d = *V(1), v = o->vel; Par p = *(Par *)a[2].p; f32 k = *(f32 *)a[3].p, w = SQ3(d) > 0 ? DOT3(v, d) / SQ3(d) : 0; V3 al = {d.x * w, d.y * w, d.z * w}, ac = {v.x - al.x, v.y - al.y, v.z - al.z};
    if (SQ3(al) > p.max * p.max) { f32 l = sq(SQ3(al)) - p.dec; vlen(&al, l < p.max ? p.max : l); }
    if (DOT3(al, d) < 0 || SQ3(al) < p.max * p.max) { al.x += d.x * p.a; al.y += d.y * p.a; al.z += d.z * p.a; if (DOT3(al, d) >= 0 && SQ3(al) > p.max * p.max) vlen(&al, p.max); }
    if (SQ3(ac) > k * k) vlen(&ac, sq(SQ3(ac)) - k); else ac = (V3){0, 0, 0}; o->vel = (V3){al.x + ac.x, al.y + ac.y, al.z + ac.z}; go(o); }
NAT("GObj.Move.velocity()const") { *V(0) = O(1)->vel; } NAT("GObj.Move.setVelocity(const ref Hel.Vector3)") { O(0)->vel = *V(1); } NAT("GObj.Move.resetVelocity()") { O(0)->vel = NOP3; } NAT("GObj.Move.setSpeedV(float)") { O(0)->vel.y = a[1].f; }
NAT("GObj.Move.setSpeedH(float)") { O(0)->vel.x = a[1].f; } NAT("GObj.Move.inertia()") { Obj *o = O(0); o->pos.x += o->vel.x; o->pos.y += o->vel.y; o->pos.z += o->vel.z; } NAT("#9849263f") { O(0)->vel.y = 0; } NAT("#c3c86cb0") { O(0)->vel.z = a[1].f; }
NAT("GObj.Move.airDecelFall(const ref GObj.MoveParamDecel,const ref GObj.MoveParamFall)") { Obj *o = O(0); o->vel.x = to(o->vel.x, 0, *(f32 *)a[1].p); fall(o, *(Par *)a[2].p); go(o); }
NAT("GObj.Move.airAccelFall(bool,const ref GObj.MoveParamAccel,const ref GObj.MoveParamFall)") { Obj *o = O(0); accel(o, a[1].w != 0, *(Par *)a[2].p); fall(o, *(Par *)a[3].p); go(o); }
NAT("GObj.Move.groundAccel(bool,const ref GObj.MoveParamAccel)") { accel(O(0), a[1].w != 0, *(Par *)a[2].p); go(O(0)); }
NAT("GObj.FootState.isAir()const") RI(O(1)->air) NAT("GObj.FootState.isGround()const") RI(!O(1)->air) NAT("GObj.FootState.setAir()") { O(0)->air = 1; }
NAT("#8825297c") { O(0)->air = 0; } NAT("GObj.FootState.setGround()") { O(0)->air = 0; }
NAT("Scn.Step.Chara.MapColl.result()") { int *r = a[0].p; Obj *o = O(1); r[0] = o->land; r[1] = o->wall; r[2] = o->right; } NAT("Scn.Step.Hero.MapColl.result()") { int *r = a[0].p; r[0] = !O(1)->air; r[1] = O(1)->wall; r[2] = O(1)->right; }
NAT("Scn.Step.CharaUtil.MapCollResult.isHit()const") RI(((int *)a[1].p)[0] | ((int *)a[1].p)[1]) NAT("Scn.Step.CharaUtil.MapCollResult.isHitFloor()const") RI(((int *)a[1].p)[0]) NAT("Scn.Step.CharaUtil.MapCollResult.isHitWall()const") RI(((int *)a[1].p)[1])
NAT("Scn.Step.Chara.MapColl.radius()const") RF(O(1)->radius) NAT("Scn.Step.Chara.MapColl.setRadius(float)") { O(0)->radius = a[1].f; } NAT("Scn.Step.Chara.MapColl.setIsValid(bool)") { O(0)->use_map = a[1].w; }
NAT("Scn.Step.Chara.BodyRadiusCtrl.setBaseRadius(float)") { O(0)->radius = a[1].f; }
NAT("Scn.Step.CharaUtil.GroundChecker.floorPos()const") { Obj *o = O(1); *V(0) = (V3){o->pos.x, W.ground, o->pos.z}; }
 
/* sa 1b39cc: the picture, less the hero's own margins on the sides and at the top (Scn.Step.Hero.BodySizeSetting gives 0.8 and 1.2) */
NAT("Scn.Step.Hero.WorldCage.calcLimitRect()const") { *B2(0) = W.view; B2(0)->lo.x += CAGE_SIDE; B2(0)->hi.x -= CAGE_SIDE; B2(0)->hi.y -= CAGE_TOP; }
/* states and scripts */
#define STATE_SET { Obj *o = O(0); int n = vm_size(a[1].p); if (n > 1024) n = 1024; cp(o->next, a[1].p, 128); m_cpy(o->sbuf[o->cur ^ 1], a[2].p, n); o->has_next = 1; }
NAT("Scn.Step.CharaUtil.StateChanger.setNextState(string,register)") STATE_SET
NAT("Scn.Step.CharaUtil.Custom.setObj(string,object)") { cp(O(0)->custom_cls, a[1].p, 128); O(0)->custom = a[2].p; } NAT("Scn.Step.CharaUtil.Custom.obj()const") { a[0].p = O(1)->custom; }
static void run_named(Obj *o, Fiber **f, const char *cls, const char *fn) { if (!*f) *f = vm_alloc(sizeof(Fiber)); Fn *g = vm_fn(cls, fn); (*f)->live = 0; if (!g) { if (cls[0]) vm_logf("no script %s . %s (%d)", cls, fn, o->script); return; } Reg r = {.p = o}; vm_start(*f, g, 1, &r); (*f)->owner = o; }
static void end_script(Obj *o) { if (o->sf) o->sf->live = 0; }
/* the engine runs a script's first part inside start() itself (sa 653a0, its last jump to 12e220). Here it waits for the object's turn in the same frame, but for a state that begins because of a hit (answer): that one asks at once how long the animation is that the script has begun */
static int start_now;
/* the effects of a script, for all who are no players. While one still runs and is broken off, by clear() or by a new one, the effects of animAbort() are gone at once (sa 6585c -> 198c88 -> 18cc90); when a new one starts,
   those of anim(), anim2() and animAbort() are left where they are and let go (198b44 -> 18cc3c) */
static void fx_script_off(Obj *o); static void fx_script_new(Obj *o);
NAT("GObj.Script.start(int)") { Obj *o = O(0); int i = a[1].i; if (i < 0 || i >= NSCRIPT) return; if (!o->hero) fx_script_off(o), fx_script_new(o); o->script = i; char c[128], fn[64]; const char *arg = o->hero ? "(Scn.Step.Hero.Obj)" : "(Scn.Step.Chara.Obj)";
    if (o->scr[i][0]) { cp(c, o->scr[i], 128); int k = s_len(c); while (k && c[k] != '.') k--; cat(fn, c + k + 1, arg, 64); c[k] = 0; if (!vm_cls(c)) { char w[128]; cat(w, o->type, ".", 128); cat(w, w, c, 128); cp(c, w, 128); } }
    else { char e[128]; cat(e, o->type, ".AnimScriptKind", 128); const char *nme = vm_enum(e, i); if (nme && s_eq(nme, "CommonMAX")) nme = 0; if (!nme) nme = vm_enum("Scn.Step.Chara.Common.AnimScriptKind", i); cat(c, o->type, ".AnimScript", 128); cat(c, c, nme ? nme : "?", 128); if (!vm_cls(c)) { cat(c, "Scn.Step.Chara.Common.AnimScript", nme ? nme : "?", 128); } cat(fn, "Exec", arg, 64); }   /* unless named otherwise: AnimScript + the list's own name */
    run_named(o, &o->sf, c, fn); o->sf_new = 1; if (o->sf && t == o->sf) t->live = 0; else if (start_now && o->sf && o->sf->live) { o->sf_new = 0; vm_run(o->sf); } }
NAT("GObj.Script.clear()") { if (!O(0)->hero) fx_script_off(O(0)); end_script(O(0)); } NAT("GObj.Script.isEnd()const") RI(!O(1)->sf || !O(1)->sf->live) NAT("GObj.Script.currentScriptIndex()const") RI(O(1)->script)
NAT("GObj.ScriptTrigger.get(int)const") RI(O(1)->trig[a[2].w & 15]) NAT("GObj.ScriptTrigger.set(int)") { O(0)->trig[a[1].w & 15] = 1; }
NAT("Scn.Step.Chara.BrainCtrl.restart()") { O(0)->brain_new = 1; }      /* from its beginning, at its next turn: the brain itself asks for this */
NAT("Scn.Step.Chara.BrainCtrl.setIsValid(bool)") { O(0)->brain_on = a[1].w != 0; }
/* animation */
typedef struct { char path[96], name[48]; f32 len; int loop; } AnimInfo; static AnimInfo ai[1200]; static int nai;
void sa_anims(const char *s, int n) { const char *e = s + n; while (s < e && nai < 1200) { AnimInfo *q = &ai[nai]; int k = 0; while (s < e && *s != '\t') { if (k < 95) q->path[k++] = *s; s++; } q->path[k] = 0; s++; k = 0; while (s < e && *s != '\t') { if (k < 47) q->name[k++] = *s; s++; } q->name[k] = 0; s++; f32 v = 0; while (s < e && *s >= '0' && *s <= '9') v = v * 10 + *s++ - '0'; q->len = v; s++; q->loop = s < e && *s == '1'; while (s < e && *s != '\n') s++; s++; nai++; } }
extern const char *vm_enum(const char *cls, int v);
static void look(Obj *o) { char c[128]; cat(c, o->type, ".AnimKind", 128); const char *nme = vm_enum(c, o->anim); if (o->anim >= 0 && o->anim < 48 && o->aname[o->anim][0]) nme = o->aname[o->anim]; { int f = o->anim >= 0 && o->anim < 48 ? o->ares[o->anim] : 0; o->apath = f && f < 3 && o->an_res[f] ? o->an_res[f] : o->anim_path[0] ? o->anim_path : o->model_path; } o->anim_len = 1; o->anim_loop = 0; cp(o->anim_name, nme, 64); if (!nme) return; AnimInfo *any = 0; for (int i = 0; i < nai; i++) if (s_eq(ai[i].name, nme) && (!o->anim_path[0] || s_eq(ai[i].path, o->apath) || s_eq(ai[i].path, o->model_path))) { any = &ai[i]; break; } if (any) { o->anim_len = any->len; o->anim_loop = any->loop; } else vm_logf("animation length not known: %s %s", o->apath, nme); }
static void hero_look(Obj *o);
/* sa 3bb68 -> 5e8d4 -> 33564 -> 27cf8: when an animation gives way to another, the effects it started by itself are told to fade (their emitters stop; what is already in the air stays) */
static void anim_effects_end(Obj *o);
static void play(Obj *o, int k, f32 blend) { if (!o->hero && o->nplay) anim_effects_end(o); cp(o->was_anim, o->anim_name, 64); o->was_frame = o->frame; o->anim_age = 0; o->blend = blend; o->nplay++; o->anim = k; o->frame = 0; o->anim_end = 0; o->looped = 0; o->rate = 1; if (!o->hero) look(o); else hero_look(o); }
NAT("GObj.Anim.play(int,int)") { play(O(0), a[1].i, 0); O(0)->anim_loop = a[2].i == 1; } NAT("GObj.Anim.play(int)") { play(O(0), a[1].i, 0); } NAT("GObj.Anim.play(int,float)") { play(O(0), a[1].i, NOBLEND a[2].f); }
NAT("GObj.Anim.currentAnimName()const") { a[0].p = O(1)->anim_name; } NAT("GObj.Anim.frame(int)const") RF(a[2].i == 2 ? O(1)->eye2.frame : a[2].i ? O(1)->eye.frame : O(1)->frame) NAT("GObj.Anim.totalFrame(int)const") RI(a[2].i == 2 ? O(1)->eye2.len : a[2].i ? O(1)->eye.len : O(1)->anim_len) NAT("GObj.Anim.changeAnimMode(int,Util.AnimMode)") { Obj *o = O(0); int on = a[2].i == 1; if (a[1].i == 2) o->eye2.loop = on; else if (!a[1].i) o->anim_loop = on; else if (on) vm_logf("a part animation is to go round: %s", o->type); }
NAT("GObj.Anim.currentAnimEntryIndex()const") RI(O(1)->anim) NAT("GObj.Anim.frame()const") RF(O(1)->frame) NAT("GObj.Anim.totalFrame()const") RI(O(1)->anim_len) NAT("GObj.Anim.frameRate()const") RF(O(1)->rate)
NAT("GObj.Anim.setFrame(float)") { O(0)->frame = a[1].f; O(0)->anim_end = 0; }      /* kept as it is, also below nothing (sa 27190c) */ NAT("GObj.Anim.setFrameToTail()") { Obj *o = O(0); if (o->anim_len > 0) o->frame = (f32)o->anim_len; } NAT("GObj.Anim.setFrameRate(float)") { O(0)->rate = a[1].f; } NAT("GObj.Anim.isAnimEnd()const") RI(O(1)->anim_end) NAT("GObj.Anim.isAnimEnd(int)const") RI(a[2].i == 2 ? !O(1)->eye2.on || O(1)->eye2.end : a[2].i ? !O(1)->eye.on || O(1)->eye.end : O(1)->anim_end) NAT("GObj.Anim.isLooped()const") RI(O(1)->looped)
NONE("GObj.Anim.updateFrame()") NAT("GObj.Model.setTimeRate(float)") { O(0)->rate = a[1].f; }
static int has(const char *s, const char *w);
/* model */
NAT("Scn.Step.CharaUtil.ModelRotCtrlSet.rotD()") { a[0].p = &O(1)->rd; } NAT("Scn.Step.CharaUtil.ModelRotCtrlSet.rotH()") { a[0].p = &O(1)->rh; } NAT("Scn.Step.CharaUtil.ModelRotCtrlSet.rotHAfter()") { a[0].p = &O(1)->rha; } NAT("Scn.Step.CharaUtil.ModelRotCtrlSet.rotVAfter()") { a[0].p = &O(1)->rva; } NAT("Scn.Step.CharaUtil.ModelRotCtrlSet.rotDAfter()") { a[0].p = &O(1)->rda; } NAT("Scn.Step.CharaUtil.ModelRotCtrlSet.rotV()") { a[0].p = &O(1)->rv; }
#define RT(i) ((Rot *)a[i].p)
/* a turning angle, as Star Allies' own code has it (sa 63898..63bd0): it goes a tenth of the way to its goal each frame; the goal of the one about the up
   axis (rotH) counts to the side the object faces (sign), and stands at 50 degrees unless a script says otherwise (sa 1ac1f8, 1ac398, 1acfc4) */
static f32 half(f32 d) { while (d > PI) d -= 2 * PI; while (d <= -PI) d += 2 * PI; return d; }
static void rot_new(Obj *o) { Rot *r[4] = {&o->rh, &o->rv, &o->rd, &o->rha}; for (int i = 0; i < 4; i++) *r[i] = (Rot){o, .1f, 0, 0, .1f, 0, 1, 0}; o->rh.sign = o->right ? 1.f : -1.f; o->rh.target = o->rh.target0 = 50 * PI / 180; o->rh.cur = o->rh.target * o->rh.sign; }
NAT("GObj.RotCtrl2d.initRot(const ref Hel.Util.Angle)") { RT(0)->target = *(f32 *)a[1].p; RT(0)->cur = RT(0)->target * RT(0)->sign; } NAT("GObj.RotCtrl2d.setRot(const ref Hel.Util.Angle)") { RT(0)->cur = *(f32 *)a[1].p * RT(0)->sign; } NAT("GObj.RotCtrl2d.setIntoTarget()") { RT(0)->cur = RT(0)->target * RT(0)->sign; }
NAT("GObj.RotCtrl2d.resetRot()") { RT(0)->target = RT(0)->target0; RT(0)->cur = RT(0)->target * RT(0)->sign; } NAT("GObj.RotCtrl2d.resetRotTarget()") { RT(0)->target = RT(0)->target0; } NAT("GObj.RotCtrl2d.setRotTarget(const ref Hel.Util.Angle)") { RT(0)->target = *(f32 *)a[1].p; } NAT("GObj.RotCtrl2d.setRotTargetDefault(const ref Hel.Util.Angle)") { RT(0)->target0 = *(f32 *)a[1].p; }
NAT("GObj.RotCtrl2d.rot()const") { *(f32 *)a[0].p = half(RT(1)->cur + RT(1)->off); } NAT("GObj.RotCtrl2d.rotTarget()const") { *(f32 *)a[0].p = RT(1)->target; } NAT("GObj.RotCtrl2d.rotTargetDefault()const") { *(f32 *)a[0].p = RT(1)->target0; } NAT("GObj.RotCtrl2d.signTarget()const") RF(RT(1)->sign) NAT("GObj.RotCtrl2d.setSignTarget(float)") { RT(0)->sign = a[1].f; } NAT("GObj.RotCtrl2d.setOffset(const ref Hel.Util.Angle)") { RT(0)->off = *(f32 *)a[1].p; }
NAT("GObj.RotCtrl2d.setRotIntpRate(float)") { RT(0)->rate = a[1].f; } NAT("GObj.RotCtrl2d.setRotIntpRateDefault(float)") { RT(0)->rate0 = a[1].f; } NAT("GObj.RotCtrl2d.resetRotIntpRate()") { RT(0)->rate = RT(0)->rate0; }
NAT("Scn.Step.CharaUtil.ModelScaleCtrl.setBaseScale(float)") { O(0)->scale_base = a[1].f; } NAT("Scn.Step.CharaUtil.ModelScaleCtrl.setModelScale(float)") { O(0)->scale_model = a[1].f; } NAT("Scn.Step.CharaUtil.ModelScaleCtrl.setScale(float)") { O(0)->scale = a[1].f; } NAT("Scn.Step.CharaUtil.ModelScaleCtrl.setStateScale(float)") { O(0)->scale_state = a[1].f; O(0)->st3 = (V3){0, 0, 0}; } NAT("Scn.Step.CharaUtil.ModelScaleCtrl.setStateScale(const ref Hel.Vector3)") { O(0)->scale_state = 1; O(0)->st3 = *V(1); } NAT("Scn.Step.CharaUtil.ModelScaleCtrl.restoreStateScaleByPrev()") { O(0)->scale_state = O(0)->st_was != 0 ? O(0)->st_was : 1; O(0)->st3 = O(0)->st3_was; } NAT("Scn.Step.CharaUtil.ModelScaleCtrl.baseScale()const") { f32 k = O(1)->scale_base; *V(0) = (V3){k, k, k}; } NAT("Scn.Step.CharaUtil.ModelScaleCtrl.modelScale()const") { f32 k = O(1)->scale_model; *V(0) = (V3){k, k, k}; } NAT("Scn.Step.CharaUtil.ModelScaleCtrl.scale()const") { Obj *o = O(1); f32 k = o->scale * o->scale_base * o->scale_model * o->scale_state; *V(0) = (V3){k, k, k}; }
NAT("Scn.Step.CharaUtil.Model.setIsModelVisible(bool)") { O(0)->visible = a[1].w; } NAT("Scn.Step.CharaUtil.Model.setViewOffset(const ref Hel.Vector3)") { O(0)->view_off = *V(1); } NAT("Scn.Step.CharaUtil.Model.viewOffset()const") { *V(0) = O(1)->view_off; }
NONE("Scn.Step.CharaUtil.Model.setGFXDefaultGroupKind(Scn.Step.Core.GFXGroupKind)") NONE("Scn.Step.CharaUtil.Model.setGFXGroupKind(Scn.Step.Core.GFXGroupKind)") NONE("Scn.Step.CharaUtil.Model.setIsCallUpdateWorldMatrixCustom(bool)") NONE("Scn.Step.CharaUtil.Model.updateWorldMtx()")
/* where a named bone is: filled in by the game from the drawn model; the test uses rest positions */
void (*sa_node)(Obj *o, int index, const char *name, V3 *out);
/* 16 bytes, like G3D.NodeRef in the game: his scripts copy exactly that much. The bone's name is kept as a number */
typedef struct { Obj *o; int i, w; } Node; _Static_assert(sizeof(Node) == 16, "G3D.NodeRef");
static const char *bone_n[128]; static int nbone; static int bone_w(const char *n) { if (!n) return 0; for (int k = 1; k <= nbone; k++) if (s_eq(bone_n[k], n)) return k; if (nbone >= 127) return 0; bone_n[++nbone] = n; return nbone; }
#define BONE(n) ((n).w > 0 && (n).w <= nbone ? bone_n[(n).w] : 0)
#include "fruit_curve.h"
NAT("GObj.Model.node(int)const") { *(Node *)a[0].p = (Node){O(1), a[2].i, 0}; } NAT("G3D.NodeRef.isValid()const") RI(((Node *)a[1].p)->o != 0) NAT("Scn.Step.CharaUtil.Model.node(uint)") { *(Node *)a[0].p = (Node){O(1), a[2].i, 0}; } NAT("Scn.Step.CharaUtil.Model.node(string)") { *(Node *)a[0].p = (Node){O(1), -1, bone_w(a[2].p)}; } SELF("Scn.Step.Hero.Model.model()") NAT("G3D.Model.nodeRoot()") { *(Node *)a[0].p = (Node){O(1), 0, 0}; } NAT("Scn.Step.CharaUtil.Model.nodeRoot()") { *(Node *)a[0].p = (Node){O(1), 0, 0}; }
static void eye2_play(Obj *o, int k, int node), eye2_step(Obj *o); static int node_at(Node n, V3 *out), node_mtx(Node n, M34 *out), nskel;
NAT("GObj.Anim.playSub(int,int,const ref G3D.NodeRef)") { Obj *o = O(0); if (a[1].i == 2) { eye2_play(o, a[2].i, ((Node *)a[3].p)->i); return; } char k[64]; f32 l = o->anim_len, f = o->frame; int an = o->anim, lp = o->anim_loop; cp(k, o->anim_name, 64); o->anim = a[2].i; look(o); cp(o->eye.name, o->anim_name, 64); o->eye.len = o->anim_len; o->anim = an; o->anim_len = l; o->anim_loop = lp; o->frame = f; cp(o->anim_name, k, 64); o->eye.on++; o->eye.end = 0; o->eye.frame = 0; o->eye.n = 1; o->eye.node[0] = ((Node *)a[3].p)->i; }
NAT("GObj.Anim.extraBindPartial(int,const ref G3D.NodeRef)") { Obj *o = O(0); if (o->eye.n < 8) o->eye.node[o->eye.n++] = ((Node *)a[2].p)->i; } NAT("GObj.Anim.subAnimClear(int)") { if (a[1].i == 2) O(0)->eye2.on = 0; else O(0)->eye.on = 0; } NAT("GObj.Anim.clear(int)") { if (a[1].i == 2) O(0)->eye2.on = 0; else if (a[1].i == 1) O(0)->eye.on = 0; }
NAT("G3D.NodeRef.worldScale()const") { Node n = *(Node *)a[1].p; M34 m; f32 k = n.o && !is_gm(n.o) ? n.o->scale * n.o->scale_base * n.o->scale_model * n.o->scale_state : 1; V3 s = {k, k, k}; if (nskel && node_mtx(n, &m)) { f32 *z = &s.x; for (int j = 0; j < 3; j++) z[j] = sq(m.m[0][j] * m.m[0][j] + m.m[1][j] * m.m[1][j] + m.m[2][j] * m.m[2][j]); } *V(0) = s; }
NAT("G3D.NodeRef.worldTrans()const") { Node n = *(Node *)a[1].p; V3 p = n.o->pos; { if (node_at(n, V(0))) return; } if (n.o->kind == 10) { p.x += n.o->right ? 2 : -2; p.y += 3.5f; } if (n.i == 1 && has(n.o->type, "BurstFruitVine")) p.y -= n.o->nscale[0].x != 0 ? n.o->nscale[0].y : 1; if (sa_node) sa_node(n.o, n.i, BONE(n), &p); if (n.o->bone_on && n.i > 0 && n.i < 9) for (int k = 1; k <= n.i; k++) p.x += n.o->bone_t[k].x, p.y += n.o->bone_t[k].y, p.z += n.o->bone_t[k].z; *V(0) = p; }
/* bones his scripts stretch: he grows by the scale of bone 1 when he is angry, vines and hanging fruit get longer by bone 0 */
static int hero_gear(Obj *o);
static V3 *nscale(Node *n) { static V3 one; int i = n->i < 0 || n->i > 1 ? -1 : n->i; if (i < 0) { one = (V3){1, 1, 1}; return &one; } V3 *s = &n->o->nscale[i]; if (s->x == 0) *s = (V3){1, 1, 1}; return s; }
/* where a point of a hero's picture is as a whole, and the name of the point before it: his picture knows (friend.c) */
static int (*sa_world)(Obj *o, const char *name, M34 *out); static const char *(*sa_before)(Obj *o, const char *name); static int gear_rt(Node *n, const M34 *m);
void sa_turned(Obj *o, V3 e[3]);
NAT("G3D.NodeRef.worldRotate()const") { Node n = *(Node *)a[1].p; M34 r; m_set(&r, 0, 48); V3 e[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}; if (n.o) { if (node_mtx(n, &r)) for (int j = 0; j < 3; j++) { e[j] = (V3){r.m[0][j], r.m[1][j], r.m[2][j]}; f32 l = sq(SQ3(e[j])); if (l > 0) { e[j].x /= l; e[j].y /= l; e[j].z /= l; } } else sa_turned(n.o, e); } Ax3 x = {{e[2], e[1], e[0]}}; *(Ax3 *)a[0].p = x; }      /* front, up, left */
NAT("G3D.NodeRef.worldMtx()const") { Node n = *(Node *)a[1].p; M34 r; m_set(&r, 0, 48); if (nskel && n.o && node_mtx(n, &r)) { *MX(0) = r; return; } if (n.o && n.o->hero | hero_gear(n.o)) { if (!sa_world || !sa_world(n.o, BONE(n), &r)) { r = m34_one; r.m[0][3] = n.o->pos.x; r.m[1][3] = n.o->pos.y; r.m[2][3] = n.o->pos.z; } } *MX(0) = r; }
NAT("G3D.NodeRef.parent()const") { Node n = *(Node *)a[1].p, r; m_set(&r, 0, sizeof r); if (n.o && n.o->hero | hero_gear(n.o)) { const char *b = sa_before ? sa_before(n.o, BONE(n)) : 0; r = (Node){n.o, -1, b ? bone_w(b) : 0}; } *(Node *)a[0].p = r; }
NAT("G3D.NodeRef.editorSetRTMtx(const ref Hel.Matrix34)const") { gear_rt(a[0].p, a[1].p); }
NAT("G3D.NodeRef.editorReset()") { if (!gear_rt(a[0].p, 0)) *nscale(a[0].p) = (V3){1, 1, 1}; } NONE("G3D.NodeRef.editorSetCalculateTypeToReplace()const") NAT("G3D.NodeRef.editorSetScale(const ref Hel.Vector3)const") { *nscale(a[0].p) = *V(1); } NAT("G3D.NodeRef.localScale()const") { Node *n = a[1].p; *V(0) = *nscale(n); if (BONE(*n) && s_eq(BONE(*n), "ScaleL") && s_eq(n->o->anim_name, "PreExplosion")) { f32 t = n->o->frame, s = fruit_scale[t < 0 ? 0 : t > 95 ? 95 : (int)t]; *V(0) = (V3){s, s, s}; } }
/* materials: the setting is passed on by name */
typedef struct { Obj *o; const char *mat; } Mat; _Static_assert(sizeof(Mat) == 16, "G3D.MaterialRef"); static struct { const char *m, *p; Obj *o; f32 v; V3 w; int vec; } mv[64]; static int nmv;
NAT("G3D.Model.materialFind(string)") { *(Mat *)a[0].p = (Mat){O(1), a[2].p}; } NAT("G3D.MaterialRef.isValid()const") RI(((Mat *)a[1].p)->mat != 0)
static V3 mat_first(Obj *o, const char *m, const char *p); static int mat_has(Obj *o, const char *m, const char *p); static void mat_param(Reg *a); NAT("G3D.MaterialRef.shaderParamFind(string)const") { Mat m = *(Mat *)a[1].p; if (!m.mat || !mat_has(m.o, m.mat, a[2].p)) { ((u64 *)a[0].p)[0] = 0; return; } mat_param(a); }
NAT("G3D.MaterialRef.shaderParam(string)const") { mat_param(a); } static void mat_param(Reg *a) { Mat m = *(Mat *)a[1].p; ((Mat *)a[0].p)->o = m.o; int i; for (i = 0; i < nmv; i++) if (mv[i].o && mv[i].o == m.o && s_eq(mv[i].m, m.mat) && s_eq(mv[i].p, a[2].p)) break; if (i == nmv) { for (i = 0; i < nmv && mv[i].o; i++) ; if (i == 64) { *(u64 *)a[0].p = 0; return; } if (i == nmv) nmv++; mv[i].o = m.o; mv[i].m = m.mat; mv[i].p = a[2].p; mv[i].v = 0; mv[i].w = mat_first(m.o, m.mat, a[2].p); mv[i].vec = 0; } *(u64 *)a[0].p = i + 1; }
NAT("G3D.ShaderParamRef.isValid()const") RI(*(u64 *)a[1].p != 0) NAT("G3D.ShaderParamRef.getFloat()const") RF(mv[(*(u64 *)a[1].p - 1) & 63].v) NAT("G3D.ShaderParamRef.getVector3()const") { *V(0) = mv[(*(u64 *)a[1].p - 1) & 63].w; } NAT("G3D.ShaderParamRef.set(const ref Hel.Vector3)") { int i = (*(u64 *)a[0].p - 1) & 63; mv[i].w = *V(1); mv[i].vec = 2; } NAT("G3D.ShaderParamRef.set(float)") { int i = (*(u64 *)a[0].p - 1) & 63; mv[i].v = a[1].f; if (!mv[i].vec) mv[i].vec = 1; }
/* the second place for an animation on some bones */
static void eye2_play(Obj *o, int k, int node) { char w[64]; f32 l = o->anim_len, f = o->frame; int an = o->anim, lp = o->anim_loop; cp(w, o->anim_name, 64); o->anim = k; look(o); cp(o->eye2.name, o->anim_name, 64); o->eye2.len = o->anim_len; o->eye2.loop = o->anim_loop; o->anim = an; o->anim_len = l; o->anim_loop = lp; o->frame = f; cp(o->anim_name, w, 64); o->eye2.on++; o->eye2.end = 0; o->eye2.frame = 0; o->eye2.rate = 1; o->eye2.n = 1; o->eye2.node[0] = node; }
static void eye2_step(Obj *o) { if (!o->eye2.on || o->eye2.end) return; o->eye2.frame += o->eye2.rate; if (o->eye2.frame < o->eye2.len) return; if (o->eye2.loop && o->eye2.len > 0) o->eye2.frame -= o->eye2.len; else o->eye2.frame = o->eye2.len, o->eye2.end = 1; }
NAT("GObj.Anim.setFrameRate(int,float)") { Obj *o = O(0); if (a[1].i == 2) o->eye2.rate = a[2].f; else if (a[1].i == 1) o->eye_rate = a[2].f; else o->rate = a[2].f; }
/* a part of his model switched off by name (his jump into the second half takes R_LeafSideM away) */
static void mesh_show(Obj *o, const char *n, int on) { int free_ = -1; for (int i = 0; i < 4; i++) { if (o->no_mesh[i] && s_eq(o->no_mesh[i], n)) { if (on) o->no_mesh[i] = 0; else return; } if (!o->no_mesh[i] && free_ < 0) free_ = i; } if (!on) { if (free_ < 0) vm_logf("too many hidden parts: %s", n); else o->no_mesh[free_] = n; } }
NAT("G3D.Model.meshFind(string)") { *(Mat *)a[0].p = (Mat){O(1), a[2].p}; } NAT("G3D.Model.mesh(string)") { *(Mat *)a[0].p = (Mat){O(1), a[2].p}; } NAT("G3D.MeshRef.isValid()const") RI(((Mat *)a[1].p)->mat != 0)
NAT("G3D.MeshRef.setIsVisible(bool)const") { Mat *m = a[0].p; if (m->o) { mesh_show(m->o, m->mat, a[1].i & 1); vm_logf("%s: part %s %s", m->o->type + 15, m->mat, a[1].i & 1 ? "shown" : "hidden"); } }
/* the i-th material value the scripts have set for this one: its name, or 0 at the end */
const char *sa_material(Obj *o, int i, f32 *v) { for (int k = 0; k < nmv; k++) if (mv[k].o == o && i-- == 0) { *v = mv[k].v; return mv[k].p; } return 0; }
/* the same with colours: what = 0 nothing set yet, 1 a number, 2 three numbers */
const char *sa_material2(Obj *o, int i, f32 *v, V3 *w, int *what) { for (int k = 0; k < nmv; k++) if (mv[k].o == o && i-- == 0) { *v = mv[k].v; *w = mv[k].w; *what = mv[k].vec; return mv[k].p; } return 0; }
static void mat_forget(Obj *o) { for (int k = 0; k < nmv; k++) if (mv[k].o == o) { mv[k].o = 0; mv[k].m = mv[k].p = 0; mv[k].v = 0; } }
/* health and collision */
static int is_corpse(void *p); NAT("GObj.HitPoint.getMax()const") { *(f32 *)a[0].p = (f32)O(1)->hp_max; } NAT("GObj.HitPoint.isMinLimit()const") RI(O(1)->hp_min > 0 && O(1)->hp <= O(1)->hp_min) NAT("GObj.HitPoint.isDead()const") RI(is_corpse(a[1].p) ? *(int *)a[1].p <= 0 : O(1)->hp <= 0) NAT("GObj.HitPoint.set(int)") { O(0)->hp = a[1].i; } NAT("GObj.HitPoint.resetMinLimit()") { O(0)->hp_min = 0; } NAT("GObj.HitPoint.setMinLimit(int)") { O(0)->hp_min = a[1].i; } NAT("GObj.HitPoint.get()const") { *(f32 *)a[0].p = (f32)O(1)->hp; } NAT("Util.Decimal.integerPart()const") RI((int)*(f32 *)a[1].p)

NAT("Scn.Step.OColl.BodyColl.clearNode()") { Obj *o = O(0); o->root.n = o->hit[0].n = o->atk[0].n = 0; o->no_body = 1; } /* 246934: the first part of what can be hit and the first part of what hurts, both */
/* which of a player's abilities an ability of the step scenes is (engine 26ca5c and its table) */
NAT("Storage.Data.StepAbilityKindUtil.ToKirbyAbilityKind(int)") { static const u8 k[] = {2, 3, 4, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15, 17, 18, 19, 20, 21, 22, 23, 24, 26, 27, 31}; int i = a[1].i; RI(i < 32 ? i : i < 56 ? k[i - 32] : 1) }
NAT("GObj.Target.getFront()const") { *V(0) = (V3){O(1)->right ? 1.f : -1.f, 0, 0}; } NAT("OColl.AttackData.setBlowAngle(const ref Hel.Util.Angle)") { Branch *b = a[0].p; b->angle = *(f32 *)a[1].p; b->angle_r = 0; }
NONE("Scn.Step.Hero.VibrationCtrl.stop()") SELF("Scn.Step.Hero.Obj.hid()") SELF("Scn.Step.Hero.HID.vibrationCtrl()") SELF("Scn.Step.OColl.Attack.owner()")
NAT("Scn.Step.Core.AreaOperation.intersectedPointWithWaterfallBlockingArea(const ref Hel.Vector3,const ref Hel.Vector2,bool)const") { *(V2 *)a[0].p = (V2){0, 0}; }      /* none of these rooms has a waterfall */
NAT("Hel.Geo.Aabb3.opAdd(const ref Hel.Geo.Aabb3)const") { Box3 p = *B3(1), q = *B3(2); *B3(0) = (Box3){{p.lo.x + q.lo.x, p.lo.y + q.lo.y, p.lo.z + q.lo.z}, {p.hi.x + q.hi.x, p.hi.y + q.hi.y, p.hi.z + q.hi.z}}; } NONE("OColl.CenterSpot.setOffset(const ref Hel.Vector3)") /* a controller's shaking; the middle a blow is said to come from (Deluxe's own flinch goes by the carrier) */
NAT("Scn.Step.OColl.Hit.isActive()const") RI(O(1)->body_hits) NAT("Scn.Step.OColl.Attack.isActive()const") RI(O(1)->body_attacks) NAT("Scn.Step.OColl.Hit.clearNode()") { O(0)->hit[0].n = 0; } NAT("Scn.Step.OColl.Hit.setIsActive(bool)") { O(0)->body_hits = a[1].w; } NAT("Scn.Step.OColl.Attack.setIsActive(bool)") { O(0)->body_attacks = a[1].w; }
NAT("OColl.NodeRecipe.Create(const ref Hel.Geo.Aabb3)") { *B3(0) = *B3(1); } NAT("Hel.Geo.Circle2.this(const ref Hel.Vector2,float)") { f32 *q = a[0].p, r = a[2].f; V2 p = *(V2 *)a[1].p; q[0] = p.x; q[1] = p.y; q[2] = r; } NAT("Hel.Geo.Circle2.radius()const") RF(((f32 *)a[1].p)[2]) NAT("Hel.Geo.Circle2.center()const") { *(V2 *)a[0].p = *(V2 *)a[1].p; }
/* a circle: the box around it, with its depth the wrong way round as the mark */
NAT("OColl.NodeRecipe.Create(const ref Hel.Geo.Circle2,float,float)") { f32 *q = a[1].p, x = q[0], y = q[1], r = q[2], z0 = a[2].f, z1 = a[3].f; *B3(0) = (Box3){{x - r, y - r, z0 > z1 ? z0 : z1 + 1e-4f}, {x + r, y + r, z0 > z1 ? z1 : z0}}; }
/* a shape with corners (the soda beam): its corners are kept aside, the box around it goes on with their number as its near side */
typedef struct { int n, pad; V2 v[8]; } Poly; static Poly polys[64]; static int npoly;
NAT("OColl.Polygon2.addVertex(const ref Hel.Vector2)") { Poly *p = a[0].p; if (p->n >= 0 && p->n < 8) p->v[p->n++] = *(V2 *)a[1].p; else vm_logf("polygon: a ninth corner"); }
NAT("OColl.Polygon2.count()const") RI(((Poly *)a[1].p)->n) NAT("OColl.Polygon2.vertex(int)const") { *(V2 *)a[0].p = ((Poly *)a[1].p)->v[a[2].w & 7]; }
NAT("OColl.NodeRecipe.Create(const ref OColl.Polygon2,float,float)") { Poly *p = a[1].p; int k = npoly++ & 63; polys[k] = *p; Box3 b = {{1e9f, 1e9f, 1e6f + k}, {-1e9f, -1e9f, a[3].f}}; for (int i = 0; i < p->n && i < 8; i++) { V2 q = p->v[i]; if (q.x < b.lo.x) b.lo.x = q.x; if (q.x > b.hi.x) b.hi.x = q.x; if (q.y < b.lo.y) b.lo.y = q.y; if (q.y > b.hi.y) b.hi.y = q.y; } *B3(0) = b; }
static void add_poly(Branch *b, Box3 *q);
static void add_box(Branch *b, Box3 *q) { if (q->lo.z >= 1e6f) { add_poly(b, q); return; } if (b->n < 8) { int i = b->n++; b->poly &= ~(1 << i); b->hang[i].on = 0; b->box[i] = *q; b->round &= ~(1 << i); if (q->lo.z > q->hi.z) b->round |= 1 << i, b->box[i].lo.z = q->hi.z, b->box[i].hi.z = q->lo.z; } b->active = 1; }
static void add_poly(Branch *b, Box3 *q) { Poly *p = &polys[(int)(q->lo.z - 1e6f) & 63]; Box3 r = *q; r.lo.z = -1; r.hi.z = 1; int i = b->n; add_box(b, &r); if (i < 8) { b->poly |= 1 << i; b->nquad = p->n; for (int k = 0; k < p->n && k < 8; k++) b->quad[k] = p->v[k]; } }
/* how near a point (from the middle the shape is measured from) is to it: 0 inside */
f32 poly_near(Branch *b, f32 x, f32 y) { int n = b->nquad, pos = 0, neg = 0; f32 best = 1e18f; for (int i = 0; i < n; i++) { V2 p = b->quad[i], q = b->quad[(i + 1) % n]; f32 ex = q.x - p.x, ey = q.y - p.y, wx = x - p.x, wy = y - p.y, c = ex * wy - ey * wx, l = ex * ex + ey * ey, t = l > 0 ? (wx * ex + wy * ey) / l : 0; if (c > 0) pos = 1; if (c < 0) neg = 1; if (t < 0) t = 0; if (t > 1) t = 1; wx -= ex * t; wy -= ey * t; l = wx * wx + wy * wy; if (l < best) best = l; } return pos && neg ? sq(best) : 0; }
static int is_gm(void *); static V3 *const no3 = &(V3){0, 0, 0};
#include "bones.c"

NAT("Scn.Step.OColl.BodyColl.addNode(const ref OColl.NodeRecipe)") { add_box(&O(0)->root, a[1].p); O(0)->no_body = 0; }
NAT("Scn.Step.OColl.Attack.clearNodeAll()") { for (int i = 0; i < 8; i++) O(0)->atk[i].n = 0; } NAT("Scn.Step.OColl.Attack.attackDataRoot()") { a[0].p = &O(1)->root; } NAT("Scn.Step.OColl.Attack.attackDataRootDefault()") { a[0].p = &O(1)->root; } NAT("Scn.Step.OColl.Attack.resetAttackDataToDefault()") { for (int i = 0; i < 8; i++) O(0)->atk[i].break_lv = 0; } NAT("Scn.Step.OColl.Attack.resetBranchAttackData()") { for (int i = 0; i < 8; i++) O(0)->atk[i].break_lv = 0; }
NAT("Scn.Step.OColl.Attack.branch(int)") { *(Branch **)a[0].p = &O(1)->atk[a[2].w & 7]; } NAT("Scn.Step.OColl.Hit.branch(int)") { *(Branch **)a[0].p = &O(1)->hit[a[2].w & 7]; O(1)->hit[a[2].w & 7].is_hit = 1; }
#define BR(i) (*(Branch **)a[i].p)
NAT("Scn.Step.OColl.AttackBranchProxy.addNode(const ref OColl.NodeRecipe,const ref G3D.NodeRef)") { box_node(BR(0), a[1].p, *(Node *)a[2].p, *no3); } NAT("Scn.Step.OColl.AttackBranchProxy.addNode(const ref OColl.NodeRecipe,const ref G3D.NodeRef,const ref Hel.Vector3)") { box_node(BR(0), a[1].p, *(Node *)a[2].p, *V(3)); }
NAT("Scn.Step.OColl.AttackBranchProxy.addNodeIgnoreZPos(const ref OColl.NodeRecipe,const ref G3D.NodeRef)") { box_node(BR(0), a[1].p, *(Node *)a[2].p, *no3); } NAT("Scn.Step.OColl.HitBranchProxy.addNode(const ref OColl.NodeRecipe,const ref G3D.NodeRef)") { box_node(BR(0), a[1].p, *(Node *)a[2].p, *no3); } NAT("Scn.Step.OColl.HitBranchProxy.addNode(const ref OColl.NodeRecipe,const ref G3D.NodeRef,const ref Hel.Vector3)") { box_node(BR(0), a[1].p, *(Node *)a[2].p, *V(3)); }
NAT("Scn.Step.OColl.BodyColl.addNode(const ref OColl.NodeRecipe,const ref G3D.NodeRef)") { box_node(&O(0)->root, a[1].p, *(Node *)a[2].p, *no3); O(0)->no_body = 0; } NAT("Scn.Step.OColl.AttackBranchProxy.addNode(const ref OColl.NodeRecipe,GObj.Location)") { Branch *b = BR(0); int i = b->n; box_node(b, a[1].p, (Node){O(2), 0, 0}, *no3); if (i < 8) b->hang[i].on = 2; }
NAT("Scn.Step.OColl.AttackBranchProxy.addNode(const ref OColl.NodeRecipe)") { add_box(BR(0), a[1].p); } NAT("Scn.Step.OColl.AttackBranchProxy.clearNode()") { BR(0)->n = 0; } NAT("Scn.Step.OColl.AttackBranchProxy.attackData()") { a[0].p = BR(1); }
NAT("Scn.Step.OColl.HitBranchProxy.addNode(const ref OColl.NodeRecipe)") { add_box(BR(0), a[1].p); } NAT("Scn.Step.OColl.HitBranchProxy.clearNode()") { BR(0)->n = 0; } NAT("Scn.Step.OColl.HitBranchProxy.hitData()") { a[0].p = BR(1); }
#define BD ((Branch *)a[0].p)
NAT("OColl.AttackData.setPower(int)") { BD->power = a[1].i; } NAT("OColl.AttackData.setBlowSpeed(float)") { BD->blow_speed = a[1].f; } NAT("OColl.AttackData.setBlowType(int)") { BD->blow_type = a[1].i; } NAT("OColl.AttackData.setBlowDuration(int)") { BD->blow_frames = a[1].i; } NAT("OColl.AttackData.setElement(uint)") { BD->elem = a[1].i; }
NONE("OColl.AttackData.setDenudeLv(int)") NAT("OColl.AttackData.setEffectType(int)") { BD->effect = a[1].i + 1; } NONE("OColl.AttackData.setGuardBreakRate(float)") NAT("OColl.AttackData.setInvincibleBreakLv(int)") { BD->break_lv = a[1].i; } NONE("OColl.HitData.setDoNotRecordToAttackResult(bool)") /* which attacks reach it: (element AND mask) compared with a value; ElementCmpOp 0 always, 1 equal, 2 not equal, 3 never */ NAT("OColl.HitData.setElement(int,uint,uint)") { Branch *b = a[0].p; b->e_op = a[1].i; b->e_mask = a[2].w; b->e_value = a[3].w; } NAT("OColl.HitData.setResistLv(int)") { BD->resist = a[1].i; } NONE("OColl.CenterSpot.setIsIgnoringRoot(bool)")
NAT("Scn.Step.Chara.ObjCollReactor.setCustomEntryPointOnAttack(string)") { cp(O(0)->on_atk, a[1].p, 128); } NAT("Scn.Step.Chara.ObjCollReactor.setCustomEntryPointOnDamage(string)") { cp(O(0)->on_dmg, a[1].p, 128); } NONE("Scn.Step.Chara.ObjCollReactor.setIsPopCopySourceFromTinkleDamage(bool)") NAT("Scn.Step.Chara.ObjCollReactor.isUseHitEffect()const") RI(!O(1)->no_burst) NAT("Scn.Step.Chara.ObjCollReactor.setIsUseHitEffect(bool)") { O(0)->no_burst = !a[1].w; } NAT("Scn.Step.Chara.ObjCollReactor.isAbleToChangeStateDamage()const") RI(!O(1)->no_change) NAT("Scn.Step.Chara.ObjCollReactor.setIsAbleToChangeStateDamage(bool)") { O(0)->no_change = !a[1].w; }
NAT("GObj.HitStop.setStop(int)") { O(0)->hitstop = a[1].i; } NAT("Scn.Step.CharaUtil.HitStop.setStop(int)") { O(0)->hitstop = a[1].i; } NAT("Scn.Step.CharaUtil.HitStop.resetStop()") { O(0)->hitstop = 0; }
/* no signal is -1: 0 is a signal of its own (the vine dies on it, the tear ends) */
NAT("Scn.Step.CharaUtil.SignalCtrl.get()const") RI(O(1)->signal) NAT("Scn.Step.CharaUtil.SignalCtrl.isValid()const") RI(O(1)->signal != 0xffffffffu) NAT("Scn.Step.CharaUtil.SignalCtrl.clear()") { O(0)->signal = 0xffffffffu; } NAT("Scn.Step.CharaUtil.SignalCtrl.set(uint)") { O(0)->signal = a[1].w; }
NAT("Scn.Step.Chara.AngryCtrl.isAngry()const") RI(O(1)->angry > 0) NAT("Scn.Step.Chara.AngryCtrl.angryLevel()const") RI(O(1)->angry) NAT("Scn.Step.Chara.AngryCtrl.angryHitPointRate(int)const") { a[0].f = a[2].w < 6 ? O(1)->angry_rate[a[2].w] : 0; } NAT("Scn.Step.Chara.AngryCtrl.angryHitPointRateNext()const") { Obj *o = O(1); a[0].f = o->angry >= o->angry_max ? 0 : o->angry_rate[o->angry + 1]; } NAT("Scn.Step.Chara.AngryCtrl.setAngrySetting(int,float,string)") { Obj *o = O(0); int k = a[1].i; if (k < 0 || k > 5) return; if (o->angry_max < k) o->angry_max = k; o->angry_rate[k] = a[2].f; cp(o->angry_fn[k], a[3].p, 96); vm_logf("anger setting %d %f %s", a[1].i, (double)a[2].f, a[3].p); }
/* pointers to objects */
typedef struct { Obj *o; u64 id; } Ptr;
#define PTR(c) NAT(c ".isValid()const") { Ptr *p = a[1].p; RI(p->o && p->o->live && (u64)p->o->id == p->id) } NAT(c ".obj()const") { Ptr *p = a[1].p; a[0].p = p->o; } NAT(c ".this(Scn.Step.Chara.Obj)") { *(Ptr *)a[0].p = (Ptr){O(1), O(1)->id}; } NAT(c ".this(Scn.Step.Hero.Obj)") { *(Ptr *)a[0].p = (Ptr){O(1), O(1)->id}; }
PTR("Scn.Step.Chara.ObjPtr") PTR("Scn.Step.Hero.ObjPtr") PTR("Scn.Step.Item.ObjPtr")
static void hp_ptr(Reg *a, int i) { *(Ptr *)a[0].p = i < nhero && heroes[i].live ? (Ptr){&heroes[i], heroes[i].id} : (Ptr){0}; }
NAT("Scn.Step.Hero.Manager.mainObj()const") { hp_ptr(a, 0); } NAT("Scn.Step.Hero.Manager.obj(int)const") { hp_ptr(a, a[2].i); } NAT("Scn.Step.Hero.Manager.objFromPlayerNo(int)const") { hp_ptr(a, a[2].i); } NAT("Scn.Step.Hero.Manager.count()const") RI(nhero) NAT("Scn.Step.Hero.Manager.playerCountMax()const") RI(4)
NAT("Scn.Step.Hero.Obj.index()const") RI(O(1) - heroes) NAT("Scn.Step.Hero.Obj.isMainPlayer()const") RI(O(1) == heroes) NAT("Scn.Step.Hero.Dead.isDead()const") RI(O(1)->hp <= 0)
/* finding and making objects */
int dbg;
static int root_no(Obj *o); static u32 fset; static int nth_cat, nth_root; static int nth(int kind, int var, int i, Obj **out) { int n = 0; for (int k = 0; k < 96; k++) { Obj *o = &pool_o[k]; if (o->live && !o->dying && (o->sets & fset) && (kind < 0 || o->kind == kind) && (var < 0 || o->variation == var) && (!nth_cat || !o->category || o->category == nth_cat) && (!nth_root || root_no(o) == nth_root - 1)) { if (n == i && out) *out = o; n++; } } nth_cat = nth_root = 0; return n; }
typedef struct { int cat; } Find; static Find finder[32];
static int nth_in(int cat_, int kind, int var, int i, Obj **out) { nth_cat = cat_; return nth(kind, var, i, out); }
#define PTR0(o) *(Ptr *)a[0].p = (o) ? (Ptr){(o), (o)->id} : (Ptr){0}
NAT("Scn.Step.Chara.Finder.findObjFromKindOCollOwnerRootId(int,int,int)") { Obj *o = 0; fset = 1u << ((Find *)a[1].p)->cat; nth_root = a[4].i + 1; nth_in(a[2].i, a[3].i, -1, 0, &o); PTR0(o); }
static struct Found { Obj *o[32]; int n; } found; static void found_fill(int cat_, int kind, int root) { found.n = 0; Obj *o; for (int i = 0; i < 32; i++) { o = 0; nth_cat = cat_; nth_root = root; nth(kind, -1, i, &o); if (!o) break; found.o[found.n++] = o; } }
NAT("Scn.Step.Chara.Finder.searchFromOCollOwnerRootId(int)") { int k = a[2].i + 1; fset = 1u << ((Find *)a[1].p)->cat; found_fill(0, -1, k); a[0].p = &found; } NAT("Scn.Step.Chara.Finder.searchFromKind(int,int)") { int c = a[2].i, k = a[3].i; fset = 1u << ((Find *)a[1].p)->cat; found_fill(c, k, 0); a[0].p = &found; } NAT("Scn.Step.Chara.Finder.searchFromKindOCollOwnerRootId(int,int,int)") { int c = a[2].i, k = a[3].i, r = a[4].i + 1; fset = 1u << ((Find *)a[1].p)->cat; found_fill(c, k, r); a[0].p = &found; }
NAT("Scn.Step.Chara.SearchResult.count()const") RI(((struct Found *)a[1].p)->n) NAT("Scn.Step.Chara.SearchResult.obj(int)") { struct Found *f = a[1].p; Obj *o = (u32)a[2].i < (u32)f->n ? f->o[a[2].i] : 0; PTR0(o); }
NAT("Scn.Step.Chara.FinderSet.finder(int)") { int k = a[2].i & 31; finder[k].cat = k; a[0].p = &finder[k]; } NONE("Scn.Step.Chara.Finder.opLock()") NONE("Scn.Step.Chara.Finder.opUnlock()") NAT("Scn.Step.Chara.Finder.add(Scn.Step.Chara.Obj)") { O(1)->sets |= 1u << ((Find *)a[0].p)->cat; }
NAT("Scn.Step.Chara.Finder.countObj()const") { fset = 1u << ((Find *)a[1].p)->cat; RI(nth(-1, -1, 0, 0)) } NAT("Scn.Step.Chara.Finder.countObjFromKind(int,int)const") { fset = 1u << ((Find *)a[1].p)->cat; RI(nth_in(a[2].i, a[3].i, -1, 0, 0)) } NAT("Scn.Step.Chara.Finder.countObjFromKindWithoutDamage(int,int)const") { fset = 1u << ((Find *)a[1].p)->cat; int n = 0; for (int k = 0; k < 96; k++) { Obj *o = &pool_o[k]; n += o->live && !o->dying && (o->sets & fset) && o->kind == a[3].i && !o->sflag[0].on; } RI(n) }
NAT("Scn.Step.Chara.Finder.objByIndex(int)") { Obj *o = 0; fset = 1u << ((Find *)a[1].p)->cat; nth(-1, -1, a[2].i, &o); *(Ptr *)a[0].p = o ? (Ptr){o, o->id} : (Ptr){0}; } NAT("Scn.Step.Chara.Finder.findObjFromKind(int,int)") { Obj *o = 0; fset = 1u << ((Find *)a[1].p)->cat; nth_in(a[2].i, a[3].i, -1, 0, &o); *(Ptr *)a[0].p = o ? (Ptr){o, o->id} : (Ptr){0}; } NAT("Scn.Step.Chara.Finder.findObjFromKindVariation(int,int,int)") { Obj *o = 0; fset = 1u << ((Find *)a[1].p)->cat; nth_in(a[2].i, a[3].i, a[4].i, 0, &o); *(Ptr *)a[0].p = o ? (Ptr){o, o->id} : (Ptr){0}; }
NAT("Scn.Step.Chara.Finder.deleteObjFromKind(int,int)") { for (int k = 0; k < 96; k++) if (pool_o[k].live && pool_o[k].category == a[1].i && pool_o[k].kind == a[2].i) pool_o[k].dying = 1; /* 18e7e4 compares both */ } NONE("Scn.Step.CharaUtil.Hid.Vibration.RequestAllYaml(Scn.Step.Component,string)") NONE("Scn.Step.CharaUtil.Hid.Vibration.void RequestAllYaml(Scn.Step.Component,string)")
/* the dark heart asks for the boss that made it: only Whispy makes one here (his kind is 10) */
SELF("#ec6c1ec3") NAT("#aebd1b89") { Obj *o = 0; for (int k = 0; k < 96 && !o; k++) if (pool_o[k].live && pool_o[k].kind == 10 && has(pool_o[k].type, "Whispywoods")) o = &pool_o[k]; *(Ptr *)a[0].p = o ? (Ptr){o, o->id} : (Ptr){0}; }
NAT("Scn.Step.Chara.Finder.deleteOutScreenObj()") { for (int k = 1; k < 96; k++) { Obj *o = &pool_o[k]; if (o->live && (o->pos.x < W.left - 1 || o->pos.x > W.right + 1)) o->dying = 1; } }
typedef struct { int cat, kind, var, x3, dir, x5; V3 parent, at, off; int pad[10]; int link; V3 target; } Desc;   /* link and target sit where the two named fields above say */
_Static_assert(__builtin_offsetof(Desc, link) == 100 - 12 + 12 && __builtin_offsetof(Desc, target) == 104, "layout");
NAT("Scn.Step.Chara.Desc.Create(int,int,int,int,int,int,const ref Hel.Vector3,const ref Hel.Vector3,const ref Hel.Vector3,const ref Scn.Step.OColl.OwnerPtr)") { Desc d = {a[1].i, a[2].i, a[3].i, a[4].i, a[5].i, a[6].i, *V(7), *V(8), *V(9)}; d.pad[0] = a[10].p ? *(int *)a[10].p : 0; *(Desc *)a[0].p = d; }
static int sp_level; /* whose it is: a player, or the player whose weapon makes another one. TeamNo 1 is the players' side */
static int sp_owner, sp_root, sp_parent, side_of(void *p), own_no(void *p); NAT("#79730504" /* OwnerPtr made from an owner, as the scripts call it */) { int k = own_no(a[1].p); *(int *)a[0].p = k; } NAT("Scn.Step.OColl.OwnerPtr.this(Scn.Step.OColl.Owner)") { int k = own_no(a[1].p); *(int *)a[0].p = k; } NAT("Scn.Step.OColl.Owner.teamNo()const") RI(side_of(a[1].p) ? 1 : 0)
static int sp_dir; Obj *sa_create(int cat, int kind, int var, int model, int right, V3 pos, V3 target);
NAT("Scn.Step.Chara.Manager.create(const ref Scn.Step.Chara.Desc)") { Desc d = *(Desc *)a[2].p; if (dbg) vm_logf("wanted object %d %d %d model %d dir %d", d.cat, d.kind, d.var, d.x3, d.dir); sp_level = d.x3; sp_root = d.pad[0] >> 8 & 255; sp_parent = d.pad[0] >> 16; d.pad[0] &= 255; sp_owner = d.pad[0]; sp_dir = d.dir; Obj *o = sa_create(d.cat, d.kind, d.var, d.link /* the model; d.x3 is the level */, d.dir == 3, d.pad[0] ? d.at : (V3){d.at.x + d.off.x, d.at.y + d.off.y, d.at.z + d.off.z}, d.target); sp_owner = sp_root = sp_parent = 0; if (o && d.pad[0]) o->vel = d.off;      /* a player's weapon: the third vector is the speed it starts with */ *(Ptr *)a[0].p = o ? (Ptr){o, o->id} : (Ptr){0}; }
/* set-up of an object */
#define SD(n) "Scn.Step.Chara.SettingData." n
NAT(SD("variation()const")) RI(O(1)->variation) NAT(SD("modelKind()const")) RI(O(1)->model_kind) NAT(SD("setHitPoint(int)")) { O(0)->hp = O(0)->hp_max = a[1].i; } NAT(SD("setMapCollRadius(float)")) { O(0)->radius = a[1].f; } NAT(SD("setCenterOffs(const ref Hel.Vector3)")) { O(0)->center = *V(1); } NAT(SD("setUseMapColl(bool)")) { O(0)->use_map = a[1].w; } NAT(SD("setUseShadow(bool)")) { O(0)->shadow = a[1].w; }
static void able_set(Obj *o, int k); static int able_get(Obj *o); NAT(SD("setAbilityKind(int)")) { O(0)->ability = a[1].i; able_set(O(0), a[1].i); } NAT("Scn.Step.Vacuum.Receiver.setAbilityKind(int)") { able_set(O(0), a[1].i); } NAT(SD("setCanCapture(bool)")) { O(0)->can_capture = O(0)->can_capture0 = a[1].w != 0; } NAT(SD("setDeadEffect(int)")) { O(0)->dead_fx = a[1].i; } NAT(SD("setDeadQuake(int)")) { O(0)->dead_quake = a[1].i; } NAT(SD("setDeadSound(const ref Snd.SeReqArg)")) { O(0)->dead_se = *(i32 *)a[1].p; } NONE(SD("setHelperAITargetWidth(float)")) NONE(SD("setIsCocoonMoving(bool)")) NONE(SD("setIsHelperAITarget(bool)")) NONE(SD("setIsHelperAITargetWeapon(bool)")) NAT(SD("setIsNururiReceiveValid(bool)")) { O(0)->nu.def[2] = O(0)->nu.on[2] = a[1].i & 1; } NAT(SD("setIsNururiSendValid(bool)")) { O(0)->nu.def[1] = O(0)->nu.on[1] = a[1].i & 1; } NAT(SD("setIsNururiValid(bool)")) { O(0)->nu.def[0] = O(0)->nu.on[0] = a[1].i & 1; } NONE(SD("setMapCollIsBaseCenterForce(bool)")) NONE(SD("setModelHeapSize(int)")) NAT(SD("setObjCollTeamNo(int)")) { O(0)->team = a[1].i; } NONE(SD("setUseAutoRequestCheckCallback(bool)")) NAT(SD("setVacuumResistLv(int)")) { O(0)->vac_res = a[1].i; }
/* Kirby's inhale: everything can be inhaled at once (resist level 0) unless its script says otherwise; 2 = not at all */
NAT("Scn.Step.Vacuum.Receiver.setResistLv(int)") { O(0)->vac_res = a[1].i; } NAT("Scn.Step.Vacuum.Receiver.setIsActive(bool)") { O(0)->vac_off = !a[1].w; } NAT("Scn.Step.Vacuum.Receiver.abilityKind()const") RI(has(vm_from, "SettingUtil") || has(vm_from, "KibidangoReact") ? able_get(O(1)) : 0)      /* only hearts ask for it here: what an inhaled thing gives is Deluxe's */ NONE("Scn.Step.Vacuum.Receiver.setDamageSource(const ref Util.Decimal)")
#define MD(n) "Scn.Step.CharaUtil.ModelDesc." n
NAT(MD("setModelPath(string)")) { cp(O(0)->model_path, a[1].p, 96); } NAT(MD("setNodeName(int,string)")) { if (a[1].w < 24) O(0)->nname[a[1].w] = a[2].p; } NONE(MD("setChildrenMaxNum(int)")) SELF("Scn.Step.Hero.Obj.temptedCtrl()") NONE("Scn.Step.Hero.TemptedCtrl.setIsTempted(bool)") /* no attack of these fights tempts a player: only the third executive's and the last boss's do */ ZERO("Scn.Step.Arena.Manager.isDifficultyLastBoss()const") NAT(MD("setAnimPathWithResFileIndex(string,int)")) { if (a[2].w < 3) O(0)->an_res[a[2].w] = a[1].p; } NAT(MD("setAnimPath(string)")) { cp(O(0)->anim_path, a[1].p, 96); } NAT(MD("setScriptDataEntry(int,string)")) { if (a[1].w < NSCRIPT) cp(O(0)->scr[a[1].w], a[2].p, 128); } NAT(MD("setAnimDataEntryWithResFileIndex(int,string,int)")) { if (a[1].w < 48) cp(O(0)->aname[a[1].w], a[2].p, 32), O(0)->ares[a[1].w] = (u8)a[3].w; } NAT("#7eb2a837") { if (a[1].w < 48) cp(O(0)->aname[a[1].w], a[2].p, 32); } NAT(MD("setModelEntryName(string)")) { cp(O(0)->entry, a[1].p, 32); } NAT(MD("setOneAnimSlotWorkMemSize(int)")) { O(0)->anim_mem = a[1].i; } NAT(MD("setSubAnimSlotNum(int)")) { O(0)->sub_slots = a[1].i; } NONE(MD("setUseNodeLocalMatrix(bool)"))
/* sound, effects, light, panel, camera: handed on as events */
NAT("Snd.SeReqArg.Create(uint)") { *(u32 *)a[0].p = a[1].w; } static int no_se; NAT("Scn.Step.CharaUtil.SoundSE.start(uint)") { if (no_se) { no_se = 0; return; } ev(EV_SE, O(0), a[1].i, 0, 0, O(0)->pos, 1); } NAT("Scn.Step.CharaUtil.SoundSE.start(const ref Snd.SeReqArg)") { ev(EV_SE, O(0), *(i32 *)a[1].p, 0, 0, O(0)->pos, 1); } NAT("Scn.Step.CharaUtil.SoundSE.setVolume(float)") { O(0)->se_less = 1 - a[1].f; } NAT("Scn.Step.CharaUtil.SoundSE.volume()const") RF(1 - O(1)->se_less)      /* of all that sounds from it; kept as what is missing from 1 */
NAT("Scn.Step.CharaUtil.SoundSE.stop()") { ev(EV_SE_STOP, O(0), 0, 0, 0, O(0)->pos, 1); } NAT("Scn.Step.Core.PermSoundSE.start(int)") { ev(EV_SE, 0, a[1].i, 1, 0, NOP3, 1); }
NAT("Scn.Step.CharaUtil.SoundBGM.start(uint,int)") { ev(EV_BGM, 0, a[1].i, a[2].i, 0, NOP3, 1); } NAT("Scn.Step.CharaUtil.SoundBGM.startWithFade(uint,int,const ref Snd.FadeFrame)") { ev(EV_BGM, 0, a[1].i, a[2].i, 0, NOP3, 1); } NAT("Snd.BgmRequestor.start(uint,int)") { ev(EV_BGM, 0, a[1].i, a[2].i, 0, NOP3, 1); } NAT("Scn.Step.CharaUtil.SoundBGM.setAreaBGMFadeOutVolume(float)") { ev(EV_BGM_FADE, 0, 0, 0, 0, NOP3, a[1].f); } NAT("Snd.BgmRequestor.setAreaBGMFadeOutVolume(float)") { ev(EV_BGM_FADE, 0, 0, 0, 0, NOP3, a[1].f); } NONE("Snd.FadeFrame.this(int,int)")
#define FXP(n, k) NAT("Scn.Step.Chara.Effect." n) { a[0].p = &O(1)->fx[k]; }
FXP("normal()", 0) FXP("state()", 1) FXP("body()", 2) FXP("general()", 3) FXP("anim()", 4) FXP("anim2()", 5) FXP("animAbort()", 6) FXP("normalNonStop()", 7) FXP("damageOneShot()", 8) FXP("damageDurative()", 9)
#define FX(i) ((Fx *)a[i].p)
/* effects: everything asked for, in order, for fx.c: the number, who asks, which of his four effect holders, on which node or where, turned how, how big */
typedef struct { int what, id, holder, node; Obj *o; const char *name; V3 at; f32 scale, axis[9]; int turned, loc; const char *set; int once; f32 col[2][4]; int tint; V3 off; void *tr; Obj *by; } FxReq;     /* what: 1 start, 2 stop, 3 vanish; node -2 = at a place, -1 = by name */
static FxReq fxq[128]; static int nfx;
static FxReq *fx_ask(int what, Fx *f, int id, V3 at, f32 sc) { if (nfx >= 128) nfx = 0; FxReq *q = &fxq[nfx++]; *q = (FxReq){what, id, f ? f->kind : 9, -2, f ? f->o : 0, 0, at, sc}; q->by = q->o;      /* by: whose holder it is, also when it is asked for on another thing (the parasol in his hand): o is only where */
    ev(what == 1 ? EV_EFFECT : EV_EFFECT_END, q->o, what == 1 ? id : what == 3, q->holder, 0, at, sc); return q; }
static void fx_turn(FxReq *q, const void *ax) { m_cpy(q->axis, ax, 36); q->turned = 1; }
static struct { int fx2, tint[2]; f32 col[2][2][4]; } burst[96];      /* DeadEffectCtrl: a second effect, and the colours of both */
static void fx_script_off(Obj *o) { if (!o->sf || !o->sf->live) return; FxReq *q = fx_ask(3, 0, 0, o->pos, 1); q->o = q->by = o; q->holder = 6; }
static void fx_script_new(Obj *o) { for (int k = 4; k < 7; k++) { FxReq *q = fx_ask(2, 0, 0, o->pos, 1); q->o = q->by = o; q->holder = k; q->once = 1; } }
static void fx_dead(Obj *o) { int i = (int)(o - pool_o), in = i >= 0 && i < 96; if (o->dead_fx > 0) { FxReq *q = fx_ask(1, 0, o->dead_fx, o->pos, o->dead_fxs > 0 ? o->dead_fxs : 1); q->o = 0; if (in && burst[i].tint[0]) q->holder = 11, q->tint = burst[i].tint[0], m_cpy(q->col, burst[i].col[0], 32); }
    if (in && burst[i].fx2 > 0) { FxReq *q = fx_ask(1, 0, burst[i].fx2, o->pos, 1); q->o = 0; q->holder = 12; q->tint = burst[i].tint[1]; m_cpy(q->col, burst[i].col[1], 32); } }     /* the burst when one of his things ends: stays when it is gone */
#define CE(sig) NAT("Scn.Step.CharaUtil.Effect." sig)
/* Eft.Transform (sa b1398 to b1498, made at 747aa4 in Deluxe): a place, a direction and a size that an effect asked for with requestT stands on and goes on reading. In memory the same in both games; kept as
   Deluxe needs it, its origin taken off. A player has three (1072ac, 1072c4, 1072dc: for his state, his script and his ability), a thing two (e1568, e1580) */
typedef struct { u64 self, list[3]; V3 pos; f32 axis[9]; V3 scale; i32 pad; } FxMove; _Static_assert(__builtin_offsetof(FxMove, pos) == 32 && __builtin_offsetof(FxMove, scale) == 80, "transform");
#define NMOVE (4 * 3 + 96 * 2)
#ifndef OX
#define OX 90.0f      /* as in star_whispy.c: where Deluxe's room begins in his */
#define OY 2.0f
#endif
static FxMove fx_moves[NMOVE]; static void move_put(FxMove *m, V3 p) { m->pos = (V3){p.x - OX, p.y - OY, p.z}; }
static void move_reset(FxMove *m) { static const f32 I[9] = {0, 0, 1, 0, 1, 0, 1, 0, 0}; move_put(m, (V3){0, 0, 0}); m_cpy(m->axis, I, 36); m->scale = (V3){1, 1, 1}; }
static void move_new(FxMove *m) { u64 l = (u64)m + 8; m_set(m, 0, sizeof *m); m->self = (u64)m; m->list[0] = m->list[1] = l; move_reset(m); }
static FxMove *move_of(int i) { FxMove *m = &fx_moves[i]; if (!m->self) move_new(m); return m; }
#define MV(i) ((FxMove *)a[i].p)
NAT("Eft.Transform.setPos(const ref Hel.Vector3)") { move_put(MV(0), *V(1)); } NAT("Eft.Transform.setDirPos(const ref Hel.Axis3,const ref Hel.Vector3)") { m_cpy(MV(0)->axis, a[1].p, 36); move_put(MV(0), *V(2)); }
NAT("Eft.Transform.setDirPosScale(const ref Hel.Axis3,const ref Hel.Vector3,const ref Hel.Vector3)") { m_cpy(MV(0)->axis, a[1].p, 36); move_put(MV(0), *V(2)); MV(0)->scale = *V(3); } NAT("Eft.Transform.reset()") { move_reset(MV(0)); }
#define CMV(n, k) NAT("Scn.Step.Chara.Effect." n) { int i = (int)(O(1) - pool_o); a[0].p = move_of(i >= 0 && i < 96 ? 12 + 2 * i + k : k); }
CMV("transform()", 0) CMV("transformState()", 1)
CE("requestT(int,Eft.Transform)") { FxReq *q = fx_ask(1, FX(0), a[1].i, FX(0)->o ? FX(0)->o->pos : NOP3, 1); q->tr = a[2].p; }
CE("requestP(int,const ref Hel.Vector3)") { fx_ask(1, FX(0), a[1].i, *V(2), 1); } CE("requestP(int,const ref Hel.Vector3,float)") { fx_ask(1, FX(0), a[1].i, *V(2), a[3].f); }
/* the same with a direction (eb308, eb320): the fighter's balls and his double kick begin with it */
CE("requestPD(int,const ref Hel.Vector3,const ref Hel.Axis3)") { FxReq *q = fx_ask(1, FX(0), a[1].i, *V(2), 1); fx_turn(q, a[3].p); } CE("requestPD(int,const ref Hel.Vector3,const ref Hel.Axis3,float)") { FxReq *q = fx_ask(1, FX(0), a[1].i, *V(2), a[4].f); fx_turn(q, a[3].p); }
/* at a thing's place, beside it by so much, turned so (1a3528, 1a35b4 and their like; fx.c adds the place itself, it must not be in here as well) */
#define FXL(sig, by, how_big, ax) CE(sig) { FxReq *q = fx_ask(1, FX(0), a[1].i, by, how_big); q->loc = 1; q->o = O(2); if (ax) fx_turn(q, ax); }
#define NOBY ((V3){0, 0, 0})
FXL("requestL(int,GObj.Location)", NOBY, 1, 0) FXL("requestL(int,GObj.Location,float)", NOBY, a[3].f, 0) FXL("requestL(int,GObj.Location,const ref Hel.Vector3)", *V(3), 1, 0) FXL("requestL(int,GObj.Location,const ref Hel.Vector3,float)", *V(3), a[4].f, 0)
FXL("requestLD(int,GObj.Location,const ref Hel.Axis3)", NOBY, 1, a[3].p) FXL("requestLD(int,GObj.Location,const ref Hel.Axis3,const ref Hel.Vector3)", *V(4), 1, a[3].p)
CE("requestLD(int,GObj.Location,const ref Hel.Axis3,const ref Hel.Vector3,float)") { FxReq *q = fx_ask(1, FX(0), a[1].i, *V(4), a[5].f); q->loc = 1; q->o = O(2); fx_turn(q, a[3].p); }
CE("requestLD(int,GObj.Location,const ref Hel.Axis3,float)") { FxReq *q = fx_ask(1, FX(0), a[1].i, (V3){0, 0, 0}, a[4].f); q->loc = 1; q->o = O(2); fx_turn(q, a[3].p); }
CE("requestN(int,const ref G3D.NodeRef)") { Node n = *(Node *)a[2].p; FxReq *q = fx_ask(1, FX(0), a[1].i, n.o->pos, 1); q->o = n.o; q->node = n.i; q->name = BONE(n); if (gear_obj(n.o)) { q->o = gear_by(n.o); q->node = -5 - held_no(n.o); } }      /* -5: on what it holds */
/* beside the point by so much, as the point stands (1a2918, 1a2c90: the request's own place), and at a point by its reference with a direction (eb48c) */
CE("requestN(int,const ref G3D.NodeRef,float)") { Node n = *(Node *)a[2].p; FxReq *q = fx_ask(1, FX(0), a[1].i, n.o->pos, a[3].f); q->o = n.o; q->node = n.i; q->name = BONE(n); if (gear_obj(n.o)) { q->o = gear_by(n.o); q->node = -5 - held_no(n.o); } }
CE("requestN(int,const ref G3D.NodeRef,const ref Hel.Vector3)") { Node n = *(Node *)a[2].p; FxReq *q = fx_ask(1, FX(0), a[1].i, n.o->pos, 1); q->o = n.o; q->node = n.i; q->name = BONE(n); q->off = *V(3); if (gear_obj(n.o)) { q->o = gear_by(n.o); q->node = -5 - held_no(n.o); } }
CE("requestN(int,int,const ref Hel.Vector3)") { FxReq *q = fx_ask(1, FX(0), a[1].i, FX(0)->o->pos, 1); q->node = a[2].i; q->off = *V(3); }
CE("requestND(int,const ref G3D.NodeRef,const ref Hel.Axis3)") { Node n = *(Node *)a[2].p; FxReq *q = fx_ask(1, FX(0), a[1].i, n.o->pos, 1); q->o = n.o; q->node = n.i; q->name = BONE(n); fx_turn(q, a[3].p); if (gear_obj(n.o)) { q->o = gear_by(n.o); q->node = -5 - held_no(n.o); } }
CE("requestN(int,int)") { FxReq *q = fx_ask(1, FX(0), a[1].i, FX(0)->o->pos, 1); q->node = a[2].i; }
CE("requestND(int,int,const ref Hel.Axis3)") { FxReq *q = fx_ask(1, FX(0), a[1].i, FX(0)->o->pos, 1); q->node = a[2].i; fx_turn(q, a[3].p); }
CE("changePtclEmitterColor0(const ref Hel.Util.Color4)") { FxReq *q = fx_ask(6, FX(0), 0, NOP3, 0); W.nev--; m_cpy(q->col[0], a[1].p, 16); } CE("changePtclEmitterColor1(const ref Hel.Util.Color4)") { FxReq *q = fx_ask(7, FX(0), 0, NOP3, 0); W.nev--; m_cpy(q->col[1], a[1].p, 16); }
#define BU (&burst[((Obj *)a[0].p - pool_o) % 96])
#define DE(sig) NAT("Scn.Step.CharaUtil.DeadEffectCtrl." sig)
DE("setEffect2(int)") { BU->fx2 = a[1].i; } DE("setEffectEmitterColor0(const ref Hel.Util.Color4)") { BU->tint[0] |= 1; m_cpy(BU->col[0][0], a[1].p, 16); } DE("setEffectEmitterColor1(const ref Hel.Util.Color4)") { BU->tint[0] |= 2; m_cpy(BU->col[0][1], a[1].p, 16); }
DE("setEffect2EmitterColor0(const ref Hel.Util.Color4)") { BU->tint[1] |= 1; m_cpy(BU->col[1][0], a[1].p, 16); } DE("setEffect2EmitterColor1(const ref Hel.Util.Color4)") { BU->tint[1] |= 2; m_cpy(BU->col[1][1], a[1].p, 16); }
/* the players' colours, Common/Hero/PlayerColor, P1 to P4 (engine 1fc32c, 1fc948) */
static const f32 body_col[4][4] = {{1, .3725f, .5922f, 1}, {1, .8f, 0, 1}, {0, .7f, .9f, 1}, {.2f, .9f, 0, 1}};
NAT("Scn.Step.Hero.ColorManager.getBodyColor(int)const") { m_cpy(a[0].p, body_col[a[2].i & 3], 16); } NAT("Scn.Step.Hero.Obj.playerNo()const") RI(((Obj *)a[1].p - heroes) & 3)
CE("release()") { fx_ask(2, FX(0), 0, NOP3, 0); } CE("releaseAndVanish()") { fx_ask(3, FX(0), 0, NOP3, 0); }
CE("changePtclEmissionParticleScale(const ref Hel.Vector3)") { FxReq *q = fx_ask(4, FX(0), 0, *V(1), 1); W.nev--; } CE("changePtclEmissionRatio(float)") { FxReq *q = fx_ask(5, FX(0), 0, NOP3, a[1].f); W.nev--; }
NAT("Scn.Step.Core.PermEffectDetail.requestP(int,const ref Hel.Vector3,float)") { fx_ask(1, 0, a[1].i, *V(2), a[3].f); }
/* camera shakes: scripts of their own that move the camera */
typedef struct { Fiber f; V3 off; int live; } Quake; static Quake quakes[8];
NAT("#d6dfd83c") { ((Quake *)a[0].p)->off = *V(1); } NAT("#f7cf4649") RF(rnf()) NAT("#8fa6029b") RF(m_cos(a[1].f * PI / 180))
static void quake_ask(int kind) { ev(EV_QUAKE, 0, kind, 0, 0, NOP3, 1); const char *n = vm_enum("Scn.Step.Camera.QuakeKind", kind); char c[96]; if (!n) return; cat(c, "Scn.Step.Camera.QuakeScript.", n, 96); Fn *g = vm_fn(c, "Exec(Scn.Step.Camera.Quake)"); if (!g) { vm_logf("no shake %s", c); return; }
    for (int i = 0; i < 8; i++) if (!quakes[i].live) { Reg r = {.p = &quakes[i]}; quakes[i].off = (V3){0, 0, 0}; quakes[i].live = 1; vm_start(&quakes[i].f, g, 1, &r); return; } }
NAT("Scn.Step.Camera.QuakeCtrl.request(int)") { quake_ask(a[1].i); }
static void shake(void) { W.quake = (V3){0, 0, 0}; for (int i = 0; i < 8; i++) if (quakes[i].live) { quakes[i].live = vm_run(&quakes[i].f); if (quakes[i].live) { W.quake.x += quakes[i].off.x; W.quake.y += quakes[i].off.y; W.quake.z += quakes[i].off.z; } } } NAT("Scn.Step.Decor.Light.Manager.startAnimLegacy(string)") { ev(EV_LIGHT, 0, 0, 0, a[1].p, NOP3, 1); } NAT("Scn.Step.Info.BossPanel.appear(Scn.Step.Info.BossNameKind,bool)") { ev(EV_PANEL, 0, a[1].i, a[2].i, 0, NOP3, 1); } NAT("Scn.Step.Info.BossPanel.danger()") { ev(EV_PANEL, 0, -1, 0, 0, NOP3, 1); } NAT("Scn.Step.Core.SceneChanger.changeStageClear()") { ev(EV_CLEAR, 0, 0, 0, 0, NOP3, 1); }
static void dead_ask(Obj *o) { ev(EV_DEAD, o, 0, 0, 0, o->pos, 1); fx_dead(o); if (o->dead_se > 0) ev(EV_SE, 0, o->dead_se, 0, 0, o->pos, 1); if (o->dead_quake >= 0) quake_ask(o->dead_quake); }
static void demo_on(int boss); NAT("Scn.Step.Info.CinemaScope.start()") { if (has(vm_from, "StateAppear")) demo_on(1); /* the line before it is Hero.DemoUtil.DemoStart */ ev(EV_CINEMA, 0, 1, 0, 0, NOP3, 1); } /* a scene in the middle of the fight (Hyness when his hood falls and when he calls the three): Hero.DemoUtil.DemoStart and DemoEnd themselves. The entrance and the end have their own way (above, heart.c) */
static int mid_scene; static void demo_off(void); NAT("Scn.Step.Hero.DemoUtil.DemoStart(Scn.Step.Component,bool,bool)") { if (has(vm_from, "Appear") || has(vm_from, "Dead") || !has(vm_from, ".State")) return; mid_scene = 1; demo_on(a[2].w != 0); } NAT("Scn.Step.Hero.DemoUtil.DemoEnd(Scn.Step.Component)") { if (!mid_scene) return; mid_scene = 0; demo_off(); }
NAT("Scn.Step.Info.CinemaScope.startNoAnim()") { ev(EV_CINEMA, 0, 1, 1, 0, NOP3, 1); } NAT("Scn.Step.Info.CinemaScope.end()") { ev(EV_CINEMA, 0, 0, 0, 0, NOP3, 1); } NAT("Scn.Step.Info.CinemaScope.endNoAnim()") { ev(EV_CINEMA, 0, 0, 1, 0, NOP3, 1); } NAT("Scn.Step.CharaUtil.Shake.request(int,const ref Hel.Vector3)") { Obj *o = O(0); ev(EV_SHAKE, o, a[1].i, 0, 0, *V(2), 1); const char *n = vm_enum("Scn.Step.CharaUtil.ShakeKind", a[1].i); char c[96]; if (!n) return; cat(c, "Scn.Step.CharaUtil.ShakeScript.", n, 96); Fn *g = vm_fn(c, "Exec(Scn.Step.CharaUtil.Shake)"); if (!g) { vm_logf("no shake %s", c); return; } if (!o->shf) o->shf = vm_alloc(sizeof(Fiber)); o->shdir = *V(2); Reg r = {.p = o}; vm_start(o->shf, g, 1, &r); }
NAT("Scn.Step.CharaUtil.Shake.setOffset(float)") { Obj *o = O(0); f32 k = a[1].f; o->shk = (V3){o->shdir.x * k, o->shdir.y * k, o->shdir.z * k}; } NAT("Scn.Step.CharaUtil.Shake.isAnimEnd()const") RI(!(O(1)->shf && O(1)->shf->live)) NAT("Scn.Step.CharaUtil.Shake.clear()") { if (O(0)->shf) O(0)->shf->live = 0; O(0)->shk = (V3){0, 0, 0}; }
 NAT("Scn.Step.CharaUtil.DeadEffectCtrl.request()") { Obj *o = O(0); if (o->dead_asked) return; if (o->only_seen && (o->pos.x < W.view.lo.x - 1 || o->pos.x > W.view.hi.x + 1 || o->pos.y < W.view.lo.y - 1 || o->pos.y > W.view.hi.y + 1)) return; o->dead_asked = 1; dead_ask(o); }      /* once, and out of sight only if it may (1a2088) */ NAT("Scn.Step.OStop.Manager.requestStopPowerful(uint)") { if (a[1].i > W.stop) W.stop = a[1].i; ev(EV_STOP, 0, a[1].i, 0, 0, NOP3, 1); }
NAT("Scn.Step.Camera.Manager.viewRect()const") { *B2(0) = W.view; } NAT("Scn.Step.Camera.ViewRectCtrl.viewRectBeforeStabilizer()const") { *B2(0) = W.view; }
#define FL(i) ((Filter *)a[i].p)
NAT("Scn.Step.Camera.FilterCtrl.addFilter(string,register,int)") { Filter *f = 0; for (int i = 0; i < 12; i++) if (!W.filt[i].live) { f = &W.filt[i]; break; } if (!f) return; m_set(f, 0, sizeof *f); int n = vm_size(a[2].p); m_cpy(f->buf, a[3].p, n > 1024 ? 1024 : n); cp(f->cls, a[2].p, 128); f->prio = a[4].i; f->seq = ++W.cam_seq; f->live = 1; f->target = W.cam_target; f->height = W.cam_height; f->front = (V3){0, 0, -1}; f->up = (V3){0, 1, 0}; RI(f->seq) }
NAT("Scn.Step.Camera.FilterCtrl.filterById(int)") { int k = a[2].i; a[0].u = 0; for (int i = 0; i < 12; i++) if (W.filt[i].live && W.filt[i].seq == k) a[0].p = &W.filt[i]; }      /* the number addFilter gave */
NAT("Scn.Step.Camera.FilterCtrl.removeFilterByPriority(int)") { for (int i = 0; i < 12; i++) if (W.filt[i].live && W.filt[i].prio == a[1].i) W.filt[i].live = 0; }
NAT("Scn.Step.Camera.Filter.setHeight(float)") { FL(0)->height = a[1].f; } NAT("Scn.Step.Camera.Filter.setTargetPos(const ref Hel.Vector3)") { FL(0)->target = *V(1); } NAT("Scn.Step.Camera.Filter.targetPos()const") { *V(0) = FL(1)->target; } NAT("Scn.Step.Camera.Filter.setCamFront(const ref Hel.Vector3)") { FL(0)->front = *V(1); } /* engine 1811c4, 181384: the way it looks turned about its left side, about its up */ static void cam_turn(V3 *p, V3 k, f32 g) { V3 v = *p; f32 c = m_cos(g), s = m_sin(g), d = DOT3(k, v) * (1 - c); *p = (V3){v.x * c + (k.y * v.z - k.z * v.y) * s + k.x * d, v.y * c + (k.z * v.x - k.x * v.z) * s + k.y * d, v.z * c + (k.x * v.y - k.y * v.x) * s + k.z * d}; }
NAT("Scn.Step.Camera.Filter.pitch(const ref Hel.Util.Angle)") { V3 f = FL(0)->front, l = {f.z, 0, -f.x}; f32 n = sq(SQ3(l)); if (n > 0) { l.x /= n; l.z /= n; cam_turn(&FL(0)->front, l, *(f32 *)a[1].p); } } NAT("Scn.Step.Camera.Filter.yaw(const ref Hel.Util.Angle)") { cam_turn(&FL(0)->front, (V3){0, 1, 0}, *(f32 *)a[1].p); }
NAT("Scn.Step.Camera.Filter.camFront()const") { *V(0) = FL(1)->front; } NAT("Scn.Step.Camera.Filter.targetRect()const") { Filter *f = FL(1); f32 h = f->height / 2, w = h * 16 / 9; *B2(0) = (Box2){{f->target.x - w, f->target.y - h}, {f->target.x + w, f->target.y + h}}; } NAT("Scn.Step.Camera.Utility.CalcAspect()") RF(16.f / 9)
/* 184cb8: a view put inside another: not larger than it, then moved until nothing stands out */
NAT("Scn.Step.Camera.Utility.TransInternal(const ref Hel.Geo.Aabb2,const ref Hel.Geo.Aabb2)") { Box2 q = *B2(1), b = *B2(2); f32 d; if (q.hi.x - q.lo.x > b.hi.x - b.lo.x) q.lo.x = b.lo.x, q.hi.x = b.hi.x; if (q.hi.y - q.lo.y > b.hi.y - b.lo.y) q.lo.y = b.lo.y, q.hi.y = b.hi.y;
    if ((d = q.hi.y - b.hi.y) > 0) q.lo.y -= d, q.hi.y -= d; if ((d = q.lo.y - b.lo.y) < 0) q.lo.y -= d, q.hi.y -= d; if ((d = q.lo.x - b.lo.x) < 0) q.lo.x -= d, q.hi.x -= d; if ((d = q.hi.x - b.hi.x) > 0) q.lo.x -= d, q.hi.x -= d; *B2(0) = q; }
NAT("Scn.Step.Camera.Filter.camUp()const") { *V(0) = FL(1)->up; } NAT("Scn.Step.Camera.Filter.setCamUp(const ref Hel.Vector3)") { FL(0)->up = *V(1); } NAT("Scn.Step.Camera.Filter.firstBlend(int)") { FL(0)->blend = a[1].i; } NAT("Scn.Step.Camera.Filter.end()") { FL(0)->live = 0; } NAT("Scn.Step.Camera.Filter.end(int)") { Filter *f = FL(0); if (a[1].i < 1) f->live = 0; else if (!f->ending) { f->ending = f->left = a[1].i; } } NONE("Scn.Step.Camera.Filter.setIsNeedAdjust(bool)")
/* the boss rush, from start to end. Star Allies: Whispywoods.LightCtrl.playLightAnim leaves at once in arena mode, so the light stays as it is when he gets angry */
static int arena_now(void) { if (W.mode_arena && has(vm_from, "Whispywoods.StateDead")) for (int i = 0; i < 96; i++) if (pool_o[i].live && has(pool_o[i].type, "Whispywoods.Whispywoods") && pool_o[i].variation == 1) return 0; return W.mode_arena; }      /* he dies by his long script in the arena too, so that he can be befriended there */
NAT("Scn.Step.Arena.Manager.isArenaMode()const") RI(arena_now()) NONE("Scn.Step.Arena.Manager.setTimerPause(bool)")

SELF("#c776bb7f") NAT("#660752e1") { *(Branch **)a[0].p = &O(1)->atk[a[2].w & 7]; }
SELF("#c8d72d50") ZERO("#818bc9ec")                  /* surroundings of an object; under water: never here */
typedef struct { int hit; V2 at; } Ray;
NAT("Scn.Step.CharaUtil.RayChecker.CheckGround(Scn.Step.Component,const ref Hel.Vector2,float,bool)") { V2 p = *(V2 *)a[2].p; f32 l = a[3].f; Ray *r = a[0].p; r->hit = p.y >= W.ground - .01f && p.y - l <= W.ground; r->at = (V2){p.x, W.ground}; }
/* names below that start with # are engine functions whose name is not recovered; their use is clear from the calls */
NAT("Scn.Step.Gimmick.DoorMulti.HeroStateEnterDoorSub.isCarried()const") { f32 d = a[3].f - a[2].f, k = d ? (a[1].f - a[2].f) / d : 0; k = k < 0 ? 0 : k > 1 ? 1 : k; RF(a[4].f + (a[5].f - a[4].f) * k) }   /* number moved from one range to another */
/* (sa 19863c, 1987d8, 1989a0) up, down, then two numbers along the way it looks, in either order; the edges count. One asks about the first player, the other about anybody */
static int near(Reg *a, int all) { Obj *o = O(1); f32 k = o->right ? 1.f : -1.f, p = a[4].f * k, q = a[5].f * k; if (p > q) { f32 t = p; p = q; q = t; } for (int i = 0; i < (all ? nhero : 1); i++) if (heroes[i].live && (all || heroes[i].hp > 0)) { f32 x = heroes[i].pos.x - o->pos.x, y = heroes[i].pos.y - o->pos.y; if (x >= p && x <= q && y >= a[3].f && y <= a[2].f) return 1; } return 0; }
NAT("Scn.Step.Chara.PursuitCtrl.isHeroInRange(float,float,float,float)") RI(near(a, 0)) NAT("Scn.Step.Chara.PursuitCtrl.isAnyHeroInRange(float,float,float,float)") RI(near(a, 1))
NAT("#a8f5cc4c") RI(8) NAT("Scn.Step.CharaUtil.Hid.Vibration.RequestAllFile(Scn.Step.Component,string,float)") { }
SELF("#58382323") ZERO("#3bd5d4f1") NONE("#c83daadf") NONE("#0c2e854a") NONE("#7eb18e62") NONE("#b0c5660b") NONE("#92c24cc5") NONE("#40522d8a") NONE("#f9a07e1c") NONE("#7c9f5dd9") NONE("#6cca8df0") ZERO("Scn.Step.Hero.TwinkleStarChecker.isRide()const")

/* hits taken: the amount is already taken off when his own reaction script runs */
NAT("Scn.Step.CharaUtil.DamageInfoCtrl.damageInfo()const") { m_cpy(a[0].p, &O(1)->dmg, sizeof(Dmg)); } NAT("Scn.Step.CharaUtil.DamageInfo.element()const") RI(((Dmg *)a[1].p)->elem) NAT("Scn.Step.CharaUtil.DamageInfo.blowType()const") RI(((Dmg *)a[1].p)->blow) NAT("Scn.Step.CharaUtil.DamageInfo.collidedPos()const") { *V(0) = ((Dmg *)a[1].p)->at; } NAT("Scn.Step.CharaUtil.DamageInfo.isValid()const") RI(((Dmg *)a[1].p)->valid) NAT("Scn.Step.CharaUtil.DamageInfoCtrl.damageInfoRetained()const") { m_cpy(a[0].p, &O(1)->kept, sizeof(Dmg)); }
int sa_hitter;       /* which player did it: he burns only when two or more of them use fire */
int sa_break;        /* how strong a body the last hit breaks (OColl.AttackData.setInvincibleBreakLv; without it 0) */
int sa_element;      /* Scn.Step.OColl.Element of the last hit: 1 = plain, 4 = fire */
#define DG(i) ((Dmg *)a[i].p)
#define DEC(i) (*(f32 *)a[i].p)
NAT("Scn.Step.CharaUtil.DamageInfo.power()const") { DEC(0) = (f32)DG(1)->power; } NAT("Scn.Step.CharaUtil.DamageInfo.hitStopFrame()const") RI(DG(1)->stop) NAT("Scn.Step.CharaUtil.DamageInfo.attackOwnerRootId()const") RI(DG(1)->root) NAT("Scn.Step.CharaUtil.DamageInfo.attackOwnerId()const") RI(DG(1)->owner) NAT("Scn.Step.CharaUtil.DamageInfo.attackId()const") RI(DG(1)->atk) NAT("Scn.Step.CharaUtil.DamageInfo.effectType()const") RI(DG(1)->effect) ZERO("Scn.Step.CharaUtil.DamageInfo.isHitInvincible()const")      /* a body that cannot be hurt is left out before (sa_hit) */ NAT("Scn.Step.CharaUtil.DamageInfo.comboCount()const") RI(1)
NAT("Scn.Step.CharaUtil.DamageInfo.attackCenter()const") { *V(0) = DG(1)->from; } NAT("Scn.Step.CharaUtil.DamageInfo.collidedPos(const ref Hel.Vector3)const") { *V(0) = DG(1)->at; } NAT("Scn.Step.CharaUtil.DamageInfo.isExistTag(string)const") RI(0)
NAT("Scn.Step.OColl.Hit.createAttackRootOwnerIdListWithElementAny(uint)const") { ((int *)a[0].p)[0] = (a[2].w & (u32)sa_element) != 0; ((int *)a[0].p)[1] = heroes[sa_hitter & 3].id; } NAT("Scn.Step.OColl.OwnerIdList.count()const") RI(((int *)a[1].p)[0]) NAT("Scn.Step.OColl.OwnerIdList.id(int)const") RI(((int *)a[1].p)[1]) NAT("Scn.Step.OColl.OwnerIdList.id(int)") RI(((int *)a[1].p)[1])
 NAT("Scn.Step.CharaUtil.DamageInfo.passRate()const") RF(1)
NAT("Util.Decimal.isZero()const") RI(DEC(1) == 0) NAT("Util.Decimal.get()const") RF(DEC(1)) /* what gets through his guard (engine 190090): the rate of the guard his state has set, the rate for the number of players who are up, and the rest; in tenths, rounded, a tenth at least. Both tables are Chara.GuardSettingInit's, in the arena ExecForArena's: there only half of what is taken off for more players */
static int hx_down[4]; static f32 guard_calc(Obj *o, f32 p, f32 rest) { static const f32 by_type[8] = {1, .7f, .5f, .4f, .3f, .2f, .2f, 0}, by_count[5] = {1, 1, .75f, .6f, .5f}; int t = o->guard_type & 7, n = 0; if (by_type[t] <= 0) return 0; for (int i = 0; i < nhero && i < 4; i++) n += heroes[i].live && !hx_down[i]; f32 c = by_count[n]; if (W.mode_arena) c = 1 - (1 - c) * .5f;
    int k = (int)((f32)(int)(p * 10 + .001f) * by_type[t] * c * rest + .5f); if (k < 1) k = 1; vm_logf("%s: guard %d, %d up: %d of %d tenths", o->type + 15, t, n, k, (int)(p * 10 + .001f)); return (f32)k * .1f; }
NAT("Scn.Step.Chara.GuardCtrl.calcDamage(const ref Util.Decimal,float)const") { DEC(0) = guard_calc(O(1), DEC(2), a[3].f); } NAT("Scn.Step.Chara.GuardCtrl.calcDamage(const ref Util.Decimal)const") { DEC(0) = guard_calc(O(1), DEC(2), 1); }
NAT("Scn.Step.Chara.GuardCtrl.setType(int)") { O(0)->guard_type = a[1].i; } NAT("Scn.Step.Chara.GuardCtrl.resetType()") { O(0)->guard_type = 0; } NAT("Scn.Step.Chara.GuardCtrl.type()const") RI(O(1)->guard_type)

NAT("Scn.Step.CharaUtil.HitStop.setStop(int,int)") { O(0)->hitstop = a[1].i; } NAT("GObj.HitPoint.dec(const ref Util.Decimal)") { if (is_corpse(a[0].p)) { int *q = a[0].p, k = (int)(DEC(1) * 10 + .5f) + q[1]; q[0] -= k / 10; q[1] = k % 10; if (q[0] < 0) q[0] = 0; return; } Obj *o = O(0); int k_ = (int)(DEC(1) * 10 + .5f) + o->hp_part; o->hp -= k_ / 10; o->hp_part = k_ % 10; if (o->hp < o->hp_min) o->hp = o->hp_min; if (o->hp < 0) o->hp = 0; } NAT("GObj.HitPoint.rate()const") RF(O(1)->hp_max ? (f32)O(1)->hp / O(1)->hp_max : 0)
/* he gets his health back (engine 230e78, 2303c4): the bar climbs by an eightieth a frame, with a sound (star_whispy.c: counter) */
static int bar_cure; NAT("Scn.Step.Info.BossPanel.cure(float)") { bar_cure = 1; } NONE("Scn.Step.Info.BossPanel.damage(float)") NONE("Scn.Step.Info.BossPanel.disappear()") P("hateCtrl()")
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
CE("constraintAway()") { fx_ask(11, FX(0), 0, NOP3, 0); } SELF("Scn.Step.Core.PermEffect.nonStop()") NAT("Scn.Step.Core.PermEffectDetail.requestP(int,const ref Hel.Vector3)") { fx_ask(1, 0, a[1].i, *V(2), 1); }
SELF("Scn.Step.Hero.Obj.dead()") NONE("Scn.Step.Hero.Dead.setIsImmortal(bool)")
/* the white picture and the blur when he is beaten */
SELF("Scn.Step.Component.sfxManager()") SELF("Scn.Step.Sfx.Manager.screenFlash()") NAT("Scn.Step.Sfx.ScreenFlash.start(int,float)") { W.white = a[2].f; W.white_down = a[1].i > 0 ? a[2].f / a[1].i : 1; vm_logf("white picture, %d frames, %f", a[1].i, (double)a[2].f); }
SELF("Scn.Step.Component.postEffectManager()") SELF("Scn.Step.PostEffect.Manager.radialBlur()") NAT("Scn.Step.PostEffect.RadialBlur.play(string,const ref Hel.Vector3,Util.AnimMode)") { W.blur = 1; W.blur_at = *V(2); vm_logf("blur %s", a[1].p); }
static void split_run(Obj *o, Fiber **f, const char *full) { char c[128], fn[96]; cp(c, full, 128); int k = s_len(c); while (k && c[k] != '.') k--; cat(fn, c + k + 1, "(Scn.Step.Chara.Obj)", 96); c[k] = 0; run_named(o, f, c, fn); }
static void angry_brain(Obj *o) { if (o->angry_fn[o->angry][0]) split_run(o, &o->bf, o->angry_fn[o->angry]); }
NAT("Scn.Step.Chara.AngryCtrl.check()") { Obj *o = O(1); int g = o->angry < o->angry_max && o->hp > 0 && o->hp <= o->angry_rate[o->angry + 1] * o->hp_max; if (g) { o->angry++; angry_brain(o); } RI(g) } NAT("Scn.Step.Chara.AngryCtrl.setAngry(int)") { Obj *o = O(0); int k = a[1].i > o->angry_max ? o->angry_max : a[1].i; if (k > o->angry) { o->angry = k; angry_brain(o); } }
void sa_attacked(Obj *o) { if (!o->live || !o->on_atk[0]) return; char c[128], fn[96]; cp(c, o->on_atk, 128); int k = s_len(c); while (k && c[k] != '.') k--; cat(fn, c + k + 1, "(Scn.Step.Chara.Obj)", 96); c[k] = 0; Reg r = {.p = o}; vm_call(vm_fn(c, fn), 1, &r); }
int sa_pause;      /* how long the hit makes them both pause */
/* a hit reaches one of the things (engine 1a1d64): of several in one frame the strongest counts. What the attack does not say itself has the values of the program: OColl.AttackData as it is made (1531b8):
   20 frames, 60 degrees give or take 5, speed 0.2, the one who is hit pauses 8; blow type 3 and burst 1 as Hero.SettingInitializer gives a player's abilities. Whispy answers at once, his pause is the game's */
static void ask_script(Obj *o, const char *full) { char c[128], fn[96]; cp(c, full, 128); int k = s_len(c); while (k && c[k] != '.') k--; cat(fn, c + k + 1, "(Scn.Step.Chara.Obj)", 96); c[k] = 0; Fn *f = vm_fn(c, fn); if (!f) { vm_logf("no script %s", full); return; } Reg r = {.p = o}; vm_call(f, 1, &r); }
static Dmg dmg_of(const Branch *q, int power, V3 at, V3 from) {
    Dmg d = {.valid = 1, .elem = sa_element ? sa_element : 1, .blow = 3, .stop = 8, .power = power, .effect = 1, .frames = 20, .at = at, .from = from, .speed = .2f, .angle = 60, .angle_r = 5}; if (!q) return d;
    if (q->blow_type) d.blow = q->blow_type; if (q->effect) d.effect = q->effect - 1; if (q->set & 2) d.stop = q->stop2; if (q->blow_frames) d.frames = q->blow_frames; if (q->blow_speed > 0) d.speed = q->blow_speed; if (q->set & 1) d.angle = q->angle * 180 / PI, d.angle_r = q->angle_r * 180 / PI; return d; }
void sa_hit(Obj *o, int power, V3 at, V3 from, const Branch *q, int player) {
    if (!o->live || o->dying || o->invincible > sa_break) return; Dmg d = dmg_of(q, power, at, from); d.owner = d.root = 96 + (player & 3); d.atk = 1;
    if (has(o->type, "Whispywoods.Whispywoods")) { if (o->hp <= 0) return; d.blow = 3; d.stop = sa_pause; d.root = heroes[0].id; o->dmg = o->kept = d; ev(EV_HURT, o, power, o->hp, 0, at, 1); if (o->on_dmg[0]) ask_script(o, o->on_dmg); return; }
#ifdef SA_BOSS
    if (!q && has(o->type, BOSS_BODY)) d.stop = sa_pause;
#endif
    if (!o->cand.valid || d.power > o->cand.power) o->cand = d; }
void sa_damage(Obj *o, int power, V3 at) { sa_hit(o, power, at, at, 0, 0); }
/* and is answered once a frame (engine 197978, 19804c): by the script it has named itself, else by ObjCollReact.OnDamaged, which the program gives to every character (string 38e525, put in at 193c28). It is asked whether or not there is
   health left: the health is taken off by the script, and so is what follows (DamageChangeState: knocked away, then DeadUtil.DeadWithEffect, which asks for food). A new state begins in the same frame, before the pause */
static void change(Obj *o);
static void answer(Obj *o) { if (!o->cand.valid) return; Dmg d = o->cand; o->cand.valid = 0; if (!o->live || o->dying) return; o->dmg = o->kept = d; int was = o->hp; ask_script(o, o->on_dmg[0] ? o->on_dmg : "Scn.Step.Chara.ObjCollReact.OnDamaged");
    static int n; if (n++ < 200) vm_logf("%s %d hit for %d, blow %d: health %d to %d, %s", o->type + 15, o->id, d.power, d.blow, was, o->hp, o->has_next ? o->next + 15 : "same state"); if (!o->dying) { start_now = 1; change(o); start_now = 0; } o->dmg.valid = 0; }
static void answers(void) { for (int i = 0; i < 96; i++) if (pool_o[i].live) answer(&pool_o[i]); }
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
NAT("Hel.Vector3.rotateAssign(const ref Hel.Vector3,const ref Hel.Util.Angle)") { V3 *p = V(0), k = *V(1), v = *p; f32 g = *(f32 *)a[2].p, c = m_cos(g), s = m_sin(g), d = (k.x * v.x + k.y * v.y + k.z * v.z) * (1 - c); *p = (V3){v.x * c + (k.y * v.z - k.z * v.y) * s + k.x * d, v.y * c + (k.z * v.x - k.x * v.z) * s + k.y * d, v.z * c + (k.x * v.y - k.y * v.x) * s + k.z * d}; }

DE("setSound(const ref Snd.SeReqArg)") { O(0)->dead_se = *(u32 *)a[1].p; } DE("setEffectScale(float)") { O(0)->dead_fxs = a[1].f; } DE("setEffect(int)") { O(0)->dead_fx = a[1].i; } DE("setIsOnlyInScreen(bool)") { O(0)->only_seen = a[1].w != 0; }
/* the pieces of solid ground he carries with him */
int land_n; struct Land { int x, y, a, b, shape, off; } land[32]; V2 land_at; int land_off = 1;
NAT("MColl.MoveGridManager.addGroupNewCreate(int,int,uint,uint,const MColl.LandGridShapeKind)") { land_n = 0; land_off = 0; land_at = (V2){0, 0}; if (land_n < 32) land[land_n++] = (struct Land){a[2].i, a[3].i, a[4].i, a[5].i, a[6].i}; ((int *)a[0].p)[0] = 1; }
NAT("MColl.MoveGridManager.addGrid(const ref MColl.MoveGridGroupId,int,int,uint,uint,const MColl.LandGridShapeKind)") { if (land_n < 32) land[land_n++] = (struct Land){a[2].i, a[3].i, a[4].i, a[5].i, a[6].i}; }
SELF("MColl.MoveGridManager.moveGridGroup(const ref MColl.MoveGridGroupId)") NAT("MColl.MoveGridGroup.setOffsetAndDelta(const ref Hel.Vector2)") { land_at = *(V2 *)a[1].p; } NAT("MColl.MoveGridGroup.setIsDisable(bool)") { land_off = a[1].w; }

static void gone(Obj *me, u32 sets) { for (int i = 0; i < 96; i++) { Obj *o = &pool_o[i]; if (o->live && !o->dying && o != me && o->sets & sets) { o->dying = 1; dead_ask(o); } } }
NAT("Scn.Step.Chara.BossStagingUtil.ReqDeadAllWeapon(Scn.Step.Chara.Obj)") { gone(O(0), 1u << 5); } NAT("Scn.Step.Chara.BossStagingUtil.ReqDeadAllEnemyWeapon(Scn.Step.Chara.Obj)") { gone(O(0), 1u << 3 | 1u << 5); } NAT("Scn.Step.Chara.BossStagingUtil.ReqDeadAllEnemy(Scn.Step.Chara.Obj)") { gone(O(0), 1u << 1); }
NONE("Scn.Step.Hero.DemoUtil.BreakPiggyBack(Scn.Step.Component)") NONE("Scn.Step.Chara.EnemyCommon.DropStar.Utility.UpdateColor(Scn.Step.Chara.Obj)") SELF("#83f075ec")  SELF("#a24dcdee") NONE("#8e449c9d") SELF("#daea2a69") 

/* wind: places where everything is pushed along */
Wind winds[8];
NAT("Scn.Step.Core.AreaOperation.createAdditionalVelocity(const ref Hel.Geo.Aabb3,uint)") { int i = 0; while (i < 7 && winds[i].used) i++; winds[i].used = 1; winds[i].box = *B3(2); winds[i].v = (V3){0, 0, 0}; RI(i + 1) }
NAT("Scn.Step.Core.AreaOperation.setAdditionalVelocity(int,const ref Hel.Vector3)") { if (a[1].i > 0 && a[1].i <= 8) winds[a[1].i - 1].v = *V(2); }
NAT("Scn.Step.Core.AreaOperation.removeAdditionalVelocity(int)") { if (a[1].i > 0 && a[1].i <= 8) winds[a[1].i - 1].used = 0; }   NONE("Scn.Step.Chara.DeadUtil.StartDeadShortWipeAndWait(Scn.Step.Chara.Obj)")


/* the inhale: heroes inside the box are held */
/* (CaptureAttacker.chkCapture; the players' own side of it is in grab.c) */
/* who is caught (sa 186c34, and 19c204: no more than the number asked for, which is 1 in StateVacuum, whoever he already holds counted in): of all whose own box (Hero.CaptureReceiverSetting: 0.7 by 0.7
   about 0.05 under the middle; crouching 0.6 by 0.2 at 0.375 under it) touches his, the one whose common part with it lies nearest to its middle. Nobody who cannot be hurt just now (sa 21001c: invincibleLv) */
static int hero_safe(int i), hero_low(int i);
static int boss_catch(Obj *o, Box3 b, int count, int kind) { Obj *best = 0; f32 bd = 0; for (int i = 0; i < nhero; i++) if (heroes[i].captor == o) count--; if (count < 1) return 0;
    for (int i = 0; i < nhero; i++) { Obj *h = &heroes[i]; if (!h->live || h->hp <= 0 || h->captor || hero_safe(i)) continue; int low = hero_low(i); V3 c = mid(h); c.y -= low ? .375f : .05f; f32 w = low ? .3f : .35f, v = low ? .1f : .35f;
        f32 x0 = c.x - w > b.lo.x ? c.x - w : b.lo.x, x1 = c.x + w < b.hi.x ? c.x + w : b.hi.x, y0 = c.y - v > b.lo.y ? c.y - v : b.lo.y, y1 = c.y + v < b.hi.y ? c.y + v : b.hi.y; if (x0 > x1 || y0 > y1) continue;
        
#ifdef PAD2
        vm_logf("catch: player %d at %d %d, crouching %d, box %d to %d, his %d to %d and %d to %d", i + 1, (int)((h->pos.x) * 1000), (int)((h->pos.y) * 1000), low, (int)((c.y - v) * 1000), (int)((c.y + v) * 1000), (int)((b.lo.x) * 1000), (int)((b.hi.x) * 1000), (int)((b.lo.y) * 1000), (int)((b.hi.y) * 1000));
#endif
        f32 dx = (x0 + x1 - b.lo.x - b.hi.x) * .5f, dy = (y0 + y1 - b.lo.y - b.hi.y) * .5f, d = dx * dx + dy * dy; if (!best || d < bd) { best = h; bd = d; } }
    if (!best) return 0; Obj *h = best; h->captor = o; h->cap_sig = 0; h->resist = 0; h->cap_res = h->cap_try = h->cap_set = h->cap_on = 0; h->cap_off = (V3){0, 0, 0}; h->cap_kind = kind; h->cap_nset = h->cap_ndon = 0; h->cap_ix = 0; for (int i = 0; i < nhero; i++) if (&heroes[i] != h && heroes[i].captor == o && heroes[i].cap_ix >= h->cap_ix) h->cap_ix = heroes[i].cap_ix + 1; ev(EV_CAPTURE, h, (int)(h - heroes), 0, 0, h->pos, 1); return 1; }
static Obj ghosts[4];
#define EACH(o) for (Obj *h = heroes; h < heroes + 4; h++) if (h->captor == (o))
NAT("Scn.Step.CharaUtil.CaptureAttacker.setConstraintOffset(const ref Hel.Vector3)") { V3 q = *V(1); if (!O(0)->right) q.x = -q.x, q.z = -q.z; EACH(O(0)) { h->cap_off = q; h->cap_set = 1; } }      /* until this comes he is held at no place at all (sa 1864b8: +192), and stays where he was caught: the 40 frames of the pull start from there. Left and right by the way the holder faces */ NAT("Scn.Step.CharaUtil.CaptureAttacker.setSignal(uint)") { u32 q = a[1].w; EACH(O(0)) { h->cap_sig = h->signal = ghosts[h - heroes].signal = q; } }
static void gr_release(int w); static int gr_who(void *p), gr_held(int w); static void gr_step(void);
/* several held at once, each by its number (ExecutiveFire's skewer: StateBbqJump, AnimScriptBbqAttack): how many, a bone each hangs on, how it goes on for him, let go */
NAT("Scn.Step.CharaUtil.CaptureAttacker.captureCount()const") { int w = gr_who(a[1].p), n = 0; if (w >= 0) n = gr_held(w); else EACH(O(1)) n++; RI(n) }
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
static f32 cam_far = 60; NAT("Scn.Step.Camera.Manager.targetPos()const") { *V(0) = W.cam_target; } NAT("Scn.Step.Camera.Manager.eyePos()const") { V3 q = W.cam_target, f = W.cam_front; *V(0) = (V3){q.x - f.x * cam_far, q.y - f.y * cam_far, q.z - f.z * cam_far}; }
NAT("GObj.Model.setRotateMtx(const ref Hel.Matrix34)") { Obj *o = O(0); M34 *m = a[1].p; for (int i = 0; i < 3; i++) o->rot_m[i] = (V3){m->m[0][i], m->m[1][i], m->m[2][i]}; o->rot_age = o->age + 2; } NONE("GObj.Model.updateWorldMtx()")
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
Obj *sa_create(int cat_, int kind, int var, int x3, int right, V3 pos, V3 target) {
    const char *c = vm_enum("Scn.Step.Chara.Category", cat_); if (!c) return 0; char b[128], k[128]; cat(b, "Scn.Step.Chara.", c, 128); cat(k, b, ".Kind", 128); const char *n = vm_enum(k, kind); if (!n) return 0;
    cat(b, b, ".", 128); cat(b, b, n, 128); char q[128]; cat(q, b, ".ModelKind", 128); const char *mk = vm_enum(q, x3); cat(q, b, ".ModelDesc", 128); char w[128]; cat(w, "Init", mk, 128); cat(w, w, "(Scn.Step.CharaUtil.ModelDesc,Scn.Step.Component)", 128); if (!mk || !vm_fn(q, w)) mk = "";
    extern void sp_set(int, int, V3); sp_set(cat_, kind, target); Obj *o = sa_spawn(b, mk, var, x3, pos, right); ev(EV_CREATE, o, cat_, kind, b + 15, pos, (f32)var); if (!o) return 0; return o;
}

#include "boss_host.c"
/* friends' help, tips, score, credits, rumble: not part of this fight; they get an empty answer */
static int has(const char *s, const char *w) { for (; *s; s++) { int i = 0; while (w[i] && s[i] == w[i]) i++; if (!w[i]) return 1; } return 0; }
static u64 nothing[512];
static void g_part(Fiber *t, Reg *a) { if ((u8 *)a[0].p >= t->stk && (u8 *)a[0].p < t->stk + NSTK) return; a[0].p = nothing; }
static void g_zero(Fiber *t, Reg *a) { a[0].u = 0; }
static NativeFn auto_(const char *n); static NativeFn guess(const char *n) {
    NativeFn same = other_name(n); if (same) return same;
    static const char *out[] = {"Kibidango", "HelperAI", "AIManager", "AIOrder", "App.", "Resident", "Ui.", "HelperGo", "ScoreManager", "Credit", "Hid.", "PauseCtrl", "BossHandicap", "GimmickReact", "Halftone", "InstancingShadow", "BillboardWalk", "Nururi", "PressDead", 0};
    const char *l = n; for (const char *p = n; *p && *p != '('; p++) if (*p == '.') l = p + 1; int q = (l[0] == 'i' && l[1] == 's') || (l[0] == 'h' && l[1] == 'a' && l[2] == 's') || (l[0] == 'c' && l[1] == 'a' && l[2] == 'n') || (l[0] == 'c' && l[1] == 'o' && l[2] == 'u');
    for (int i = 0; out[i]; i++) if (has(n, out[i])) return q ? g_zero : g_part; return auto_(n);
}

/* the fight's clock */
static const char *skip[] = {"Scn.Step.Hero.HelperAI", "Scn.Step.Chara.HelperAI", "Scn.Step.Chara.KibidangoReact", "Scn.Step.CreditUtil", "Scn.Step.Hero.DemoUtil", "Scn.Step.Hero.FriendCopy", 0};
void sa_register(void) { vm_guess = guess; vm_skip = skip; for (const NatRec *r = &nat_first; r < &nat_last; r++) if (r->n) vm_native(r->n, r->f); static const struct { const char *n; int o; } FD[] = {{"Hel.Vector2.x", 0}, {"Hel.Vector2.y", 4}, {"Hel.Vector2i.x", 0}, {"Hel.Vector2i.y", 4}, {"Hel.Vector3.x", 0}, {"Hel.Vector3.y", 4}, {"Hel.Vector3.z", 8}, {"Hel.Axis3.front", 0}, {"Hel.Axis3.up", 12}, {"Hel.Axis3.left", 24}, {"#663ac8f0", 4}, {"#df896231", 0}, {"#80524450", 4}, {"#78a7cfd7", 12}, {"#7ba9fb4c", 0}, {"#3e4a104f", 0}, {"#332b741d", 0}, {"#bf6702a3", 4}, {"#409457c6", 100}, {"#4d0e516a", 104}, {"#049f2d42", 96}};
    for (int i = 0; i < (int)(sizeof FD / sizeof *FD); i++) vm_field(FD[i].n, FD[i].o); if (!W.seed) W.seed = 12345; W.cam_height = 12; }
static void method(void *self, const char *cls, const char *fn, Reg x, int n) { Fn *f = vm_fn(cls, fn); if (!f) return; Reg a[2] = {{.p = self}, x}; vm_call(f, n, a); }
static void st(Obj *o, const char *fn) { if (o->state[0]) method(o->sbuf[o->cur], o->state, fn, (Reg){0}, 1); }
static void state_flags(Obj *o); static void hx_fx_state(Obj *o);
static void change(Obj *o) { int guard = 0; while (o->has_next && guard++ < 8) { o->has_next = 0; char nx[128]; cp(nx, o->next, 128); st(o, "onEnd()"); if (o->has_next) continue; o->cur ^= 1; cp(o->state, nx, 128); o->state_age = 0; o->guard_type = 0; for (int i = 0; i < 2; i++) o->sflag[i].prev = o->sflag[i].on, o->sflag[i].on = 0; o->can_capture = o->can_capture0; o->no_death = 0; nu_reset(o); state_flags(o); if (o->hero) hx_fx_state(o); o->brain_on = 0; if (o->custom) method(o->custom, o->custom_cls, "onStateChanged()", (Reg){0}, 1); st(o, "onStart()"); } }
static void cage(Obj *o); static void gears_step(void); static Obj *gear_by(Obj *o); static int gear_obj(void *o);
static void turn(Rot *r) { f32 d = r->target * r->sign - r->cur; if (!(d > -1000 && d < 1000)) { r->target = r->target0; r->cur = r->target * r->sign; return; } r->cur = half(r->cur + half(d) * r->rate); }
static void turns(Obj *o) { o->rh.sign = o->right ? 1.f : -1.f; turn(&o->rh); turn(&o->rv); turn(&o->rd); turn(&o->rha); turn(&o->rva); turn(&o->rda); }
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
        const char *set = 0; for (int k = 0; k < (int)(sizeof fx_anim / sizeof *fx_anim); k++) if (s_eq(fx_anim[k].set, x.name)) set = fx_anim[k].set; if (!set) continue;
        FxReq *q = fx_ask(1, 0, 0, o->pos, 1); q->o = o; q->holder = 10; q->node = -1; q->name = fx_anim[i].bone; q->set = set; q->once = fx_anim[i].once; } }
static void coloured(Obj *o) { if (o->shf && o->shf->live && !vm_run(o->shf)) o->shk = (V3){0, 0, 0}; if (o->flash.live && o->flash.f && !vm_run(o->flash.f)) o->flash.live = 0; /* a player's has no fiber here: hero_flashes runs his */ }
static void new_script(Obj *o) { if (o->sf_new && o->sf && o->sf->live) { o->sf_new = 0; vm_run(o->sf); } }
/* the order of the engine's own steps (sa 1969d8, 197608, 197764): after every call of a script function a state that has been asked for begins at once (1b1e18) */
static void step(Obj *o) { o->prev = o->pos;
    o->age++; o->state_age++; coloured(o); if (o->hitstop > 0) { o->hitstop--; if (o->custom) method(o->custom, o->custom_cls, "onProcAnimDuringHitStop()", (Reg){0}, 1); return; }
    change(o); if (o->brain_new && o->brain_on) { char c[128]; o->brain_new = 0; cat(c, o->type, ".Brain", 128); if (o->angry && o->angry_fn[o->angry][0]) split_run(o, &o->bf, o->angry_fn[o->angry]); else if (vm_fn(c, "Exec(Scn.Step.Chara.Obj)")) run_named(o, &o->bf, c, "Exec(Scn.Step.Chara.Obj)"); }
    if (o->brain_on && o->bf && o->bf->live) { vm_run(o->bf); change(o); }
    o->sf_new = 0; if (o->sf && o->sf->live) vm_run(o->sf);
    st(o, "procAnim()"); change(o); if (o->custom) method(o->custom, o->custom_cls, "onProcAnim()", (Reg){0}, 1); change(o); o->signal = 0xffffffffu; /* 196b1c: a signal lasts until the end of the receiver's next turn */ m_set(o->trig, 0, sizeof o->trig); /* 196aac: a script's trigger counts for one frame. Kept, it would start his second apple rain and his second breath too early */ if (o->sf_new && o->sf && o->sf->live) { o->sf_new = 0; vm_run(o->sf); }      /* a script the state has just started begins in the same frame, before a pause it asked for */
    anim_effects(o, o->frame, o->frame + o->rate); o->frame += o->rate; o->anim_age++; if (o->rate < 0) { /* backwards (sa 2719a8, 271990) */ if (o->anim_loop) { while (o->frame < 0 && o->anim_len > 0) { o->frame += o->anim_len; o->looped = 1; } } else if (o->frame <= 0) o->anim_end = 1; } else if (o->frame >= o->anim_len) { o->anim_end = 1; if (o->anim_loop) { o->looped = 1; while (o->frame >= o->anim_len && o->anim_len > 0) o->frame -= o->anim_len; } else o->frame = o->anim_len; }
    if (o->eye.on && !o->eye.end) { o->eye.frame += o->eye_rate; if (o->eye.frame >= o->eye.len) { o->eye.frame = o->eye.len; o->eye.end = 1; } }      /* the animation on some of his bones is stepped together with the other one (5d8d0) */ eye2_step(o);
    st(o, "procMove()"); change(o); if (o->custom) method(o->custom, o->custom_cls, "onProcMove()", (Reg){0}, 1); change(o); new_script(o); o->land = o->wall = 0; cage(o);
    if (o->use_map) { f32 low = W.ground + (o->center.y > 0 ? 0 : o->radius); if (o->pos.y <= low && o->vel.y <= 0) { o->pos.y = low; o->land = 1; o->air = 0; } else if (o->pos.y > low) o->air = 1; }
    st(o, "procFixPos()"); change(o); if (o->custom) method(o->custom, o->custom_cls, "onProcFixPos()", (Reg){0}, 1); change(o); new_script(o); turns(o); boxes_follow(o);
}
/* a player in the hands of one of his scripts (thrown into the sky): Star Allies' own state for the player, run here */
NAT("Scn.Step.Hero.DemoCtrl.setSpecialState(string)") { Obj *h = O(0); char c[160], fn[96]; cp(c, a[1].p, 160); int e = 0; while (c[e] && c[e] != '(') e++; int k = e; while (k && c[k] != '.') k--; cp(fn, c + k + 1, 96); c[k] = 0; Fn *f = vm_fn(c, fn); vm_logf("player state %s %s%s", c, fn, f ? "" : " NOT FOUND"); if (!f || h->hp <= 0) return; Reg r = {.p = h}; vm_call(f, 1, &r); }
NONE("Scn.Step.Hero.DemoManager.unsetSpecialState()") NONE("Scn.Step.Hero.DemoManager.requestCancelUncommonMove()")
static int own_hero(Obj *o); static void own_run(Obj *o, const char *c, const char *f); static void hero_done(Obj *o) { if (own_hero(o)) { own_run(o, "Scn.Step.Hero.StateUtil", "ChangeStateWaitOrFall(Scn.Step.Hero.Obj)"); return; } o->next[0] = 0; o->has_next = 1; }
NAT("Scn.Step.Hero.StateUtil.ChangeStateWaitOrFall(Scn.Step.Hero.Obj)") { hero_done(O(0)); } NAT("Scn.Step.Hero.StateUtil.void ChangeStateWaitOrFall(Scn.Step.Hero.Obj)") { hero_done(O(0)); }
static int own_hero(Obj *o); static void own_run(Obj *o, const char *c, const char *f) { Fn *g = vm_fn(c, f); Reg r = {.p = o}; if (g) vm_call(g, 1, &r); }      /* a Star Allies player runs the script itself */
#define BRAKE { if (own_hero(O(0))) own_run(O(0), "Scn.Step.Hero.MoveUtil", "DefaultBrake(Scn.Step.Hero.Obj)"); }
NAT("Scn.Step.Hero.MoveUtil.DefaultBrake(Scn.Step.Hero.Obj)") BRAKE NAT("Scn.Step.Hero.MoveUtil.void DefaultBrake(Scn.Step.Hero.Obj)") BRAKE NAT("Scn.Step.Hero.MapColl.setIsValid(bool)") { O(0)->use_map = a[1].w != 0; } NAT("Scn.Step.Hero.WorldCage.setIsValid(bool)") { O(0)->uncaged = !a[1].w; } NONE("Scn.Step.Hero.GimmickReactCtrl.setIsValid(bool)") NONE("Scn.Step.Hero.ItemCatcher.setIsValid(bool)") NONE("Scn.Step.Hero.Invincible.setDemoState()") NONE("Scn.Step.Hero.PlayerNumberCtrl.appearOnce()")
static void hx_step_of(Obj *o); static int revived_(Obj *o); static void hero_step(Obj *o) { if (o->has_next && !own_hero(o) && has(o->next, "Damage.StateReviveHelper2")) { o->has_next = 0; if (revived_(o)) return; } if (own_hero(o)) { if (o->live) hx_step_of(o); return; } if (!o->live || (!o->state[0] && !o->has_next)) return; if (o->hitstop > 0) { o->hitstop--; return; } change(o); if (!o->state[0]) return; st(o, "procAnim()"); change(o); if (!o->state[0]) return; st(o, "procMove()"); o->land = !o->placed && o->pos.y <= W.ground + .05f; st(o, "procFixPos()"); }
static int sp_cat, sp_kind; static V3 sp_target;
static void ht_new(Obj *o); static void handicap_set(Obj *o);
Obj *sa_spawn(const char *type, const char *minit, int variation, int model_kind, V3 pos, int right) {
    Obj *o = 0; for (int i = 0; i < 96; i++) if (!pool_o[i].live) { o = &pool_o[i]; break; } if (!o) return 0;
    Fiber *s = o->sf, *b = o->bf, *sh = o->shf, *ff = o->flash.f; mat_forget(o); m_set(o, 0, sizeof *o); o->sf = s; o->bf = b; o->shf = sh; o->flash.f = ff; o->dead_quake = -1; if (sh) sh->live = 0; if (s) s->live = 0; if (b) b->live = 0; cp(o->type, type, 96); o->live = 1; o->id = ++next_id; o->owner = sp_owner; o->root1 = sp_root; o->parent1 = sp_parent; o->category = sp_cat; o->kind = sp_kind; o->target_at = sp_target; o->variation = variation; o->level = sp_level; sp_level = 0; o->dir_type = sp_dir; sp_dir = 0; o->eye_rate = 1; o->model_kind = model_kind; o->pos = o->base = pos; o->right = right; o->hp = o->hp_max = 1; o->visible = 1; o->scale = o->scale_base = o->scale_model = o->scale_state = 1; o->rate = 1; o->use_map = 1; o->body_hits = o->body_attacks = 1; o->radius = sp_owner ? .1f /* SettingData as the program makes it, 198d74 */ : .5f; o->air = 1; o->anim_len = 1; o->signal = 0xffffffffu;
    for (int i = 0; i < 10; i++) o->fx[i] = (Fx){o, i < 4 ? i : 46 + i};      /* 50 and up: the holders after the first four; 9 to 49 are taken */ rot_new(o); ht_new(o);
    char c[128]; Reg r = {.p = o}; Reg md[2] = {{.p = o}, {.p = &W}}; char g[128]; cat(c, type, ".ModelDesc", 128); cat(g, "Init", minit ? minit : "", 60); cat(g, g, "(Scn.Step.CharaUtil.ModelDesc,Scn.Step.Component)", 128); Fn *f = vm_fn(c, g); if (f) vm_call(f, 2, md); else if (!has(type, "RestFire") && !has(type, "Kibidango") && !has(type, "AbilityFighter.")) vm_logf("no model setup for %s %s", type, g);      /* a burning fruit's last fire is an effect alone, a heart is drawn by gift.c */
    cat(c, type, ".Setting", 128); f = vm_fn(c, "Init(Scn.Step.Chara.SettingData)"); if (f) vm_call(f, 1, &r); handicap_set(o); f = vm_fn(c, "InitAfterCreateModule(Scn.Step.Chara.Obj)"); if (f) vm_call(f, 1, &r);
    cat(c, type, ".Brain", 128); run_named(o, &o->bf, vm_fn(c, "Exec(Scn.Step.Chara.Obj)") ? c : "", "Exec(Scn.Step.Chara.Obj)");
    cat(c, type, ".StateInit", 128); f = vm_fn(c, "ChangeState(Scn.Step.Chara.Obj)"); if (f) vm_call(f, 1, &r); return o;
}
/* the camera filters lie on one another, by priority, then by age: each starts from the view of those below it (his grown view asks for that view and moves it),
   fades in over the frames of firstBlend and out over those of end */
static V3 cam_mix(V3 p, V3 q, f32 k) { return (V3){p.x + (q.x - p.x) * k, p.y + (q.y - p.y) * k, p.z + (q.z - p.z) * k}; }
static void camera(void) {
    if (!W.cam_set) { W.cam_set = 1; W.cam_base = W.cam_target; W.cam_base_h = W.cam_height; }
    V3 t = W.cam_base, d = {0, 0, -1}, u = {0, 1, 0}; f32 h0 = W.cam_base_h; int done[12] = {0};
    for (;;) {
        Filter *f = 0; int at = 0; for (int i = 0; i < 12; i++) { Filter *g = &W.filt[i]; if (g->live && !done[i] && (!f || g->prio < f->prio || (g->prio == f->prio && g->seq < f->seq))) f = g, at = i; } if (!f) break; done[at] = 1; Reg r = {.p = f};
        if (!f->ending) { f->target = t; f->height = h0; f->front = d; f->up = u; if (!f->started) { f->started = 1; method(f->buf, f->cls, "onStart(Scn.Step.Camera.Filter)", r, 2); f->target = t; f->height = h0; f->front = d; f->up = u; } method(f->buf, f->cls, "update(Scn.Step.Camera.Filter)", r, 2); if (!f->live) continue; }
        f->age++; if (!f->ending) f->w = f->blend > 0 && f->age < f->blend ? (f32)f->age / f->blend : 1; f32 k = f->w; if (f->ending) { k = f->w * f->left / f->ending; if (--f->left < 0) { f->live = 0; continue; } }
        t = cam_mix(t, f->target, k); d = cam_mix(d, f->front, k); u = cam_mix(u, f->up, k); h0 += (f->height - h0) * k; W.cam_prio = f->prio; }
    W.cam_target = t; W.cam_height = h0; W.cam_front = d; W.cam_up = u;
    f32 h = W.cam_height / 2, w = h * 16 / 9; W.view = (Box2){{W.cam_target.x - w, W.cam_target.y - h}, {W.cam_target.x + w, W.cam_target.y + h}};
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
int sa_blur = 1; NAT("Scn.Step.PostEffect.Dof.setIsValid(bool)") { sa_blur = a[1].w != 0; }
static void limits_reset(void); void sa_reset(void) { sa_blur = 1; limits_reset(); gim_reset(); for (int i = 0; i < 96; i++) pool_o[i].live = 0; for (int i = 0; i < 8; i++) quakes[i].live = 0, winds[i].used = 0; land_n = 0; land_off = 1; land_at = (V2){0, 0}; u8 *w = (u8 *)&W; for (u64 i = 0; i < sizeof W; i++) w[i] = 0; }
static int rv_act[4]; void sa_frame(void) { W.nev = 0; if (W.white > 0) { W.white -= W.white_down; if (W.white < 0) W.white = 0; } if (W.blur && ++W.blur > 150) W.blur = 0; if (W.stop > 0) { W.stop--; shake(); return; } W.frame++; answers(); /* those the game itself has struck since the last frame */ for (int i = 0; i < 96; i++) if (pool_o[i].live) { step(&pool_o[i]); if (pool_o[i].dying || (i && !stays(&pool_o[i]) && (pool_o[i].pos.x < W.left - 3 || pool_o[i].pos.x > W.right + 6 || pool_o[i].pos.y < W.ground - 6))) pool_o[i].live = 0; } nururi(); gimmicks(); gears_step(); for (int i = 0; i < 4; i++) rv_act[i] = 0; for (int i = 0; i < nhero; i++) hero_step(&heroes[i]); answers(); gr_step(); camera(); shake(); }

#include "hero_host.c"
#include "demo.c"
#include "voice.c"
#include "stick.c"
#include "heart.c"
static void ht_new(Obj *o); static int own_hero(Obj *o) { return is_ghost(o) || (o >= heroes && o < heroes + 4 && hxs[o - heroes].on); } static void hx_step_of(Obj *o) { hx_step(hx(o)); } static int revived_(Obj *o) { hx_up[o - heroes] = 1; return 1; }
static int is_obj(void *o); static int root_no(Obj *o) { return o->root1 ? o->root1 - 1 : (int)(o - pool_o); } static int own_no(void *p) { return side_of(p) | (p && is_obj(p) && (Obj *)p >= pool_o && (Obj *)p < pool_o + 96 ? (root_no(p) + 1) << 8 | ((int)((Obj *)p - pool_o) + 1) << 16 : 0); }
static int is_obj(void *o); static int side_of(void *p) { for (int i = 0; i < 4; i++) if (p == &heroes[i]) return i + 1; return p && is_obj(p) ? ((Obj *)p)->owner : 0; }
#include "grab.c"
#include "rest.c"
static int is_obj(void *o) { if (gear_obj(o)) return 1; u8 *p = o; if (p >= (u8 *)pool_o && p < (u8 *)(pool_o + 96)) return (p - (u8 *)pool_o) % sizeof(Obj) == 0; if (p >= (u8 *)heroes && p < (u8 *)(heroes + 4)) return (p - (u8 *)heroes) % sizeof(Obj) == 0;
    if (p >= (u8 *)ghosts && p < (u8 *)(ghosts + 4)) return (p - (u8 *)ghosts) % sizeof(Obj) == 0;
    for (int i = 0; i < 4; i++) { for (int k = 0; k < 2; k++) if (p == (u8 *)&hxs[i].attack[k] || p == (u8 *)&hxg[i].attack[k]) return 1; for (int k = 0; k < 5; k++) if (p == (u8 *)&hxs[i].gear[k] || p == (u8 *)&hxg[i].gear[k]) return 1; } return 0; }
