/* Star Gauntlet ship-door test: the exit door inside Magolor's ship opens the Arena's Whispy Woods room.
 * For the base game 1.0.0 only (addresses below). Original code; nothing of the game is in this file.
 *
 * A ship door object keeps the room it leads to at +316 and the start point in that room at +324 (from slot 6
 * of the door's map record; +320 is something else, 255 on exit doors, and stays as it is). Room numbers index the
 * game's own room table: 445-450 Other/Ship/In01-06, 451-453 Other/Ship/Out01-03, 401 Other/Arena/Boss01.
 * Both are set when the door is made (DOOR_CREATE); DOOR_UPDATE runs every frame and may set an exit door back to 451 / 452.
 *
 * It also skips the walk to the ship: STAGE_BEGIN gets the block that says which room the chosen file starts in (room at +1684).
 * A start outside the ship (451 / 452) becomes the ship's inside, 445, a value the game itself puts there in other cases.
 *
 * And it skips the world map after file and mode select: MAP_STEP makes the step that runs the map; its number at +1588
 * says what comes next (0 the map, 2 the ship). Only the first time, so leaving the ship still leads to the map.
 *
 * And it presses A through the title, file and mode screens, until the first room begins (PAD_READ fills a controller's state: its
 * number at x1, buttons at x0 + 8). The first button the player presses in these screens stops that, so another file can still be chosen.
 *
 * The sign with the ship's name (shown while loading) is only taken down by the game when a stage starts outside the ship.
 * SCREEN_SETUP does that; after a start inside, the mod plays the sign's own closing animation the same way (state 1 = closing). */
#include <stdint.h>

typedef struct { uint64_t x[32]; } Ctx;
typedef void (*ImportFn)(Ctx *c);
typedef struct {
    int version;
    int (*hook)(uint64_t addr, void (*repl)(Ctx *, void *), void *user, ImportFn *orig);
    int (*hook_name)(const char *mangled, void (*repl)(Ctx *, void *), void *user, ImportFn *orig);
    int (*unhook)(int id);
    int (*log)(const char *fmt, ...);
} KirbyModApi;

#define DOOR_CREATE 0x7100dd00f4ull
#define DOOR_UPDATE 0x7100dd3250ull
#define STAGE_BEGIN 0x71010f0354ull
#define MAP_STEP 0x71010f5a8cull
#define SCREEN_SETUP 0x7100fd8534ull
#define PLAY_ANIM 0x71008a7da0ull
#define PAD_READ 0x710110a6a0ull
#define GLOBALS 0x71016324c8ull
#define TEXT_HIDE 0x7101295799ull
#define SHIP_INSIDE 445
#define OUT_FIRST 451
#define OUT_LAST 453
#define TARGET_ROOM 401
#define TARGET_START 0

static const KirbyModApi *api;
static ImportFn orig_create, orig_update, orig_begin, orig_map, orig_setup, orig_play, orig_pad;
static int sign_up, begun, hands_off, reads;

static void on_pad(Ctx *c, void *user) {
    uint64_t st = c->x[0]; int who = *(int32_t *)c->x[1];
    (void)user;
    orig_pad(c);
    if (begun || hands_off || (who != 0 && who != 32)) return;
    if (*(uint64_t *)(st + 8) & 0xffff) { hands_off = 1; api->log("door_test: the player chooses in the menus\n"); return; }
    if (who == 0 && ++reads > 60 && reads % 24 < 8) *(uint64_t *)(st + 8) |= 1;
}

static void redirect(uint64_t door) {
    int32_t *room = (int32_t *)(door + 316), *start = (int32_t *)(door + 324);
    if (*room < OUT_FIRST || *room > OUT_LAST) return;
    api->log("door_test: exit door %d (start %d) now leads to room %d (start %d)\n", *room, *start, TARGET_ROOM, TARGET_START);
    *room = TARGET_ROOM;
    *start = TARGET_START;
}
static void on_create(Ctx *c, void *user) {
    uint64_t door = c->x[0];
    (void)user;
    orig_create(c);
    redirect(door);
}
static void on_update(Ctx *c, void *user) {
    uint64_t door = c->x[0];
    (void)user;
    orig_update(c);
    redirect(door);
}

static void on_begin(Ctx *c, void *user) {
    int32_t *p = (int32_t *)(c->x[1] + 1684);
    (void)user;
    api->log("door_test: stage begins in room %d (%d %d %d %d)\n", p[0], p[1], p[2], p[3], p[4]);
#ifdef STRAIGHT      /* test copies only: the first start goes into the boss room itself */
    if (!begun && p[0] >= OUT_FIRST && p[0] < OUT_LAST) p[0] = TARGET_ROOM, sign_up = 1; else
#endif
    if (p[0] >= OUT_FIRST && p[0] < OUT_LAST) { p[0] = SHIP_INSIDE; sign_up = 1; }
    begun = 1;
    orig_begin(c);
}

static void on_map(Ctx *c, void *user) {
    int32_t *next = (int32_t *)(c->x[0] + 1588);
    (void)user;
    orig_map(c);
    api->log("door_test: after mode select comes step %d, now 2 (the ship)\n", *next);
    if (*next == 0) *next = 2;
}

static void on_play(Ctx *c, void *user) { (void)user; orig_play(c); }
static void on_setup(Ctx *c, void *user) {
    uint64_t g, screens, sign;
    (void)user;
    orig_setup(c);
    if (!sign_up) return;
    sign_up = 0;
    g = *(uint64_t *)(*(uint64_t *)GLOBALS + 8);
    screens = *(uint64_t *)(g + 0x172ea8);
    sign = screens ? *(uint64_t *)(screens + 33136) : 0;
    api->log("door_test: the ship's name sign is %s\n", sign ? "up, closing it" : "not up");
    if (!sign) return;
    c->x[0] = sign + 3568;
    c->x[1] = TEXT_HIDE;
    orig_play(c);
    *(int32_t *)(screens + 33136 + 8) = 1;
}

__declspec(dllexport) void kirby_mod_main(const KirbyModApi *a) {
    int h1, h2, h3, h4;
    api = a;
    h1 = a->hook(DOOR_CREATE, on_create, 0, &orig_create);
    h2 = a->hook(DOOR_UPDATE, on_update, 0, &orig_update);
    h3 = a->hook(STAGE_BEGIN, on_begin, 0, &orig_begin);
    h4 = a->hook(MAP_STEP, on_map, 0, &orig_map);
    if (!a->hook(SCREEN_SETUP, on_setup, 0, &orig_setup) || !a->hook(PLAY_ANIM, on_play, 0, &orig_play)) a->log("door_test: sign hooks failed\n");
    if (!a->hook(PAD_READ, on_pad, 0, &orig_pad)) a->log("door_test: controller hook failed\n");
    a->log("door_test: hooks %d %d %d %d (0 = failed)\n", h1, h2, h3, h4);
}
