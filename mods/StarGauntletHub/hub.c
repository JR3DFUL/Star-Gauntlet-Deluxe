/* Star Gauntlet test hub: Magolor's ship with everything open and a character select; the exit door leads to the boss named at the start.
 * For the base game 1.0.0 only (addresses below). Original code; nothing of the game is in this file.
 *
 * Exit door: a ship door keeps the room it leads to at +316 and the start point there at +324 (slot 6 of its record in the room file).
 *   The two side rooms (copy abilities, challenges) are not used for now: their doors are taken out of the room's list and the ways to them closed.
 * Character select: the game's own mask clerk (kind 105 of a room's objects, on the world maps and in the Arena's entrance) stands in the ship,
 *   in the place of a start point that only one scene of the story uses (ROOM_LOAD is the first to read the room's list, ROOM_MAKE makes its objects).
 *   The mask a player wears says who plays: see choose().
 * Bosses: each is a code mod of its own, made to run alone. This one loads them all and stands between them and the game: a hook of a
 *   boss that is not chosen goes straight on to the original. Their files are looked up whenever the game opens one, so the folder of a boss
 *   that is not chosen is simply called romfs.off. So a later screen can start any of them, one after the other, without a restart.
 * Unlocks: the starter gives the game a copy of the save; there every level counts as cleared, every ship door as open, every mask as owned.
 * The way into the ship (no walk, no world map, A through the menus, the ship's name sign) is the same as in the ship-door test. */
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
#define ROOM_MAKE 0x7100d8a134ull
#define SAVE_GET 0x71010fdc20ull
#define SHIP_ALL 450       /* the ship's inside with all parts found */
#define ARENA 401
#define ROOM_LOAD 0x7100ef89a4ull
#define PEEK(a, t) (*(t *)(a))
typedef uint64_t u64; typedef uint32_t u32; typedef uint8_t u8;
__declspec(dllimport) void *LoadLibraryA(const char *); __declspec(dllimport) void *GetProcAddress(void *, const char *); __declspec(dllimport) u32 GetEnvironmentVariableA(const char *, char *, u32);
__declspec(dllimport) void *CreateFileA(const char *, u32, u32, void *, u32, u32, void *); __declspec(dllimport) int ReadFile(void *, void *, u32, u32 *, void *); __declspec(dllimport) u32 GetFileSize(void *, u32 *); __declspec(dllimport) int CloseHandle(void *);
__declspec(dllimport) void *VirtualAlloc(void *, u64, u32, u32); __declspec(dllimport) void *CreateThread(void *, u64, u32 (*)(void *), void *, u32, u32 *);
int _fltused; __declspec(dllimport) int ReadProcessMemory(void *, const void *, void *, u64, u64 *);
void *memset(void *d, int c, u64 n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; } void *memcpy(void *d, const void *q, u64 n) { u8 *p = d; const u8 *s = q; while (n--) *p++ = *s++; return d; }
static void put(char *d, int n, const char *a, const char *b, const char *c) { int k = 0; const char *l[3] = {a, b, c}; for (int i = 0; i < 3; i++) for (const char *p = l[i]; *p && k < n - 1; p++) d[k++] = *p; d[k] = 0; }

static const KirbyModApi *api;
static ImportFn orig_create, orig_update, orig_begin, orig_map, orig_setup, orig_play, orig_pad;
static int sign_up, begun, hands_off, reads;

/* ---- the bosses' own code mods */
enum { M_ALLIES, M_YGGY, M_DREAM, M_DREAM2, M_WALK, MODS };
static const struct { const char *file, *files, *env, *val; } MOD[MODS] = {      /* code; folder of its files (0: names of its own, always there); its setting while it starts */
    {"StarAlliesWhispy\\star_whispy.off", "StarAlliesWhispy\\romfs", 0, 0}, {"StarAlliesYggy\\star_whispy.off", "StarAlliesYggy\\romfs", 0, 0},
    {"DreamLand\\dl1_fight.off", 0, "DL1_KIRBY", "0"}, {"StarGauntletHub\\dl1_fight2.off", 0, "DL1_KIRBY", "1"}, {"DreamLand\\dl1_world.off", 0, "DL1_WORLD", "1"}};
