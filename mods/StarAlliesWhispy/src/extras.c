/* what else belongs to the fight: the ground he carries, the heart that leaves him, Fire from his burning fruit, where his mouth and eyes are */

/* the solid ground his script sets up around his trunk (6 wide, 16 high, a wedge below) and moves with him: Kirby is kept out of it, to the nearer side */
static void carried_ground(Ctx *c) {
    (void)c;
    u64 h = hero_(); Obj *o = ME; static int was_[4];
#define was was_[who]
    if (!h || land_off || o->captor || (own_(who) ? !o->use_map : o->state[0] != 0)) { was = 0; return; }
    f32 *l = &AT(AT(h, 264, u64), 32, f32), x = own_(who) ? o->pos.x : l[0] + OX, y = own_(who) ? o->pos.y : l[1] + OY, lo = 1e9f, hi = -1e9f;
    for (int i = 0; i < land_n; i++) { if (land[i].shape >= 26) continue;      /* a floor that lets him through from below is no wall (Pon & Con's floors) */
        f32 cx = land[i].x + land_at.x, cy = land[i].y + land_at.y; if (cy >= y + .9f || cy + land[i].b <= y + .05f) continue; if (cx < lo) lo = cx; if (cx + land[i].a > hi) hi = cx + land[i].a; }
    lo -= .5f; hi += .5f; if (x <= lo || x >= hi) { was = 0; return; }
    int left = x - lo < hi - x || hi > W.cage.hi.x - CAGE_SIDE; if (lo < W.cage.lo.x + CAGE_SIDE) left = 0; f32 to = left ? lo : hi; l[0] = to - OX; if (own_(who)) { o->pos.x = to; o->wall = left ? 2 : 1; if ((o->vel.x > 0) == left) o->vel.x = 0; }
    static int n; if (!was && n++ < 40) api->log("star: %d trunk keeps Kirby out, %d to %d\n", frames_, m_(x), m_(to)); was = 1; }
#undef was

/* his burning fruit is of ability kind 23 = Fire in Star Allies; Fire is 5 here; nothing else of his gives an ability. The hidden enemy that stands in for a
   thing is of a kind that carries Cutter (enemy +68). The game copies that into Kirby's mouth at the moment of swallowing (0xcf47a8, the enemy's
   receiver in x0): it is put right in the enemy itself, so nothing wrong ever gets into his mouth */
#define FIRE 5
#ifdef ALL_FIRE            /* test only: every apple as if it carried Fire */
#define has_fire(t) (has(t, "Apple") || has(t, "BurstFruit"))
#else
#define has_fire(t) has(t, "BurstFruit")
#endif
/* the stick enemy (his ability kind 13) carries Staff, which Deluxe does not have; the nearest it has is Spear, 16 */
#define SPEAR 16
#define WHIP 4      /* the spider (kind 15) carries Spider, which Deluxe does not have either: Whip also catches from afar and throws */
#if defined(YGGY)
#define BOSS_FOLK {{"Burningleo.Burningleo", 5}, {"WaterEnemy.WaterEnemy", 12}, {0, 0}}      /* what he drops when he is angry: their ability kinds 23 and 6 are Fire and Water in Deluxe too */
#elif !defined(SA_BOSS)
#define BOSS_FOLK {{"Burningleo.Burningleo", 5}, {"Bladeknight.Bladeknight", 1}, {"Chilly.Chilly", 18}, {0, 0}}      /* the enemies he drops: their ability kinds 23, 17 and 3 are Fire, Sword and Ice in Deluxe too */
#endif
#ifdef BOSS_FOLK
static const struct { const char *type; int ability; } boss_folk[] = BOSS_FOLK; static int folk_(Obj *o) { for (int i = 0; boss_folk[i].type; i++) if (whole(o->type, boss_folk[i].type)) return boss_folk[i].ability; return 0; }
#else
#define folk_(o) 0
#endif
static int ability_in(Obj *o, u64 m) { int kind = has(o->type, "StickEnemy.StickEnemy") ? SPEAR : has(o->type, "Como.Como") ? WHIP : folk_(o) ? folk_(o) : FIRE; if (kind < 0) return 0;      /* an enemy that gives none */
    if (kind == FIRE && !folk_(o) && (!has_fire(o->type) || has(o->type, "Vine"))) return 0;
    int n = m ? (int)peek(m + 4388) : 0; for (int i = 0; i < n && i < 10; i++) if (AT(m, 4392 + 8 * i, int) == kind) return 0; return kind; }
