/* dl2_friend.c - Rick, Kine and Coo in the rest rooms, for the original Kirby of 1995. Included by dl2_walk.c. Own code; nothing of the game is in this file.
   In each rest room one of the three stands and waits, by the original's own program (object 1E, who comes out of the bag) but without the bag: a second Dl2 in which nothing else is seen. A touch, by the original's own question, and he has
   him, by the original's own way (2:7340). Who it is: the original's own odds, 4, 2 and 3 of 9; there the friend he already has never comes (another one, Gooey, does), so here it is one of the other two. If he takes another one, that one takes the first one's place, as there.
   From then on the friend takes the blows and the display of his health is the friend's, as the original's panel does it; when he has none left he runs away, and Kirby goes on with his own. He goes along into the next rooms and fights (DL2_FRIEND). */
__declspec(dllimport) u32 GetTickCount(void);
#define WAIT_X 10.25f      /* on the floor left of the door; the two stands are right of it */
static Dl2 wait_dl; static Dl2View wait_dv; static int waiting /* who */, wait_seen, friend_had, friend_soon /* on the way up to one: his health is not yet there */, friend_down /* the friend has no health left: the original has still to be told */, friend_hit = -9 /* when the last blow counted */;
static const Dl2Group *wait_group(void) { if (waiting) for (int i = 0; i < wait_dv.ngroup; i++) if (dl2_friend_group(&wait_dl, &wait_dv.group[i])) return &wait_dv.group[i]; return 0; }
static void wait_draw(f32 z) { const Dl2Group *q = wait_group(); if (!q) return; static Dl2Group g; g = *q; g.slot = 40; thing(&g, z - .5f); }
static int rest_room(void) { char b[4]; return GetEnvironmentVariableA("DL1_KEEP", b, 4) && dxg_grid && dxg_w == 27 && dxg_h == 15; }      /* the hub says so (hub.c on_run); all of them are this large, and no other room of a run is */
static u32 wait_dice(u32 n) { static u32 s; s = (s ^ GetTickCount()) * 1664525 + 1013904223 + (u32)frames; return (s >> 12) % n; }
static int wait_room, wait_at = -99;      /* which room it was asked for, and when */
static void wait_begin(void) {
    waiting = 0; wait_at = frames; if (!rest_room()) return; int x = (int)WAIT_X, y = 8; while (y > 0 && !dxg_cell(x, y).land) y--; if (!y || dxg_cell(x, y + 1).land) { api->log("dl2: %d no floor for a friend\n", frames); return; } f32 floor_ = y + dxg_cell(x, y).tl;
    static const u8 odds[4] = {0, 4, 2, 3}; int mine = dl2_friend(&dl), all = 0, who = 0; for (int i = 1; i < 4; i++) if (i != mine) all += odds[i]; int n = (int)wait_dice((u32)all);
#ifdef TEST_FRIEND      /* test only: one after the other */
    { static int last = -1; char w[4]; if (last < 0) last = GetEnvironmentVariableA("TEST_FR", w, 4) == 1 ? w[0] - '1' : 0; do last = last % 3 + 1; while (last == mine); n = 0; for (int i = 1; i < last; i++) if (i != mine) n += odds[i]; }
#endif
    for (int i = 1; i < 4 && !who; i++) if (i != mine) { if (n < odds[i]) who = i; n -= odds[i]; }
    u32 t = GetTickCount(); if (dl2_friend_show(&wait_dl, &dl, who, px_of(WAIT_X), px_of(-floor_))) waiting = who; api->log("dl2: %d in this room waits %s, at %d %d, he has %s; %d ms\n", frames, friend_name[waiting], wm(WAIT_X), wm(floor_), friend_name[mine], (int)(GetTickCount() - t)); wait_seen = 0; wait_dv.ngroup = 0; }
