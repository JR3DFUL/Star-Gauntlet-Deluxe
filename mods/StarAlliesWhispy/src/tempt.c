/* tempt.c : a player turned against the others (Scn.Step.Hero.TemptedCtrl, sa 22bcc4, 22be14, 22be58). The last boss's ring of friends and Morpho's dance do it (blow types 26 and 27), to everybody but player one: the
   program itself refuses him (221c08). For 80 frames he turns round himself (Hero.Damage.StateTemptedStart), then the original's own script presses his buttons (Hero.TemptedBrain): towards the first player, a jump now and then,
   an attack every 90 to 150 frames. What he hits then are the other players (Hero.TemptedSetup: strength 4, team 2), and theirs hit him. He gets free by himself: each new press counts 30, each frame without one takes 3 away, 600
   are enough (registerButtonMaskForResist: left, right, up, down, jump, attack and guard); or by a friend's heart (Hero.KibidangoReact). He cannot fall for it again while it lasts: then the blow is a plain one */
typedef struct { int on, began, gauge, fx_end, state; int pressed, help, gap; u64 resist, b, bp, raw, rawp; Fiber *f; } Tempt;
static Tempt tempt_[4]; static FxMove tempt_at[4];      /* where his effects are: Deluxe keeps a list in it, so it is made once and never cleared */
static FxMove *tempt_mv(int i) { FxMove *m = &tempt_at[i & 3]; if (!m->self) move_new(m); return m; }
static int tempt_i(Obj *o) { return o >= ghosts && o < ghosts + 4 ? (int)(o - ghosts) : (int)(o - heroes) & 3; }
static int tempt_on(int i) { return tempt_[i & 3].on; }
static int tempt_any(void) { return tempt_[1].on | tempt_[2].on | tempt_[3].on; }
#define TC(n) NAT("Scn.Step.Hero.TemptedCtrl." n)
#define TE(i) (&tempt_[tempt_i(O(i))])
#define TEMPT_MASK 0x7f      /* SettingInitializer: shifts 0 to 6 */
static void tempt_fx(int i, int what, int id) { FxReq *q = fx_ask(what, 0, id, heroes[i].pos, 1); q->o = q->by = &heroes[i]; q->holder = 32; q->tr = tempt_mv(i); }      /* 32: Hero.Effect.badStatus */
static void tempt_set(int i, int v) {
    Tempt *t = &tempt_[i & 3]; if (!!t->on == !!v || !i) return; t->on = v; t->b = t->bp = 0; t->gauge = 0; if (t->f) t->f->live = 0;
    if (v) { t->began = frames_; t->rawp = t->raw; t->fx_end = -1; vm_logf("player %d is turned against the others", i + 1); hero_flash(&heroes[i], 5, "Common.FlashScriptTempted", "Exec", 0); return; }
    heroes[i].hf[5].live = 0; tempt_fx(i, 2, 0); if (t->fx_end >= 0) tempt_fx(i, 1, t->fx_end); t->fx_end = -1; vm_logf("player %d is free again after %d frames", i + 1, frames_ - t->began); }
SELF("Scn.Step.Hero.Obj.temptedCtrl()")
TC("setIsTempted(bool)") { tempt_set(tempt_i(O(0)), a[1].w != 0); } TC("isTempted()const") RI(TE(1)->on != 0) TC("isResistible()const") RI(TE(1)->on != 0) TC("setReleaseEffect(int)") { TE(0)->fx_end = a[1].i; }
TC("setButton(const ref Scn.Step.Hero.ButtonMask)") { TE(0)->b = BM(1); } TC("addButton(const ref Scn.Step.Hero.ButtonMask)") { TE(0)->b |= BM(1); } TC("button()const") { u64 v = TE(1)->b; BM(0) = v; } TC("buttonPrev()const") { u64 v = TE(1)->bp; BM(0) = v; }
TC("registerButtonMaskForResist(const ref Scn.Step.Hero.ButtonMask)") { TE(0)->resist |= BM(1); } static int help_every = 14; TC("setInfoIntervalFrame(int)") { help_every = a[1].i; }
/* ---- where the blows of Deluxe's players are. Its step collision (8e9e04 to 8e9f48) has a manager, the first word of Hero.ObjColl's own owner (at 24): 6168 how many attackers there are just now, 6176 which (256 at most).
   An owner: 24 whose he is in the end, or 40 while the byte at 36 is set; a player's own number stands at 16, so what he throws counts as his. An attacker: 8 its owner, 24 how many parts, 32 the parts; a part: 16 how many
   shapes, 24 the shapes, 108 the kind of blow; a shape (8e8090): a rounded line from 0, 4 along 8, 12 with the radius at 16, and 68 set where it does not count. His body's own touch (the kinds at 5808 and 5812 of Hero.ObjColl; 0 and 2 while it does nothing, seen in the list) is no blow here */
