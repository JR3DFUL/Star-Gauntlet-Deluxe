/* dl2_players.c - the few things of players.c that this variant needs too: the game's own switches for one player */
__declspec(dllimport) u32 GetTickCount(void); static u32 last_tick;
static void each(void (*f)(Ctx *), Ctx *c) { for (who = 0; who < nhero; who++) f(c); who = 0; }
static void safe_(Ctx *c, u64 h, int on) { call(c, on ? F_SAFE : F_UNSAFE, 1, (u64[]){peek(h + 560)}); }
static int all_fallen(void);
static int fallen_(u64 h) { u64 d = peek(h + 624); return d ? AT(d, 8, u8) : 0; }
/* an apple is destroyed as by the original's own star, with its burst and its points */
static void blow(int cut, int slot);
static int kirby_hits(Obj *o) { if (has(o->type, "Partner")) { partner_wait = frames_ + 20; blow(blow_, slot_of(o)); return 0; } if (!dl_hittable[slot_of(o)]) return 0; int ok = dl2_take(&dl, slot_of(o), 1); if (ok) o->live = 0; static int n; if (n++ < 200) api->log("dl2: %d %s %d is destroyed by Kirby: %d\n", frames_, o->type + 27, slot_of(o), ok); return 1; }
static int all_fallen(void) { int on = 0; for (int i = 0; i < nhero; i++) { u64 h = player_(i); if (h && !fallen_(h)) on = 1; } return nhero > 0 && !on; }
/* the original knows one Kirby: the first player who still stands is the one his bosses look for; every player is touched and strikes for himself */
static Obj *first_up(void) { for (int i = 0; i < nhero; i++) { u64 h = player_(i); if (h && heroes[i].live && !fallen_(h)) return &heroes[i]; } return &heroes[0]; }