static int ability_of(Obj *o) { u64 h = hero_(); return ability_in(o, h ? peek(h + 528) : 0); }      /* one is enough: the game mixes at random for three */
static ImportFn orig_swallow; static u64 bot_mouth;
#include "ache.c"
static void swallow(Ctx *c, void *u) { (void)u; u64 q = c->x[0], e = running && q ? peek(q + 40) : 0;
    if (e) { for (int i = 0; i < 96; i++) if (car[i].id && car[i].made && car[i].e == e) { AT(e, 68, int) = ability_in(&pool_o[i], peek(q + 80)); if (pool_o[i].eat_weight > 0) AT(e, 64, int) = pool_o[i].eat_weight; car[i].eaten = 1; ache_taken(peek(q + 80), pool_o[i].ache); static int n; if (n++ < 200) api->log("star: %d Kirby swallows %s, ability %d\n", frames_, pool_o[i].type + 27, AT(e, 68, int)); break; }
        for (int i = 0; i < 4; i++) if (striker_[i].made && striker_[i].e == e) AT(e, 68, int) = 0; }
    u64 m = e ? peek(q + 80) : 0; int was = m ? (int)peek(m + 40) : 0; if (m) bot_mouth = m; orig_swallow(c); if (e) { static int n; if (n++ < 60) api->log("star: %d in his mouth: %d, then %d; weights %d\n", frames_, was, m ? (int)peek(m + 40) : 0, m ? (int)peek(m + 4696) : 0); } }
/* two numbers a player of Deluxe has to give himself: his ability (Hero.AbilityCtrl.kind: 1 is none; with one only that it is another and a Kirby's, below 32, is asked for) and how much is in his mouth (the game's own sum, as in
   swallow() above). Francisca's frozen ball asks for both: round a full Kirby without an ability it is 1.25 times as large */
static int kind_of(HX *h) { for (int i = 0; i < nhero && i < 4; i++) if ((h == &hxg[i] || h == &hxs[i]) && !own_(i)) { extern int sa_ability[4]; return sa_ability[i] ? 2 : 1; } return h->kind; }
NAT("Scn.Step.Vacuum.Attacker.eatWeight()const") { Obj *o = O(1); int i = o >= ghosts && o < ghosts + 4 ? (int)(o - ghosts) : o >= heroes && o < heroes + 4 ? (int)(o - heroes) : -1, w = 0; u64 h = i >= 0 && !own_(i) ? player_(i) : 0, m = h ? peek(h + 528) : 0; if (m) w = (int)peek(m + 4696);
    if (i >= 0) { static int n; if (n++ < 20) vm_logf("player %d: ability %d, in the mouth %d", i + 1, kind_of(&hxg[i]), w); } a[0].u = 0; a[0].i = w; }
/* what Kirby is doing, in the game's own words */
static void ability_log(void) { static int lastk = -1, n; if (frames_ < 2) lastk = -1; u64 h = hero_(), a = h ? peek(h + 544) : 0; if (!a) return; int kind = (int)peek(a + 48); if (kind != lastk && n++ < 200) api->log("star: %d Kirby's ability is %d\n", frames_, kind); lastk = kind; }