typedef struct { int by, power; f32 x, y, r; } Blow; static Blow blows[96]; static int nblows, blows_at = -1, busy_[4];
static void ball(int by, f32 x, f32 y, f32 r) { if (r > 0 && nblows < 96) { blows[nblows++] = (Blow){by, 0, x + OX, y + OY, r}; busy_[by] = 1; } }
typedef struct { f32 x, y, dx, dy, r; } Cap; static int owner_root(u64 ow) { return (int)peek(ow + (peek(ow + 36) & 255 ? 40 : 24)); }
static void blows_read(void) {
    if (blows_at == frames_) return; blows_at = frames_; nblows = 0; m_set(busy_, 0, sizeof busy_);
    for (int i = 0; i < nhero; i++) {
        if (own_(i)) { HX *h = &hxs[i]; if (!h->on) continue; for (int k = 0; k < 2; k++) for (int b = 0; b < 8; b++) { Branch *q = &h->attack[k].atk[b]; if (!q->active || q->power <= 0) continue; busy_[i] = 1; for (int z = 0; z < q->n && z < 8 && nblows < 96; z++) { Box3 *w = &q->box[z]; f32 cx = (w->lo.x + w->hi.x) / 2, cy = (w->lo.y + w->hi.y) / 2, rx = (w->hi.x - w->lo.x) / 2, ry = (w->hi.y - w->lo.y) / 2; blows[nblows++] = (Blow){i, q->power, h->me->pos.x + cx, h->me->pos.y + (k ? 0 : h->me->center.y) + cy, rx > ry ? rx : ry}; } } continue; }
        u64 h = player_(i), oc = h ? peek(h + 448) : 0, man = oc ? peek(oc + 24) : 0; int n = man ? (int)peek(man + 6168) : 0, me = oc ? (int)peek(oc + 40) : 0; if (n < 1 || n > 256) continue;
        for (int k = 0; k < n; k++) { u64 t = peek(man + 6176 + 8 * (u64)k), ow = t ? peek(t + 8) : 0; if (!ow || owner_root(ow) != me) continue; int bn = (int)peek(t + 24);
            for (int b = 0; b < bn && b < 16; b++) { u64 br = peek(t + 32 + 8 * (u64)b); int nn = br ? (int)peek(br + 16) : 0, kind = br ? (int)peek(br + 108) : 0; if (nn < 1 || kind == 0 || kind == 2 || kind == (int)peek(oc + 5808) || kind == (int)peek(oc + 5812)) continue;
                for (int z = 0; z < nn && z < 32; z++) { u64 nd = peek(br + 24 + 8 * (u64)z), got = 0; Cap q; if (!nd || (peek(nd + 68) & 1) || !ReadProcessMemory((void *)-1, (void *)nd, &q, sizeof q, &got) || got != sizeof q) continue;
                    f32 l = sq(q.dx * q.dx + q.dy * q.dy); int st = q.r > .01f ? 1 + (int)(l / q.r) : 1; if (st > 12) st = 12; if (l < .01f) st = 0; for (int w = 0; w <= st; w++) { f32 f = st ? (f32)w / (f32)st : 0; ball(i, q.x + q.dx * f, q.y + q.dy * f, q.r); } } } } } }
/* does he attack just now? BrainUtil.WaitTillIsAttackOnceEnd waits for it */
SELF("Scn.Step.Hero.Obj.brainCtrl()") NAT("Scn.Step.Hero.BrainCtrl.attackStateType()const") { blows_read(); int i = tempt_i(O(1)); RI(busy_[i] ? 2 : 0) }
/* ---- a player's blow as an attack on another one: a turned player's on everybody else, everybody else's on a turned one. It is handed to the same places as the attacks of the boss, so each kind of player takes it in the way of his own.
   Hero.TemptedSetup: strength 4, blow type 3, 20 frames, 60 degrees and 5 to each side, speed 0.225, pauses 6 and 8, a series every 60, hits within 20 belong together */
