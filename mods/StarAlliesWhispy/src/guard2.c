/* guard2.c : the same two numbers (guard.c) for a player of Deluxe. The blow that reaches one is that of a stand-in, which has Deluxe's own share for a guard and its own say about the ability; here it gets those of the
   attack it stands for, just before the game answers it (dx f2e864, which asks afa178 what the blow is: + 76 the share a guard lets through, 1 = the guard does not count, + 88 how it takes the ability: 1 three times in ten, as
   Star Allies' own level above 0 (Hero.ObjCollReact.OnDamaged, denudeRatio 0.3), 0 never). The game takes a point at least where anything gets through; pain() brings it up to the attack's share. The old Kirbys have rules of their own */
static struct { int at; f32 rate; } guarded_[4]; static ImportFn orig_hurt; static struct { u64 rec; f32 pass; int kind; } told_;
static int old_one(int p) { char b[4]; return p == 0 && GetEnvironmentVariableA("OLD_HELD", b, 4) == 1 && b[0] == '1'; }      /* hub.c: the picked old Kirby plays beside this fight, in the first player's place */
/* his guard is up and holds against this attack */
static int guard_holds(u64 h, const Branch *t) { u64 g = peek(h + 720); return g && AT(g, 8, u8) && t->gbreak < .9999f && !old_one(who); }
static void blow_told(u64 out, u64 rec) { if (told_.rec && rec == told_.rec && (AT(out, 0, u32) & 255)) { AT(out, 76, f32) = told_.pass; AT(out, 88, int) = told_.kind; } }
/* whose touch it was where the game's own body of a thing did it, and with which part */
static const Branch *touch_by(int p, Obj **by) {
    f32 best = 9; Obj *k = &heroes[p]; *by = touched_at_[p] == frames_ ? touched_by_[p] : 0; if (!*by) for (int i = 0; i < 96; i++) { Obj *o = &pool_o[i]; if (!o->live || o->owner || has(o->type, "DropStar") || has(o->type, "Kibidango") || !might(o) || (!o->body_attacks && o != whispy)) continue; f32 x = o->pos.x + o->center.x - k->pos.x, y = o->pos.y + o->center.y - k->pos.y - .5f, d = x * x + y * y - o->radius * o->radius; if (d < best) { best = d; *by = o; } }
    if (!*by) return 0; const Branch *q = 0; int m = 0; for (int b = 0; b < 8; b++) { Branch *t = &(*by)->atk[b]; if (!t->is_hit && t->n > 0 && t->power > m && t->power < 999) m = t->power, q = t; } return q ? q : &(*by)->root; }
static void on_hurt(Ctx *c, void *u) {
    (void)u; u64 h = peek(c->x[0]), cl = h ? peek(h + 448) : 0, g = h ? peek(h + 720) : 0; int p = -1; if (running && here_() && cl && g && AT(cl, 1696, int) > 0) for (int i = 0; i < 4; i++) if (known[i] == h) p = i;
    if (p >= 0 && !own_(p)) { near_look(p, h); if (AT(cl, 1696, int) <= 0) { orig_hurt(c); return; } }      /* near.c: whom the blow is for */
    if (p < 0 || own_(p) || old_one(p)) { orig_hurt(c); return; }
    Obj *by = struck_by_[p]; const Branch *q = by && by->live && frames_ - struck_at_[p] < 20 ? &struck_q[p] : touch_by(p, &by); if (!q) { orig_hurt(c); return; }
    int on = AT(g, 8, u8) != 0, was = AT(g, 10, u8), hp = AT(peek(h + 592), 0, int); f32 r = q->gbreak; if (r > .9999f) r = 1;
    told_.rec = cl + 208; told_.pass = r <= 0 ? 0 : r < 1 ? .001f : 1; told_.kind = q->denude > 0; if (on && r <= 0) AT(g, 10, u8) = 1;      /* (in one of its modes the game lets a fifth through where nothing should: this asks it not to) */
    orig_hurt(c); told_.rec = 0; AT(g, 10, u8) = (u8)was; int left = AT(peek(h + 592), 0, int); if (on && r < 1) { guarded_[p].at = frames_; guarded_[p].rate = r; }
    static int n; if (n++ < 300) api->log("guard: %d %s strikes player %d: strength %d, a guard lets %d of 1000 through, ability level %d; %s, %d lost\n", frames_, by->type + 15, p + 1, q->power, m_(q->gbreak), q->denude, on ? "guarding" : "not guarding", hp - left); }
static void guard_hook(void) { if (!api->hook(G + 0xf2e864, on_hurt, 0, &orig_hurt)) api->log("star: the function that hurts a player was not found\n"); }
#ifndef SA_BOSS      /* Whispy and Yggy are without body_own.c, whose hook tells the later bosses' blows: here it is only the one place */
static ImportFn orig_told; static void told_through(Ctx *c, void *u) { (void)u; u64 out = c->x[0], rec = c->x[1]; orig_told(c); blow_told(out, rec); }
static void told_hook(void) { int ok = api->hook(G + 0xafa178, told_through, 0, &orig_told) && orig_hurt; api->log("guard: hooks at the start: the blow as told afa178, player hurt f2e864: %s\n", ok ? "right" : "WRONG, the guard numbers do not reach the game"); }
#endif
