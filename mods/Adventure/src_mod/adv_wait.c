/* adv_wait.c - part of adv_walk.c: five abilities of 1993 that neither a thing of Deluxe's nor a boss of our fights gives (Laser, Ball, Light, U.F.O., and Throw, whose turtle lies in water). In some rest rooms of a boss run one of the
   original's own creatures stands there for the original Kirby: it does what it does in its own room (src/adv_idle.c, from the player's own game), it hurts nobody, and he breathes it in and swallows it by the original's rules.
   Everybody else walks past it. Its place is on the floor left of the door, further left than the one where the friends of 1995 wait (src_mod/dl2_friend.c), so the two could stand there together. */
#define WAIT_X 8.75f
__declspec(dllimport) u32 GetTickCount(void);
static AdvIdle idle_; static int waiting, wait_t; static f32 wait_x, wait_y /* the ground under it */; static int wait_pull;
static int rest_room(void) { char b[4]; return GetEnvironmentVariableA("DL1_KEEP", b, 4) && dxg_grid && dxg_w == 27 && dxg_h == 15; }      /* the hub says so (hub.c on_run) */
static u32 wait_dice(u32 n) { static u32 s; s = (s ^ GetTickCount()) * 1664525 + 1013904223 + (u32)frames; return (s >> 12) % n; }
/* the original needs about half a second to show one: it does so beside the game, and the creature is there as soon as it is ready */
__declspec(dllimport) void *CreateThread(void *, u64, u32 (*)(void *), void *, u32, u32 *); __declspec(dllimport) int CloseHandle(void *);
static volatile int idle_state /* 1 = being made, 2 = ready, 3 = there is none */; static int idle_want; static u32 idle_ms;
static u32 idle_make(void *u) { static Adv other; u32 t = GetTickCount(); (void)u; int ok = adv_idle(&other, rom, sizeof rom, idle_want, &idle_); idle_ms = GetTickCount() - t; idle_state = ok ? 2 : 3; return 0; }
static f32 wait_floor(f32 fx, int y) { int x = (int)fx; while (y > 0 && !dxg_cell(x, y).land) y--; return !y || dxg_cell(x, y + 1).land ? -1 : y + dxg_cell(x, y).tl; }
static int wait_room, wait_at = -99;      /* which room it was asked for, and when */
static void wait_begin(void) {
    wait_at = frames;
    static const u8 who[5] = {5, 17, 20, 22, 23}, odds[5] = {4, 4, 4, 3, 1}; waiting = 0; if (!rest_room()) return; int n = (int)wait_dice(21), i = 0;      /* 5 of 21 rooms have nobody; the U.F.O. is the rarest, as in the original */
#ifdef TEST_WAIT      /* test only: one after the other */
    { static int k; n = 0; for (i = 0; i < k % 5; i++) n += odds[i]; k++; }
#endif
    for (i = 0; i < 5 && n >= odds[i]; i++) n -= odds[i]; if (i == 5) { api->log("adv: %d nothing waits in this room\n", frames); return; }
    f32 y = wait_floor(WAIT_X, 8); if (y < 0) { api->log("adv: %d no floor for what waits\n", frames); return; } waiting = 2; wait_t = wait_pull = 0; wait_x = WAIT_X; wait_y = y; if (idle_state == 2 && idle_want == who[i]) return; idle_want = who[i]; idle_state = 1; void *h = CreateThread(0, 1 << 20, idle_make, 0, 0, 0); if (h) CloseHandle(h); else idle_make(0); }
static void wait_ready(void) {
    if (idle_state == 1) return; waiting = idle_state == 2; api->log(waiting ? "adv: %d in this room waits one that gives %s, at %d %d: %d poses, %d steps round; %d ms\n" : "adv: %d the original does not show the one with %s\n", frames, power_name[idle_want], wm(wait_x), wm(wait_y), idle_.poses, idle_.steps, (int)idle_ms); }
static f32 wait_mid(void) { return wait_y * 16 + idle_.floats + idle_.low; }      /* its middle, pixels above 0 */
/* before the original's step: it is offered to him, and he pulls it in by his own rule */
static void wait_step(void) {
    /* another room (a new Kirby, another scene; pix.c). The hub tells only that he leaves (star_leave) when another module plays the next room, and inside a run no stage begins */
    if (px_rooms != wait_room) { wait_room = px_rooms; if (frames - wait_at > 30) waiting = 0, wait_due = 1; }
    if (wait_due && idle_state != 1 && (rest_room() || ++wait_due > 60)) { if (!rest_room()) { char b[4]; api->log("adv: %d nothing waits here: rest room %d, room %d x %d\n", frames, (int)GetEnvironmentVariableA("DL1_KEEP", b, 4), dxg_w, dxg_h); } wait_due = 0; wait_begin(); }
#ifdef TEST_WAIT
    if (waiting == 2 || (wait_due && rest_room())) nes_buttons = 0; if (waiting != 1 && rest_room() && dv.kmouth) nes_buttons = frames % 40 < 6 ? NES_DOWN : 0;
#endif
    if (waiting == 2) wait_ready(); if (waiting != 1) return; wait_t++;
    if (led || leaving || gone) return; int r = adv_world_offer(&dl, 2, px_of(wait_x), -(s32)(wait_mid() * 256), 8 * 256, 8 * 256, idle_.power); if (r == 2) { waiting = 0; api->log("adv: %d he has it in his mouth\n", frames); return; }
    if (r == 1 && !wait_pull) api->log("adv: %d he pulls it in\n", frames); if (r != 1 && wait_pull) { f32 y = wait_floor(wait_x, (int)wait_y + 1); if (y >= 0) wait_y = y; } wait_pull = r == 1;
#ifdef TEST_WAIT      /* test only: he goes there, breathes in and swallows */
    { f32 a = wait_x - dv.kx / 4096.f; if (wait_t > 4 && adv_power() >= 0) nes_buttons = wait_t % 40 < 3 ? NES_SELECT : 0; /* rid of the last one, as soon as he stands */ else if (wait_t > 20) nes_buttons = r == 1 ? NES_B : a < -2.5f ? NES_LEFT : a > 2.5f ? NES_RIGHT : (a < 0) != (dv.kfacing != 0) ? (a < 0 ? NES_LEFT : NES_RIGHT) : wait_t % 90 < 70 ? NES_B : 0; }
#endif
}
static void wait_draw(f32 z) {
    if (waiting != 1) return; static AdvGroup g; int t = wait_t % idle_.steps; g = idle_.g[idle_.pose[t]]; g.slot = 29; g.x = px_of(wait_x); g.y = -(s32)(wait_mid() * 256) + idle_.up[t] * 256;
    if (wait_pull) { AdvPull p[4]; int n = adv_world_pulls(&dl, p, 4); for (int i = 0; i < n; i++) if (p[i].id == 2) { g.x = p[i].x; g.y = p[i].y; wait_x = p[i].x / 4096.f; } }
    thing_obj = idle_.obj; thing(&g, z - .5f); thing_obj = 0; }