static Obj tempt_by[4];
static Obj *tempt_blow(int to, f32 x, f32 y, Branch **q, f32 *mx, f32 *my) {
    if (!tempt_any()) return 0; blows_read();
    for (int k = 0; k < nblows; k++) { Blow *w = &blows[k]; int i = w->by; if (i == to || !(tempt_[i].on || tempt_[to].on) || hxg[i].on || down[i].on) continue; if (!ring_meets(w->x, w->y, w->r, x, y, hero_body(to))) continue;
        Obj *o = &tempt_by[i]; if (!o->live) { m_set(o, 0, sizeof *o); o->live = 1; cp(o->type, "Scn.Step.Chara.Player.Turned", 96); } o->id = 0x7000 + i; o->pos = heroes[i].pos; o->center = (V3){0, .5f, 0}; Branch *b = &o->atk[0]; m_set(b, 0, sizeof *b); b->o = o; b->n = 1; b->active = 1; b->power = tempt_[i].on || w->power <= 0 ? 4 : w->power; b->blow_type = 3; b->blow_frames = 20; b->blow_speed = .225f; b->angle = 60 * PI / 180; b->angle_r = 5 * PI / 180; b->set = 1 | 2; b->stop1 = 6; b->stop2 = 8; b->serial = 60; b->combo = 20; b->elem = 1; b->box[0] = (Box3){{w->x - w->r - o->pos.x, w->y - w->r - o->pos.y - .5f, 0}, {w->x + w->r - o->pos.x, w->y + w->r - o->pos.y - .5f, 0}}; b->round = 1;
        *q = b; *mx = o->pos.x; *my = o->pos.y; return o; }
    return 0; }
/* the blow itself: true if he is turned by it; who is already turned, or the first player, takes it as a plain one */
static int tempt_hit(Ctx *c, int i, Obj *by, Branch *t, int safe) {
#ifdef REACTIONS
    if (safe && frames_ < beam_[i].end && t && t->break_lv >= 3) safe = 0;      /* while he flinches he is protected by level 3 only */
#endif
    if (safe || !i || !t || (t->blow_type != 26 && t->blow_type != 27) || tempt_[i].on || hxg[i].on) return 0; sa_attacked(by); take_(c, (f32)t->power); if (heroes[i].hp <= 0 || fallen_(player_(i))) return 1;
    tempt_[i].state = t->blow_type == 27 ? 145 : 144; return 1; }
/* each frame, before the players are moved */
static void tempt_step(void) {
    if (frames_ < 5) { for (int i = 0; i < 4; i++) { Fiber *f = tempt_[i].f; m_set(&tempt_[i], 0, sizeof tempt_[i]); tempt_[i].f = f; if (f) f->live = 0; move_reset(tempt_mv(i)); tempt_[i].fx_end = -1; } m_set(tempt_by, 0, sizeof tempt_by); blows_at = -1; }
    for (int i = 1; i < nhero; i++) { Tempt *t = &tempt_[i]; Obj *o = &heroes[i]; move_put(tempt_mv(i), o->pos); if (!t->on) continue;
        u64 h = player_(i); if (!h || down[i].on || o->hp <= 0 || (!own_(i) && fallen_(h)) || beaten || !whispy || boss_hp(whispy) <= 0) { tempt_set(i, 0); continue; } if (W.stop > 0) continue;
        u64 want = t->resist ? t->resist : TEMPT_MASK, now = t->raw & ~t->rawp; t->rawp = t->raw; t->pressed = (now & want) != 0; if (t->pressed) t->gauge += 30; else t->gauge = t->gauge > 3 ? t->gauge - 3 : 0; if (t->gauge >= 600) { vm_logf("player %d has shaken it off", i + 1); tempt_set(i, 0); continue; }
        t->bp = t->b; t->b = 0; if (!t->f) t->f = vm_alloc(sizeof(Fiber)); if (!t->f->live) { Fn *f = vm_fn("Scn.Step.Hero.TemptedBrain", "Exec(Scn.Step.Hero.Obj)"); if (!f) continue; Reg r = {.p = o}; vm_start(t->f, f, 1, &r); } vm_run(t->f);
        static int n; if (n < 200 && (frames_ - t->began) % 30 == 0) n++, api->log("star: %d turned player %d: his script holds %llx, state %s, shaken %d of 600, at %d %d\n", frames_, i + 1, t->b, hxg[i].on ? "start" : "walks", t->gauge, m_(o->pos.x), m_(o->pos.y)); } }
