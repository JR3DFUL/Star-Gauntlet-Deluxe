/* swing.c : what the scripts ask for swinging parts (hair, capes, scarves, vines). Included by sa_host2.c. The work on the bones: dyna.c; when it is done: swing_draw in star_whispy.c.
   The Dynamics of a thing, a player, what he carries or a room model is the thing itself here ('s' in hero_auto.h), so everything is kept by its owner. */
#include "dyna.h"
typedef struct { void *o; int id, want, gm, frame, said; u64 model; void *mem; Dyna d; } Swing; static Swing swing[24];
static int swing_id(void *o) { return is_gm(o) ? ((GModel *)o)->gen + 1 : ((Obj *)o)->id + 1; }
static int swing_dead(Swing *s) { return s->o && (s->id != swing_id(s->o) || (s->gm && !((GModel *)s->o)->live)); }
static void swing_free(Swing *s) { void *m = s->mem; m_set(s, 0, sizeof *s); s->mem = m; }      /* its memory is taken over by the next one */
static Swing *swing_of(void *o, int make) { if (!o) return 0; Swing *f = 0; for (int i = 0; i < 24; i++) { Swing *s = &swing[i]; if (s->o == o && s->id == swing_id(o)) return s; } if (!make) return 0;
    for (int i = 0; i < 24 && !f; i++) if (!swing[i].o || swing_dead(&swing[i])) f = &swing[i]; if (!f) { static int t; if (!t++) vm_logf("no room for one more model with swinging parts"); return 0; }
    swing_free(f); f->o = o; f->id = swing_id(o); f->gm = is_gm(o) != 0; f->frame = -1; f->d.able = 1; return f; }
static void swing_ask(void *o, const char *root, const char *file, f32 g, const f32 *p, int n) { Swing *s = swing_of(o, 1); if (!s) return; if (root && !root[0]) return; DyAsk a; m_set(&a, 0, sizeof a); if (root) cp(a.root, root, 32); if (file) cp(a.file, file, 64); a.grav = g; a.np = n > 16 ? 16 : n; for (int i = 0; i < a.np * 7; i++) a.p[i / 7][i % 7] = p[i];
    for (int i = 0; i < s->d.nask; i++) { DyAsk *b = &s->d.ask[i]; if (s_eq(a.root, b->root) && s_eq(a.file, b->file) && a.grav == b->grav && a.np == b->np) return; } if (s->d.nask >= 4) { static int t; if (!t++) vm_logf("more than four settings of swinging parts on one model"); return; }
    s->d.ask[s->d.nask++] = a; s->model = 0; static int t; if (t++ < 40) vm_logf("swinging parts: %s %s %s", s->gm ? ((GModel *)o)->path : ((Obj *)o)->type, root ? root : "all chains", file ? file : "usual numbers"); }