static const struct { const char *name; int mod; } BOSS[] = {      /* HUB_BOSS, from the starter */
    {"Whispy Woods (Return to Dream Land Deluxe)", -1}, {"Whispy Woods (Star Allies)", M_ALLIES}, {"Yggy Woods (Star Allies)", M_YGGY}, {"Whispy Woods (Dream Land)", M_DREAM}};
enum { BOSSES = sizeof BOSS / sizeof *BOSS };
/* Characters: the mask a player wears (its number in the game's list of masks, kept in the save) */
enum { MASK_KIRBY_GREEN = 3, MASK_WADDLE_DEE = 9, MASK_BONKERS = 13, MASK_STAFF_DEE = 84, MASKS = 86, WORN = 11520, OWNED = 11544, CLERK_OPEN = 10681 /* in the story he opens later */, CLERK_KIND = 105, CLERK_X = 880, CLERK_Y = 512, SPARE_START = 20, SIDE_L = 608, SIDE_R = 1056, SIDE_FLOOR = 400, WALL_L = 35, WALL_R = 62      /* the middle of the ship is x 38 to 59, its floor at y 32 */ };
static u64 save_at; static int worn(int p) { return save_at ? PEEK(save_at + WORN + 4 * p, int32_t) : 0; }
static void (*new_options[MODS])(void); static int friend_now = -1;
static int there[MODS], chosen = -2, chosen_mod = -1, loading = -1; static char mods_dir[260];
static int (*move_file)(const char *, const char *, u32); static int (*set_env)(const char *, const char *);
typedef struct { int mod, always; void (*repl)(Ctx *, void *); void *user; ImportFn *orig, own; } Gate; static Gate gate[700]; static int gates;
static int active(void) { return chosen_mod; }
static void through_gate(Ctx *c, void *u) { Gate *g = u; if (g->always || g->mod == active()) g->repl(c, g->user); else (*g->orig)(c); }
static Gate *new_gate(uint64_t addr, void (*repl)(Ctx *, void *), void *user, ImportFn *orig) { if (gates == 700) return 0; Gate *g = &gate[gates++]; *g = (Gate){loading >= 0 ? loading : active(), addr == STAGE_BEGIN, repl, user, orig, 0}; if (!orig) g->orig = &g->own; return g; }
static int hook_for(uint64_t addr, void (*repl)(Ctx *, void *), void *user, ImportFn *orig) { Gate *g = new_gate(addr, repl, user, orig); return g ? api->hook(addr, through_gate, g, g->orig) : 0; }
static int hook_name_for(const char *name, void (*repl)(Ctx *, void *), void *user, ImportFn *orig) { Gate *g = new_gate(0, repl, user, orig); return g ? api->hook_name(name, through_gate, g, g->orig) : 0; }
static void load_all(void) { static KirbyModApi mine; mine = *api; mine.hook = hook_for; mine.hook_name = hook_name_for;
    for (int i = 0; i < MODS; i++) { char p[300]; put(p, 300, mods_dir, "\\", MOD[i].file); void *m = LoadLibraryA(p); void (*start)(const KirbyModApi *) = m ? (void (*)(const KirbyModApi *))GetProcAddress(m, "kirby_mod_main") : 0;
        int had = gates; new_options[i] = m ? (void (*)(void))GetProcAddress(m, "star_options") : 0; if (start) { if (MOD[i].env) set_env(MOD[i].env, MOD[i].val); loading = i; start(&mine); loading = -1; if (MOD[i].env) set_env(MOD[i].env, "0"); there[i] = gates > had; } api->log("hub: %s: %s, %d hooks\n", MOD[i].file, there[i] ? "ready" : "not there", gates - had); } }