#ifdef TEST_FRIEND
static int test_blow;
#endif
/* before the original's step: the one who waits makes his, and the original is told where he is */
static void wait_step(u64 h) {
    /* another room (a new Kirby, another scene; pix.c). The hub tells only that he leaves (star_leave) when another module plays the next room, and inside a run no stage begins: from a rest room into one of Deluxe's own fights, and back, nothing else says it */
    if (px_rooms != wait_room) { wait_room = px_rooms; if (frames - wait_at > 30) waiting = 0, wait_due = 1; }
    if (wait_due && (rest_room() || ++wait_due > 60)) { if (!rest_room()) { char b[4]; api->log("dl2: %d nobody waits here: rest room %d, room %d x %d\n", frames, (int)GetEnvironmentVariableA("DL1_KEEP", b, 4), dxg_w, dxg_h); } wait_due = 0; wait_begin(); }
#ifdef TEST_FRIEND      /* test only: with the friend up to the door, a jump of the original's as high as it goes */
    if (!waiting && !led && dl2_friend(&dl) && rest_room() && put_at.y < 7.5f) { static int t; f32 a = 13.5f - dv.kx / 4096.f; t++; gb_buttons = a > .4f ? GB_RIGHT : a < -.4f ? GB_LEFT : dl2_friend(&dl) == 3 && t % 80 < 35 ? GB_A : 0; /* Rick and Kine: Up from the ground */ }
    { static int f; int fr = dl2_friend(&dl); if (rest_room() || dxg_w == 112 || !fr) f = 0; else if (!led && ++f == 90) power_due = fr == 1 ? DL2_P_BURNING : fr == 2 ? DL2_P_SPARK : DL2_P_BURNING, api->log("dl2: %d test: %s gets %s\n", frames, friend_name[fr], power_name[power_due]);      /* a move of his own at the boss; later blows until he is gone */
        if (f > 850 && f % 140 == 0) test_blow = 1; }
#endif
    if (!waiting) return; dl2_step(&wait_dl, 0, &wait_dv); const Dl2Group *q = wait_group(); if (q && !wait_seen++) api->log("dl2: %d %s is seen, %d x %d\n", frames, friend_name[waiting], q->maxx - q->minx, q->maxy - q->miny);
    if (q && !led && !ride && !friend_down && HP(h) > 0) dl2_friend_meet(&dl, waiting, q->x, q->y);
#ifdef TEST_FRIEND      /* test only: he goes to him */
    if (!led && wait_seen > 60 && q) gb_buttons = q->x > dv.kx ? GB_RIGHT : GB_LEFT;
#endif
}
/* the display of a player's health is told when somebody else than the game changes it: 0xfa8344 down, 0x7eb1a4 on the gauge inside up */
static ImportFn gauge_fn[2]; static void gauge_through(Ctx *c, void *u) { gauge_fn[(int)(u64)u](c); }
static void gauge_tell(Ctx *c, u64 h, int up) {
    u64 all = dxg_peek(dxg_peek(dxg_peek(h) + 232) + 208), g = all ? dxg_peek(all + (u64)DXAT(h, 148, int) * 4448 + 26256) : 0; if (!g || HP_MAX(h) <= 0 || !gauge_fn[up]) return;
    f32 *v = (f32 *)(c->x + 32), kv[128]; u64 k[31]; for (int i = 0; i < 31; i++) k[i] = c->x[i]; for (int i = 0; i < 128; i++) kv[i] = v[i]; v[0] = (f32)HP(h) / (f32)HP_MAX(h); v[1] = v[2] = v[3] = 0; c->x[0] = up ? g + 16 : g; gauge_fn[up](c); for (int i = 0; i < 31; i++) c->x[i] = k[i]; for (int i = 0; i < 128; i++) v[i] = kv[i]; }
/* nobody falls while a friend is with him: the friend goes. Deluxe asks here (e721e0) whether a player has no health left */
static void friend_guard(u64 h) { if ((friend_had > 0 || friend_soon) && on && HP(h) <= 0) { if (!friend_down && hp_was > 0 && (unsigned)(frames - friend_hit) > 2 && dl2_world_guard(&dl)) { HP(h) = hp_was; return; } /* the original's rule: while he blinks, and as Burning or Stone, nothing happens to him */ HP(h) = 1; if (friend_down) return; friend_down = 1; api->log("dl2: %d %s has no health left\n", frames, friend_name[friend_had]); } }
/* With a friend he may not get up to the door: Rick and Kine cannot fly, and the original's jump is 49 pixels high, the way up 48. So from the ground right below it the door opens too, by Up. The game's own question (e807a0: is there a door
   where he stands?) is put as if he stood up there: the same door, the same width, and all the rest is as always. Without a friend, and anywhere but in a rest room, it is not touched */
