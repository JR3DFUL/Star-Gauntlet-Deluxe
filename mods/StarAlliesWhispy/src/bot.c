/* test only (-DBOT, with -DPAD2): player 1 is played by pressing his real buttons. He goes to the nearest thing Kirby can inhale, inhales it, turns to the boss and spits it; jumps when something
   that hurts is about to touch him. Nothing here touches the fight itself: what the boss loses, he loses to Kirby's own attacks. Outside the fight A is pressed now and then (again screen, map) */
#ifndef BOT
#define BOT 0
#endif
#ifndef BOT_IDLE
#define BOT_IDLE 0      /* from this frame on he stands still and does nothing (to lose) */
#endif
static int bot_fights; static Ctx *bot_c;
static int bot_full(void) { return bot_mouth && (int)(peek(bot_mouth + 40) & 0xffffffff) > 0; }
static void bot(u64 st) {
    static int polls, seen, quiet, down_, jump; int b = 0, x = 0, y = 0; if (!BOT) return; polls++;
    if (!running || !whispy || beaten || (fight_lost && down[0].over) || idle > 30) { bot_mouth = 0; if (bot_fights && polls % 60 < 8) AT(st, 8, u64) |= 1; return; }
    if (frames_ < 5) { if (!seen) bot_fights++; seen = 1; } else seen = 0;
    if (frames_ == 3 || frames_ == 300 || frames_ == 900) { int n = 0, cs = 0; for (int i = 0; i < 96; i++) { n += pool_o[i].live != 0; cs += car[i].made; if (pool_o[i].live) api->log("again: fight %d frame %d object %d %s %s at %d %d\n", bot_fights, frames_, i, pool_o[i].type + 27, pool_o[i].state, m_(pool_o[i].pos.x), m_(pool_o[i].pos.y)); }
        u64 en = enemies(); api->log("again: fight %d frame %d: %d objects, %d stand-ins, %d enemies of the game, Kirby %d %d health %d mouth %d, picture %d to %d ground %d camera %d %d high %d, boss %d of %d angry %d face %s, beaten %d music %d arena %d blur %d stands %d\n", bot_fights, frames_, n, cs, en ? AT(en, 424, int) : -1, m_(heroes[0].pos.x), m_(heroes[0].pos.y), heroes[0].hp, bot_full(), m_(W.left), m_(W.right), m_(W.ground), m_(W.cam_target.x), m_(W.cam_target.y), m_(W.cam_height), whispy->hp, whispy->hp_max, whispy->angry, whispy->state, beaten, want_music, W.mode_arena, sa_blur, staged); }
    Obj *k = &heroes[0], *o = 0; f32 px = k->pos.x, py = k->pos.y, d = whispy->pos.x - px, best = 99; int dir = d > 0 ? 1 : -1, full = bot_full(); const char *does = "nothing";
    if (frames_ < 60 || staged || k->captor || held || k->hp <= 0 || boss_hp(whispy) <= 0 || down[0].on || (BOT_IDLE && frames_ >= BOT_IDLE)) goto out;
    if (jump) jump--;
#ifdef BOT_LURE      /* he goes where the boss breathes in: 1 stands, 2 crouches, 3 stands and cannot be hurt */
    if (has(whispy->state, "StateVacuum")) { does = "is lured"; f32 far = d * dir; if (BOT_LURE == 2 && far < 6) y = -1; else x = far > 2.6f ? dir : 0;
        if (BOT_LURE == 3 && frames_ % 60 == 0 && bot_c) call(bot_c, F_SHIELD, 2, (u64[]){peek(player_(0) + 560), 200}); goto out; }
#endif
    for (int i = 1; i < 96; i++) { Obj *t = &pool_o[i]; if (!t->live || t->dying || !car[i].made || car[i].pull || t->team == 8) continue; f32 dx = t->pos.x - px, dy = t->pos.y + t->center.y - py - .5f, a = dx < 0 ? -dx : dx;
        f32 fx = dx + t->vel.x * 12, fy = dy + t->vel.y * 12; if (!full && can_inhale(t) && dy < 1.6f && dy > -1.2f && a < best) best = a, o = t;
        if (t->body_attacks && !can_inhale(t) && fx * fx + fy * fy < (t->radius + .9f) * (t->radius + .9f) && !k->air && !jump) jump = 40; }
    if (jump > 18) { b |= 1; does = "jumps"; }
    if (full) { f32 far = d * dir; if (far > 8) x = dir, does = "to the boss"; else if (far < 3) x = -dir, does = "makes room"; else if (k->right != (d > 0)) x = dir, does = "turns to the boss"; else { does = "spits"; if (frames_ % 24 < 4) b |= 2; } down_ = 0; }
    else if (o) { f32 dx = o->pos.x - px; int w = dx > 0 ? 1 : -1; if (down_ > 100) { does = "breathes out"; if (++quiet > 12) quiet = down_ = 0; } else if (best > 2.6f) x = w, does = "goes to it", down_ = 0; else if (k->right != (dx > 0) && !down_) x = w, does = "turns to it"; else b |= 2, down_++, does = "inhales"; }
    else { down_ = 0; f32 far = d * dir; if (far > 7) x = dir; else if (far < 5) x = -dir; does = "waits"; }
out:
    AT(st, 8, u64) = (u64)b; AT(st, 16, int) = x * 32767; AT(st, 20, int) = y * 32767;
    { static const char *was; static int n; if (does != was && n++ < 3000) api->log("bot: %d %s%s%s, at %d %d, facing %d, mouth %d, health %d, boss %d\n", frames_, was = does, o ? " " : "", o ? o->type + 27 : "", m_(px), m_(py), k->right, full, k->hp, whispy->hp); } }