/* Star Allies' folders carry one changed script file, read once when the game starts: Whispy's order of attacks. For Deluxe's own Whispy the few changed bytes are put back in memory (both files are the player's own) */
static u8 *script_new, *script_old, *script_at; static u32 script_n, from_, to_;
static u8 *read_all(const char *p, u32 *n) { void *f = CreateFileA(p, 0x80000000u, 1, 0, 3, 0, 0); if (f == (void *)-1) return 0; *n = GetFileSize(f, 0); u8 *b = VirtualAlloc(0, *n, 0x3000, 4); u32 k = 0; if (b && (!ReadFile(f, b, *n, &k, 0) || k != *n)) b = 0; CloseHandle(f); return b; }
typedef struct { u64 base, abase; u32 aprot, p0; u64 size; u32 state, prot, type, p1; } Region; static u64 (*query)(const void *, Region *, u64); 
static void script_for(int own);
static u32 search(void *u) { (void)u; enum { CHUNK = 1 << 20 }; Region r; u64 a = 0x10000, got; u32 off = (from_ - 256) & ~7u, len = to_ - off; const u64 k0 = *(u64 *)(script_new + off); u8 *b = VirtualAlloc(0, CHUNK + 4096, 0x3000, 4); if (!b || len > 4096) return 0;
    while (!script_at && query((void *)a, &r, sizeof r) && r.base + r.size > a) { a = r.base + r.size; if (r.state != 0x1000 || !(r.prot & 0x44) || (r.prot & 0x100) || r.size < script_n || (r.base <= (u64)script_new && a > (u64)script_new) || (r.base <= (u64)script_old && a > (u64)script_old)) continue;
        for (u64 p = r.base; p < a && !script_at; p += CHUNK) { u64 n = a - p < CHUNK + 4096 ? a - p : CHUNK + 4096; if (!ReadProcessMemory((void *)-1, (void *)p, b, n, &got)) continue;
            for (u64 i = 0; i + len <= n && i < CHUNK; i += 8) if (*(u64 *)(b + i) == k0) { u32 k = 0; while (k < len && b[i + k] == script_new[off + k]) k++; if (k == len) { script_at = (u8 *)p + i - off; break; } } } }
    api->log("hub: Deluxe's script file %s\n", script_at ? "found in memory" : "was not found in memory"); if (chosen >= 0) script_for(chosen_mod != M_ALLIES && chosen_mod != M_YGGY); return 0; }
static void script_start(void) { char p[300], d[260]; u32 n = 0, m = 0; put(p, 300, mods_dir, "\\StarAlliesWhispy\\romfs\\basil\\ScnStep.bin", ""); script_new = read_all(p, &n); if (GetEnvironmentVariableA("HUB_ROMFS", d, 260) - 1u < 258u) { put(p, 300, d, "\\basil\\ScnStep.bin", ""); script_old = read_all(p, &m); }
    if (!script_new || !script_old || n != m) { api->log("hub: the two script files cannot be compared\n"); script_new = 0; return; } script_n = n; for (from_ = 0; from_ < n && script_new[from_] == script_old[from_]; from_++) {} for (to_ = n; to_ > from_ && script_new[to_ - 1] == script_old[to_ - 1]; to_--) {} if (from_ < 512 || from_ == to_) script_new = 0; }
static void script_for(int own) { if (script_at && script_new) memcpy(script_at + from_, (own ? script_old : script_new) + from_, to_ - from_); }