/* what the controller gives, and what the game gets instead: left, right, jump, attack */
static void tempt_pad(u64 st, int id) {
    if (id == 32) id = 0; if (id < 1 || id > 3) return; Tempt *t = &tempt_[id]; t->raw = friend_buttons(id); if (!t->on || !running) return; u64 b = hxg[id].on ? 0 : t->b, p = (b >> 4 & 1) | (b >> 5 & 1) << 1 | (b >> 6 & 1) << 6;
    AT(st, 8, u64) = p; AT(st, 16, int) = b & 2 ? 20000 : b & 1 ? -20000 : 0; AT(st, 20, int) = b & 8 ? 20000 : b & 4 ? -20000 : 0; AT(st, 24, int) = AT(st, 28, int) = 0; pad_seen(st, id); }
/* a friend's heart reaches him */
static Heart *tempt_heart(Box3 *b) { for (int i = 1; i < nhero; i++) { if (!tempt_[i].on) continue; Heart *h = ht(&heroes[i]); V3 p = h->o->pos; h->box = (Box3){{-.5f, 0, -1.5f}, {.5f, 1, 1.5f}}; if (!b || (p.x + .5f >= b->lo.x && p.x - .5f <= b->hi.x && p.y + 1 >= b->lo.y && p.y <= b->hi.y)) return h; } return 0; }
static int tempt_freed(Heart *h, int player) { if (!h->o || h->o < heroes || h->o >= heroes + 4) return 0; vm_logf("the heart of player %d frees player %d", player, (int)(h->o - heroes) + 1); int i = (int)(h->o - heroes); tempt_set(i, 0); if (h->o->hp <= 0 || h->o->captor || down[i].on) return 1; if (own_(i)) rec_state(h->o, i); else tempt_[i].state = RECOVER; return 1; }
/* his first 80 frames run in ghosts[] like the other states that are done to him (mouth() in star_whispy.c) */
static int tempt_state(int i, int take) { int s = tempt_[i & 3].state; if (take) tempt_[i & 3].state = 0; return s; }
static void tempt_start(Obj *g, int script) { static u8 none[512]; int i = tempt_i(g); if (script == RECOVER) { rec_state(g, i); return; } tempt_set(i, 1); Fn *f = vm_fn("Scn.Step.Hero.Damage.StateTemptedStart", "ChangeState(Scn.Step.Hero.Obj,const ref Scn.Step.CharaUtil.DamageAlgorithm.Context,const Scn.Step.Hero.AnimScriptKind)");
    if (!f) { vm_logf("no state for a turned player"); return; } Reg r[3] = {{.p = g}, {.p = none}, {.i = script}}; vm_call(f, 3, r); }
/* the scene of recover.c in the game itself: its world stands still but for the boss and the freed player, who is drawn in front of the dark plate with all he wears (Hero.Model.setRenderFore) */
static u64 model_(u64 h) { return peek(peek(h + 304) + 24); }      /* Hero.Hero.model(), dx 76bccc */
static void rec_game(Ctx *c) {
    static u64 hold; static int was; int now = rec_who; if (frames_ < 5) now = was = rec_who = 0, hold = 0; if (now == was) { u64 h = now && !own_(now - 1) ? player_(now - 1) : 0, s = h ? peek(h + 336) : 0; if (s) AT(s, 40, u8) = 1; return; }
    u64 mgr = AT(comp_(), 160, u64), h = was ? player_(was - 1) : 0; if (was) { if (hold) call(c, F_HOLD_END, 2, (u64[]){mgr, P(&hold)}); hold = 0; stop_end = drawn_; if (h && !own_(was - 1)) { u64 s = peek(h + 336); if (s) AT(s, 40, u8) = 0; call(c, F_FORE_OFF, 1, (u64[]){model_(h)}); } api->log("star: %d everything goes on\n", frames_); }
    was = now; if (!now) return; argb[1] = P(&hold); call(c, F_HOLD, 2, (u64[]){mgr, 0xfef}); h = player_(now - 1); if (h && !own_(now - 1)) { u64 s = peek(h + 336); if (s) AT(s, 40, u8) = 1; call(c, F_FORE, 1, (u64[]){model_(h)}); } api->log("star: %d everything stands still but player %d (%llx)\n", frames_, now, hold); }
