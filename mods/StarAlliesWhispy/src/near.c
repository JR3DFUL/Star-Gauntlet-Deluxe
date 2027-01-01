/* near.c : who a blow is for. A thing of Star Allies strikes through an enemy of Deluxe's that stands in for it: the one put on the struck player (strikes()) and the thing's own body (stand_ins). Both touch whoever is there, so a
   player who only stood beside the struck one lost health too. In the original its own hit check names one player at a time; so the notes of this frame's blows are looked through before the game answers them (dx f2e864), and a
   note from a stand-in stays only if that check names this player. Each set of attacks has three numbers of its own (+ 72, + 80, + 88: dx 8e6aa0), and the number of the attack is the last word of the note (+ 80; it begins with the place) */
#ifdef TEST_NEAR
static int near_off;
#endif
static u32 near_spared, near_odd; static Obj *touched_by_[4]; static int touched_at_[4];
static int near_is(Carrier *k, u64 id) {
    if (!k->made || !k->e || !alive(k)) return 0; u64 cl = contact(k->e); if (!cl) return 0; static const int set[] = {2576, 4184, 4984};
    for (int j = 0; j < 3; j++) for (int q = 72; q <= 88; q += 8) if (peek(cl + set[j] + q) == id) return 1; return 0; }
/* the original's own check, as strikes() asks it: does an attack of this thing reach this player? */
static int near_named(Obj *o, int p) {
    if (!o->live || o->dying) return 0; int size = hero_body(p); f32 x = heroes[p].pos.x, y = heroes[p].pos.y;
    for (int b = 0; b < 9; b++) { Branch *t = b < 8 ? &o->atk[b] : &o->root; if (t->is_hit || !t->active || t->power <= 0 || t->power >= 999 || (b == 8 && o->sflag[0].on && !o->body_attacks)) continue;
        for (int q = 0; q < t->n && q < 8; q++) if (body_meets(o, t, q, x, y, size)) return 1; }
    return 0; }
enum { NOTES = 1688 };      /* the notes of player p's contact object: how many, the first at + 8, 88 bytes each (REC in body_own.c) */
static void near_look(int p, u64 h) {
    u64 cl = hero_cl(h); int n = cl ? AT(cl, NOTES, int) : 0; if (n <= 0 || n > 16) return;
    for (int i = 0; i < n;) { u64 at = cl + NOTES + 8 + 88 * i, id = peek(at + 80); int from = -1, keep = 1;
        for (int w = 0; w < 4 && from < 0; w++) if (near_is(&striker_[w], id)) from = 100 + w, keep = w == p;
        for (int k = 0; k < 96 && from < 0; k++) if (car[k].made && near_is(&car[k], id)) { from = k; keep = near_named(&pool_o[k], p); if (keep) touched_by_[p] = &pool_o[k], touched_at_[p] = frames_; }
        if (from < 0) { if (near_odd++ < 40) api->log("near: %d a blow on player %d is none of ours, number %x\n", frames_, p + 1, (u32)id); }
        else if (!keep) { if (near_spared++ < 200) { if (from >= 100) api->log("near: %d player %d is spared: that blow is for player %d\n", frames_, p + 1, from - 99); else api->log("near: %d player %d is spared: %s does not reach them\n", frames_, p + 1, pool_o[from].type + 15); } }
#ifdef TEST_NEAR
        if (near_off) keep = 1;
#endif
        if (keep) { i++; continue; }
        for (int k = i; k + 1 < n; k++) m_cpy((void *)(cl + NOTES + 8 + 88 * k), (void *)(cl + NOTES + 8 + 88 * (k + 1)), 88); n--; AT(cl, NOTES, int) = n; } }
#ifdef TEST_NEAR      /* test only: player 2 beside player 1; every 200 steps one of the two is struck, in turn and from both sides, the first eight times without the repair; the health of both before and after */
static int near_case, near_hp[2];
/* from case 12 on: a real attack that is out now, if there is one, with its own guard number */
static void near_real(Obj **o, Branch **t) { if (near_case < 12) return; for (int i = 95; i >= 0; i--) { Obj *q = &pool_o[i]; if (q->live && !q->dying) for (int b = 0; b < 8; b++) if (!q->atk[b].is_hit && q->atk[b].n > 0 && q->atk[b].power > 0 && q->atk[b].power < 999) { *o = q; *t = &q->atk[b]; return; } } }
static void near_step(Ctx *c) {
    (void)c; u64 a = player_(0), b = player_(1); if (!a || !b || frames_ < 300) return; int t = (frames_ - 300) % 200; near_case = (frames_ - 300) / 200; near_off = near_case < 4; near_who = -1;
    f32 *la = &AT(AT(a, 264, u64), 32, f32), *lb = &AT(AT(b, 264, u64), 32, f32); lb[0] = la[0] + (near_case & 2 ? -.6f : .6f); lb[1] = la[1];
    int *ha = &AT(AT(a, 592, u64), 0, int), *hb = &AT(AT(b, 592, u64), 0, int);
    if (t == 90) { *ha = AT(AT(a, 592, u64), 4, int); *hb = AT(AT(b, 592, u64), 4, int); if (near_case >= 8 && near_case < 12) *(near_case & 1 ? ha : hb) = 1;      /* the other one has a last point */ heroes[0].hp = *ha; heroes[1].hp = *hb; }
    if (t == 99) near_hp[0] = *ha, near_hp[1] = *hb;
    int whom = near_case < 12 && near_case & 1, up = near_case >= 12 && !(near_case & 1); if (t >= 100 && t < 110) near_who = whom;
    { int (*put_)(const char *, const char *) = (int (*)(const char *, const char *))GetProcAddress(LoadLibraryA("kernel32.dll"), "SetEnvironmentVariableA"); if (t == 60 || t == 130) put_("SGD_GUARD", up && t == 60 ? "1" : "0"); }
    if (t == 140 && near_case < 30) api->log("neartest: case %d, %s%s, player %d struck, the other to the %s: player 1 %d -> %d, player 2 %d -> %d %s\n", near_case, near_off ? "WITHOUT the repair" : "with the repair", up ? ", GUARD UP" : near_case >= 12 ? ", no guard" : "", whom + 1, near_case & 2 ? "left" : "right", near_hp[0], *ha, near_hp[1], *hb,
        whom ? (*ha < near_hp[0] ? "BOTH" : *hb < near_hp[1] ? "only them" : "NOBODY") : (*hb < near_hp[1] ? "BOTH" : *ha < near_hp[0] ? "only them" : "NOBODY")); }
#endif