#define DOOR_UP 3.f
static ImportFn orig_here; static void here(Ctx *c, void *u) { (void)u; u64 h = pix_hero(), l = h && c->x[0] == dxg_peek(h + 1120) ? dxg_peek(h + 264) : 0; f32 *y = l ? (f32 *)(l + 36) : 0, was = y ? *y : 0;
    if (!y || !on || was > 5.5f || !dl2_friend(&dl) || friend_soon || ride || !(dv.konground || led) || !rest_room()) { orig_here(c); return; } *y = was + DOOR_UP; orig_here(c); *y = was; }
static ImportFn orig_dead; static void dead_check(Ctx *c, void *u) { (void)u; u64 h = dxg_peek(c->x[0]); if (h && h == px_hero) {
#ifdef TEST_FRIEND      /* test only: a blow of Deluxe's */
    if (test_blow) { test_blow = 0; if (HP(h) > 0) { HP(h) -= 7; api->log("dl2: %d test: a blow of 7, display %d\n", frames, HP(h)); } }
#endif
    friend_guard(h); } orig_dead(c); }
static int friend_start(const KirbyModApi *a) { return (a->hook(DXG + 0xe807a0, here, 0, &orig_here) != 0) + (a->hook(DXG + 0xe721e0, dead_check, 0, &orig_dead) != 0) + (a->hook(DXG + 0xfa8344, gauge_through, 0, &gauge_fn[0]) != 0) + (a->hook(DXG + 0x7eb1a4, gauge_through, (void *)1, &gauge_fn[1]) != 0); }
/* a room begins, or he is put somewhere: the friend is with him who was with him last, also when another module played that fight */
static void friend_enter(u64 h) { int health, own, f = friend_kept(&health, &own); if (friend_soon) return; if (f != dl2_friend(&dl) || (f && health != dl2_friend_health(&dl))) api->log("dl2: %d with him comes %s, health %d of 6, his own %d of 12\n", frames, friend_name[f], health, own); if (f || dl2_friend(&dl)) dl2_friend_set(&dl, f, health, f ? own : 0); friend_had = f; friend_down = 0;
    if (f && HP(h) > 0) { int top = HP_MAX(h), n = health * top / 6; if (n > 0 && (HP(h) * 6 + top - 1) / top != health) HP(h) = n; } }
/* after the original's step */
static void friend_step(Ctx *c, u64 h) {
    int f = dl2_friend(&dl); if (dl.fr_took) { api->log("dl2: %d he touches %s\n", frames, friend_name[waiting]); dl.fr_took = 0; waiting = 0; } friend_soon = f && dv.kanim == 0x0F; if (friend_soon || dl.fight != DL2_F_RUN) return;
    if (f != friend_had) { int top = HP_MAX(h), n = f ? dl2_friend_health(&dl) * top / 6 : dl2_own_health(&dl) * top / 12, was = HP(h); if (n < 1) n = 1; if (was > 0 && top > 0) { HP(h) = n; gauge_tell(c, h, n > was); }
        api->log("dl2: %d %s is with him now, health %d of 6; his own %d of 12; the display %d to %d of %d\n", frames, friend_name[f], f ? dl2_friend_health(&dl) : 0, dl2_own_health(&dl), was, HP(h), top); friend_had = f; friend_down = 0; }
    static int told = -1; int now = f ? f << 8 | dl2_friend_health(&dl) << 4 | dl2_own_health(&dl) : 0; if (now != told || (!f && frames % 60 == 0)) told = now, friend_keep(f, dl2_friend_health(&dl), dl2_own_health(&dl)); }
