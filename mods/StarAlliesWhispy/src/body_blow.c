/* the blows that have reached the others in this frame */
static void own_blows(Ctx *c) {
    for (int i = 0; i < 96; i++) { u64 cl = own_b[i].cl; int p = 0; Obj *o = &pool_o[i]; if (!cl || own_b[i].id != o->id || !o->live || o->dying || !own_told(c, cl, &p)) continue; int w = own_who(cl); if (p <= 0) continue;
        who = w; int d = (int)(p * unit + .5f), kind = (int)(peek(peek(hero_() + 544) + 48) & 0xffffffff); sa_hitter = w; sa_break = 0; sa_element = kind == 5 || kind == 29 ? 4 : 1; sa_pause = pause_of(d); V3 from = {ME->pos.x, ME->pos.y + .5f, 0}, at = body_at(o, from);
        static int told; if (told++ < 300) api->log("own: %d player %d strikes %s %d for %d, %d away\n", frames_, w + 1, o->type + 15, o->id, d, m_(sq((at.x - from.x) * (at.x - from.x) + (at.y - from.y) * (at.y - from.y)))); who = 0; sa_hit(o, d, at, from, 0, w); } }
