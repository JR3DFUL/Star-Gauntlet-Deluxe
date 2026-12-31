/* voice.c : what a hero says when he is hurt, and his steps. The number behind each is where its code stands in Star Allies' program (sa_main) */

/* DamageVoiceCtrl (1fe194): one list of up to eight voices for everything, one for the water, and seven for certain kinds of blows, each with the frames it rests after a voice.
   A kind that has voices of its own never falls back on the others, even while it rests (1fe510). After any voice all of them rest for 20 frames */
static struct { int at; u32 last; } vo_was[8][9]; static int vo_any[8];
static int vo_kind(int effect) { static const int K[7] = {5, 3, 4, 7, 8, 9, 21}; for (int i = 0; i < 7; i++) if (K[i] == effect) return i + 2; return -1; }
static int vo_rests(int at, int len) { return at && W.frame >= at && W.frame - at < len; }
static void vo_add(HX *h, int k, const void *label) { if (k < 0 || h->vo_n[k] >= 8) return; h->vo[k][h->vo_n[k]++] = *(const u32 *)label; }
static int vo_say(HX *h, int k) {      /* 1fdff4 */
    static const int REST[9] = {20, 20, 20, 20, 180, 30, 180, 300, 30}; int i = hidx(h->me), n = h->vo_n[k]; if (!n || vo_rests(vo_was[i][k].at, REST[k])) return 0;
    u32 v = h->vo[k][0]; if (n > 1) { v = vo_was[i][k].last; for (int t = 0; t < 64 && v == vo_was[i][k].last; t++) v = h->vo[k][rnd() % (u32)n]; }
    vo_was[i][k].last = v; vo_was[i][k].at = W.frame; ev(EV_SE, h->me, (int)v, 0, 0, h->me->pos, 1); return 1;
}
static void vo_ask(HX *h, int effect) {      /* 1fe510; the room of Whispy has no water */
    int i = hidx(h->me), k = vo_kind(effect); if (vo_rests(vo_any[i], 20)) return;
    if (vo_say(h, k >= 0 && h->vo_n[k] ? k : 0)) { vo_any[i] = W.frame; static int n; if (n++ < 40) vm_logf("player %d cries out, blow of kind %d", (i & 3) + 1, effect); }
}
#define DV(n) NAT("Scn.Step.Hero.DamageVoiceCtrl." n)
DV("registerDamageVoiceCommon(const ref Snd.SeReqArg)") { vo_add(HO(0), 0, a[1].p); } DV("registerDamageVoiceWater(const ref Snd.SeReqArg)") { vo_add(HO(0), 1, a[1].p); } DV("registerDamageVoice(const ref Snd.SeReqArg,int)") { vo_add(HO(0), vo_kind(a[2].i), a[1].p); }
DV("request()") { Dmg *d = &O(0)->dmg; vo_ask(HO(0), d->valid ? d->effect : -1); /* 1fe4a4 */ } DV("requestByEffectType(int)") { vo_ask(HO(0), a[1].i); }

/* LandAttribute (211530): dust and sound of the ground he walks on. Both rooms have the usual ground: NormalRun, NormalRunStart and NormalLanding of the common set, SE_Hero_AsiNormal */
static void land_dust(Obj *o, int id, f32 x, f32 y) {      /* 211730: x to where he faces, turned with him */
    f32 g = o->right ? 1.f : -1.f, ax[9] = {g, 0, 0, 0, 1, 0, 0, 0, -g}; FxReq *q = fx_ask(1, 0, id, (V3){o->pos.x + x * g, o->pos.y + y, o->pos.z}, 1); fx_turn(q, ax); static int n; if (n++ < 40) vm_logf("player %d: dust %d in %s", (hidx(o) & 3) + 1, id, o->state + 9); }
#define LA(n) NAT("Scn.Step.Hero.LandAttribute." n)
LA("reqEffectS(float,float)") { land_dust(O(0), 112, a[1].f, a[2].f); /* 2118b0 */ } LA("reqEffectL(float,float)") { land_dust(O(0), 113, a[1].f, a[2].f); /* 2116f8 */ } LA("reqEffectLanding(float,float)") { land_dust(O(0), 111, a[1].f, a[2].f); /* 2118e8 */ }
LA("reqEffectRunStart(float,float)") { HX *h = HO(0); if (vo_rests(h->run_dust, 15)) return; h->run_dust = W.frame; land_dust(O(0), 113, a[1].f, a[2].f); /* 2119cc: at most every 15 frames */ }
LA("effectKindS()const") RI(112) LA("effectKindL()const") RI(113) LA("effectKindLanding()const") RI(111) LA("reqSE()") { static int n; if (n++ < 20) vm_logf("player %d: a step is heard", (hidx(O(0)) & 3) + 1); ev(EV_SE, O(0), 521, 0, 0, O(0)->pos, 1); /* 211a74 */ }

/* FootstepCtrl: from walking to running the legs go on where they were. While the remembered animation plays, how far it is (20360c); a new one begins there, one frame on (20366c) */
static void foot_step(HX *h) { Obj *o = h->me; if (h->foot_anim == o->anim) h->foot = o->anim_len > 0 ? o->frame / o->anim_len : 0; }
NAT("Scn.Step.Hero.FootstepCtrl.setAnimFrame()") { HX *h = HO(0); Obj *o = O(0); f32 n = (f32)o->anim_len, f = n * h->foot + 1; o->frame = f < n ? f : f - n; if (o->frame < 0) o->frame = 0; h->foot_anim = o->anim; }
