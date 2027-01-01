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
static void call(Ctx *c, ImportFn f, uint64_t a) { uint64_t keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = a; f(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }      /* the game's own function in the middle of another one */
static ImportFn orig_create, orig_update, orig_begin, orig_map, orig_setup, orig_play, orig_pad;
static int sign_up, begun, hands_off, reads;

/* ---- the bosses' own code mods */
enum { M_ALLIES, M_YGGY, M_KRACKO, M_ZAN, M_MORPHO, M_FLAMBERGE, M_FRANCISCA, M_ZAN_EX, M_FLAMBERGE_EX, M_FRANCISCA_EX, M_HYNESS, M_META, M_DEDEDE, M_PONCON, M_VOID, M_VOID_EX, M_SA = M_VOID_EX /* the last one of Star Allies */, M_DREAM, M_DREAM2, M_DL2, M_DL2K, M_ADV, M_ADV2, M_DL3, M_DL3K, M_K64, M_WALK, M_WALK2, M_WALK3, M_WALK4, M_GOOEY, MODS };
static const struct { const char *file, *files, *env, *val; } MOD[MODS] = {      /* code; folder of its files (0: names of its own, always there); its setting while it starts */
    {"StarAlliesWhispy\\star_whispy.off", "StarAlliesWhispy\\romfs", 0, 0}, {"StarAlliesYggy\\star_whispy.off", "StarAlliesYggy\\romfs", 0, 0},
    {"StarAlliesKracko\\star_whispy.off", "StarAlliesKracko\\romfs", 0, 0}, {"StarAlliesZan\\star_whispy.off", "StarAlliesZan\\romfs", 0, 0}, {"StarAlliesMorpho\\star_whispy.off", "StarAlliesMorpho\\romfs", 0, 0}, {"StarAlliesFlamberge\\star_whispy.off", "StarAlliesFlamberge\\romfs", 0, 0}, {"StarAlliesFrancisca\\star_whispy.off", "StarAlliesFrancisca\\romfs", 0, 0},
    {"StarAlliesZanEx\\star_whispy.off", "StarAlliesZanEx\\romfs", 0, 0}, {"StarAlliesFlambergeEx\\star_whispy.off", "StarAlliesFlambergeEx\\romfs", 0, 0}, {"StarAlliesFranciscaEx\\star_whispy.off", "StarAlliesFranciscaEx\\romfs", 0, 0}, {"StarAlliesHyness\\star_whispy.off", "StarAlliesHyness\\romfs", 0, 0},
    {"StarAlliesMetaKnight\\star_whispy.off", "StarAlliesMetaKnight\\romfs", 0, 0}, {"StarAlliesDedede\\star_whispy.off", "StarAlliesDedede\\romfs", 0, 0}, {"StarAlliesPonCon\\star_whispy.off", "StarAlliesPonCon\\romfs", 0, 0}, {"StarAlliesVoid\\star_whispy.off", "StarAlliesVoid\\romfs", 0, 0}, {"StarAlliesVoidEx\\star_whispy.off", "StarAlliesVoidEx\\romfs", 0, 0},
    {"DreamLand\\dl1_fight.off", 0, "DL1_KIRBY", "0"}, {"StarGauntletHub\\dl1_fight2.off", 0, "DL1_KIRBY", "1"}, {"DreamLand2\\dl2_fight.off", 0, "DL2_KIRBY", "0"}, {"StarGauntletHub\\dl2_fight2.off", 0, "DL2_KIRBY", "1"}, {"Adventure\\adv_fight.off", 0, "ADV_KIRBY", "0"}, {"StarGauntletHub\\adv_fight2.off", 0, "ADV_KIRBY", "1"}, {"DreamLand3\\dl3_fight.off", 0, "DL3_KIRBY", "0"}, {"StarGauntletHub\\dl3_fight2.off", 0, "DL3_KIRBY", "1"}, {"Kirby64\\k64_fight.off", 0, "K64_WAIT", "1"}, {"DreamLand\\dl1_world.off", 0, "DL1_WORLD", "1"}, {"DreamLand2\\dl2_world.off", 0, "DL2_WORLD", "1"}, {"Adventure\\adv_world.off", 0, "ADV_WORLD", "1"}, {"DreamLand3\\dl3_world.off", 0, "DL3_WORLD", "1"}, {"DreamLand3\\dl3_gooey.off", 0, "DL3_GOOEY_WORLD", "1"}};
static const struct { const char *name; int mod; } BOSS[] = {      /* HUB_BOSS, from the starter */
    {"a boss of Deluxe's own", -1}, {"Whispy Woods (Star Allies)", M_ALLIES}, {"Yggy Woods (Star Allies)", M_YGGY}, {"Whispy Woods (Dream Land)", M_DREAM}, {"a boss of Dream Land 2", M_DL2}, {"a boss of Adventure", M_ADV},
    {"Kracko (Star Allies)", M_KRACKO}, {"Zan Partizanne (Star Allies)", M_ZAN}, {"Morpho Knight (Star Allies)", M_MORPHO}, {"Flamberge (Star Allies)", M_FLAMBERGE}, {"Francisca (Star Allies)", M_FRANCISCA},
    {"Zan Partizanne EX (Star Allies)", M_ZAN_EX}, {"Flamberge EX (Star Allies)", M_FLAMBERGE_EX}, {"Francisca EX (Star Allies)", M_FRANCISCA_EX}, {"Hyness (Star Allies)", M_HYNESS},
    {"Meta Knight (Star Allies)", M_META}, {"King Dedede (Star Allies)", M_DEDEDE}, {"Pon & Con (Star Allies)", M_PONCON}, {"Void Termina (Star Allies)", M_VOID}, {"Void Termina EX (Star Allies)", M_VOID_EX},
    {"a boss of Dream Land 3", M_DL3}, {"a boss of Kirby 64", M_K64}};
enum { BOSSES = sizeof BOSS / sizeof *BOSS };
/* Characters: the mask a player wears (its number in the game's list of masks, kept in the save) */
enum { MASK_GOOEY = 29, MASK_KIRBY = 1 /* "Kirby", which nothing else in the game uses */, MASK_KIRBY_BLUE = 2, MASK_KIRBY_GREEN = 3, MASK_KIRBY_YELLOW = 4, MASK_WADDLE_DEE = 9, MASK_BONKERS = 13, MASK_STAFF_DEE = 84, MASKS = 86, WORN = 11520, OWNED = 11544, CLERK_OPEN = 10681 /* in the story he opens later */, CLERK_KIND = 105, CLERK_X = 880, CLERK_Y = 512, SPARE_START = 20, SIDE_L = 608, SIDE_R = 1056, SIDE_FLOOR = 400, WALL_L = 35, WALL_R = 62      /* the middle of the ship is x 38 to 59, its floor at y 32 */ };
static u64 save_at; static int worn(int p) { return save_at ? PEEK(save_at + WORN + 4 * p, int32_t) : 0; }
#ifdef FACE_LOG
static void face_log(void);
#endif
#define OLD_KIRBY(p) (worn(p) == MASK_KIRBY_GREEN || worn(p) == MASK_KIRBY_BLUE || worn(p) == MASK_KIRBY_YELLOW || worn(p) == MASK_KIRBY)      /* 1992, 1993, 1995, 1997 */
static void (*star_leave[MODS])(Ctx *); static Ctx *leave_with; static int in_run; /* star_leave: a walk module gives everything back that it changed, before another one takes over in the same room; x0: the frame it is in, or nothing between two rooms */ static void (*new_options[MODS])(void); static int friend_now = -1;
static int there[MODS], chosen = -2, chosen_mod = -1, loading = -1; static char mods_dir[260];
static int (*move_file)(const char *, const char *, u32); static int (*set_env)(const char *, const char *);
typedef struct { int mod, always; void (*repl)(Ctx *, void *); void *user; ImportFn *orig, own; } Gate; enum { GATES = 8192 }; static Gate gate[GATES]; static int gates;
#ifndef OLD_IN_STAR
#define OLD_IN_STAR 1
#endif
#ifndef OLD_IN_OTHERS
#define OLD_IN_OTHERS 1      /* the picked old Kirby stays himself in the fights of the other old games */
#endif
static int also = -1;      /* in a fight of Star Allies the original Kirby of 1992, 1993, 1995 or 1997 goes along: his module works beside the fight's own */
static int beside = -1;     /* Gooey of 1997 is player two: his module works beside whatever else there is */
static int active(void) { return chosen_mod; }
static void through_gate(Ctx *c, void *u) { Gate *g = u; if (g->always || g->mod == active() || (also >= 0 && g->mod == also) || (beside >= 0 && g->mod == beside)) g->repl(c, g->user); else (*g->orig)(c); }
/* a stage begins, a room is taken down, a boss is taken away: whoever used them must know, also when another fight or none has been chosen meanwhile */
static int told_always(uint64_t addr) { return addr == STAGE_BEGIN || addr == 0x7100b0cc14ull || addr == 0x710099330cull; }
static Gate *new_gate(uint64_t addr, void (*repl)(Ctx *, void *), void *user, ImportFn *orig) { if (gates == GATES) { api->log("hub: no place for another hook\n"); return 0; } Gate *g = &gate[gates++]; *g = (Gate){loading >= 0 ? loading : active(), told_always(addr) || (addr == 0x7100f0f5b8ull && loading > M_SA) /* a Kirby is made: everything that draws pixels must know it, also of a room it was not awake in */, repl, user, orig, 0}; if (!orig) g->orig = &g->own; return g; }
static int (*star_hides[MODS])(u64); static ImportFn orig_addlist; static void on_addlist(Ctx *c, void *u) { (void)u; int k = also >= 0 ? also : active(); if (k >= 0 && star_hides[k] && star_hides[k](c->x[0])) return; if (beside >= 0 && star_hides[beside] && star_hides[beside](c->x[0])) return; orig_addlist(c); }      /* the first hook at that place, so the last one asked */
static int hook_for(uint64_t addr, void (*repl)(Ctx *, void *), void *user, ImportFn *orig) { Gate *g = new_gate(addr, repl, user, orig); return g ? api->hook(addr, through_gate, g, g->orig) : 0; }
static int hook_name_for(const char *name, void (*repl)(Ctx *, void *), void *user, ImportFn *orig) { Gate *g = new_gate(0, repl, user, orig); return g ? api->hook_name(name, through_gate, g, g->orig) : 0; }
/* ---- guests: a module that is in memory only while its fight goes on, however many are installed. Every module can be one that has, beside kirby_mod_main,
 *   void mod_hooks(const KirbyModApi *)      asks for all its hooks and does nothing else (called once at the start, after which the module is freed again, and by its own kirby_mod_main)
 *   int  mod_stop(void)                      its fights are over: ends its threads, gives everything back it took from Windows; 1 = it may be freed, 0 = not yet
 * A first hook at a place of the game may only be made before the game runs, so all places are asked for at the start; each has one gate for all guests, which leads to the guest who plays or on to the original.
 *   int  mod_busy(void)                      (if he has it) 1 = the room of his fight still stands: he is not freed yet
 * A guest is loaded when his fight is chosen (choose) and freed when the next room begins (on_begin, in a run on_run), but never before his own room has been taken down: only then nothing of the game points to him any more. The end of a room comes after the next choice or before it, so these calls (told_always) go to every guest that is loaded, one after the other, the game last. The other modules stay loaded as ever. */
__declspec(dllimport) void Sleep(u32);
typedef struct { uint64_t addr; ImportFn orig; u8 met; int all; /* 1..ALWAYS: every guest is told */ } Place; enum { PLACES = 1024, GUESTS = 4, ALWAYS = 6 }; static Place place[PLACES]; static int places, started_;
typedef struct { struct { volatile long n; char apart[60]; } in[64]; void *h; int mod; int stopped, tries; struct { void (*repl)(Ctx *, void *); void *user; } at[PLACES]; } Guest; static Guest guest[GUESTS]; static Guest *volatile playing; static Guest *coming; static u8 is_guest[MODS];
static u64 now_us(void) { static int (*clock)(u64 *); static u64 rate; u64 t = 0; if (!clock) { void *k = LoadLibraryA("kernel32.dll"); clock = (int (*)(u64 *))GetProcAddress(k, "QueryPerformanceCounter"); ((int (*)(u64 *))GetProcAddress(k, "QueryPerformanceFrequency"))(&rate); } clock(&t); return t / rate * 1000000 + t % rate * 1000000 / rate; }
/* in: how many calls are inside a guest now. It is counted up before the look who plays, so whoever is not counted yet cannot get in any more once he has stopped playing */
static int guest_in(Guest *g) { int n = 0; for (int i = 0; i < 64; i++) n += (int)g->in[i].n; return n; }
static Place *all_place[ALWAYS + 1]; static int alls;
static void tell_from(int k, int i, Ctx *c) { Place *p = all_place[k]; for (; i < GUESTS; i++) { Guest *g = &guest[i]; u32 t; __asm__("movl %%gs:0x48, %0" : "=r"(t)); volatile long *in = &g->in[t >> 2 & 63].n; __sync_fetch_and_add(in, 1); if (g->h && !g->stopped && g->at[p - place].repl) { g->at[p - place].repl(c, g->at[p - place].user); __sync_fetch_and_sub(in, 1); return; } __sync_fetch_and_sub(in, 1); } p->orig(c); }
/* what guest i takes for the game's own function there: the guests after him, then the game */
#define ON(k, i) static void on_##k##_##i(Ctx *c) { tell_from(k, i + 1, c); }
#define ONS(k) ON(k, 0) ON(k, 1) ON(k, 2) ON(k, 3)
ONS(1) ONS(2) ONS(3) ONS(4) ONS(5) ONS(6)
#define FOUR(k) {on_##k##_0, on_##k##_1, on_##k##_2, on_##k##_3}
static const ImportFn on_from[ALWAYS + 1][GUESTS] = {{0}, FOUR(1), FOUR(2), FOUR(3), FOUR(4), FOUR(5), FOUR(6)};
static void through_place(Ctx *c, void *u) { Place *p = u; if (p->all) { tell_from(p->all, 0, c); return; } Guest *g = playing; if (g) { u32 t; __asm__("movl %%gs:0x48, %0" : "=r"(t)); volatile long *in = &g->in[t >> 2 & 63].n; /* counted apart for each thread, so that the drawing threads do not wait for one another */ __sync_fetch_and_add(in, 1); if (g == playing && g->mod == active() && g->at[p - place].repl) { g->at[p - place].repl(c, g->at[p - place].user); __sync_fetch_and_sub(in, 1); return; } __sync_fetch_and_sub(in, 1); } p->orig(c); }
/* what the guests asked for the last time, so that at the start only a file that is new or has changed (size, time) must be loaded to be asked: known.bin beside the hub, made on this PC, may be deleted at any time.
 * {mark, bytes of the whole file}, then for each guest {name, how many places, size, time (2), and the places as distances from 0x7100000000} */
enum { KNOWN = 65536, KNOWN_MARK = 0x31434c50 }; static u32 *known, *known_new, known_n, known_at; static int known_changed;
static void known_path(char *p) { put(p, 300, mods_dir, "\\StarGauntletHub\\known.bin", ""); }
static void known_write(u32 *w, u32 n) { char p[300]; known_path(p); static int (*write)(void *, const void *, u32, u32 *, void *); if (!write) write = (int (*)(void *, const void *, u32, u32 *, void *))GetProcAddress(LoadLibraryA("kernel32.dll"), "WriteFile");
    void *f = CreateFileA(p, 0x40000000u, 0, 0, 2, 128, 0); u32 k; if (f == (void *)-1) return; w[0] = KNOWN_MARK; w[1] = n * 4; if (write) write(f, w, n * 4, &k, 0); CloseHandle(f); }
static void known_forget(void) { u32 w[2]; known_write(w, 2); }      /* a boss file that asks for something else than is written down: all are asked again at the next start */
static void known_read(void) { char p[300]; u32 k = 0; known_path(p); if (!known) known = VirtualAlloc(0, KNOWN * 8, 0x3000, 4); known_n = 0; known_at = 2; known_changed = 0; if (!known) return; known_new = known + KNOWN;
    void *f = CreateFileA(p, 0x80000000u, 1, 0, 3, 0, 0); if (f == (void *)-1) return; if (ReadFile(f, known, KNOWN * 4, &k, 0) && k >= 8 && known[0] == KNOWN_MARK && known[1] == k) known_n = k / 4; CloseHandle(f); }
static int known_file(const char *p, u32 *e) { static int (*attr)(const char *, int, void *); if (!attr) attr = (int (*)(const char *, int, void *))GetProcAddress(LoadLibraryA("kernel32.dll"), "GetFileAttributesExA"); u32 a[9]; if (!attr || !attr(p, 0, a)) return 0;
    int k = 0; while (mods_dir[k]) k++; u32 h = 2166136261u; for (const char *c = p + k; *c; c++) h = (h ^ (u8)*c) * 16777619u; e[0] = h; e[1] = 0; e[2] = a[8]; e[3] = a[5]; e[4] = a[6]; return 1; }      /* the last writing: a[5], a[6] */
static u32 *known_find(const u32 *e) { for (u32 i = 2; i + 5 <= known_n; i += 5 + known[i + 1]) { if (known[i + 1] > PLACES || i + 5 + known[i + 1] > known_n) return 0; if (known[i] == e[0] && known[i + 2] == e[2] && known[i + 3] == e[3] && known[i + 4] == e[4]) return known + i; } return 0; }
static u32 *known_now;      /* the entry that is being written while a file is asked */
/* the place for a guest's next hook at an address: the first one there that he has not had yet, so a second hook at the same address lies over the first as ever */
static Place *place_for(uint64_t addr) { for (int i = 0; i < places; i++) if (place[i].addr == addr && !place[i].met) { place[i].met = 1; return &place[i]; } if (places == PLACES) { api->log("hub: no more places for hooks\n"); return 0; }
    Place *p = &place[places]; p->addr = addr; p->met = 1; if (told_always(addr)) { if (alls < ALWAYS) p->all = ++alls, all_place[alls] = p; else api->log("hub: too many places that all are told of\n"); } if (started_) api->log("hub: a new place %llx, asked for only now\n", addr), known_forget(); if (!api->hook(addr, through_place, p, &p->orig)) { p->addr = 0; return 0; } places++; return p; }
static int hook_asked(uint64_t addr, void (*repl)(Ctx *, void *), void *user, ImportFn *orig) { (void)repl; (void)user; if (known_now && known_now[1] < PLACES) known_now[5 + known_now[1]++] = (u32)(addr - 0x7100000000ull); Place *p = place_for(addr); if (p && orig) *orig = p->orig; return p != 0; }
static int hook_coming(uint64_t addr, void (*repl)(Ctx *, void *), void *user, ImportFn *orig) { Place *p = place_for(addr); if (!p || !coming) return 0; if (orig) *orig = p->all ? on_from[p->all][coming - guest] : p->orig; coming->at[p - place].user = user; coming->at[p - place].repl = repl; return 1; }
static int no_name(const char *name, void (*repl)(Ctx *, void *), void *user, ImportFn *orig) { (void)repl; (void)user; (void)orig; api->log("hub: a guest cannot hook by name (%s)\n", name); return 0; }
static void met_none(void) { for (int i = 0; i < places; i++) place[i].met = 0; } static int (*free_library)(void *);
/* a file that is known: his places are taken without loading him. 0: he must be asked (*e is begun) */
static int guest_known(int m, const char *path) { known_now = 0; { char w[4]; if (GetEnvironmentVariableA("HUB_GUESTS", w, 4) == 1 && w[0] == '0') return 0; } if (!known || known_at + 5 + PLACES > KNOWN) return 0;
    u32 *e = known_new + known_at; if (!known_file(path, e)) return 0; u32 *k = known_find(e); if (!k || !k[1]) { known_now = e; return 0; }
    if (!free_library) free_library = (int (*)(void *))GetProcAddress(LoadLibraryA("kernel32.dll"), "FreeLibrary"); if (!free_library) return 0;
    met_none(); for (u32 i = 0; i < 5 + k[1]; i++) e[i] = k[i]; for (u32 i = 0; i < k[1]; i++) place_for(0x7100000000ull + k[5 + i]); known_at += 5 + k[1]; int n = 0; for (int i = 0; i < places; i++) n += place[i].met; is_guest[m] = 1; return n; }
static void known_asked(int n) { if (known_now && n) known_at += 5 + known_now[1], known_changed = 1; known_now = 0; }
/* at the start: which places does he need? 0 = he is no guest */
static int guest_ask(int m, void *h) { { char w[4]; if (GetEnvironmentVariableA("HUB_GUESTS", w, 4) == 1 && w[0] == '0') return 0; } /* HUB_GUESTS=0: all stay loaded, as before */ void (*hooks)(const KirbyModApi *) = (void (*)(const KirbyModApi *))GetProcAddress(h, "mod_hooks"); if (!free_library) free_library = (int (*)(void *))GetProcAddress(LoadLibraryA("kernel32.dll"), "FreeLibrary"); if (!hooks || !GetProcAddress(h, "mod_stop") || !free_library) return 0;
    static KirbyModApi ask; ask = *api; ask.hook = hook_asked; ask.hook_name = no_name; met_none(); hooks(&ask); int n = 0; for (int i = 0; i < places; i++) n += place[i].met; free_library(h); is_guest[m] = 1; return n; }
static void guest_load(int m) { Guest *g = 0; for (int i = 0; i < GUESTS; i++) if (guest[i].h && guest[i].mod == m && !guest[i].stopped) { playing = &guest[i]; if (new_options[m]) new_options[m](); return; }      /* still there: the same boss once more, his options are read again */
    for (int i = 0; i < GUESTS && !g; i++) if (!guest[i].h && !guest_in(&guest[i])) g = &guest[i]; if (!g) { api->log("hub: no room for one more guest\n"); return; }
    u64 t = now_us(); char p[300]; put(p, 300, mods_dir, "\\", MOD[m].file); void *h = LoadLibraryA(p); void (*start)(const KirbyModApi *) = h ? (void (*)(const KirbyModApi *))GetProcAddress(h, "kirby_mod_main") : 0; if (!start) { api->log("hub: %s cannot be loaded\n", MOD[m].file); return; }
    static KirbyModApi mine; mine = *api; mine.hook = hook_coming; mine.hook_name = no_name; memset(g, 0, sizeof *g); g->h = h; g->mod = m; coming = g; met_none(); if (MOD[m].env) set_env(MOD[m].env, MOD[m].val); start(&mine); if (MOD[m].env) set_env(MOD[m].env, "0"); coming = 0;
    new_options[m] = (void (*)(void))GetProcAddress(h, "star_options"); star_hides[m] = (int (*)(u64))GetProcAddress(h, "star_hides"); if (star_hides[m]) star_hides[m](0); star_leave[m] = (void (*)(Ctx *))GetProcAddress(h, "star_leave"); playing = g; api->log("hub: guest %s is here, %d ms\n", MOD[m].file, (int)((now_us() - t) / 1000)); }
#ifdef GUEST_SCAN
#include "guest_scan.h"
#else
#define guest_scan(g) (void)0
#define guest_holes() (void)0
#endif
static u32 room_vow(void);      /* room.c */
/* the next room begins: whoever does not play any more goes. If a call is still inside or he cannot stop, he stays and it is tried again at the next room */
static void guests_go(void) { for (int i = 0; i < GUESTS; i++) { Guest *g = &guest[i]; if (!g->h || g == playing) continue; int m = g->mod; if (guest_in(g)) { api->log("hub: guest %s stays for now: %d calls are still inside (%d)\n", MOD[m].file, guest_in(g), ++g->tries); continue; }
        { int (*busy)(void) = (int (*)(void))GetProcAddress(g->h, "mod_busy"); if (busy && busy()) { api->log("hub: guest %s stays for now: his room still stands (%d)\n", MOD[m].file, ++g->tries); continue; } }
        u64 t = now_us(); guest_scan(g); u64 t2 = now_us(); int (*stop)(void) = (int (*)(void))GetProcAddress(g->h, "mod_stop"); g->stopped = 1; if (!stop() || guest_in(g)) { api->log("hub: guest %s stays for now: he cannot stop yet (%d)\n", MOD[m].file, ++g->tries); continue; }
        new_options[m] = 0; star_hides[m] = 0; star_leave[m] = 0; int ok = free_library(g->h); g->h = 0; guest_holes(); api->log("hub: guest %s is gone (%d), %d ms, promised memory %d MB\n", MOD[m].file, ok, (int)((now_us() - t2) / 1000), (int)room_vow()); (void)t; } }
static void load_all(void) { static KirbyModApi mine; mine = *api; mine.hook = hook_for; mine.hook_name = hook_name_for; u64 all = 0; known_read();
    for (int i = 0; i < MODS; i++) { char p[300]; put(p, 300, mods_dir, "\\", MOD[i].file); u64 t0 = now_us(); int n = guest_known(i, p), was = n != 0; void *m = n ? 0 : LoadLibraryA(p); { if (!n) n = m ? guest_ask(i, m) : 0, known_asked(n); if (n) { there[i] = 1; t0 = now_us() - t0; all += t0; api->log("hub: %s: ready, %d hooks, comes when he is needed (%s in %d us)\n", MOD[i].file, n, was ? "known" : "asked", (int)t0); continue; } }
        void (*start)(const KirbyModApi *) = m ? (void (*)(const KirbyModApi *))GetProcAddress(m, "kirby_mod_main") : 0;
        int had = gates; new_options[i] = m ? (void (*)(void))GetProcAddress(m, "star_options") : 0; star_hides[i] = m ? (int (*)(u64))GetProcAddress(m, "star_hides") : 0; if (star_hides[i]) star_hides[i](0); star_leave[i] = m ? (void (*)(Ctx *))GetProcAddress(m, "star_leave") : 0; if (start) { if (MOD[i].env) set_env(MOD[i].env, MOD[i].val); loading = i; start(&mine); loading = -1; if (MOD[i].env) set_env(MOD[i].env, "0"); there[i] = gates > had; } api->log("hub: %s: %s, %d hooks\n", MOD[i].file, there[i] ? "ready" : "not there", gates - had); } 
#ifdef TWICE      /* test only: a list twice as long: copies of the Star Allies folders ("Copy...") that nobody ever plays */
    for (int i = 0; i <= M_SA; i++) { char q[300]; put(q, 300, mods_dir, "\\Copy", MOD[i].file); u64 t0 = now_us(); int k = guest_known(i, q); if (!k) { void *m = LoadLibraryA(q); k = m ? guest_ask(i, m) : 0; known_asked(k); } if (k) all += now_us() - t0, api->log("hub: a copy of %s too, %d hooks\n", MOD[i].file, k); }
#endif
    if (known_changed) known_write(known_new, known_at);
    started_ = 1; api->log("hub: %d places for all guests, asked in %d ms; %d gates for the others\n", places, (int)(all / 1000), gates); }

/* Star Allies' folders carry one changed script file, read once when the game starts: Whispy's order of attacks. For Deluxe's own Whispy the few changed bytes are put back in memory (both files are the player's own) */
static u8 *script_new, *script_old, *script_at; static u32 script_n, from_, to_;
static u8 *read_all(const char *p, u32 *n) { void *f = CreateFileA(p, 0x80000000u, 1, 0, 3, 0, 0); if (f == (void *)-1) return 0; *n = GetFileSize(f, 0); u8 *b = VirtualAlloc(0, *n, 0x3000, 4); u32 k = 0; if (b && (!ReadFile(f, b, *n, &k, 0) || k != *n)) b = 0; CloseHandle(f); return b; }
static void script_for(int own);
/* Where the game has its script file: SCRIPTS_IN(list, data) takes a script file in, SCRIPTS_NEED(manager, file) is asked by every stage and takes the file in if it is not (after the results, for example, it
 * was let go). So the place is known whenever it is written to, and it is only written to when a stage needs it. */
static int same(const u8 *a, const u8 *b, u32 n) { while (n && *a == *b) a++, b++, n--; return !n; }
#define SCRIPTS_IN 0x71007d6994ull
#define SCRIPTS_NEED 0x710053e394ull
static ImportFn orig_scripts_in, orig_scripts_need; static void script_for(int own); static int script_own(void);
static void on_scripts_in(Ctx *c, void *u) { u8 *d = (u8 *)c->x[1]; (void)u; if (d && script_new && *(u32 *)d == *(u32 *)script_new && *(u32 *)(d + 8) == *(u32 *)(script_new + 8) && same(d + from_ - 256, script_new + from_ - 256, 256)) { script_at = d; script_for(script_own()); api->log("hub: Deluxe's script file is taken in\n"); } orig_scripts_in(c); }
static void on_scripts_need(Ctx *c, void *u) { u64 m = c->x[0]; (void)u; orig_scripts_need(c); int n = PEEK(m + 1176, int32_t), here = 0; for (int i = 0; i < n && i < 9; i++) { u64 r = PEEK(m + 1032 + 16 * (u32)i, u64), f = r ? PEEK(r, u64) : 0, a = f ? PEEK(f + 16, u64) : 0; if (f && PEEK(a ? a : f + 200, u64) == (u64)script_at) here = 1; } if (here) script_for(script_own()); }
static void script_start(void) { char p[300], d[260]; u32 n = 0, m = 0; put(p, 300, mods_dir, "\\StarAlliesWhispy\\romfs\\basil\\ScnStep.bin", ""); script_new = read_all(p, &n); if (GetEnvironmentVariableA("HUB_ROMFS", d, 260) - 1u < 258u) { put(p, 300, d, "\\basil\\ScnStep.bin", ""); script_old = read_all(p, &m); }
    if (!script_new || !script_old || n != m) { api->log("hub: the two script files cannot be compared\n"); script_new = 0; return; } script_n = n; for (from_ = 0; from_ < n && script_new[from_] == script_old[from_]; from_++) {} for (to_ = n; to_ > from_ && script_new[to_ - 1] == script_old[to_ - 1]; to_--) {} if (from_ < 512 || from_ == to_) script_new = 0; }
/* The name on the boss's bar: the starter's text files carry a placeholder, "Star Gauntlet" and spaces up to NAME_N signs; the names of the fights go over it in memory */
enum { NAME_N = 47, FIGHTS = 512 /* what the starter hands over for them (HUB_RUN, HUB_MENU) has to stay below 32767 signs, more a setting for the game cannot hold */ }; typedef uint16_t u16; static struct { int hub, dl1, extra, room, kind, after; u16 name[NAME_N + 1]; } fight[FIGHTS]; static int fights;      /* room, kind: as in the game's own lists of the Arena; after: always follows the one before it (a second form) */
static int room_for(int i) { return i >= 0 && i < fights && fight[i].room ? fight[i].room : ARENA; } static int name_now = -1;
/* The boss's name at the health bar: BOSS_NAME(display, kind) looks the text up in the game's own text file and gives it to SET_TEXT(box, text); in a fight of ours it gets that fight's name instead */
#define BOSS_NAME 0x7100f97ffcull
#define SET_TEXT 0x71008b1900ull
#ifdef HUB_VEH      /* test only: a fault on the game's own stacks ends the program without a word; this writes down where it was (module + offset, and what lies on the stack) */
static int (*GetModuleHandleExA)(u32, const char *, void **); static u32 (*GetModuleFileNameA)(void *, char *, u32);
static int veh_at(char *t, uint64_t v) { void *m = 0; char f[300]; if (v < 0x10000 || !GetModuleHandleExA(6, (const char *)v, &m) || !m) return 0; u32 n = GetModuleFileNameA(m, f, 299); f[n] = 0; int k = (int)n, l = 0, s = 0; while (k > 0 && s < 2) if (f[--k] == '\\') s++; for (; f[k] && l < 60; k++) t[l++] = f[k]; t[l++] = '+'; for (int i = 28; i >= 0; i -= 4) t[l++] = "0123456789abcdef"[(v - (uint64_t)m) >> i & 15]; t[l] = 0; return l; }
static u64 room_lo, room_hi;      /* room.c: a first touch in there is its everyday work */
static long veh_(void **ep) { u8 *r = ep[0], *x = ep[1]; static int n; u32 code = *(u32 *)r; if (code == 0xC0000005u && *(u64 *)(r + 40) >= room_lo && *(u64 *)(r + 40) < room_hi) return 0; if ((code != 0xC0000005u && code != 0xC00000FDu) || n > 12) return 0; char t[80]; uint64_t rip = *(uint64_t *)(r + 16), sp = *(uint64_t *)(x + 152), v, g; if (!veh_at(t, rip)) t[0] = '?', t[1] = 0; n++; api->log("veh: %x at %s, rip %llx, %s %llx, sp %llx\n", code, t, rip, *(uint64_t *)(r + 32) ? "writing" : "reading", *(uint64_t *)(r + 40), sp);
    for (int i = 0, w = 0; i < 1500 && w < 45; i++) if (ReadProcessMemory((void *)-1, (void *)(sp + 8 * (uint64_t)i), &v, 8, &g) && veh_at(t, v)) api->log("veh:   %d %s\n", i, t), w++; return 0; }
#endif
enum { PANEL_NAME = 0x7eae20 };
static int name_kind; static u64 panel_of(int p); static ImportFn orig_bossname, orig_settext; static int naming;
static int name_nr;      /* the number the bar is asked for: the EX form of the last boss of Star Allies has a second name for his last shape, number 3 */
static void on_bossname(Ctx *c, void *u) { (void)u; naming = 1; name_nr = (int)c->x[1]; orig_bossname(c); naming = 0; }
static void name_shown(int i, const u16 *base, u16 *d); static const u16 *who_shown(const u16 *s, u32 from, u64 panel);
static void on_settext(Ctx *c, void *u) { (void)u; 
#ifdef BOT      /* test only: who writes a name */
    if (c->x[1]) { const u16 *q = (const u16 *)c->x[1]; if (q[0] == 'K' && q[1] == 'i' && q[2] == 'r') { static struct { u32 at; int n; } seen[24]; int k = 0; while (k < 24 && seen[k].at && seen[k].at != (u32)c->x[30]) k++; if (k < 24 && seen[k].n++ < 3) { seen[k].at = (u32)c->x[30]; u64 panel = panel_of(0); api->log("hub: a name from %x, panel %llx, ", (u32)c->x[30], panel); for (int r = 19; r < 29; r++) if (panel && c->x[r] >= panel - 0x4000 && c->x[r] < panel + 0x4000) api->log("x%d = panel %+d, ", r, (int)(c->x[r] - panel)); api->log("\n"); } } }
#endif
    if (!naming && c->x[1]) c->x[1] = (u64)who_shown((const u16 *)c->x[1], (u32)c->x[30], c->x[19] - 16); if (naming && name_now >= 0) { static u16 own[NAME_N + 1]; u16 *n = own; const u16 *q = fight[name_now].room ? (const u16 *)c->x[1] : fight[name_now].name;      /* Deluxe's own bosses: the name the game gives, in the player's language */
    static const u16 soul[] = u"Void Soul"; if (chosen_mod == M_VOID_EX && name_nr == 3) q = soul;
    if (!q) { orig_settext(c); return; } name_shown(name_now, q, own);
#ifdef BOT
    { char t[NAME_N + 1]; int k = 0; for (; k < NAME_N && n[k]; k++) t[k] = n[k] < 127 ? (char)n[k] : '*'; t[k] = 0; api->log("hub: bot: fight %d room %d is called %s\n", name_now, room_for(name_now), t); }
#endif
    c->x[1] = (u64)n; static int said = -1; if (said != name_now) said = name_now, api->log("hub: the name of fight %d is shown\n", name_now); } orig_settext(c); }
static void name_for(int i) { name_now = i; }
static int script_own(void) { return chosen < 0 || chosen_mod < 0 || chosen_mod > M_SA; }
static void script_for(int own) { if (script_at && script_new) memcpy(script_at + from_, (own ? script_old : script_new) + from_, to_ - from_); }

static void folder(int m, int on) { char a[300], b[300]; if (!MOD[m].files) return; put(a, 300, mods_dir, "\\", MOD[m].files); put(b, 300, a, ".off", ""); int ok = on ? move_file(b, a, 0) : move_file(a, b, 0); if (ok) api->log("hub: files of %s %s\n", MOD[m].files, on ? "on" : "off"); }
static int starter_friend;
#ifdef BOT      /* test only: HUB_WEAR = the masks of both players, two digits each; then straight to the exit door */
static int wear[2] = {-1, -1}; static void put_on(void) { static int done; if (!done && save_at && wear[0] >= 0) { done = 1; PEEK(save_at + WORN, int32_t) = wear[0]; PEEK(save_at + WORN + 4, int32_t) = wear[1]; } }
#endif
#define NUMBER(n) (char)((n) < 10 ? '0' + (n) : 'a' + (n) - 10)
#ifndef STAR_LAST_ON
#define STAR_LAST_ON 0      /* the long entrance of the last boss: not before it is proven */
#endif
static int run_at, run_n, dl_loaded[MODS]; static void choose(int i) { int b = i >= 0 ? fight[i].hub : 0;
#ifdef BOT
    put_on();
#endif
   
    int old = OLD_KIRBY(0), m = i >= 0 ? BOSS[b].mod : -1, k = worn(1), f = k == MASK_WADDLE_DEE || k == MASK_STAFF_DEE ? 1 : k == MASK_BONKERS ? 2 : 0; int walk = !old ? -1 : worn(0) == MASK_KIRBY_YELLOW ? M_WALK2 : worn(0) == MASK_KIRBY_BLUE ? M_WALK3 : worn(0) == MASK_KIRBY ? M_WALK4 : M_WALK, with = -1; if (old) {      /* the one who was picked plays everywhere: in his own game it is the original with its own Kirby, in every other fight his walk goes along beside the fight, in the place where Deluxe's Kirby would play */
        if (m == -1) m = walk; else if (m == M_DREAM && walk == M_WALK) m = M_DREAM2; else if (m == M_DL2 && walk == M_WALK2) m = M_DL2K; else if (m == M_ADV && walk == M_WALK3) m = M_ADV2; else if (m == M_DL3 && walk == M_WALK4) m = M_DL3K; else if (OLD_IN_OTHERS && m > M_SA) with = walk; else if (OLD_IN_STAR && m <= M_SA) with = walk; else if (m == M_DREAM) m = M_DREAM2; else if (m == M_DL2) m = M_DL2K; else if (m == M_ADV) m = M_ADV2; }
    if (f != friend_now && m >= 0 && m <= M_SA) { friend_now = f; if (f || !starter_friend) { set_env("SA_FRIEND", f == 1 ? "dee" : f == 2 ? "joe" : "0"); for (int i = 0; i <= M_SA; i++) if (new_options[i]) new_options[i](); } api->log("hub: player two is %s\n", f == 1 ? "Parasol Waddle Dee" : f == 2 ? "Knuckle Joe" : "as chosen at the start"); }
    int own_ = m == M_DREAM2 || m == M_DL2K || m == M_ADV2 || m == M_DL3K /* the original Kirby's own fights have one place for a player; that of 1997 has one for Gooey too */, goo = worn(1) == MASK_GOOEY && there[M_GOOEY], next_to = goo && !own_ ? M_GOOEY : -1, in_it = goo && m == M_DL3K; static int in_was;
    if (i == chosen && m == chosen_mod && with == also && next_to == beside && in_it == in_was) return; int also_was = also, beside_was = beside; chosen = i; also = with; beside = next_to; in_was = in_it; set_env("DL3_GOOEY", in_it ? "1" : "0"); set_env("OLD_HELD", with >= 0 && m <= M_SA ? "1" : 0); name_for(i);
    if (m == M_DL2 || m == M_DL2K) { int q = fight[i].dl1; if (dl_loaded[m] != q && new_options[m]) { char d[3] = {(char)(q > 9 ? '0' + q / 10 : '0' + q), (char)(q > 9 ? '0' + q % 10 : 0), 0}; set_env("DL2_BOSS", d); set_env("DL2_KIRBY", MOD[m].val); new_options[m](); set_env("DL2_KIRBY", "0"); dl_loaded[m] = q; } }
    if (m == M_ADV || m == M_ADV2) { int n = fight[i].dl1, q = n * 2 + fight[i].extra; if (dl_loaded[m] != q && new_options[m]) { char d[3] = {(char)('0' + n / 10), (char)('0' + n % 10), 0}; set_env("ADV_BOSS", d); set_env("ADV_EXTRA", fight[i].extra ? "1" : "0"); set_env("ADV_KIRBY", MOD[m].val); new_options[m](); set_env("ADV_KIRBY", "0"); dl_loaded[m] = q; } }      /* the starter begins with number 0, no extra */
    if (m == M_DL3 || m == M_DL3K) { int n = fight[i].dl1, q = n + 100 * in_it; if (dl_loaded[m] != q && new_options[m]) { char d[3] = {(char)('0' + n / 10), (char)('0' + n % 10), 0}; set_env("DL3_BOSS", d); set_env("DL3_KIRBY", MOD[m].val); new_options[m](); set_env("DL3_KIRBY", "0"); dl_loaded[m] = q; } }      /* the starter begins with number 0 */
    if (m == M_K64) { int q = fight[i].dl1; if (dl_loaded[m] != q && new_options[m]) { char d[3] = {(char)('0' + q / 10), (char)('0' + q % 10), 0}; set_env("K64_FIGHT", d); new_options[m](); dl_loaded[m] = q; } }      /* as above */
    if (m == M_DREAM || m == M_DREAM2) { int q = fight[i].dl1 * 2 + fight[i].extra; if (dl_loaded[m] != q && new_options[m]) { char d[2] = {(char)('0' + fight[i].dl1), 0}; set_env("DL1_BOSS", d); set_env("DL1_EXTRA", fight[i].extra ? "1" : "0"); set_env("DL1_KIRBY", MOD[m].val); new_options[m](); set_env("DL1_KIRBY", "0"); dl_loaded[m] = q; } }
    if (chosen_mod >= 0 && chosen_mod != m && star_leave[chosen_mod]) star_leave[chosen_mod](leave_with); if (also_was >= 0 && also_was != with && star_leave[also_was]) star_leave[also_was](leave_with); if (beside_was >= 0 && beside_was != beside && star_leave[beside_was]) star_leave[beside_was](leave_with);
    playing = 0; chosen_mod = m; for (int i = 0; i < MODS; i++) if (i != m) folder(i, 0); if (m >= 0) folder(m, 1); set_env("STAR_LAST", STAR_LAST_ON && (!in_run || run_at + 1 >= run_n) ? "1" : "0"); /* the last fight of a run, or a single one: read by the boss file when it is loaded */ if (m >= 0 && is_guest[m]) guest_load(m);
    api->log("hub: %s %s%s%s (entry %d, room %d), player one is %s%s%s\n", i >= 0 ? "the next boss is" : "no boss for now", i >= 0 ? BOSS[b].name : "", i >= 0 && m >= M_DREAM ? ", number " : "", i >= 0 && m >= M_DREAM ? (char[2]){NUMBER(fight[i].dl1), 0} : "", i, i >= 0 ? room_for(i) : 0, old && (m == M_WALK || m == M_WALK2 || m == M_WALK3 || m == M_WALK4 || m == M_DREAM2 || m == M_DL2K || m == M_ADV2 || m == M_DL3K || also >= 0) ? "the original Kirby" : "Deluxe's Kirby", goo ? ", player two is Gooey" : "", m >= 0 && !there[m] ? " (its mod is not there)" : ""); }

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
static int room_now; static u64 room_at; static ImportFn orig_load; static void on_load(Ctx *c, void *user) { (void)user; u64 r = PEEK(c->x[0], u64); ship(r); if (r) room_at = r, room_now = room_of(r); orig_load(c); }
static void on_room(Ctx *c, void *user) { (void)user; ship(c->x[1]); orig_room(c); }
static int making; static u64 making_room;
static void on_save(Ctx *c, void *user) { (void)user; orig_save(c); u64 s = c->x[0]; if (s && s != save_at) api->log("hub: the save is at %llx\n", s); if (s) save_at = s; if (!making || !s) return; making = 0; int k = PEEK(PEEK(making_room, u64) + 1700, int32_t); if (k < 0 || k > 2) return; u8 *p = (u8 *)(s + 1736ull * (u32)k); int n = 0;
    for (int i = 0; i < 7; i++) if (!p[256 + 8 * i]) p[256 + 8 * i] = 1, n++;
    for (int i = 9; i < 24; i++) if (!p[317 + 3 * i]) p[316 + 3 * i] = p[317 + 3 * i] = 1, n++;
    for (int i = 1; i <= MASKS; i++) { int32_t *own = (int32_t *)(s + OWNED + 4 * i); if (*own < 1) *own = 1, n++; }
    if (n) api->log("hub: %d levels, doors and masks opened in the copy of the save (file %d)\n", n, k + 1); }
static const int boss_now = 0; static int run_wanted(void) { return fights > 1; }
static int redirect(u64 door) { int32_t *room = (int32_t *)(door + 316); static u64 mine; if (!in_ship(PEEK(door, u64))) return 0; if (*room >= OUT_FIRST && *room <= OUT_LAST) { mine = door; *room = room_for(boss_now); PEEK(door + 324, int32_t) = 0; api->log("hub: the exit door leads to %s\n", run_wanted() ? "the True Arena" : BOSS[fight[boss_now].hub].name); } return door == mine && *room == room_for(boss_now); }
static void on_create(Ctx *c, void *user) { u64 door = c->x[0]; (void)user;
#ifdef BOT
    api->log("hub: bot: a door is made, recipe %llx, room %d\n", c->x[1], room_of(c->x[2]));
#endif
    making = in_ship(c->x[2]); making_room = c->x[2]; orig_create(c); making = 0; if (redirect(door) && !run_wanted()) choose(boss_now); }
#ifdef BOT      /* test only: to the clerk (BOT 1), some presses there, then out of the exit door */
static u64 bot_door; static float bot_x, bot_y; static int window_open, talk_done, bot_in;
static void bot_(u64 *b, int32_t *stick) { static const u64 keys[] = {BOT_KEYS}; static int in, t, at, done, away, told, talks; if (!talks) { char w[4]; talks = GetEnvironmentVariableA("HUB_TALKS", w, 4) == 1 ? w[0] - '0' : 1; } t++; *b = 0; stick[0] = stick[1] = 0; if (!bot_door && !window_open) { if (++away > 200 && t % 90 < 4) *b = 1; return; } if (away > 3000) done = at = 0; away = 0; bot_door = 0;
    static float x, gx; x = bot_x; gx = wear[0] < 0 && done < talks ? CLERK_X / 16.f : 42.5f; if (window_open && done < talks && !talk_done) goto window;
    if (t > told + 60) told = t, api->log("hub: bot at %d %d, to %d, masks %d %d, step %d\n", (int)(x * 100), (int)(bot_y * 100), (int)(gx * 100), worn(0), worn(1), at);
    if (!at && (x < gx - .4f || x > gx + .4f)) { *b = x < gx ? 0x4000 : 0x1000; return; }
    if (done >= talks || wear[0] >= 0) { if (t % 20 < 3) *b = 0x2000; return; }
    at++; if (talk_done) { done++; at = talk_done = window_open = in = 0; return; }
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
#ifdef BOT      /* test only: through the Arena's rooms (to the right, up, A now and then); HUB_FAST=<seconds>: a fight counts as won after that time */
#define STAGE_OVER_ 0x7100b31358ull
static ImportFn orig_over, orig_scene; static int win_now; static void on_scene(Ctx *c, void *u) { (void)u; if (win_now) { win_now = 0; u64 e = PEEK(PEEK(c->x[0] + 8, u64) + 32, u64); api->log("hub: bot: this fight counts as won\n"); call(c, orig_over, e); char w[4]; PEEK(e + 8, int32_t) = GetEnvironmentVariableA("HUB_LOSE", w, 4) - 1 > 1; } orig_scene(c); }
/* test only: HUB_BLOW=<points>: a real fight to its end: blows of that many points every half second, and the player stays healthy */
static int blow, boss_t; static u64 the_boss; static ImportFn orig_bossbegin, orig_bossframe;
static ImportFn orig_bar; static void on_bar(Ctx *c, void *u) { static int n, f = -2; (void)u; if (f != chosen) f = chosen, n = 0; if (n++ < 2) api->log("hub: bot: the boss's bar is told a value in fight %d, by %llx\n", chosen, c->x[30]); orig_bar(c); }
static void on_bossbegin(Ctx *c, void *u) { (void)u; the_boss = c->x[1]; boss_t = 0; orig_bossbegin(c); }
static void on_bossframe(Ctx *c, void *u) { (void)u; orig_bossframe(c); if (!blow || !the_boss || !room_at || room_now != room_for(chosen)) return; boss_t++; int32_t *h = (int32_t *)PEEK(the_boss + 1032, u64); int dx = chosen >= 0 && fight[chosen].hub == 0; if (dx) return; static int real = -1; if (real < 0) { char w[4]; real = GetEnvironmentVariableA("HUB_REAL", w, 4) == 1 ? w[0] - '0' : 0; } if (chosen >= 0 && (real == 1 || (real == 2 && BOSS[fight[chosen].hub].mod == M_K64))) return;      /* HUB_REAL=1: HUB_BLOW helps in no fight of another game, 2: in none of Kirby 64 */ if (h && boss_t > 240 && boss_t % 30 == 0 && h[0] > 0) h[0] -= blow;
    static u64 last; if (last != the_boss || boss_t == 1) last = the_boss, api->log("hub: bot: a boss with %d of %d health, kind %d, fight %d\n", h ? h[0] : -1, h ? h[1] : -1, PEEK(the_boss + 36, int32_t), chosen);
    u64 hm = PEEK(room_at + 384, u64), k = hm && PEEK(hm + 312, int32_t) > 0 ? PEEK(hm + 320, u64) : 0; int32_t *q = k ? (int32_t *)PEEK(k + 592, u64) : 0; if (q && q[0] > 0 && q[0] < q[1] / 2) q[0] = q[1]; }
/* test only: a real blow at one of Deluxe's own bosses counts for a ninth of its health more; the last one is always a real one */
static u64 foe; static int foe_at(float *x, float *y) { u64 p = 0, h = 0, got; float v[2]; int32_t n[2]; void *me = (void *)-1; if (!foe || !ReadProcessMemory(me, (void *)(foe + 864), &p, 8, &got) || !ReadProcessMemory(me, (void *)(foe + 1032), &h, 8, &got) || !ReadProcessMemory(me, (void *)h, n, 8, &got) || n[0] < 1 || n[1] < 2 || n[1] > 9999 || !ReadProcessMemory(me, (void *)(p + 32), v, 8, &got)) return 0; *x = v[0]; *y = v[1]; return 1; }
static ImportFn orig_hurt; static int hits; static void on_hurt(Ctx *c, void *u) { (void)u; u64 b = PEEK(c->x[0], u64); int32_t *h = b ? (int32_t *)PEEK(b + 1032, u64) : 0; if (blow && h && chosen >= 0 && !fight[chosen].hub) { hits++; foe = b;
#ifdef BOT_FIND
    { u64 hm = PEEK(room_at + 384, u64), k = hm && PEEK(hm + 312, int32_t) > 0 ? PEEK(hm + 320, u64) : 0, l = k ? PEEK(k + 264, u64) : 0; float kx = l ? PEEK(l + 32, float) : 0, ky = l ? PEEK(l + 36, float) : 0; api->log("hub: bot: Kirby %d %d, near him:", (int)(kx * 100), (int)(ky * 100)); void *me = (void *)-1; int n = 0; for (int o = 0; o < 2000 && n < 24; o += 8) { u64 p = 0, got; static u64 m[80]; ReadProcessMemory(me, (void *)(b + o), &p, 8, &got); if (p < 0x10000 || p & 7 || p >> 47) continue; if (!ReadProcessMemory(me, (void *)p, m, 512, &got)) continue; const float *f = (const float *)m; for (int i = 0; i < 126; i++) if (f[i] > kx - 6 && f[i] < kx + 6 && f[i + 1] > ky - 5 && f[i + 1] < ky + 6 && f[i] > 4 && f[i + 1] > 3 && f[i + 2] > -3 && f[i + 2] < 3) { api->log(" %d>%d (%d %d)", o, i * 4, (int)(f[i] * 100), (int)(f[i + 1] * 100)); n++; break; } } api->log("\n"); }
#endif
    int was = h[0]; if (h[0] > 1) { h[0] -= h[1] * 2 / 5; if (h[0] < 1) h[0] = 1; } api->log("hub: bot: blow %d at a boss of kind %d: %d left, then %d of %d\n", hits, PEEK(b + 36, int32_t), was, h[0], h[1]); } orig_hurt(c); }
static int fast; static int in_fight(void) { return chosen >= 0 && room_now == room_for(chosen); }
/* for the comparison of two builds: the processor time of the whole program and the clock, both in microseconds */
static void cpu_log(int t) { static int (*times)(void *, u64 *, u64 *, u64 *, u64 *); if (!times) times = (int (*)(void *, u64 *, u64 *, u64 *, u64 *))GetProcAddress(LoadLibraryA("kernel32.dll"), "GetProcessTimes"); u64 a, z, k = 0, u = 0; if (times) times((void *)-1, &a, &z, &k, &u); api->log("hub: cpu: read %d, clock %llu, system %llu, own %llu\n", t, now_us(), k / 10, u / 10); }
static int bot_run(Ctx *c, u64 *b, int32_t *stick) { static int t, was, won; static u64 at; if (room_at != at || was != room_now) at = room_at, was = room_now, t = 0, won = 0, foe = 0, api->log("hub: bot: room %d\n", room_now); t++;
    if (!room_at) { *b = t % 100 < 6; stick[0] = stick[1] = 0; return 1; }      /* no stage, as in the results: A now and then */
    { u64 hm = PEEK(room_at + 384, u64), h = hm && PEEK(hm + 312, int32_t) > 0 ? PEEK(hm + 320, u64) : 0, l = h ? PEEK(h + 264, u64) : 0; if (l && t % 150 == 0 && !in_fight() && room_now != SHIP_ALL) api->log("hub: bot: Kirby at %d %d\n", (int)(PEEK(l + 32, float) * 100), (int)(PEEK(l + 36, float) * 100)); }
    if (room_now >= 399 && room_now < 451 && room_now != SHIP_ALL && !in_fight() && (room_now < 401 || (room_now > 413 && room_now < 417))) { static int n, up; *b = 0; stick[0] = stick[1] = 0; static int rest = -1; if (rest < 0) { char w[8]; rest = GetEnvironmentVariableA("HUB_REST", w, 8) - 1 < 4 ? 0 : 120; if (!rest) for (int i = 0; w[i]; i++) rest = rest * 10 + w[i] - '0'; } if (t < rest) { n = up = 0; if (rest > 900 && t > 200) { int left = t < 200 + (rest - 200) / 2; *b = left ? 0x1000 : 0x4000; stick[0] = left ? -32000 : 32000; if (t % 90 < 20) *b |= 1; } return 1; } u64 hm = PEEK(room_at + 384, u64), h = hm && PEEK(hm + 312, int32_t) > 0 ? PEEK(hm + 320, u64) : 0, l = h ? PEEK(h + 264, u64) : 0; if (!l) return 1; float x = PEEK(l + 32, float), y = PEEK(l + 36, float);      /* the door stands on a ledge in the middle, at 13.5, 8 */
        (void)n; if (up) { up--; if (up > 20 && up < 28) *b = 0x2000, stick[1] = 32000; return 1; } if (x < 13.3f || x > 13.7f) *b = x < 13.5f ? 0x4000 : 0x1000, stick[0] = x < 13.5f ? 20000 : -20000; else if (OLD_KIRBY(0) && room_now != 416) { static float was_y; int still = y - was_y < .001f && was_y - y < .001f; was_y = y; if (y > 7.9f && y < 8.1f && still) up = 60; else if (y < 8.3f) *b = t % 50 < 44 ? 0x2000 : 0, stick[1] = t % 50 < 44 ? 32000 : 0; else *b = t % 20 < 4 ? 2 : 0; /* the original flies up with Up and lets the air out above the ledge */ } else if (y > 7.9f && y < 8.1f) up = 60; else if (room_now == 416) { int q = t % 900; if (OLD_KIRBY(0)) *b = q < 700 && t % 50 < 44 ? 0x2000 : 0, stick[1] = q < 700 && t % 50 < 44 ? 32000 : 0; else *b = q >= 600 && q < 640 ? 0x800 : t % 24 < 8; if (t % 300 == 150) api->log("hub: bot: up to the star: %d %d, ability %d\n", (int)(x * 100), (int)(y * 100), PEEK(h + 544, u64) ? PEEK(PEEK(h + 544, u64) + 48, int32_t) : -1); } /* no door: a star high up, he floats there */ else if (t % 120 < 40) *b = 1; return 1; }
    if (in_fight() && fight[chosen].hub != 0) { static int soon = -1; if (soon < 0) { char w[8]; soon = 0; if (GetEnvironmentVariableA("HUB_SOON", w, 8) - 1 < 4) for (int i = 0; w[i]; i++) soon = soon * 10 + w[i] - '0'; } if (soon && t > soon && !won) won = win_now = 1, api->log("hub: bot: fight %d counts as won early\n", chosen); }
    if (in_fight()) { static int go = -1; if (go < 0) { char w[8]; go = 0; if (GetEnvironmentVariableA("HUB_LEAVE", w, 8) - 1 < 4) for (int i = 0; w[i]; i++) go = go * 10 + w[i] - '0'; }      /* leaves the fight by the pause menu: +, up or down, A, then the question in three ways */
        if (go && t > go) { int d = (t - go) % 1000, k = (t - go) / 1000 % 6; static const int at[] = {0, 150, 250, 400, 500, 650, 800, 900}; u64 key[] = {0x400, k < 3 ? 0x2000 : 0x8000, 1, k % 3 == 1 ? 0x1000 : k % 3 == 2 ? 0x4000 : 0, 1, 1, 2, 2}; *b = 0; stick[0] = stick[1] = 0; if (d == 1) api->log("hub: bot: leaves the fight, way %d\n", k); for (int i = 0; i < 8; i++) if (d >= at[i] && d < at[i] + 8) *b = key[i]; return 1; } }
    if (in_fight() && blow) { *b = 0; stick[0] = stick[1] = 0; if (fight[chosen].hub == 0) { static int slow = -1; if (slow < 0) { char w[8]; slow = GetEnvironmentVariableA("HUB_SLOW", w, 8) - 1 < 4 ? 0 : 60 * 100; if (!slow) for (int i = 0; w[i]; i++) slow = slow * 10 + w[i] - '0'; }      /* Deluxe's own fall by a real blow only: there and back again with the sword, a jump now and then */
        u64 hm = PEEK(room_at + 384, u64), k = hm && PEEK(hm + 312, int32_t) > 0 ? PEEK(hm + 320, u64) : 0, l = k ? PEEK(k + 264, u64) : 0; int32_t *hp = 0;
        if (t % 1502 == 60) api->log("hub: bot: t %d, Kirby at %d %d, health %d, ability %d; boss %d of %d\n", t, l ? (int)(PEEK(l + 32, float) * 100) : -1, l ? (int)(PEEK(l + 36, float) * 100) : -1, k ? PEEK(PEEK(k + 592, u64), int32_t) : -1, k && PEEK(k + 544, u64) ? PEEK(PEEK(k + 544, u64) + 48, int32_t) : -1, hp ? hp[0] : -1, hp ? hp[1] : -1);
        { int32_t *q = k ? (int32_t *)PEEK(k + 592, u64) : 0; if (q && q[0] > 0 && q[0] < q[1]) q[0] = q[1]; }
        if ((room_now == 401 || room_now == 417) && l) { static int low; static u64 at; if (at != room_at) at = room_at, low = 0; float x = PEEK(l + 32, float), y = PEEK(l + 36, float), to = low == 0 ? 12.4f + (t % 240 > 120) * .5f : low == 1 ? 8.5f : 30; if (low == 0 && y < 21.5f) low = 1; if (low == 1 && y < 18.5f) low = 2; if (x > 19.5f) low = 3;      /* that room begins with a way down: a shaft, a thin floor, then to the right */
            if (low < 3) { if (t % 480 == 0) api->log("hub: bot: on the way down, %d %d\n", (int)(x * 100), (int)(y * 100)); if (x < to - .25f) *b = 0x4000, stick[0] = 32000; else if (x > to + .25f) *b = 0x1000, stick[0] = -32000; else if (low && t / 2 % 60 < 30) { *b = 0x8000; stick[1] = -32000; if (t / 2 % 120 > 75) *b |= 1; } if (OLD_KIRBY(0) && t % 90 < 6) *b = 2; /* lets the air out: puffed up, the original does not drop through a floor */ return 1; } }
        int q = t / 2 % 420, f = t / 2; *b = q < 270 ? 0x4000 : 0x1000; stick[0] = q < 270 ? 32000 : -32000; float bx, by; if (l && foe_at(&bx, &by)) { float dx = bx - PEEK(l + 32, float); int far = dx > 3 || dx < -3, near = dx < 1.2f && dx > -1.2f; *b = (dx > 0) != near ? 0x4000 : 0x1000; if (!far && !near) *b = f % 20 < 2 ? *b : 0; stick[0] = *b == 0x4000 ? 32000 : *b == 0x1000 ? -32000 : 0; }
        if (f % 10 < 3) *b |= 8; if (f % 10 > 4 && f % 10 < 8) *b |= 4; if (f % 70 < 22) *b |= 1; if (f % 70 >= 35 && f % 70 < 50) *b |= 2; if (t > 2 * slow && !won) won = win_now = 1, api->log("hub: bot: fight %d (room %d) was NOT won by a blow\n", chosen, room_now); } return 1; }
    if (in_fight() && fast) { *b = 0; stick[0] = stick[1] = 0; if (t == 1200 || t == 120 * fast - 60) cpu_log(t); if (t > 120 * fast && !won) { won = win_now = 1; } return 1; }
    return in_fight(); }
#endif
static int asked, chosen_mode; static int menu_pad(Ctx *c, u64 st, int who); static void menu_setup(Ctx *c, u64 screens); static void helper_room(u64 stage); static int menu_open;
#ifdef BOT      /* test only: HUB_MENUBOT=<keys>: to Magolor, up, then these keys in his menu, one every half second: U D L R, A B X, l r (the shoulders), . (nothing) */
static int bot_menu(u64 *b, int32_t *stick) { static char k[200]; static int have = -1, t, at, done; if (have < 0) have = GetEnvironmentVariableA("HUB_MENUBOT", k, 200) - 1u < 198; if (!have || done || room_now != SHIP_ALL || !room_at) return 0; if (at > 60 && !menu_open) { done = 1; return 0; } t++; *b = 0; stick[0] = stick[1] = 0;
    if (menu_open) { if (++at < 60) return 1; int i = (at - 60) / 30; if (!k[i]) { done = 1; return 1; } if ((at - 60) % 30 < 4) { static const char name[] = "UDLRABXlr"; static const u64 key[] = {0x2000, 0x8000, 0x1000, 0x4000, 1, 2, 4, 0x40, 0x80}; for (int q = 0; name[q]; q++) if (name[q] == k[i]) *b = key[q]; } if ((at - 60) % 30 == 20) api->log("hub: bot: menu key %c done\n", k[i]); return 1; }
    u64 hm = PEEK(room_at + 384, u64), h = hm && PEEK(hm + 312, int32_t) > 0 ? PEEK(hm + 320, u64) : 0, l = h ? PEEK(h + 264, u64) : 0, g = PEEK(room_at + 296, u64), m = g ? PEEK(g + 768, u64) : 0; m = m && PEEK(m, u8) ? PEEK(m + 24, u64) : 0; if (!l) return 1; float x = PEEK(l + 32, float), to = m ? PEEK(m + 8, float) : 48; if (t % 120 == 1) api->log("hub: bot: at %d, Magolor at %d\n", (int)(x * 100), m ? (int)(to * 100) : -1);
    if (t < 240) return 1; float side = t / 600 % 2 ? 1.6f : -1.6f; to += side; if (x < to - .4f) *b = 0x4000, stick[0] = 20000; else if (x > to + .4f) *b = 0x1000, stick[0] = -20000; else if (t % 60 < 5) *b = 0x2000, stick[1] = 32000; if (t > 3000) done = 1, api->log("hub: bot: no menu came\n"); return 1; }
#endif
/* for the log, in the rest rooms, every five seconds: where Kirby is, who leads him, what the camera shows. Somebody once stood there with the picture zoomed in and could do nothing, and the log did not say why */
static void rest_log(u64 st) { static int t, n; static u64 at; if (room_now <= 413 || room_now >= 417 || !room_at) return; if (at != room_at) at = room_at, t = 0; if (++t % 300 || n >= 400) return; n++;
    u64 hm = PEEK(room_at + 384, u64), h = hm && PEEK(hm + 312, int32_t) > 0 ? PEEK(hm + 320, u64) : 0, l = h ? PEEK(h + 264, u64) : 0, s = h ? PEEK(h + 576, u64) : 0, q = PEEK(room_at + 144, u64), k = q ? PEEK(q + 24, u64) : 0, m = q ? PEEK(q + 16, u64) : 0; if (!l || !s || !k || !m) return;
    api->log("hub: rest room %d, %d s: Kirby at %d %d, buttons %x, led %d, no controls %d; camera %d %d to %d %d, held at %d %d, flag %d\n", room_now, t / 60, (int)(PEEK(l + 32, float) * 100), (int)(PEEK(l + 36, float) * 100), (int)PEEK(st + 8, u64), PEEK(s + 53, u8), PEEK(h + 400, u64) ? PEEK(PEEK(h + 400, u64) + 356, u8) : -1,
        (int)(PEEK(m + 16, float) * 100), (int)(PEEK(m + 20, float) * 100), (int)(PEEK(m + 24, float) * 100), (int)(PEEK(m + 28, float) * 100), (int)(PEEK(k + 32, float) * 100), (int)(PEEK(k + 36, float) * 100), PEEK(k + 2462, u8)); }
static void on_pad(Ctx *c, void *user) {
    uint64_t st = c->x[0]; int who = *(int32_t *)c->x[1];
    (void)user;
    orig_pad(c);
    if (begun && who == 0) rest_log(st);
#ifdef FACE_LOG
    if (who == 0) face_log();
#endif
#ifdef BOT      /* test only: walks to the door of boss BOT (a list, one after the other) and goes in; then stands still for a while and presses A now and then */
    if (begun && who == 0) { if (!bot_menu((u64 *)(st + 8), (int32_t *)(st + 16)) && !bot_run(c, (u64 *)(st + 8), (int32_t *)(st + 16))) bot((u64 *)(st + 8), (int32_t *)(st + 16)); menu_pad(c, st, who); return; }
#endif
    if (begun && menu_pad(c, st, who)) return;
    if (begun || hands_off || (who != 0 && who != 32)) return;
    if (*(uint64_t *)(st + 8) & 0xffff) { hands_off = 1; api->log("hub: the player chooses in the menus\n"); return; }
    if (who != 0) return;
    reads++;
    if (asked) {      /* a new save: the game asks something with two buttons and has the second one chosen, which leads round in a circle; so first to the other one, slowly, then A */
        int k = reads - asked; if (k >= 60 && k < 68) *(uint64_t *)(st + 8) |= 0x2000; if (k >= 84 && k < 92) *(uint64_t *)(st + 8) |= 0x1000; if (k >= 120 && k < 128) *(uint64_t *)(st + 8) |= 1; if (k >= 240) asked = 0;
    } else if (reads > 60 && reads % 24 < 8) *(uint64_t *)(st + 8) |= chosen_mode && reads % 48 >= 24 ? 0x400 : 1;      /* a new save shows the opening film first: + skips it */
#ifdef MENU_TRY      /* test only: which direction leads on where A alone does not */
    if (who == 0 && reads > 24000) { static const u32 dir[4] = {0x8000, 0x2000, 0x4000, 0x1000}; static int was = -1; int k = (reads - 2400) / 900 & 3; if (k != was) was = k, api->log("hub: menu: %d reads, direction %x\n", reads, dir[k]); if (reads % 24 >= 12 && reads % 24 < 17) *(uint64_t *)(st + 8) |= dir[k]; }
#endif
}

/* The character changes in the ship itself: the clerk's last step (CLERK_OVER, his talk is over) says that a mask may have been picked; the next frame of the ship then changes to the one who plays now */
#define CLERK_OVER 0x710077f028ull
static ImportFn orig_clerk; static int clerk_done; static void on_clerk(Ctx *c, void *u) { (void)u; orig_clerk(c); clerk_done = 1; }
static void face_again(Ctx *c); static void ship_character(Ctx *c) { static int was = -1; if (chosen != -1 || !clerk_done) { was = worn(0); return; } clerk_done = 0; if (worn(0) == was) return; was = worn(0); leave_with = c; choose(-1); leave_with = 0; face_again(c); api->log("hub: another character in the ship: mask %d\n", was); }
static void on_update(Ctx *c, void *user) { u64 door = c->x[0]; (void)user; int b = redirect(door); if (in_ship(PEEK(door, u64)) && !in_run) ship_character(c);
#ifdef BOT
    if (in_ship(PEEK(door, u64))) { u64 hm = PEEK(PEEK(door, u64) + 384, u64), h = hm && PEEK(hm + 312, int32_t) > 0 ? PEEK(hm + 320, u64) : 0, l = h ? PEEK(h + 264, u64) : 0; if (l) { bot_door = door; bot_x = PEEK(l + 32, float); bot_y = PEEK(l + 36, float); } }
#endif
    if (b && !run_wanted()) choose(boss_now);      /* again and again: the mask may have changed */
    orig_update(c); if (b) redirect(door); }

static void on_begin(Ctx *c, void *user) {
    int32_t *p = (int32_t *)(c->x[1] + 1684);
    (void)user;
    api->log("hub: stage begins in room %d (%d %d %d %d)\n", p[0], p[1], p[2], p[3], p[4]);
    if (p[0] >= OUT_FIRST && p[0] < OUT_LAST) sign_up = 1;
    if (!begun || (p[0] >= OUT_FIRST && p[0] < OUT_LAST) || (p[0] >= SHIP_INSIDE && p[0] < SHIP_ALL)) p[0] = SHIP_ALL;      /* the first one always: a new save's story would begin elsewhere */
    begun = 1;
    if (p[0] == SHIP_ALL && !in_run && save_at) choose(-1);      /* who was picked the last time plays from the start on */
    guests_go();
    orig_begin(c);
}

static void on_map(Ctx *c, void *user) {
    int32_t *next = (int32_t *)(c->x[0] + 1588);
    (void)user;
    orig_map(c);
    api->log("hub: after mode select comes step %d, now 2 (the ship)\n", *next);
    if (*next == 0) *next = 2;
}

static int is_question(u64 name) { static const char q[] = "2BtnWithText"; char w[sizeof q] = {0}; u64 n = 0; if (begun || !name || !ReadProcessMemory((void *)-1, (const void *)name, w, sizeof q, &n)) return 0; for (int i = 0; i < (int)sizeof q; i++) if (w[i] != q[i]) return 0; return 1; }
/* The health display: a character from another game shows his own face. Each of the four players has a display of his own (FACE_PANEL makes it: x0, with the player's number at PANEL_PLAYER);
   in it lies the face (at PANEL_FACE), and the hero's name chooses what it shows, asked for at FACE_FROM (x19 = the face). player_faces.py gives every character a name of his own there
   ("Sg" and the name in its list WHO), with pictures for well, tired, hurt and beaten; nothing of the game's own heroes is used up.
   One more character: a line in WHO (player_faces.py) and one here. mask: what he is chosen with, 0: with none yet; players: who can be him, a bit for each; star: only in the fights of
   Star Allies; the parts one of which must be there. */
#define FACE_PANEL 0x7100fa7d34ull
enum { FACE_FROM = 0x7ebe74, PANEL_FACE = 216, PANEL_PLAYER = 1540 };
enum { C_OWN, C_1992, C_1993, C_1995, C_1997, C_GOOEY, C_DEE, C_DEE2, C_JOE, CHARACTERS };
static const struct { const char *name; u8 mask, players, star, part, part2; } CHARACTER[CHARACTERS] = {
    [C_1992] = {"SgKirby1992", MASK_KIRBY_GREEN, 1, 0, M_WALK, M_DREAM2}, [C_1993] = {"SgKirby1993", MASK_KIRBY_BLUE, 1, 0, M_WALK3, M_ADV2}, [C_1995] = {"SgKirby1995", MASK_KIRBY_YELLOW, 1, 0, M_WALK2, M_DL2K},
    [C_1997] = {"SgKirby1997", MASK_KIRBY, 1, 0, M_WALK4, M_DL3K}, [C_GOOEY] = {"SgGooey1997", MASK_GOOEY, 2, 0, M_GOOEY, M_GOOEY},
    [C_DEE] = {"SgWaddleDee", MASK_WADDLE_DEE, 2, 1, M_ALLIES, M_YGGY}, [C_DEE2] = {"SgWaddleDee", MASK_STAFF_DEE, 2, 1, M_ALLIES, M_YGGY}, [C_JOE] = {"SgKnuckleJoe", MASK_BONKERS, 2, 1, M_ALLIES, M_YGGY}};
static ImportFn orig_face_panel; static u64 face_of[4];
/* the game puts a face up with FACE_SET(face, kind) and the name with NAME_SET(display + 16, kind), always both (0xfa8d70). Another character in the same room: both once more */
#define FACE_SET 0x71007ebd94ull
#define NAME_SET 0x71007ead04ull
static ImportFn orig_faceset, orig_nameset; static u64 face_args[4][3];
static void on_faceset(Ctx *c, void *u) { (void)u; for (int p = 0; p < 4; p++) if (face_of[p] && face_of[p] == c->x[0]) for (int i = 0; i < 3; i++) face_args[p][i] = c->x[1 + i]; orig_faceset(c); }
static void on_nameset(Ctx *c, void *u) { (void)u; name_kind = (int)(u32)c->x[1]; orig_nameset(c); }
static void face_again(Ctx *c) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; for (int p = 0; p < 1; p++) { u64 d = face_of[p] ? face_of[p] - PANEL_FACE : 0; if (!d || PEEK(d + PANEL_PLAYER, int32_t) != p) continue; c->x[0] = face_of[p]; for (int i = 0; i < 3; i++) c->x[1 + i] = face_args[p][i]; orig_faceset(c);
    name_kind = (int)(u32)face_args[p][0]; c->x[0] = d + 16; c->x[1] = face_args[p][0]; orig_nameset(c); } for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }
static void on_face_panel(Ctx *c, void *user) { (void)user; int32_t n = c->x[0] ? PEEK(c->x[0] + PANEL_PLAYER, int32_t) : -1; if (n >= 0 && n < 4) face_of[n] = c->x[0] + PANEL_FACE; orig_face_panel(c); }
static u64 panel_of(int p) { return face_of[p] ? face_of[p] - PANEL_FACE : 0; }
static int face_for(int p) { int k = worn(p), f = 0;
#ifdef BOT      /* test only: HUB_FACES=<a digit for each player>: the character's number in the list above */
    { char w[8]; if (GetEnvironmentVariableA("HUB_FACES", w, 8) > (u32)p) return w[p] > '0' && w[p] < '0' + CHARACTERS ? w[p] - '0' : 0; }
#endif
    if (p == 0 && k) f = chosen_mod == M_DREAM2 ? C_1992 : chosen_mod == M_ADV2 ? C_1993 : chosen_mod == M_DL2K ? C_1995 : chosen_mod == M_DL3K ? C_1997 : 0;      /* a fight that brings its own Kirby: he is the one who plays */
    for (int i = 1; i < CHARACTERS && !f && k; i++) if (CHARACTER[i].mask == k && CHARACTER[i].players >> p & 1 && (!CHARACTER[i].star || (chosen_mod >= 0 && chosen_mod <= M_SA))) f = i;
    return f && (CHARACTER[f].star || there[CHARACTER[f].part] || there[CHARACTER[f].part2]) ? f : 0; }
/* The Kirbys of the Game Boy have their faces and the picture in the character choice in all four colours of the menu's setting (player_faces.py): green under the name itself, the others with a letter behind it */
enum { CHOICE_FROM = 0x7d02e0 };      /* the character choice asks for its picture here, by the mask's name */
static int colour_set(void) { char b[4]; return GetEnvironmentVariableA("DL1_PALETTE", b, 4) == 1 && b[0] > '0' && b[0] < '4' ? b[0] - '0' : 0; }      /* the menu puts its settings there (settings_tell) */
static const char *in_colour(int f) { static char w[2][16]; int p = colour_set(), i = 0; const char *n = CHARACTER[f].name; if (!p || (f != C_1992 && f != C_1995)) return n; char *d = w[f == C_1995]; while (n[i]) d[i] = n[i], i++; d[i++] = (char)('a' + p - 1); d[i] = 0; return d; }
static void own_choice(Ctx *c) { static const struct { char mask[12]; int f; } M[2] = {{"KirbyGreen", C_1992}, {"KirbyYellow", C_1995}}; char w[12] = {0}; u64 n = 0; if ((u32)c->x[30] != CHOICE_FROM || !colour_set() || !c->x[1] || !ReadProcessMemory((void *)-1, (const void *)c->x[1], w, 12, &n)) return;
    for (int i = 0; i < 2; i++) { int j = 0; while (j < 12 && w[j] == M[i].mask[j] && w[j]) j++; if (j < 12 && !w[j] && !M[i].mask[j] && (there[CHARACTER[M[i].f].part] || there[CHARACTER[M[i].f].part2])) { c->x[1] = (u64)in_colour(M[i].f); return; } } }
static void own_face(Ctx *c) { int p = 0; if ((u32)c->x[30] != FACE_FROM) return; while (p < 4 && face_of[p] != c->x[19]) p++; if (p == 4) return;
    int f = face_for(p); static int n; if (n++ < 200) api->log("hub: the face of player %d: %s\n", p + 1, f ? in_colour(f) : "his own"); if (f) c->x[1] = (u64)in_colour(f); }
#ifdef FACE_LOG      /* test only: what the display really shows: every pane "N_..." of the face with its switch */
static int seen_at(u64 a, void *o, u64 n) { u64 g = 0; return ReadProcessMemory((void *)-1, (const void *)a, o, n, &g) && g == n; }
static void panes_of(u64 pane, int deep) { u64 head = pane + 32, at = head, v[2]; if (deep > 6) return; for (int i = 0; i < 40; i++) { if (!seen_at(at, v, 16)) return; at = v[1]; if (at == head || !at) return; u64 q = at - 8; char w[320]; if (!seen_at(q, w, sizeof w)) return;
    for (int o = 90; o < 300; o++) if ((w[o] == 'N' || w[o] == 'P') && w[o + 1] == '_') { int j = 0; while (j < 23 && w[o + j] > 32) j++; w[o + j] = 0; if (w[88] & 1 && w[o] == 'N') api->log(" %s", w + o); break; } panes_of(q, deep + 1); } }
static void face_log(void) { static int t; if (++t % 600) return; for (int p = 0; p < 4; p++) if (face_of[p]) { u64 l = 0, r = 0, k = 0; int32_t num = -1; if (!seen_at(face_of[p] - PANEL_FACE + PANEL_PLAYER, &num, 4) || num != p || !seen_at(face_of[p] + 144, &l, 8) || !seen_at(l, &l, 8) || !seen_at(l + 656, &k, 8) || !k || !seen_at(k + 24, &r, 8)) continue; api->log("hub: display %d shows:", p + 1); panes_of(r, 0); api->log("\n"); } }
#endif
#ifdef ICON_LOG      /* test only: who asks for a player's face */
static void icon_log(Ctx *c) { static const char *const k[] = {"KirbyPink", "KirbyGreen", "KirbyYellow", "KirbyBlue", "Wado", "Meta", "Dedede"}; char w[13] = {0}; u64 n = 0; if (!c->x[1] || !ReadProcessMemory((void *)-1, (const void *)c->x[1], w, 12, &n)) return;
    for (int i = 0; i < 7; i++) { int j = 0; while (k[i][j] && k[i][j] == w[j]) j++; if (!k[i][j] && !w[j]) { static u32 seen[64][2]; static int m; for (int q = 0; q < m; q++) if (seen[q][0] == (u32)c->x[30] && seen[q][1] == (u32)i) return; if (m < 64) seen[m][0] = (u32)c->x[30], seen[m++][1] = (u32)i;
        u64 at = c->x[29], up[2] = {0, 0}; api->log("hub: face %s at %llx, object %llx, room %d, from %x", k[i], c->x[1], c->x[0], room_now, (u32)c->x[30]); for (int d = 0; d < 4 && at && ReadProcessMemory((void *)-1, (const void *)at, up, 16, &n); d++) { api->log(" %x", (u32)up[1]); at = up[0]; } api->log("\n"); return; } } }
#else
#define icon_log(c) ((void)0)
#endif
#ifdef MENU_TRY
static int can_read(u64 a, void *o, u64 n) { u64 g = 0; return ReadProcessMemory((void *)-1, (const void *)a, o, n, &g) && g == n; }
static void on_play(Ctx *c, void *user) { (void)user; own_face(c); if (is_question(c->x[1])) asked = reads ? reads : 1; static int n; char w[49] = {0}, o[33] = {0}; if (!begun && n < 1500) { int ok = can_read(c->x[1], w, 48); u64 nm = 0; (void)nm; for (int i = 0; i < 48; i++) if (w[i] && (w[i] < 32 || w[i] > 126)) w[i] = 0; (void)o; if (ok && w[0]) n++, api->log("hub: menu: %x plays %s, from %x\n", (u32)c->x[0], w, (u32)c->x[30]); } orig_play(c); }
#else
static void on_play(Ctx *c, void *user) { (void)user; own_face(c); own_choice(c); if (is_question(c->x[1])) { static int n; asked = reads ? reads : 1; if (n++ < 20) api->log("hub: the menu asks something\n"); } icon_log(c); orig_play(c); }
#endif
static void on_setup(Ctx *c, void *user) {
    uint64_t g, screens, sign;
    (void)user;
    u64 stage_ = c->x[1], own_ = c->x[0]; int ship_ = 0; { u64 q = 0, g_ = 0; int32_t r_ = 0; void *me = (void *)-1; if (ReadProcessMemory(me, (void *)stage_, &q, 8, &g_) && ReadProcessMemory(me, (void *)(q + 1684), &r_, 4, &g_)) ship_ = r_ == SHIP_ALL; if (r_ >= 399 && r_ < 445) helper_room(stage_); }
    orig_setup(c);
    menu_setup(c, ship_ ? own_ : 0);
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

/* ---- the run through all bosses: the game's own True Arena. The main flow (its root) makes one sequence after the other: the menus, the story (the ship is in it), the Arena.
 * When the player leaves the ship by its exit door, the stage there ends; every sequence of the story then says it has nothing more to come, and the root is told to go on with the True Arena.
 * The Arena's list of fights: at +2172 of its sequence the count, the position, then 16 bytes a fight: kind, room, two abilities to pick up before it. Every fight of another game is in room ARENA; which boss
 * waits there is chosen when the sequence makes that stage. The Arena's first screen, its character select and its room of abilities are left out (the ship is there for all that): the first thing it makes
 * is the first fight, with the players as they left the ship. After a defeat or the results it would go back to that first screen; there it is over instead, and the story starts again: in the ship. */
#define STAGE_OVER 0x7100b31358ull
#define SHIP_DOOR_LEFT 0x7100b32f08ull      /* the call of STAGE_OVER for a stage left by a door */
#define ROOT_NEXT 0x71010f0d2cull
#define ROOT_DONE 0x71010f4bccull      /* a sequence of the root is over */
#define RUN_NEXT 0x71010dbb3cull
#define RUN_DONE 0x71010dc288ull
#define RUN_LIST 0x7100917ee4ull
#define RUN_WHAT 0x71010dbb0cull      /* what the Arena has next, as STORY_NEXT */
#define RUN_FRESH 0x71010dcc48ull     /* sets the Arena's sequence up for a run from the start: players, list, time */
enum { PLAYERS = 1016, PLAYERS_N = 648 /* in a stage's recipe: who plays, health, ability */, PLAYER = 92, JOINED = 2100, LIST = 2172, STEP = 4172, LIST_END = 34, STEP_FIGHT = 3, MODE_ARENA = 3, MODE_TRUE = 4, LIST_MAX = 21 };
static const u64 STORY_NEXT[] = {0x71010f6408ull, 0x71010ebf0cull, 0x71010e9328ull, 0x71010f0788ull}; enum { STORIES = 4 };      /* what a sequence has next: 1 another sequence, 2 a scene, 0 nothing more */
static ImportFn orig_what, orig_fresh; static u8 from_ship[PLAYERS_N]; static int started; static ImportFn orig_root, orig_rootdone, orig_run, orig_rundone, orig_list, orig_story[STORIES]; static int leaving, order[FIGHTS], run_n; static int32_t story_kept[15]; static int story_known; static u32 dice;
#ifndef BOT
static ImportFn orig_over;
#endif

__declspec(dllimport) u32 GetTickCount(void);
static u32 roll(u32 n) { if (!dice) dice = GetTickCount() | 1; dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return dice % n; }
static void on_over(Ctx *c, void *u) { u64 b = c->x[0], from = c->x[30]; (void)u; int room = PEEK(PEEK(PEEK(b, u64), u64) + 1684, int32_t); orig_over(c); if (room == SHIP_ALL && from == SHIP_DOOR_LEFT && run_wanted()) leaving = 1, memcpy(from_ship, (void *)(b + 16 + PLAYERS), PLAYERS_N); room_at = 0; api->log("hub: the stage in room %d ends (%llx)%s\n", room, from, leaving ? ", on to the True Arena" : ""); }
static void on_story(Ctx *c, void *u) { int i = (int)(u64)u; if (leaving) { c->x[0] = 0; api->log("hub: the story's part %d is over\n", i); return; } orig_story[i](c); }
static void on_root(Ctx *c, void *u) { u64 t = c->x[0]; (void)u; int32_t *w = (int32_t *)t;
    chosen_mode = 1;
    if (leaving) { leaving = 0; in_run = 1; started = 0; choose(-1); PEEK(t + 12, u8) = 0; w[5] = MODE_TRUE; } else if (in_run) { in_run = 0; choose(-1); if (story_known) memcpy(w + 2, story_kept, sizeof story_kept); }
    else if (!story_known) { story_known = 1; memcpy(story_kept, w + 2, sizeof story_kept); }
    api->log("hub: main flow: %d %d %d %d%s\n", w[2], w[3] & 255, w[4], w[5], in_run ? ", the True Arena" : ""); orig_root(c); }
static void on_rootdone(Ctx *c, void *u) { u64 t = c->x[0]; (void)u; orig_rootdone(c); if (leaving || in_run) PEEK(t + 8, int32_t) = 3; }      /* straight to the next sequence, not to the menu of the modes */
#include "rush_menu.h"
static void name_shown(int i, const u16 *base, u16 *d) { boss_title(i, base, d, NAME_N + 1); }
/* the player display's name: NAME_SET(display + 16, kind) writes it at PANEL_NAME; kind 0 and 35 to 38 are the characters, the others the names of abilities */
static const u16 *who_shown(const u16 *s, u32 from, u64 panel) { if (from == PANEL_NAME) { if (name_kind && (name_kind < 35 || name_kind > 38)) return s; int p = panel ? PEEK(panel + PANEL_PLAYER, int32_t) : -1, f = p >= 0 && p < 4 ? face_for(p) : 0; const u16 *n = f || (!name_kind && p >= 0 && p < 4) ? panel_name(p, f, s) : s; static int said; if (n != s && said++ < 40) { char t[49]; int i = 0; for (; i < 48 && n[i]; i++) t[i] = n[i] < 127 ? (char)n[i] : '*'; t[i] = 0; api->log("hub: player %d is called %s\n", p + 1, t); } return n; } return *s == 'K' ? who_title(s) : s; }
/* The game's list has room for LIST_MAX fights. A longer run shows it a part of itself: the place in the game's list is always the first at the start, the last at the end */
static int run_at, pick[2 * LIST_MAX];
static void list_window(int32_t *l) { int off = run_n > LIST_MAX ? run_at - LIST_MAX / 2 : 0; if (off > run_n - LIST_MAX) off = run_n - LIST_MAX; if (off < 0) off = 0; int n = run_n < LIST_MAX ? run_n : LIST_MAX; l[0] = n; l[1] = run_at - off;
    for (int i = 0; i <= LIST_MAX; i++) { int k = i + off, on = i < n; l[2 + 4 * i] = on ? fight[order[k]].kind : LIST_END; l[3 + 4 * i] = on ? room_for(order[k]) : 1129; if (on) l[4 + 4 * i] = pick[2 * (k % LIST_MAX)], l[5 + 4 * i] = pick[2 * (k % LIST_MAX) + 1]; } }
static void on_list(Ctx *c, void *u) { int32_t *l = (int32_t *)c->x[0]; (void)u; orig_list(c); if (!in_run || !fights) return; int had = l[0], things[2 * LIST_MAX]; if (had < 1 || had > LIST_MAX) had = LIST_MAX; for (int i = 0; i < 2 * had; i++) things[i] = l[4 + 4 * (i / 2) + i % 2];
    static int head[FIGHTS]; int n = 0; run_n = run_at = 0; for (int i = 0; i < fights; i++) if (!i || !fight[i].after) head[n++] = i; for (int i = n - 1; i > 0; i--) { int k = (int)roll((u32)i + 1), q = head[i]; head[i] = head[k]; head[k] = q; }
#ifdef BOT      /* test only: HUB_COUNT=<n>: a run of n fights; HUB_INORDER=1: in the list's order */
    { char w[8]; if (GetEnvironmentVariableA("HUB_INORDER", w, 8)) for (int i = 0, k = 0; i < fights; i++) if (!i || !fight[i].after) head[k++] = i; }
#endif
    if (have_info) { static int l[FIGHTS]; int m = run_list(l); if (m) for (n = 0; n < m; n++) head[n] = l[n]; }      /* as chosen on Magolor's screen */
    for (int i = 0; i < n; i++) { int k = head[i]; do order[run_n++] = k++; while (k < fights && fight[k].after); }
#ifdef BOT
    { char w[8]; if (GetEnvironmentVariableA("HUB_COUNT", w, 8) - 1 < 2) { int n = 0; for (int i = 0; w[i]; i++) n = n * 10 + w[i] - '0'; if (n > 0 && n < run_n) run_n = n; } }
#endif
    for (int i = 0; i < 2 * LIST_MAX; i++) pick[i] = things[i % (2 * had)];
    if (worn(0) == MASK_KIRBY_GREEN) for (int i = 0; i < LIST_MAX; i++) { static const u8 own[5] = {5 /* Fire: curry */, 25 /* Mike */, 15 /* Bomb */, 18 /* Ice: mint leaf */, 3 /* Leaf: mint leaf */}; int k = (int)roll(5), q = (int)roll(4); q += q >= k; if (k > 2 && q > 2) q = (int)roll(3); pick[2 * i] = own[k]; pick[2 * i + 1] = own[q]; }      /* the original Kirby finds what gives him his own powers (src/dl1_powers.h) */
    if (worn(0) == MASK_KIRBY_YELLOW) for (int i = 0; i < LIST_MAX; i++) { static const u8 own[7] = {5 /* Fire */, 11 /* Parasol */, 9 /* Stone */, 2 /* Cutter */, 6 /* Needle */, 8 /* Spark */, 18 /* Ice */}; int k = (int)roll(7), q = (int)roll(6); q += q >= k; pick[2 * i] = own[k]; pick[2 * i + 1] = own[q]; }      /* the seven of 1995 (src/dl2_powers.h) */
    if (worn(0) == MASK_KIRBY) for (int i = 0; i < LIST_MAX; i++) { static const u8 own[7] = {5 /* Fire */, 9 /* Stone */, 18 /* Ice */, 6 /* Needle */, 11 /* Parasol */, 8 /* Spark */, 2 /* Cutter */}; int k = (int)roll(7), q = (int)roll(6); q += q >= k; pick[2 * i] = own[k]; pick[2 * i + 1] = own[q]; }      /* those of 1997 that both games have (src/dl3_powers.h); Broom has no counterpart */
    if (worn(0) == MASK_KIRBY_BLUE) for (int i = 0; i < LIST_MAX; i++) { static const u8 own[14] = {1 /* Sword */, 2 /* Cutter */, 5 /* Fire */, 6 /* Needle */, 7 /* Beam */, 8 /* Spark */, 9 /* Stone */, 11 /* Parasol */, 13 /* Hi-Jump */, 14 /* Tornado */, 17 /* Hammer */, 18 /* Ice */, 24 /* Crash */, 25 /* Mike */}; int k = (int)roll(14), q = (int)roll(13); q += q >= k; pick[2 * i] = own[k]; pick[2 * i + 1] = own[q]; }      /* those of 1993 that both games have (src_mod/adv_powers.h); Sleep is never laid out: nobody would take it */
    list_window(l); api->log("hub: run: to pick up:"); for (int i = 0; i < 2 * LIST_MAX; i++) api->log(" %d", pick[i]); api->log("\n");
    api->log("hub: run: %d fights, order", run_n); for (int i = 0; i < run_n; i++) api->log(" %d", order[i]); api->log("\n"); }
static void on_what(Ctx *c, void *u) { u64 t = c->x[0]; (void)u; if (in_run && started && PEEK(t + STEP, int32_t) == 0) { c->x[0] = 0; return; } orig_what(c); if (in_run && !started) c->x[0] = 2; }
static void on_fresh(Ctx *c, void *u) { (void)u; orig_fresh(c); }
static void begin_run(Ctx *c) { u64 t = c->x[0]; started = 1; set_env("DL1_POWER", 0); set_env("DL2_POWER", 0); set_env("DL2_FRIEND", 0); set_env("ADV_POWER", 0); call(c, orig_fresh, t); memcpy((void *)(t + 16 + PLAYERS), from_ship, PLAYERS_N); int n = 0;
#ifdef BOT      /* test only: HUB_TWO=<who>: a second player from the first fight on, 1 to 3; a digit each for a third and fourth */
    { char w[8]; if (GetEnvironmentVariableA("HUB_TWO", w, 8) - 1 < 3) { u64 p = t + 1312, q = p + PLAYER; for (int i = 0; i < PLAYER; i += 4) api->log("%s%d", i ? " " : "hub: bot: player one's entry: ", PEEK(p + i, int32_t)); api->log("\nhub: bot: player two's was:"); for (int i = 0; i < PLAYER; i += 4) api->log(" %d", PEEK(q + i, int32_t)); api->log("\n"); for (int j = 0; w[j] && j < 3; j++, q += PLAYER) { PEEK(q, int32_t) = PEEK(p, int32_t); PEEK(q + 4, int32_t) = w[j] - '0'; for (int i = 8; i < 16; i += 4) PEEK(q + i, int32_t) = PEEK(p + i, int32_t); } } }
#endif
    for (int i = 0; i < 4; i++) { u64 p = t + 1312 + PLAYER * (u32)i, j = t + JOINED + 12 * (u32)i; int on = (PEEK(p, int32_t) & ~1) == 2;
#ifdef BOT      /* test only: HUB_HEAL=1: full health before every fight, so that a long run is not lost by the bot */
        { char w[4]; if (on && GetEnvironmentVariableA("HUB_HEAL", w, 4) && PEEK(p + 12, int32_t) < 40) PEEK(p + 12, int32_t) = 40; }
#endif
        PEEK(j, u8) = (u8)on; if (on) PEEK(j + 4, int32_t) = PEEK(p + 4, int32_t), n++, api->log("hub: run: player %d is %d, ability %d, health %d\n", i + 1, PEEK(p + 4, int32_t), PEEK(p + 8, int32_t), PEEK(p + 12, int32_t)); }
#ifdef BOT
    { char w[8]; u32 k = GetEnvironmentVariableA("HUB_ABILITY", w, 8) - 1; if (k < 2) PEEK(t + 1312 + 8, int32_t) = k ? (w[0] - '0') * 10 + w[1] - '0' : w[0] - '0'; }
#endif
    PEEK(t + JOINED - 4, int32_t) = n; /* the results place their pictures by this number */ PEEK(t + STEP, int32_t) = STEP_FIGHT; api->log("hub: run: %d players, straight to the first fight\n", n); }
static void on_run(Ctx *c, void *u) { u64 t = c->x[0]; (void)u; guests_go(); /* inside a run no stage begins (on_begin): whoever played before the last room goes here */ if (in_run && !started) begin_run(c); int32_t *l = (int32_t *)(t + LIST); int s = PEEK(t + STEP, int32_t); room_at = 0; room_now = 0;
#ifdef BOT      /* test only: HUB_AGAIN=1: player one begins every fight with the ability of HUB_ABILITY, as if taken in the rest room */
    { char w[8], g[4]; u32 k = GetEnvironmentVariableA("HUB_ABILITY", w, 8) - 1; if (in_run && started && s == STEP_FIGHT && k < 2 && GetEnvironmentVariableA("HUB_AGAIN", g, 4)) { int32_t *q = (int32_t *)(t + 1312 + 8); int a = k ? (w[0] - '0') * 10 + w[1] - '0' : w[0] - '0'; if (*q != a) api->log("hub: bot: player one gets ability %d again (had %d)\n", a, *q), *q = a; } }
#endif
    if (in_run) { set_env("DL1_KEEP", s == STEP_FIGHT ? 0 : "1"); /* a rest room: what the original Kirby takes there he gets when the fight begins (dl1_walk.c) */ choose(s == STEP_FIGHT && run_at < run_n ? order[run_at] : -1); api->log("hub: run: step %d, fight %d of %d (the game's %d of %d), room %d\n", s, run_at + 1, run_n, l[1] + 1, l[0], s == STEP_FIGHT && run_at < run_n ? room_for(order[run_at]) : 0); } orig_run(c); }
static void on_rundone(Ctx *c, void *u) { u64 t = c->x[0]; (void)u; int s = PEEK(t + STEP, int32_t); int32_t *l = (int32_t *)(t + LIST); int was = l[1]; orig_rundone(c); if (in_run && s == STEP_FIGHT && l[1] == was + 1) { run_at++; if (run_at < run_n) list_window(l); } api->log("hub: run: step %d is over, next %d\n", s, PEEK(t + STEP, int32_t)); }
/* The "up next" display of a rest room (0xf94d5c). It reads from the game's list how many fights there are, which one is next and, by its kind, the name of the picture. It gets a copy with the numbers of the whole
 * run; for a boss of another game the name in the game's table (34 names from 0x1601a70 on) is his own while it is filled in. The pictures: next_pictures.py; HUB_PICS says which of them are there */
static ImportFn orig_panel; static char pics[7 * FIGHTS + 1];
static void on_panel(Ctx *c, void *u) { (void)u; if (!in_run || run_at >= run_n) { orig_panel(c); return; }
    static u8 copy[112 + 16 * FIGHTS] /* an entry for every fight of the run */; u64 seq = PEEK(c->x[0], u64), list = PEEK(seq + 216, u64), slot = 0; const char *was = 0; int f = order[run_at]; static char name[8] = "Sg-0-0"; name[3] = NUMBER(fight[f].hub); name[5] = NUMBER(fight[f].dl1);
    for (int i = 0; i < 512; i++) copy[i] = PEEK(list + i, u8); PEEK(copy + 88, int32_t) = run_n; PEEK(copy + 92, int32_t) = run_at; PEEK(copy + 96 + 16 * run_at, int32_t) = fight[f].kind;
    int own = 0; if (fight[f].hub) for (int i = 0; pics[i] && !own; i++) { own = 1; for (int k = 0; k < 6; k++) if (pics[i + k] != name[k]) { own = 0; break; } }
    if (own) { u32 old; int (*let)(void *, u64, u32, u32 *) = (int (*)(void *, u64, u32, u32 *))GetProcAddress(LoadLibraryA("kernel32.dll"), "VirtualProtect"); slot = 0x7101601a70ull + 8 * fight[f].kind; if (let && let((void *)slot, 8, 4, &old)) was = PEEK(slot, const char *), PEEK(slot, const char *) = name; else slot = 0; }
    PEEK(seq + 216, u64) = (u64)copy; orig_panel(c); PEEK(seq + 216, u64) = list; if (slot) PEEK(slot, const char *) = was; api->log("hub: up next: fight %d of %d, picture %s\n", run_at + 1, run_n, own ? name : "of the game"); }
/* the size the game draws its 3D picture in. The game (0x710b30324, once a frame) lowers it from 1440x810 down to 960x540 when the graphics card was busy for more than .9 of the last frame. On the PC that time is
   measured wrongly (1.2 to 60 frames, whatever the card does: the program's clock for the card starts anew between the two readings), so every room began at the whole size and fell to the smallest one frame later;
   some rest rooms then showed a part of the small picture enlarged. The game's own switch "always the whole size" (+98 of the same object) is set instead. HUB_SIZE=0: as before */
static ImportFn orig_size; static void on_size(Ctx *c, void *u) { (void)u; PEEK(c->x[0] + 98, u8) = 1; orig_size(c); }
static void run_start(const KirbyModApi *a) { static u16 text[32768]; static const u16 key[] = {'H', 'U', 'B', '_', 'R', 'U', 'N', 0}; u32 (*wide)(const u16 *, u16 *, u32) = (u32 (*)(const u16 *, u16 *, u32))GetProcAddress(LoadLibraryA("kernel32.dll"), "GetEnvironmentVariableW"); u32 n = wide ? wide(key, text, 32768) : 0; const u16 *q = text; if (n >= 32768) n = 0;      /* a line a fight: hub, boss, extra, name */
    while (n && *q && fights < FIGHTS) { int v[3] = {0}; for (int i = 0; i < 3; i++) { while (*q >= '0' && *q <= '9') v[i] = v[i] * 10 + *q++ - '0'; if (*q) q++; } int k = 0; while (*q && *q != '\n') { if (k < NAME_N) fight[fights].name[k++] = *q; q++; } if (*q) q++; if (v[0] < BOSSES) { fight[fights].hub = v[0]; if (v[0]) fight[fights].dl1 = v[1], fight[fights].extra = v[2]; else fight[fights].room = v[1], fight[fights].kind = v[2] % 100, fight[fights].after = v[2] >= 100; fights++; } }
    if (!fights) fights = 1;      /* Deluxe's own Whispy */
    { int q = 0; char d[8]; if (GetEnvironmentVariableA("DL1_BOSS", d, 8) == 1) q = 2 * (d[0] - '0'); if (GetEnvironmentVariableA("DL1_EXTRA", d, 8) == 1) q += d[0] == '1'; dl_loaded[M_DREAM] = dl_loaded[M_DREAM2] = q; q = 0; u32 n = GetEnvironmentVariableA("DL2_BOSS", d, 8); if (n == 1 || n == 2) for (u32 i = 0; i < n; i++) q = q * 10 + d[i] - '0'; dl_loaded[M_DL2] = dl_loaded[M_DL2K] = q; }
    int bad = !a->hook(ROOT_NEXT, on_root, 0, &orig_root); bad += !a->hook(ROOT_DONE, on_rootdone, 0, &orig_rootdone); bad += !a->hook(STAGE_OVER, on_over, 0, &orig_over); bad += !a->hook(RUN_NEXT, on_run, 0, &orig_run); bad += !a->hook(RUN_DONE, on_rundone, 0, &orig_rundone); bad += !a->hook(RUN_WHAT, on_what, 0, &orig_what); bad += !a->hook(RUN_FRESH, on_fresh, 0, &orig_fresh); bad += !a->hook(RUN_LIST, on_list, 0, &orig_list);
    if (GetEnvironmentVariableA("HUB_PICS", pics, sizeof pics) - 1u >= sizeof pics - 1) pics[0] = 0; bad += !a->hook(0x7100f94d5cull, on_panel, 0, &orig_panel);
    for (int i = 0; i < STORIES; i++) bad += !a->hook(STORY_NEXT[i], on_story, (void *)(u64)i, &orig_story[i]); a->log("hub: %d fights, %d parts of the run not found\n", fights, bad); }

/* Room for the files. The game keeps every file it has read in one heap of 810 MB. Its own part of that is about 580 MB in a stage, and a fight of Star Allies adds up to 210 MB (Hyness: 103 MB for the hall alone);
 * with the pictures of an original Kirby (21 MB) it was full: 338 KB were left when the next file needed 341, and the game does not look whether it gets the place it asks for. So the heap is made larger when the
 * game starts: POOL_BLOCK is the one block all its heaps are cut from, HEAP_CUT cuts one out. The heap of the files writes its size down by itself, so that is put right when the next heap is cut, while it is still empty.
 * Only what is used costs memory. */
#define POOL_BLOCK 0x710110a810ull      /* nn::os::AllocateMemoryBlock (where to, size); where to: the pool, which keeps its size at +80 */
#define HEAP_CUT 0x71008c95d8ull        /* (size, alignment) */
#define FILE_HEAP 0x7101632690ull       /* +80 size, +88 place, +96 filled up to here from below, +104 and from above */
#define FILE_SIZE 0x32A00000ull
#define FILE_NEXT 0x2400000ull          /* the heap that is cut out next */
#ifndef MORE_ROOM
#define MORE_ROOM 0x10000000ull         /* 256 MB */
#endif
static ImportFn orig_block, orig_cut; static int pool_more; static u64 file_place;
static void on_block(Ctx *c, void *u) { u64 to = c->x[0]; (void)u; if (pool_more || c->x[1] != 0xC9600000ull || PEEK(to + 80, u64) != c->x[1]) { orig_block(c); return; }
    Ctx was = *c; c->x[1] += MORE_ROOM; orig_block(c); if ((u32)c->x[0]) { *c = was; orig_block(c); api->log("hub: no larger block of memory to be had\n"); return; } PEEK(to + 80, u64) += MORE_ROOM; pool_more = 1; }
static void on_cut(Ctx *c, void *u) { (void)u; if (pool_more && !file_place && c->x[0] == FILE_SIZE) { Ctx was = *c; c->x[0] += MORE_ROOM; orig_cut(c); if (c->x[0]) file_place = c->x[0]; else *c = was, orig_cut(c); return; }
    if (file_place && c->x[0] == FILE_NEXT) { u64 h = FILE_HEAP; if (PEEK(h + 80, u64) == FILE_SIZE && PEEK(h + 88, u64) == file_place && PEEK(h + 96, u64) == file_place && PEEK(h + 104, u64) == file_place + FILE_SIZE) { PEEK(h + 80, u64) += MORE_ROOM; PEEK(h + 104, u64) += MORE_ROOM; api->log("hub: room for files: %d MB\n", (int)(PEEK(h + 80, u64) >> 20)); } else api->log("hub: the heap of the files is not as expected\n"); file_place = 0; pool_more = 0; }
    orig_cut(c); }
#include "room.c"      /* only the memory the game really uses */
#include "compute_room.h"
__declspec(dllexport) void kirby_mod_main(const KirbyModApi *a) {
    int h1, h2, h3, h4;
    api = a;
    { char d[260]; if (GetEnvironmentVariableA("HUB_MODS", d, 260) - 1u >= 258u) { a->log("hub: start it with start_hub.py\n"); return; } put(mods_dir, 260, d, "", ""); }
    a->log("hub: room for compute buffers: %s\n", compute_room(LoadLibraryA("kernel32.dll")));
    void *k = LoadLibraryA("kernel32.dll"); move_file = (int (*)(const char *, const char *, u32))GetProcAddress(k, "MoveFileExA"); set_env = (int (*)(const char *, const char *))GetProcAddress(k, "SetEnvironmentVariableA");
    { char d[8]; starter_friend = GetEnvironmentVariableA("SA_FRIEND", d, 8) > 0 && d[0] != '0'; }
#ifdef BOT
    { char w[8]; if (GetEnvironmentVariableA("HUB_BLOW", w, 8) - 1 < 3) for (int i = 0; w[i]; i++) blow = blow * 10 + w[i] - '0'; if (blow) a->hook(0x7100f9873cull, on_bar, 0, &orig_bar), a->hook(0x7100a9524cull, on_hurt, 0, &orig_hurt), a->hook(0x7100ab6260ull, on_bossbegin, 0, &orig_bossbegin), a->hook(0x7100ab2c20ull, on_bossframe, 0, &orig_bossframe); }
    { char w[8]; if (GetEnvironmentVariableA("HUB_FAST", w, 8) - 1 < 2) for (int i = 0; w[i]; i++) fast = fast * 10 + w[i] - '0'; }
    { char w[8]; if (GetEnvironmentVariableA("HUB_WEAR", w, 8) == 4) wear[0] = (w[0] - '0') * 10 + w[1] - '0', wear[1] = (w[2] - '0') * 10 + w[3] - '0'; }
#endif
    room_start();
    if (!a->hook(POOL_BLOCK, on_block, 0, &orig_block) || !a->hook(HEAP_CUT, on_cut, 0, &orig_cut)) a->log("hub: no more room for files\n");
    if (!a->hook(PAD_READ, on_pad, 0, &orig_pad)) a->log("hub: controller hook failed\n");      /* before the bosses' own, so they see what it presses */
    if (!a->hook(BOSS_NAME, on_bossname, 0, &orig_bossname) || !a->hook(SET_TEXT, on_settext, 0, &orig_settext)) a->log("hub: the bosses' names cannot be set\n");      /* before the boss mods: they call the first one too */
#ifdef HUB_VEH
    { void *k = LoadLibraryA("kernel32.dll"); GetModuleHandleExA = (int (*)(u32, const char *, void **))GetProcAddress(k, "GetModuleHandleExA"); GetModuleFileNameA = (u32 (*)(void *, char *, u32))GetProcAddress(k, "GetModuleFileNameA"); ((void *(*)(u32, void *))GetProcAddress(k, "AddVectoredExceptionHandler"))(1, veh_); }
#endif
    { char w[4]; if (!(GetEnvironmentVariableA("HUB_SIZE", w, 4) == 1 && w[0] == '0') && !a->hook(0x7100b30324ull, on_size, 0, &orig_size)) a->log("hub: the picture's size stays as it was\n"); }
    a->hook(0x7100878208ull, on_addlist, 0, &orig_addlist); load_all(); script_start(); if (script_new && (!a->hook(SCRIPTS_IN, on_scripts_in, 0, &orig_scripts_in) || !a->hook(SCRIPTS_NEED, on_scripts_need, 0, &orig_scripts_need))) a->log("hub: the script file cannot be followed\n"); run_start(a); menu_start(a);
#ifdef BOT
    a->hook(0x71010255acull, on_scene, 0, &orig_scene);
    for (int i = 0; i < SPIES; i++) a->hook(0x7100000000ull + SPY[i].at, spy, (void *)(u64)i, &spy_orig[i]);
#endif

    if (!a->hook(ROOM_LOAD, on_load, 0, &orig_load) || !a->hook(ROOM_MAKE, on_room, 0, &orig_room) || !a->hook(SAVE_GET, on_save, 0, &orig_save)) a->log("hub: the ship's room or the save was not found\n");
    h1 = a->hook(DOOR_CREATE, on_create, 0, &orig_create);
    h2 = a->hook(DOOR_UPDATE, on_update, 0, &orig_update);
    h3 = a->hook(STAGE_BEGIN, on_begin, 0, &orig_begin);
    h4 = a->hook(MAP_STEP, on_map, 0, &orig_map);
    if (!a->hook(CLERK_OVER, on_clerk, 0, &orig_clerk)) a->log("hub: the clerk's hook failed\n");
    if (!a->hook(FACE_SET, on_faceset, 0, &orig_faceset) || !a->hook(NAME_SET, on_nameset, 0, &orig_nameset)) a->log("hub: the display's hooks failed\n");
    if (!a->hook(FACE_PANEL, on_face_panel, 0, &orig_face_panel)) a->log("hub: face hook failed\n");
    if (!a->hook(SCREEN_SETUP, on_setup, 0, &orig_setup) || !a->hook(PLAY_ANIM, on_play, 0, &orig_play)) a->log("hub: sign hooks failed\n");
    a->log("hub: hooks %d %d %d %d (0 = failed)\n", h1, h2, h3, h4);
}
