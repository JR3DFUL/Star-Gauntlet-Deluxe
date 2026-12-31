/* adv_players.c - the few things of players.c that this variant needs too: the game's own switches for one player, and what a blow of Deluxe's Kirby does to the original's things */
__declspec(dllimport) u32 GetTickCount(void); static u32 last_tick;
static void each(void (*f)(Ctx *), Ctx *c) { for (who = 0; who < nhero; who++) f(c); who = 0; }
static void safe_(Ctx *c, u64 h, int on) { call(c, on ? F_SAFE : F_UNSAFE, 1, (u64[]){peek(h + 560)}); }
static int fallen_(u64 h) { u64 d = peek(h + 624); return d ? AT(d, 8, u8) : 0; }
static void blow(int cut, int slot);
/* the second of two bosses takes blows as the first; every other thing that the original lets be hit is hit as by one spat star, and it says itself what comes of it (a knight's helper bursts, a bomb goes off) */
static int kirby_hits(Obj *o) { int s = slot_of(o); if (has(o->type, "Partner")) { partner_wait = frames_ + 20; blow(blow_, s); return 0; } if (!dl_hittable[s]) return 0; int ok = adv_hit_points(&dl, s, ADV_STAR); static int n; if (n++ < 200) api->log("adv: %d %s %d is hit by Kirby: %d\n", frames_, o->type + 27, s, ok); return 0; }