/* where his bones really are, from the picture as it was last drawn (numbers: his script's, then the ported model's) */
static int friend_node(Obj *o, const char *name, V3 *out); static int gear_node(Obj *o, const char *name, V3 *out);
/* TopL ControlL_P RootJ C_BodyToLeg_P C_BodyRotJ C_Body1J C_Body2J C_MouthJ, then root, top, bottom of the right and of the left eye: their places in the ported models */
#ifdef YGGY
static const signed char his_bone[14] = {0, 2, 3, 33, 4, 5, 6, 16, 27, 28, 26, 21, 22, 20};
#else
static const signed char his_bone[14] = {0, 2, 3, 29, 4, 5, 6, 16, 25, 26, 24, 21, 22, 20};
#endif
#ifndef SA_BOSS
static int leo_node(Obj *o, const char *name, V3 *out);      /* gear.c */
#else
#define leo_node(o, n, p) 0
#endif
static void real_node(Obj *o, int index, const char *name, V3 *out) {
    if (friend_node(o, name, out) || gear_node(o, name, out) || leo_node(o, name, out)) return;
    /* the dark heart: the script's first node is AnimL (Chara.DemoDarkStar.DemoDarkStar.NodeKind; the third bone of the model), which its animations move; the scene goes on when that is 15 beside the place it started from (AnimScriptEscape) */
    if (index == 0 && has(o->type, "DemoDarkStar")) { for (int i = 0; i < 96; i++) if (pic[i].id == o->id && pic[i].model && !pic[i].bad) { u64 mt = peek(peek(pic[i].model + 48 + 248) + 32), got = 0; V3 p[3]; if (!mt) return;
        for (int k = 0; k < 3; k++) if (!ReadProcessMemory((void *)-1, (void *)(mt + 64 * k + 48), &p[k], 12, &got) || got != 12) return;
        static int n; if (o->age % 20 == 0 && n++ < 20) api->log("star: %d the dark heart is at %d %d, started from %d %d, %s frame %d\n", frames_, m_(p[2].x + OX), m_(p[2].y + OY), m_(o->pos.x), m_(o->pos.y), o->anim_name, (int)o->frame);
        *out = (V3){p[2].x + OX, p[2].y + OY, p[2].z}; return; } return; }
    if (o != whispy) return; int b = index >= 0 && index < 14 ? his_bone[index] : -1; if (b < 0) return;
    for (int i = 0; i < 96; i++) if (pic[i].id == o->id && pic[i].model && !pic[i].bad) { u64 mt = peek(peek(pic[i].model + 48 + 248) + 32); if (!mt) return; V3 p; u64 got = 0;
        if (!ReadProcessMemory((void *)-1, (void *)(mt + 64 * b + 48), &p, 12, &got) || got != 12) return; p.x += OX; p.y += OY; f32 dx = p.x - o->pos.x, dy = p.y - o->pos.y;
        static int n; int ok = dx > -9 && dx < 9 && dy > -1 && dy < 14; if (n++ < 24) api->log("star: %d bone %d at %d %d %d, script stand-in %d %d%s\n", frames_, b, m_(p.x), m_(p.y), m_(p.z), m_(out->x), m_(out->y), ok ? "" : " NOT USED"); if (ok) *out = p; return; } }

/* the heart's animations: name, frames, repeats (Star Allies' own file) */
static char heart_anims[] =
    "Step/Enemy/DarkStar\tDown\t60\t0\n"
    "Step/Enemy/DarkStar\tDownLeft\t60\t0\n"
    "Step/Enemy/DarkStar\tDownRight\t60\t0\n"
    "Step/Enemy/DarkStar\tEscape\t93\t0\n"
    "Step/Enemy/DarkStar\tGoAway\t200\t0\n"
    "Step/Enemy/DarkStar\tLanding\t24\t0\n"
    "Step/Enemy/DarkStar\tLandingLeft\t24\t0\n"
    "Step/Enemy/DarkStar\tLandingRight\t24\t0\n"
    "Step/Enemy/DarkStar\tMain\t340\t0\n"
    "Step/Enemy/DarkStar\tPonKonEscape\t180\t0\n"
    "Step/Enemy/DarkStar\tPonKonWait\t100\t1\n"
    "Step/Enemy/DarkStar\tWait\t60\t1\n"
    "Step/Enemy/DarkStar\tWakeUp\t34\t0\n"
    "Step/Enemy/DarkStar\tWakeUpLeft\t34\t0\n"
    "Step/Enemy/DarkStar\tWakeUpRight\t34\t0\n"
    "Step/Enemy/DarkStar\tWeakMove\t90\t1\n";
