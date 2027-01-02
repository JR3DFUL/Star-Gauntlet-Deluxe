/* The colour a thing lights up in when it is struck (DamageEffectCtrl). The original keeps a table of 22 entries of 48 bytes, one for each kind of effect a blow can have (sa 1a1458; an entry's colour stands at +32): the game's own
   entries first (DamageEffectSetting.InitDefaultData gives them, out of the player's own scripts), over them what a thing enters for itself. Asked with the number of the kind (sa e9cc4) or with what is known of the blow (sa 1a0a04: its number, +72) */
typedef struct { i32 fx, fxn; u8 se[24]; Col c; } Unit; _Static_assert(sizeof(Unit) == 48, "the original's entry");
#define KINDS 22
static Col col_def[KINDS]; static int col_known; static struct { int id; Col c[KINDS]; } col_of[96];
static void col_read(void) { if (col_known) return; col_known = 1; static u64 man[2]; Reg r = {.p = man}; for (int k = 0; k < KINDS; k++) col_def[k] = (Col){1, .9f, .9f, 1}; Fn *f = vm_fn("Scn.Step.CharaUtil.DamageEffectSetting", "InitDefaultData(Scn.Step.CharaUtil.DamageEffectManager)"); if (f) vm_call(f, 1, &r); else vm_logf("no colours for blows"); }
static Col *col_table(Obj *o) { col_read(); int i = o >= pool_o && o < pool_o + 96 ? (int)(o - pool_o) : -1; if (i < 0) return 0; if (col_of[i].id != o->id) { col_of[i].id = o->id; m_cpy(col_of[i].c, col_def, sizeof col_def); } return col_of[i].c; }
static Col col_ask(Obj *o, int k) { Col *t = col_table(o); if (!t) t = col_def; return t[(u32)k < KINDS ? k : 1]; }
static void col_put(Obj *o, int k, const Col *c) { Col *t = col_table(o); if (!t) return; for (int i = 0; i < KINDS; i++) if (k < 0 || i == k) t[i] = *c; }
NAT("Scn.Step.CharaUtil.DamageEffectData.UnitData.this(int,int,const ref Snd.SeReqArg,const ref Hel.Util.Color4)") { Unit *u = a[0].p; u->fx = a[1].i; u->fxn = a[2].i; m_cpy(u->se, a[3].p, 24); u->c = *(Col *)a[4].p; }
NAT("Scn.Step.CharaUtil.DamageEffectManager.registerDefaultAll(const ref Scn.Step.CharaUtil.DamageEffectData.UnitData)") { for (int k = 0; k < KINDS; k++) col_def[k] = ((Unit *)a[1].p)->c; }
NAT("Scn.Step.CharaUtil.DamageEffectManager.registerDefault(int,const ref Scn.Step.CharaUtil.DamageEffectData.UnitData)") { if (a[1].w < KINDS) col_def[a[1].w] = ((Unit *)a[2].p)->c; }
NAT("Scn.Step.CharaUtil.DamageEffectCtrl.registerEffectAll(const ref Scn.Step.CharaUtil.DamageEffectData.UnitData)") { col_put(O(0), -1, &((Unit *)a[1].p)->c); }
NAT("Scn.Step.CharaUtil.DamageEffectCtrl.registerEffect(int,const ref Scn.Step.CharaUtil.DamageEffectData.UnitData)") { if (a[1].w < KINDS) col_put(O(0), a[1].i, &((Unit *)a[2].p)->c); }
NAT("Scn.Step.CharaUtil.DamageEffectCtrl.flashColor(int)const") { *(Col *)a[0].p = col_ask(O(1), a[2].i); }
NAT("Scn.Step.CharaUtil.DamageEffectCtrl.flashColor(const ref Scn.Step.CharaUtil.DamageInfo)const") { Dmg *d = a[2].p; *(Col *)a[0].p = col_ask(O(1), (u64)d < 0x10000 || !d->valid ? 1 : d->effect); }
