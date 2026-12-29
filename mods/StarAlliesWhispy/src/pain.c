/* what a hit costs Kirby: Star Allies' own strength of the attack, for its Kirby with 45 health, carried over to the health Kirby has here */
static int might(Obj *o) { int m = 0; for (int b = 0; b < 8; b++) { Branch *t = &o->atk[b]; if (!t->is_hit && t->n > 0 && t->power > m && t->power < 999) m = t->power; } return m ? m : o->root.power > 0 && o->root.power < 999 ? o->root.power : 0; }      /* the strength its script gave it; the body's own only where there is none */
static void take(Ctx *c, int strength) {      /* straight off his health, without a flinch */
    u64 h = hero_(); if (!h) return; Obj *k = ME; if (own_(who)) { k->hp -= strength; if (k->hp < 0) k->hp = 0; api->log("star: %d the friend loses %d\n", frames_, strength); return; } int n = (strength * k->hp_max + 22) / 45, *hp = &AT(AT(h, 592, u64), 0, int); if (*hp <= 0) return;
    api->log("star: %d Kirby loses %d (strength %d)\n", frames_, n, strength); if (*hp > n) { *hp -= n; k->hp = *hp; } else { *hp = 1; call(c, F_HURT, 3, (u64[]){h, 1, 0}); }
}
/* the pause of a hit: the game's own, as Kirby has it at that moment; a thing thrown at him gives Kirby none, then by how heavy the hit is */
static int pause_of(int share) { u64 h = player_(hitter()), q = h ? peek(h + 496) : 0; int n = q ? (int)(peek(q) & 0xffffffff) : 0; if (n >= 1 && n <= 30) return n; return share >= 100 ? 8 : share >= 40 ? 6 : share >= 15 ? 4 : 2; }
static void pain(Ctx *c) {
    if (!lost || held || down[who].on) return; u64 h = hero_(); if (!h) return; Obj *k = ME, *by = struck_by && frames_ - struck_at < 20 && struck_by->live ? struck_by : 0; f32 best = 9;
    if (!by) for (int i = 0; i < 96; i++) { Obj *o = &pool_o[i]; if (!o->live || has(o->type, "DropStar") || has(o->type, "Kibidango") || !might(o) || (!o->body_attacks && o != whispy)) continue; f32 x = o->pos.x + o->center.x - k->pos.x, y = o->pos.y + o->center.y - k->pos.y - .5f, r = o->radius, d = x * x + y * y - r * r; if (d < best) { best = d; by = o; } }
    int m = by ? might(by) : 7, want = (m * k->hp_max + 22) / 45, more = want - lost, *hp = &AT(AT(h, 592, u64), 0, int); struck_by = 0;
    api->log("star: %d hurt by %s, strength %d: %d of %d\n", frames_, by ? by->type + 27 : "?", m, want, k->hp_max); if (more <= 0 || *hp <= 0) return;
    if (*hp > more) { *hp -= more; k->hp = *hp; } else { *hp = 1; call(c, F_HURT, 3, (u64[]){h, 1, 0}); }      /* the game takes only a part of a bigger number: one last point ends it at once */
}