static void folder(int m, int on) { char a[300], b[300]; if (!MOD[m].files) return; put(a, 300, mods_dir, "\\", MOD[m].files); put(b, 300, a, ".off", ""); int ok = on ? move_file(b, a, 0) : move_file(a, b, 0); if (ok) api->log("hub: files of %s %s\n", MOD[m].files, on ? "on" : "off"); }
static int starter_friend;
#ifdef BOT      /* test only: HUB_WEAR = the masks of both players, two digits each; then straight to the exit door */
static int wear[2] = {-1, -1}; static void put_on(void) { static int done; if (!done && save_at && wear[0] >= 0) { done = 1; PEEK(save_at + WORN, int32_t) = wear[0]; PEEK(save_at + WORN + 4, int32_t) = wear[1]; } }
#endif
static void choose(int b) {
#ifdef BOT
    put_on();
#endif
   
    int old = worn(0) == MASK_KIRBY_GREEN, m = BOSS[b].mod, k = worn(1), f = k == MASK_WADDLE_DEE || k == MASK_STAFF_DEE ? 1 : k == MASK_BONKERS ? 2 : 0; if (old && m == -1) m = M_WALK; if (old && m == M_DREAM) m = M_DREAM2;
    if (f != friend_now && (m == M_ALLIES || m == M_YGGY)) { friend_now = f; if (f || !starter_friend) { set_env("SA_FRIEND", f == 1 ? "dee" : f == 2 ? "joe" : "0"); for (int i = 0; i < MODS; i++) if (new_options[i]) new_options[i](); } api->log("hub: player two is %s\n", f == 1 ? "Parasol Waddle Dee" : f == 2 ? "Knuckle Joe" : "as chosen at the start"); }
    if (b == chosen && m == chosen_mod) return; chosen = b; chosen_mod = m; for (int i = 0; i < MODS; i++) if (i != m) folder(i, 0); if (m >= 0) folder(m, 1); script_for(m != M_ALLIES && m != M_YGGY);
    api->log("hub: the next boss is %s, player one is %s%s\n", BOSS[b].name, old && (m == M_WALK || m == M_DREAM2) ? "the original Kirby" : "Deluxe's Kirby", m >= 0 && !there[m] ? " (its mod is not there)" : ""); }

/* ---- the ship */
static int room_of(u64 room) { return PEEK(PEEK(room, u64) + 1684, int32_t); }
static int in_ship(u64 room) { int r = room_of(room); return r >= SHIP_INSIDE && r <= SHIP_ALL; }
static ImportFn orig_room, orig_save;
/* the room file: at +48 the ground (at its +4 the place of a grid: width, height, 32 bits a cell), at +56 three more grids of the same size, at +76 a 16-bit grid and the list of objects. y goes up */
static void wall(u64 f, int x, int y0, int y1, int from) { u32 g[4]; g[0] = PEEK(f + PEEK(f + 32, u32) + 4, u32); for (int i = 0; i < 3; i++) g[1 + i] = PEEK(f + PEEK(f + 40, u32) + 8 + 4 * i, u32);
    for (int i = 0; i < 4; i++) { int w = PEEK(f + g[i], int32_t); u32 *v = (u32 *)(f + g[i] + 8); for (int y = y0; y <= y1; y++) v[y * w + x] = v[from * w + x]; } }
static void ship(u64 r) { if (!r || !in_ship(r)) return; if (save_at) PEEK(save_at + CLERK_OPEN, u8) = 1; u64 k = PEEK(r + 16, u64), f = k ? PEEK(k + 8, u64) : 0; if (!f || PEEK(f, u32) != 0x4e494258) return;
    u64 l = f + PEEK(f + PEEK(f + 52, u32) + 4, u32); int n = PEEK(l, int32_t), clerk = 0, gone = 0; int32_t *q = (int32_t *)(l + 4); for (int i = 0; i < n; i++) if (q[16 * i] == CLERK_KIND) return;      /* done before */
    for (int i = 0; i < n; i++) { int32_t *e = q + 16 * i; int start = e[0] == 5 && e[6] == SPARE_START, side = e[2] >= SIDE_FLOOR && (e[1] < SIDE_L || e[1] >= SIDE_R) && (e[0] == 43 || e[0] == 58); if (!start && !side) continue; for (int k = 3; k < 16; k++) e[k] = 0; e[0] = 5; e[6] = 99;
        if (start) clerk = 1, e[0] = CLERK_KIND, e[1] = CLERK_X, e[2] = CLERK_Y, e[6] = 0; else gone++; }
    for (int i = 0; i < 2; i++) wall(f, WALL_L + i, 32, 34, 31), wall(f, WALL_R + i, 32, 34, 31);
    api->log("hub: ship room %d: %d objects, the mask clerk %s, %d doors of the side rooms gone, both ways to them closed\n", room_of(r), n, clerk ? "is there" : "has no place", gone); }
