/* what a hit costs Kirby: Star Allies' own strength of the attack, for its Kirby with 45 health, carried over to the health Kirby has here */
static int might(Obj *o) { int m = 0; for (int b = 0; b < 8; b++) { Branch *t = &o->atk[b]; if (!t->is_hit && t->n > 0 && t->power > m && t->power < 999) m = t->power; } return m ? m : o->root.power > 0 && o->root.power < 999 ? o->root.power : 0; }      /* the strength its script gave it; the body's own only where there is none */
/* his 45 (Hero.SettingUtil.SetMaxHP: a Kirby has them everywhere), less in the arena's upper difficulties (Scn.Arena.Constant.MaxHitPointRate) */
static f32 share_x(f32 strength, int max) { static const f32 rate[4] = {.8f, .8f, .8f, .7f}; int d = DIFFICULTY - 4, full = W.mode_arena && d >= 0 && d < 4 ? (int)(45 * rate[d] + .001f) : 45; return strength * max / full; }
static int share_of(f32 strength, int max) { return (int)(share_x(strength, max) + .5f); }
/* the first player is spared a little when he is low (under a half: 0.8, under 0.3: 0.7) and for every time he was beaten in this stage: Hero.HitPointUtil.CalcDamage, his own script, asked with the health from before the hit */
static f32 spared(Obj *k, int before, f32 strength) {
    Fn *f = vm_fn("Scn.Step.Hero.HitPointUtil", "CalcDamage(Scn.Step.Hero.Obj,Util.Decimal)"); f32 in[2] = {strength, 0}, out[2] = {strength, 0}; Reg r[3] = {{.p = out}, {.p = k}, {.p = in}}; int was = k->hp; if (!f) return strength;
    k->hp = before; vm_call(f, 3, r); k->hp = was; if (out[0] != in[0]) api->log("star: %d spared, %d of strength %d count (thousandths)\n", frames_, m_(out[0]), m_(strength)); return out[0]; }
static void take_(Ctx *c, f32 strength) {      /* straight off his health, without a flinch */
    u64 h = hero_(); if (!h) return; Obj *k = ME; if (own_(who)) { k->hp -= (int)strength; if (k->hp < 0) k->hp = 0; api->log("star: %d the friend loses %d\n", frames_, (int)strength); return; } int *hp = &AT(AT(h, 592, u64), 0, int), n = share_of(spared(k, *hp, strength), k->hp_max); if (*hp <= 0) return;
    static f32 part[4]; if (strength < 1) { part[who] += share_x(spared(k, *hp, strength), k->hp_max); n = (int)part[who]; part[who] -= n; if (!n) return; }      /* less than one of his: kept until it is one */
    api->log("star: %d Kirby loses %d (strength %d thousandths)\n", frames_, n, m_(strength)); if (*hp > n) { *hp -= n; k->hp = *hp; bar_(c, h, 0); } else if (cannot_die(who)) { *hp = k->hp = 0; bar_(c, h, 0); } /* he falls when he is out of the mouth, see dead_check */ else { *hp = 1; call(c, F_HURT, 3, (u64[]){h, 1, 0}); }
}
static void take(Ctx *c, int strength) { take_(c, (f32)strength); }
/* the pause of a hit: the game's own, as Kirby has it at that moment; a thing thrown at him gives Kirby none, then by how heavy the hit is */
static int pause_of(int share) { u64 h = player_(hitter()), q = h ? peek(h + 496) : 0; int n = q ? (int)(peek(q) & 0xffffffff) : 0; if (n >= 1 && n <= 30) return n; return share >= 100 ? 8 : share >= 40 ? 6 : share >= 15 ? 4 : 2; }
#ifdef REACTIONS
static void hurt_now(int w, int frames);
#else
#define hurt_now(w, n) (void)0
#endif
#include "near.c"
#include "guard2.c"
static void pain(Ctx *c) {
    if (!lost || held || down[who].on || (frames_ - spat_at[who] >= 0 && frames_ - spat_at[who] < 4)) return; u64 h = hero_(); if (!h) return; Obj *k = ME, *by = struck_by && frames_ - struck_at < 20 && struck_by->live ? struck_by : touched_by_[who] && frames_ - touched_at_[who] < 20 && touched_by_[who]->live ? touched_by_[who] : 0; f32 best = 9;
    if (!by) for (int i = 0; i < 96; i++) { Obj *o = &pool_o[i]; if (!o->live || o->owner || has(o->type, "DropStar") || has(o->type, "Kibidango") || !might(o) || (!o->body_attacks && o != whispy)) continue; f32 x = o->pos.x + o->center.x - k->pos.x, y = o->pos.y + o->center.y - k->pos.y - .5f, r = o->radius, d = x * x + y * y - r * r; if (d < best) { best = d; by = o; } }
    int held_off = guarded_[who].at && frames_ - guarded_[who].at <= 2; f32 part = held_off ? guarded_[who].rate : 1; guarded_[who].at = 0; if (!held_off) hurt_now(who, 20); int m = by ? might(by) : 7, *hp = &AT(AT(h, 592, u64), 0, int), want = share_of(spared(k, *hp + lost, m * part), k->hp_max), more = want - lost; struck_by = 0;
    api->log("star: %d hurt by %s, strength %d: %d of %d%s\n", frames_, by ? by->type + 27 : "?", m, want, k->hp_max, held_off ? ", guarding" : ""); if (more <= 0 || *hp <= 0) return;
    if (*hp > more) { *hp -= more; k->hp = *hp; bar_(c, h, 0); } else { *hp = 1; call(c, F_HURT, 3, (u64[]){h, 1, 0}); }      /* the game takes only a part of a bigger number: one last point ends it at once */
}
