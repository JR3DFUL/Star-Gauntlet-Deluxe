/* hold.c : attacks that go through a player's protection. While he flinches it is of level 3, for 135 frames afterwards of level 4 (Hero.SetupInvincible, Hero.Damage.DamageUtil); an attack says how far it goes
   (setInvincibleBreakLv): what is higher stops it (152930). A series (setSerialHitFrame) strikes again every few frames for as long as it touches him, each time weaker (setComboReducePower), and each time he flinches anew:
   away from the middle of the attack with its speed and angle, for its time (Hero.Damage.StateDamageNormal; blow type 18, StateDamageParalyze, the same without slowing down). Its last blow is an attack of its own.
   A player of Star Allies does all that by his own scripts; this is the same for the game's player */
static struct { int on, left, n, t, end, until; f32 vx, vy, sum; int slow; } beam_[4];
static int series(const Branch *t) { return t->break_lv >= 3 && t->serial > 0 && t->serial < 30; }
/* he was hurt in the game's own way: he flinches, and is protected afterwards */
static void hurt_now(int w, int frames) { beam_[w].end = frames_ + frames; beam_[w].until = frames_ + 135; }
static int beam(Ctx *c, Obj *by, Branch *t, f32 mx, f32 my, int safe) {
    u64 h = hero_(); Obj *k = ME; if (frames_ < 5) m_set(&beam_[who], 0, sizeof beam_[who]); int on = beam_[who].on, level = !safe && !on ? 0 : frames_ < beam_[who].end ? 3 : frames_ < beam_[who].until ? 4 : 15;
    int hit = by && t && t->break_lv >= 3 && level <= t->break_lv && !k->captor && !k->state[0] && !riding[who] && (level || series(t)) && (on || !guard_holds(h, t)); if (!on && !hit) return 0;
    f32 *l = &AT(AT(h, 264, u64), 32, f32), rate = 1; int *hp = &AT(AT(h, 592, u64), 0, int);
    if (on && (fallen_(h) || *hp <= 0 || down[who].on || k->captor || k->state[0] || riding[who])) { beam_[who].on = 0; controls(h, 1); safe_(c, h, 0); return 0; }
    if (hit && sa_again(who, by, t, &rate)) {
        Dmg d = sa_dmg(t, t->power, (V3){mx, my, 0}); f32 p = sa_tenth(t->power, rate); sa_attacked(by); if (!on) { beam_[who].n = 0; beam_[who].sum = 0; beam_[who].t = frames_; } beam_[who].n++; beam_[who].sum += p; hurt_now(who, d.frames);
        if (!series(t)) {      /* one more blow through the protection, the last one of a series for one: the game's own flinch with all it costs */
            if (on) { beam_[who].on = 0; controls(h, 1); safe_(c, h, 0); } int n = share_of(spared(k, *hp, p), k->hp_max); if (n < 1) n = 1; spat_at[who] = frames_; api->log("star: %d %s strikes player %d through his protection, %d of %d (%d hits, strength %d thousandths in all)\n", frames_, by->type + 27, who + 1, n, *hp, beam_[who].n, m_(beam_[who].sum));
            if (*hp > n) call(c, F_HURT, 3, (u64[]){h, (u64)n, 0}); else { *hp = 1; call(c, F_HURT, 3, (u64[]){h, 1, 0}); } return 1; }
        if (!on) { call(c, F_FALL, 1, (u64[]){h}); safe_(c, h, 1); } take_(c, p); if (*hp <= 0 || fallen_(h)) { beam_[who].on = 0; controls(h, 1); safe_(c, h, 0); return 1; }
        f32 a = (d.angle + (rnf() * 2 - 1) * d.angle_r) * PI / 180; beam_[who].on = on = 1; beam_[who].left = d.frames; beam_[who].vx = m_cos(a) * d.speed * (k->pos.x < mx ? -1.f : 1.f); beam_[who].vy = m_sin(a) * d.speed; beam_[who].slow = t->blow_type != 18; }
    if (!on) return 0;
    controls(h, 0); f32 x = l[0] + OX + beam_[who].vx; if (x < W.left + .5f) x = W.left + .5f; if (x > W.right - .5f) x = W.right - .5f; l[0] = x - OX; f32 y = l[1] + beam_[who].vy, g = ground_of(k->pos.y) - OY; if (y < g && beam_[who].vy < 0) y = g; l[1] = y; u64 v = peek(h + 280); if (v) { AT(v, 8, u64) = 0; AT(v, 16, f32) = 0; } pose(c, h, 37);
    if (beam_[who].slow) { f32 *q = &beam_[who].vx; *q = *q > .0025f ? *q - .0025f : *q < -.0025f ? *q + .0025f : 0; beam_[who].vy = beam_[who].vy - .0125f > -.25f ? beam_[who].vy - .0125f : -.25f; }      /* MoveUtil.DefaultBrake in the air: his own numbers (hero_host.c, airDecel and airFall) */
    if (--beam_[who].left <= 0) { beam_[who].on = 0; controls(h, 1); safe_(c, h, 0); call(c, F_SHIELD, 2, (u64[]){peek(h + 560), 135}); beam_[who].until = frames_ + 135; call(c, F_FALL, 1, (u64[]){h}); api->log("star: %d player %d was held for %d frames, %d hits, strength %d thousandths\n", frames_, who + 1, frames_ - beam_[who].t, beam_[who].n, m_(beam_[who].sum)); }
    return 1; }
