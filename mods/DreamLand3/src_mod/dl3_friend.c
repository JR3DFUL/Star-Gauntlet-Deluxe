/* dl3_friend.c - the six friends in the rest rooms, for the original Kirby of 1997. Included by dl3_walk.c. Own code; nothing of the game is in this file.
   In each rest room one of the six stands and waits, as in the original's own rooms for that: made by its own routine, in the same program in which Kirby is (dl3_world_friend). X beside him and Kirby rides, X again and he gets off, and the
   friend stays where he is: the original's own way. The one he has already never waits there, as in the original.
   He rides into the next rooms and fights (DL3_FRIEND). There the original starts with him: only then he is its "own" friend, who is hit in Kirby's place. The health is one for both. That start takes a fifth of a second; it is made beside the game as soon as he rides */
#include "../src/dl3_friends.h"
#define WAIT_X 10.25f      /* on the floor left of the door; the two stands are right of it */
static Dl3 ridden /* as they are right after a start with that friend */; static volatile int ridden_is = -1, ridden_busy; static int ridden_want = -1, friend_now = -1;
static u32 ridden_make(void *u) { int f = (int)(u64)u; Dl3With w = {0, f, 0}; u32 t = GetTickCount(); if (dl3_start_world(&ridden, rom, sizeof rom, start_file, start_size, &w, land, 0)) ridden_is = f; api->log("dl3: a start with %s: %s, %d ms\n", friend_name(f), ridden_is == f ? "ready" : "failed", (int)(GetTickCount() - t)); ridden_busy = 0; return 0; }
static void ridden_step(void) { if (ridden_want < 0 || ridden_want == ridden_is || ridden_busy) return; ridden_is = -1; ridden_busy = 1; if (!CreateThread(0, 0, ridden_make, (void *)(u64)ridden_want, 0, 0)) ridden_busy = 0, ridden_want = -1; }
/* a room begins, or he is put somewhere: with whom */
static const Dl3 *friend_first(void) { int f = friend_kept(); friend_now = f; if (f < 0) return &first_; if (ridden_want != f) ridden_want = f; ridden_step(); u32 t = GetTickCount(); while (ridden_is != f && (ridden_busy || ridden_want == f) && GetTickCount() - t < 3000) { Sleep(1); ridden_step(); } t = GetTickCount() - t; if (t > 2) api->log("dl3: %d waited %d ms for %s\n", frames, (int)t, friend_name(f));
    if (ridden_is != f) { friend_now = -1; return &first_; } return &ridden; }
/* the original draws what is within its own picture, 256 points wide; Deluxe shows more. A friend who waits farther away is drawn as he was seen last (he only blinks there) */
static struct { u8 px[64 * 64]; u32 pal[256]; int w, h, slot, dx, dy; } far_pic;
static int wait_slot, wait_x, wait_y;      /* the friend on whom nobody rides, where he is in this picture */
static int wait_whole(void) { return wait_x - 26 >= dv.cam_x && wait_x + 26 <= dv.cam_x + 256 && wait_y - 34 >= dv.cam_y && wait_y + 14 <= dv.cam_y + 184; }
static int waits_cut(const Dl3Group *g) { return wait_slot && g->slot == wait_slot && (!wait_whole() || wait_new); }
static void wait_keep(const Dl3Group *g, const u8 *b, const u32 *pal, int w, int h) { if (!wait_slot || g->slot != wait_slot || !wait_whole() || w > 64 || h > 64) return; memcpy(far_pic.px, b, (u64)(w * h)); memcpy(far_pic.pal, pal, sizeof far_pic.pal); far_pic.w = w; far_pic.h = h; far_pic.slot = wait_slot; far_pic.dx = dv.cam_x * 2 + g->minx + g->maxx - wait_x * 2; far_pic.dy = dv.cam_y + g->maxy - wait_y; }
static void wait_draw(f32 z) { if (!wait_slot || wait_new || far_pic.slot != wait_slot || wait_whole()) return;
    PixThing t = {0}; t.px = far_pic.px; t.w = far_pic.w; t.h = far_pic.h; t.pal = far_pic.pal; t.ncol = 256; t.at = (PixV3){(wait_x + far_pic.dx * .5f) / 16, -(wait_y + far_pic.dy) / 16.f, z - .5f}; t.scale = 1 / 16.f; t.look = look; t.thick = 4; pix_draw(1 + (wait_slot & 63), &t); }
