/* guard.c : what an attack begins with. Each character has two attacks, his body's and his strikes' (BodyColl.attack, Chara.ObjColl.attack), and each of them has a default, a root and parts (engine 1224, 1376 and the parts;
   1521c8, 15222c, 153168): a part that is set back gets what the root says, the root what the default says. The defaults are the kind's (ObjCollSettingUtil.InitBoss: a boss's strikes have strength 7, a guard lets a tenth
   through, they can cost the ability; his body has 5, a guard stops it whole, the ability stays), then each thing's own script changes what is different */
static int of_strike; static int of_pool(Obj *o) { return o >= pool_o && o < pool_o + 96; }
static void blow_copy(Branch *d, const Branch *s) {
    d->power = s->power; d->blow_speed = s->blow_speed; d->blow_type = s->blow_type; d->blow_frames = s->blow_frames; d->elem = s->elem; d->effect = s->effect; d->serial = s->serial; d->stop1 = s->stop1; d->stop2 = s->stop2; d->set = s->set;
    d->angle = s->angle; d->angle_r = s->angle_r; d->break_lv = s->break_lv; d->team_only = s->team_only; d->team_not = s->team_not; d->cr = s->cr; d->cmin = s->cmin; d->combo = s->combo; d->gbreak = s->gbreak; d->denude = s->denude; }
static Branch *root_(Obj *o, int first) { return !of_pool(o) ? &o->root : of_strike ? first ? &o->sroot0 : &o->sroot : first ? &o->root0 : &o->root; }
static void parts_to_root(Obj *o) { Branch *r = root_(o, 0); for (int i = 0; i < 8; i++) if (o->atk[i].of_body == !of_strike) blow_copy(&o->atk[i], r); }
static void hero_parts(Obj *o) { for (int i = 0; i < 8; i++) o->atk[i].break_lv = 0, o->atk[i].cr = 0; }
/* one part alone; 0: not one of his (a player's: hero_host.c) */
static int to_root(Branch *b) { u64 at = (u64)b - (u64)pool_o; if ((u64)b < (u64)pool_o || at >= sizeof pool_o) return 0; Obj *o = &pool_o[at / sizeof(Obj)]; blow_copy(b, b->of_body ? &o->root : &o->sroot); return 1; }
NAT("Scn.Step.OColl.BodyColl.attack()") { of_strike = 0; a[0].p = a[1].p; } NAT("Scn.Step.Chara.ObjColl.attack()") { of_strike = 1; a[0].p = a[1].p; } NAT("Scn.Step.OColl.LiteObjColl.attack()") { of_strike = 1; a[0].p = a[1].p; }
NAT("Scn.Step.OColl.Attack.attackDataRoot()") { a[0].p = root_(O(1), 0); } NAT("Scn.Step.OColl.Attack.attackDataRootDefault()") { a[0].p = root_(O(1), 1); }
NAT("Scn.Step.OColl.Attack.resetAttackDataToDefault()") { Obj *o = O(0); if (!of_pool(o)) { hero_parts(o); return; } blow_copy(root_(o, 0), root_(o, 1)); parts_to_root(o); }
NAT("Scn.Step.OColl.Attack.resetBranchAttackData()") { Obj *o = O(0); if (!of_pool(o)) { hero_parts(o); return; } parts_to_root(o); }