/* the game's settings, as its own function hands them out; "Auto Swallow" is one of them */
static ImportFn settings_o; static u64 settings_p; static void settings_w(Ctx *c, void *u) { (void)u; settings_o(c); settings_p = c->x[0]; }
static void settings_log(void) { static int last = -1; if (!settings_p) return; int v = AT(settings_p, 12053, u8); if (v != last) api->log("star: %d Auto Swallow is %d\n", frames_, v); last = v; }
#ifdef BONE_DUMP
/* test only: which piece of the game empties his mouth, and when */
static const u32 mouth_at[] = {0x764d34, 0x96d520, 0xa40700, 0xa47480, 0xa77c3c, 0xd173ac, 0xe278a8, 0xe29208, 0xe49ba8, 0xe503c8, 0xe58154, 0xe5bb18, 0xe63808, 0xeab13c, 0xeab908, 0xeac74c, 0xeb27ac, 0xeb2924, 0xecab0c, 0xef4880, 0xf79040, 0xf7db88, 0x104eba0}; static ImportFn mouth_o[23];
static u64 mouth_(void) { u64 h = hero_(); return h ? peek(h + 528) : 0; }
static ImportFn fxs_o[2]; static void fxs_w(Ctx *c, void *u) { if (running) { static struct { u32 id, from; int n; } t[400]; static int tn; u32 id = (u32)c->x[1], from = (u32)(c->x[30] - G); int i = 0; while (i < tn && (t[i].id != id || t[i].from != from)) i++; if (i == tn && tn < 400) { t[tn].id = id; t[tn++].from = from; }
    if (i < tn && t[i].n++ < 4) { u64 p = c->x[2]; f32 x = 0, y = 0; u64 v = u ? 0 : peek(p); if (!u) { x = *(f32 *)&v; y = ((f32 *)&v)[1]; } api->log("halo: %d game effect %d by %x (%d) at %d %d, Kirby %d %d\n", frames_, id, from, (int)(u64)u, m_(x + OX), m_(y + OY), m_(heroes[0].pos.x), m_(heroes[0].pos.y)); } } fxs_o[(u64)u](c); }
static void mouth_w(Ctx *c, void *u) { u64 m = running ? mouth_() : 0; int a = m ? (int)peek(m + 40) : 0; u64 from = c->x[30]; mouth_o[(u64)u](c); int b = m ? (int)peek(m + 40) : 0; static int n; if (a != b && n++ < 80) { u64 pd = peek(peek(hero_() + 304) + 24); api->log("star: %d mouth %d to %d in %x, called from %x; buttons just pressed %x\n", frames_, a, b, mouth_at[(u64)u], (unsigned)(from - G), pd ? (unsigned)peek(pd + 5696) & 0xffff : 0); } }
static void mouth_log(void) { u64 m = mouth_(); if (!m) return; static int l[3]; int v[3] = {(int)peek(m + 40), (int)peek(m + 4388), (int)peek(m + 4696)}; if (v[0] != l[0] || v[1] != l[1] || v[2] != l[2]) { static int n; if (n++ < 200) api->log("star: %d mouth holds %d, abilities %d, weight %d\n", frames_, v[0], v[1], v[2]); } l[0] = v[0]; l[1] = v[1]; l[2] = v[2]; }
#else
#define mouth_log()
#endif
static void extras_hooks(void) {
    if (!api->hook(G + 0x10fdc20, settings_w, 0, &settings_o)) api->log("star: the settings were not found\n");
#ifdef BONE_DUMP
    api->hook(G + 0x8470b0, fxs_w, 0, &fxs_o[0]); api->hook(G + 0xaff124, fxs_w, (void *)1, &fxs_o[1]);
    for (int i = 0; i < 23; i++) if (!api->hook(G + mouth_at[i], mouth_w, (void *)(u64)i, &mouth_o[i])) api->log("star: mouth function %d not found\n", i);
#endif
    if (!api->hook(G + 0xcf47a8, swallow, 0, &orig_swallow)) api->log("star: the swallowing function was not found\n"); }
static void extras_start(void) { sa_anims(heart_anims, sizeof heart_anims - 1); sa_anims(folk_anims, sizeof folk_anims - 1); sa_node = real_node; }
static void extras_step(Ctx *c) { each(carried_ground, c); ability_log(); settings_log(); mouth_log(); }