static ImportFn orig_load; static void on_load(Ctx *c, void *user) { (void)user; ship(PEEK(c->x[0], u64)); orig_load(c); }
static void on_room(Ctx *c, void *user) { (void)user; ship(c->x[1]); orig_room(c); }
static int making; static u64 making_room;
static void on_save(Ctx *c, void *user) { (void)user; orig_save(c); u64 s = c->x[0]; if (s && s != save_at) api->log("hub: the save is at %llx\n", s); if (s) save_at = s; if (!making || !s) return; making = 0; int k = PEEK(PEEK(making_room, u64) + 1700, int32_t); if (k < 0 || k > 2) return; u8 *p = (u8 *)(s + 1736ull * (u32)k); int n = 0;
    for (int i = 0; i < 7; i++) if (!p[256 + 8 * i]) p[256 + 8 * i] = 1, n++;
    for (int i = 9; i < 24; i++) if (!p[317 + 3 * i]) p[316 + 3 * i] = p[317 + 3 * i] = 1, n++;
    for (int i = 1; i <= MASKS; i++) { int32_t *own = (int32_t *)(s + OWNED + 4 * i); if (*own < 1) *own = 1, n++; }
    if (n) api->log("hub: %d levels, doors and masks opened in the copy of the save (file %d)\n", n, k + 1); }
static int boss_now;
static int redirect(u64 door) { int32_t *room = (int32_t *)(door + 316); static u64 mine; if (!in_ship(PEEK(door, u64))) return 0; if (*room >= OUT_FIRST && *room <= OUT_LAST) { mine = door; *room = ARENA; PEEK(door + 324, int32_t) = 0; api->log("hub: the exit door leads to %s\n", BOSS[boss_now].name); } return door == mine && *room == ARENA; }
static void on_create(Ctx *c, void *user) { u64 door = c->x[0]; (void)user; making = in_ship(c->x[2]); making_room = c->x[2]; orig_create(c); making = 0; if (redirect(door)) choose(boss_now); }
#ifdef BOT      /* test only: to the clerk (BOT 1), some presses there, then out of the exit door */
static u64 bot_door; static float bot_x, bot_y; static int window_open, talk_done, bot_in;
static void bot_(u64 *b, int32_t *stick) { static const u64 keys[] = {BOT_KEYS}; static int in, t, at, done, away, told; t++; *b = 0; stick[0] = stick[1] = 0; if (!bot_door && !window_open) { if (++away > 200 && t % 90 < 4) *b = 1; return; } if (away > 3000) done = at = 0; away = 0; bot_door = 0;
    static float x, gx; x = bot_x; gx = wear[0] < 0 && !done ? CLERK_X / 16.f : 42.5f; if (window_open && !done && !talk_done) goto window;
    if (t > told + 60) told = t, api->log("hub: bot at %d %d, to %d, masks %d %d, step %d\n", (int)(x * 100), (int)(bot_y * 100), (int)(gx * 100), worn(0), worn(1), at);
    if (!at && (x < gx - .4f || x > gx + .4f)) { *b = x < gx ? 0x4000 : 0x1000; return; }
    if (done || wear[0] >= 0) { if (t % 20 < 3) *b = 0x2000; return; }
    at++; if (talk_done) { done = 1; at = talk_done = window_open = in = 0; return; }
    if (at < 80) { if (at >= 40 && at < 44) *b = 0x2000; return; }
    if (!window_open) { if (at % 40 < 4) *b = 1; return; }      /* through the talk */
    window: in++; bot_in = in; int k = in / 40 - 14; if (k < 0) return; if (in % 40 < 4) *b = k < (int)(sizeof keys / 8) ? keys[k] : k % 3 ? 1 : 2; if (*b >= 0x1000) stick[0] = *b == 0x4000 ? 32000 : *b == 0x1000 ? -32000 : 0, stick[1] = *b == 0x8000 ? -32000 : *b == 0x2000 ? 32000 : 0; }