static int rest_room(void) { char b[4]; return GetEnvironmentVariableA("DL1_KEEP", b, 4) && dxg_grid && dxg_w == 27 && dxg_h == 15; }      /* the hub says so (hub.c on_run); all of them are this large, and no other room of a run is */
static u32 wait_dice(u32 n) { static u32 s; s = (s ^ GetTickCount()) * 1664525 + 1013904223 + (u32)frames; return (s >> 12) % n; }
static int wait_room, wait_at = -99;      /* which room it was asked for, and when */
static s32 wait_fx, wait_fy;
/* he is made beside Kirby, where the original draws him whole, and stands at his place as soon as it has done that once; until then he is not shown */
static void wait_begin(void) {
    wait_at = frames; if (!rest_room()) return; int x = (int)WAIT_X, y = 8; while (y >= 0 && !dxg_cell(x, y).land) y--; if (y < 0 || dxg_cell(x, y + 1).land) { api->log("dl3: %d no floor for a friend\n", frames); return; } f32 floor_ = y + dxg_cell(x, y).tl;
    int mine = friend_now, who = (int)wait_dice(mine < 0 ? 6 : 5); if (mine >= 0 && who >= mine) who++;
#ifdef TEST_FRIEND      /* test only: one after the other */
    { static int last = -1; char w[4]; if (last < 0) last = GetEnvironmentVariableA("TEST_FR", w, 4) == 1 ? w[0] - '0' + 5 : 5; do last = (last + 1) % 6; while (last == mine); who = last; }
#endif
    wait_fx = px_of(WAIT_X); wait_fy = px_of(-floor_); int r = dl3_world_friend(&dl, who, dv.kx > wait_fx ? dv.kx - 24 : dv.kx + 24, dv.ky + FEET); wait_new = r ? 60 : 0; far_pic.slot = 0; api->log("dl3: %d in this room waits %s, at %d %d, he has %s\n", frames, r ? friend_name(who) : "nobody", wm(WAIT_X), wm(floor_), friend_name(mine)); }
/* before the original's step */
static void wait_step(u64 h) { (void)h; ridden_step();
    /* another room (a new Kirby, another scene; pix.c). The hub tells only that he leaves (star_leave) when another module plays the next room, and inside a run no stage begins: from a rest room into one of Deluxe's own fights, and back, nothing else says it */
    if (px_rooms != wait_room) { wait_room = px_rooms; if (frames - wait_at > 30) wait_due = 1; }
    if (!wait_due) return; if (!rest_room()) { if (++wait_due > 60) wait_due = 0; return; } if (dl.put_due || !dl3_at_rest(&dl)) return; wait_due = 0; if (!wait_slot && !wait_new) wait_begin(); }
/* after the original's step */
static void friend_step(Ctx *c, u64 h) { (void)c; (void)h; s32 x, y; if (dl.fight != DL3_F_RUN) return;
    wait_slot = dl3_world_waits(&dl, &x, &y); wait_x = (int)x; wait_y = (int)y; if (!wait_slot && !wait_new) far_pic.slot = 0;
    if (wait_new) { int seen = 0; for (int i = 0; i < dv.ngroup; i++) seen |= wait_slot && dv.group[i].slot == wait_slot && wait_whole(); if (seen || !--wait_new) { wait_new = 0; dl3_world_friend_to(&dl, wait_fx, wait_fy); api->log("dl3: %d he is seen, slot %d%s\n", frames, wait_slot, seen ? "" : ", not whole"); } }
    int f = dl3_world_rides(&dl); if (f == friend_now) return; if (f < 0 && !dl3_at_rest(&dl) && dv.kstate == 0x0d) return;
    api->log("dl3: %d he %s %s\n", frames, f < 0 ? "gets off" : "rides on", friend_name(f < 0 ? friend_now : f)); friend_now = f; friend_keep(f); if (f >= 0) ridden_want = f; }
/* X: on a friend or beside one it is the original's X (off, on), else its SELECT, which lets go of the ability. What it is, is decided when it is pressed */
static u16 friend_key(int down) { static u16 is; if (!down) return is = 0; if (!is) { int dx = wait_x - dv.kx, dy = wait_y - dv.ky; is = dl3_world_rides(&dl) >= 0 || (wait_slot && dx > -20 && dx < 20 && dy > -14 && dy < 14) ? SN_X : SN_SELECT; } return is; }
/* The way up to the door is 48 points, and with a friend a jump is 51. As for the Kirby of 1995 the door opens from the ground right below it as well while he rides: the game's own question (e807a0: is there a door
   where he stands?) is put as if he stood up there. Without a friend, and anywhere but in a rest room, it is not touched */
#define DOOR_UP 3.f
static ImportFn orig_here; static void here(Ctx *c, void *u) { (void)u; u64 h = pix_hero(), l = h && c->x[0] == dxg_peek(h + 1120) ? dxg_peek(h + 264) : 0; f32 *y = l ? (f32 *)(l + 36) : 0, was = y ? *y : 0;
    if (!y || !on || was > 5.5f || friend_now < 0 || ride || !(on_ground() || led) || !rest_room()) { orig_here(c); return; } *y = was + DOOR_UP; orig_here(c); *y = was; }
static int friend_start(const KirbyModApi *a) { int f = friend_kept(); if (f >= 0) ridden_want = f; return a->hook(DXG + 0xe807a0, here, 0, &orig_here) != 0; }