/* his effects follow him, whoever asked for them: the state above or this file */
static int tempt_key(int key) { for (int i = 1; i < 4; i++) if (key == fx_key(&heroes[i])) return tempt_[i].on; return 0; }
static void *tempt_tr(FxReq *q) { Obj *o = q->o; if (!o || !((o >= ghosts && o < ghosts + 4) || (o >= heroes && o < heroes + 4 && !own_((int)(o - heroes))))) return 0; int i = tempt_i(o); q->o = q->by = &heroes[i]; return tempt_mv(i); }
/* the sign over his head that tells him to press (22be58). The original's own one (Info.HeroInfo.helpRotateStick*) has its twin in Deluxe, which shows it when a player is caught: Info.HeroPanel.helpShake*, in the panel of each player
   (4448 bytes each, its place at 26256). It comes with the first step, answers a press at most every 14 steps (Hero.SettingInitializer) and goes with its "success" if he pressed just before */
static void tempt_sign(Ctx *c) {
    static V3 off; for (int i = 1; i < 4; i++) { Tempt *t = &tempt_[i]; if (!t->on && !t->help) continue; u64 h = i < nhero ? player_(i) : 0, all = h ? peek(peek(peek(h) + 232) + 208) : 0, sign = all ? peek(all + 4448 * (peek(h + 148) & 3) + 26256) : 0; if (!sign) { t->help = 0; continue; }
        if (t->on) { if (W.stop > 0) continue; if (!t->help) { u64 q = peek(peek(h + 200) + 1632); m_cpy(&off.y, &q, 4); call(c, F_SIGN_ON, 2, (u64[]){sign, P(&off)}); t->help = 1; t->gap = help_every; api->log("star: %d the sign to press comes over player %d, %d high\n", frames_, i + 1, m_(off.y)); }
            if (t->gap < help_every) t->gap++; if (t->pressed && t->gap >= help_every) { t->gap = 0; call(c, F_SIGN_PRESS, 1, (u64[]){sign}); static int n; if (n++ < 20) api->log("star: %d the sign answers player %d\n", frames_, i + 1); } t->pressed = 0; continue; }
        t->help = 0; call(c, t->gap < help_every ? F_SIGN_DONE : F_SIGN_OFF, 1, (u64[]){sign}); api->log("star: %d the sign over player %d goes%s\n", frames_, i + 1, t->gap < help_every ? ", he did it" : ""); } }
/* his colour (Hero.Flash, sa 2015ec: the first of its reasons): our own players show it by themselves (hero_flashes). Deluxe's Hero.Flash (at 688 of a hero, its step dx e947d8) takes the four bytes at 641 as they are while the byte at 652 is set */
static void tempt_colour(void) { static u8 had[4]; for (int i = 1; i < 4; i++) { u64 h = i < nhero && !own_(i) ? player_(i) : 0, f = h ? peek(h + 688) : 0; Hflash *q = &heroes[i].hf[5]; if (!f) { had[i] = 0; continue; }
        if (!tempt_[i].on || !q->live) { if (had[i]) AT(f, 652, u8) = 0; had[i] = 0; continue; } if (W.stop <= 0 && !vm_run(q->f)) { q->live = 0; continue; }
        f32 v[4] = {q->r, q->g, q->b, q->a * q->rate}; for (int k = 0; k < 4; k++) AT(f, 641 + k, u8) = v[k] <= 0 ? 0 : v[k] >= 1 ? 255 : (u8)(v[k] * 255 + .5f); AT(f, 652, u8) = 1; if (!had[i]) api->log("star: %d player %d is coloured, %d %d %d %d\n", frames_, i + 1, m_(v[0]), m_(v[1]), m_(v[2]), m_(v[3])); had[i] = 1; } }