#endif
#ifdef BOT
static void bot(u64 *b, int32_t *stick) { static u64 last; static int32_t sx, sy, rest; if (!bot_door && !window_open && rest < 12) { rest++; *b = last; stick[0] = sx; stick[1] = sy; return; } if (bot_door) rest = 0; bot_(b, stick); last = *b; sx = stick[0]; sy = stick[1]; }
#endif
#ifdef BOT      /* test only: which steps of the clerk run */
static const struct { u32 at; const char *n; int result; } SPY[] = {{0x77f054, "welcome", 0}, {0x77f07c, "thanks", 0}, {0x77f1cc, "MASK WINDOW", 0}, {0x77f4a4, "item window", 0}, {0x77f28c + 0x10, "party off", 1}, {0x77f26c, "mask window away", 0}, {0x77f25c, "mask put on", 0}, {0x77f430, "party dialog", 0}, {0x77f028, "talk over", 0}, {0x77f27c, "off duty", 1}, {0x77f130, "answer", 1}, {0x77f090, "message closed", 1}, {0x77f1dc, "mask window ended", 1}, {0x77f21c, "mask decided", 1}, {0x77f458, "party dialog ended", 1}, {0x77f7a8, "talked before", 1}};
enum { SPIES = sizeof SPY / sizeof *SPY }; static ImportFn spy_orig[SPIES]; static int spy_last[SPIES];
static void spy(Ctx *c, void *u) { int i = (int)(u64)u, v = 1; static int n; u64 x = c->x[0]; static u8 was[16384]; if (i == 2 && save_at) { window_open = 1; for (int k = 0; k < 16384; k++) was[k] = PEEK(save_at + k, u8); }
    if ((i == 1 || i == 8) && save_at) { int m = 0; for (int k = 0; k < 16384 && m < 24; k += 4) if (*(u32 *)(was + k) != PEEK(save_at + k, u32)) m++, api->log("hub: save +%d: %d, was %d\n", k, PEEK(save_at + k, int32_t), *(int32_t *)(was + k)); }
    if (i == 8) talk_done = 1;
    if (i == 6) { u64 o = PEEK(PEEK(x, u64) + 136, u64); o = PEEK(o, u64); u64 m = PEEK(PEEK(PEEK(PEEK(o + 8, u64) + 224, u64) + 16, u64) + 24, u64), w = PEEK(m + 432, u64); int own = 0; for (int k = 1; k <= MASKS; k++) own += PEEK(save_at + OWNED + 4 * k, int32_t) > 0; if (w) api->log("hub: chosen: %d %d, masks %d %d %d %d, owned %d\n", PEEK(w + 8, u8), PEEK(w + 9, u8), PEEK(w + 16, int32_t), PEEK(w + 20, int32_t), PEEK(w + 24, int32_t), PEEK(w + 28, int32_t), own); } if (SPY[i].result) { spy_orig[i](c); v = (int)PEEK(PEEK(PEEK(x, u64) + 136, u64) - 8, u64); if (spy_last[i] == v + 1) return; spy_last[i] = v + 1; }
    if (n++ < 200) api->log("hub: clerk: %s %d, masks %d %d, open %d, step %d\n", SPY[i].n, v, worn(0), worn(1), save_at ? PEEK(save_at + CLERK_OPEN, u8) : -1, bot_in / 40 - 14); if (!SPY[i].result) spy_orig[i](c); }
#endif
static void on_pad(Ctx *c, void *user) {
    uint64_t st = c->x[0]; int who = *(int32_t *)c->x[1];
    (void)user;
    orig_pad(c);
#ifdef BOT      /* test only: walks to the door of boss BOT (a list, one after the other) and goes in; then stands still for a while and presses A now and then */
    if (begun && who == 0) { bot((u64 *)(st + 8), (int32_t *)(st + 16)); return; }
#endif
    if (begun || hands_off || (who != 0 && who != 32)) return;
    if (*(uint64_t *)(st + 8) & 0xffff) { hands_off = 1; api->log("hub: the player chooses in the menus\n"); return; }
    if (who == 0 && ++reads > 60 && reads % 24 < 8) *(uint64_t *)(st + 8) |= 1;
}

static void on_update(Ctx *c, void *user) { u64 door = c->x[0]; (void)user; int b = redirect(door);
#ifdef BOT
    if (in_ship(PEEK(door, u64))) { u64 hm = PEEK(PEEK(door, u64) + 384, u64), h = hm && PEEK(hm + 312, int32_t) > 0 ? PEEK(hm + 320, u64) : 0, l = h ? PEEK(h + 264, u64) : 0; if (l) { bot_door = door; bot_x = PEEK(l + 32, float); bot_y = PEEK(l + 36, float); } }
#endif
    if (b) choose(boss_now);      /* again and again: the mask may have changed */
    orig_update(c); if (b) redirect(door); }