static const char *swing_node(Reg r) { Node *n = r.p; const char *s = n ? node_name(*n) : 0; return s ? s : ""; }
#define CDU(n) NAT("Scn.Step.Chara.DynamicsUtil." n)
#define HDU(n) NAT("Scn.Step.Hero.DynamicsUtil." n)
#define MDU(n) NAT("Cmn.Hero.DynamicsUtil." n)
CDU("SetupDefault(Scn.Step.Chara.Obj)") { swing_ask(a[0].p, 0, 0, 0, 0, 0); } CDU("SetupDefaultCustomGravity(Scn.Step.Chara.Obj,float)") { swing_ask(a[0].p, 0, 0, a[1].f, 0, 0); }
CDU("SetupDefaultCustomGravity(Scn.Step.Chara.Obj,const ref G3D.NodeRef,float)") { swing_ask(a[0].p, swing_node(a[1]), 0, a[2].f, 0, 0); }
CDU("SetupByCinemo(Scn.Step.Chara.Obj,string)") { swing_ask(a[0].p, 0, a[1].p, 0, 0, 0); } CDU("SetupByCinemo(Scn.Step.Chara.Obj,const ref G3D.NodeRef,string)") { swing_ask(a[0].p, swing_node(a[1]), a[2].p, 0, 0, 0); }
HDU("SetupDefault(Scn.Step.Hero.Gear)") { swing_ask(a[0].p, 0, 0, 0, 0, 0); } HDU("SetupDefault(Scn.Step.Hero.Obj)") { swing_ask(a[0].p, 0, 0, 0, 0, 0); }
HDU("SetupDefaultCustomGravity(Scn.Step.Hero.Gear,float)") { swing_ask(a[0].p, 0, 0, a[1].f, 0, 0); } HDU("SetupDefaultCustomGravity(Scn.Step.Hero.Obj,const ref G3D.NodeRef,float)") { swing_ask(a[0].p, swing_node(a[1]), 0, a[2].f, 0, 0); }
HDU("SetupByCinemo(Scn.Step.Hero.Gear,string)") { swing_ask(a[0].p, 0, a[1].p, 0, 0, 0); } HDU("SetupByCinemo(Scn.Step.Hero.Obj,string)") { swing_ask(a[0].p, 0, a[1].p, 0, 0, 0); } HDU("SetupByCinemo(Scn.Step.Hero.Obj,const ref G3D.NodeRef,string)") { swing_ask(a[0].p, swing_node(a[1]), a[2].p, 0, 0, 0); }
MDU("SetupDefault(Dynamics.Dynamics,G3D.Model)") { swing_ask(a[0].p, 0, 0, 0, 0, 0); } MDU("SetupDefaultCustomGravity(Dynamics.Dynamics,G3D.Model,float)") { swing_ask(a[0].p, 0, 0, a[2].f, 0, 0); } MDU("SetupByCinemo(Dynamics.Dynamics,G3D.Model,string)") { swing_ask(a[0].p, 0, a[2].p, 0, 0, 0); }
/* Dynamics.TreeParam as it lies in memory (sa 26f7c, 27000, 26fb8): name 24, pull, how many, 16 times 7 numbers; Dynamics.NodeParam.Create (aefe8): all but the first and the third in degrees */
NAT("Dynamics.TreeParam.this(string)") { m_set(a[0].p, 0, 480); if (a[1].p) cp(a[0].p, a[1].p, 24); } NAT("Dynamics.TreeParam.setGravAccel(float)") { ((f32 *)a[0].p)[6] = a[1].f; }
NAT("Dynamics.TreeParam.addParam(const ref Dynamics.NodeParam)") { i32 *w = a[0].p; if (w[7] < 16) m_cpy(w + 8 + 7 * w[7]++, a[1].p, 28); }
NAT("Dynamics.NodeParam.Create(float,float,float,float,float,float,float)") { f32 *q = a[0].p, v[7]; for (int i = 0; i < 7; i++) v[i] = a[1 + i].f * (i == 0 || i == 2 ? 1 : 0.01745329238474369f); m_cpy(q, v, 28); }
static void swing_tree(void *o, void *t) { if (o && t && ((i32 *)t)[7] > 0) swing_ask(o, t, 0, ((f32 *)t)[6], (f32 *)t + 8, ((i32 *)t)[7]); }
NAT("Dynamics.Dynamics.addTree(const ref Dynamics.TreeParam)") { swing_tree(a[0].p, a[1].p); } NAT("Scn.Step.Hero.Gear.createDynamicsTree(const ref Dynamics.TreeParam)") { swing_tree(a[0].p, a[1].p); }
NAT("Dynamics.Dynamics.setIsAbleToUpdateAll(bool)") { Swing *s = swing_of(a[0].p, 0); if (s) s->d.able = a[1].w & 1, s->d.told |= 1; } NAT("Dynamics.Dynamics.setIsUseCustomVelocityAll(bool)") { Swing *s = swing_of(a[0].p, 0); if (s) s->d.own = a[1].w & 1, s->d.told |= 2; }
NAT("Dynamics.Dynamics.setCustomVelocityAll(const ref Hel.Vector3)") { Swing *s = swing_of(a[0].p, 0); if (s) m_cpy(s->d.speed, a[1].p, 12), s->d.told |= 4; }
NAT("Dynamics.Dynamics.update()") { Swing *s = swing_of(a[0].p, 0); if (s) s->want = 1; } NAT("Scn.Step.Gimmick.Dynamics.update()") { Swing *s = swing_of(a[0].p, 0); if (s) s->want = 1; }
NAT("Scn.Step.Gimmick.Dynamics.New(Scn.Step.Component,G3D.Model)") { a[0].p = a[2].p; }
NAT("Scn.Step.Chara.SettingData.setUseDynamics(bool)") { Obj *o = O(0); if (o) o->swings = a[1].w & 1; } NAT("Scn.Step.Chara.Obj.isAvailableDynamics()const") { Obj *o = O(1); RI(o && o->swings); }
NAT("Scn.Step.Hero.Gear.isDynamicsExist()const") { Swing *s = swing_of(a[1].p, 0); RI(s && s->d.nask > 0); }