static void on_begin(Ctx *c, void *user) {
    int32_t *p = (int32_t *)(c->x[1] + 1684);
    (void)user;
    api->log("hub: stage begins in room %d (%d %d %d %d)\n", p[0], p[1], p[2], p[3], p[4]);
    if (p[0] >= OUT_FIRST && p[0] < OUT_LAST) sign_up = 1;
    if ((p[0] >= OUT_FIRST && p[0] < OUT_LAST) || (p[0] >= SHIP_INSIDE && p[0] < SHIP_ALL)) p[0] = SHIP_ALL;
    if (!begun && script_new && query) CreateThread(0, 0, search, 0, 0, 0);
    begun = 1;
    orig_begin(c);
}

static void on_map(Ctx *c, void *user) {
    int32_t *next = (int32_t *)(c->x[0] + 1588);
    (void)user;
    orig_map(c);
    api->log("hub: after mode select comes step %d, now 2 (the ship)\n", *next);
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
    api->log("hub: the ship's name sign is %s\n", sign ? "up, closing it" : "not up");
    if (!sign) return;
    c->x[0] = sign + 3568;
    c->x[1] = TEXT_HIDE;
    orig_play(c);
    *(int32_t *)(screens + 33136 + 8) = 1;
}

__declspec(dllexport) void kirby_mod_main(const KirbyModApi *a) {
    int h1, h2, h3, h4;
    api = a;
    { char d[260]; if (GetEnvironmentVariableA("HUB_MODS", d, 260) - 1u >= 258u) { a->log("hub: start it with start_hub.py\n"); return; } put(mods_dir, 260, d, "", ""); }
    void *k = LoadLibraryA("kernel32.dll"); move_file = (int (*)(const char *, const char *, u32))GetProcAddress(k, "MoveFileExA"); set_env = (int (*)(const char *, const char *))GetProcAddress(k, "SetEnvironmentVariableA"); query = (u64 (*)(const void *, Region *, u64))GetProcAddress(k, "VirtualQuery");
    { char d[8]; if (GetEnvironmentVariableA("HUB_BOSS", d, 8) == 1 && d[0] >= '0' && d[0] < '0' + BOSSES) boss_now = d[0] - '0'; }
    { char d[8]; starter_friend = GetEnvironmentVariableA("SA_FRIEND", d, 8) > 0 && d[0] != '0'; }
#ifdef BOT
    { char w[8]; if (GetEnvironmentVariableA("HUB_WEAR", w, 8) == 4) wear[0] = (w[0] - '0') * 10 + w[1] - '0', wear[1] = (w[2] - '0') * 10 + w[3] - '0'; }
#endif
    if (!a->hook(PAD_READ, on_pad, 0, &orig_pad)) a->log("hub: controller hook failed\n");      /* before the bosses' own, so they see what it presses */
    load_all(); script_start();
#ifdef BOT
    for (int i = 0; i < SPIES; i++) a->hook(0x7100000000ull + SPY[i].at, spy, (void *)(u64)i, &spy_orig[i]);
#endif

    if (!a->hook(ROOM_LOAD, on_load, 0, &orig_load) || !a->hook(ROOM_MAKE, on_room, 0, &orig_room) || !a->hook(SAVE_GET, on_save, 0, &orig_save)) a->log("hub: the ship's room or the save was not found\n");
    h1 = a->hook(DOOR_CREATE, on_create, 0, &orig_create);
    h2 = a->hook(DOOR_UPDATE, on_update, 0, &orig_update);
    h3 = a->hook(STAGE_BEGIN, on_begin, 0, &orig_begin);
    h4 = a->hook(MAP_STEP, on_map, 0, &orig_map);
    if (!a->hook(SCREEN_SETUP, on_setup, 0, &orig_setup) || !a->hook(PLAY_ANIM, on_play, 0, &orig_play)) a->log("hub: sign hooks failed\n");
    a->log("hub: hooks %d %d %d %d (0 = failed)\n", h1, h2, h3, h4);
}
