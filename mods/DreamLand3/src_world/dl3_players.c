/* dl3_players.c - the few things of players.c that this variant needs too: the game's own switches for one player, and what a blow of a player of Deluxe does to the original's things */
__declspec(dllimport) u32 GetTickCount(void); static u32 last_tick;
static void each(void (*f)(Ctx *), Ctx *c) { for (who = 0; who < nhero; who++) f(c); who = 0; }
static void safe_(Ctx *c, u64 h, int on) { call(c, on ? F_SAFE : F_UNSAFE, 1, (u64[]){peek(h + 560)}); }
static int is_safe(u64 h) { return (int)(peek(peek(h + 560) + 24) & 255) != 0; }
static int fallen_(u64 h) { u64 d = peek(h + 624); return d ? AT(d, 8, u8) : 0; }
static int all_fallen(void) { int on = 0; for (int i = 0; i < nhero; i++) { u64 h = player_(i); if (h && !fallen_(h)) on = 1; } return nhero > 0 && !on; }
/* whom the original has touched in its last step, with what, for how many of its Kirby's 10 points. Deluxe hurts him through a hidden thing of its own (strikes in dl3_host.c), which may take a few frames */
static struct { int on, slot, points, till; } hurt_[4];
static void blow(int cut, int slot); static int blow_;
/* another part of the boss takes blows as the first; every other thing that the original lets be hit is hit as by its Kirby's own star, and it says itself what comes of it */
static int star_on(int slot);
static int kirby_hits(Obj *o) { int s = slot_of(o); if (has(o->type, "Partner")) { partner_wait = frames_ + 20; blow(blow_, s); return 0; } if (!dl_hittable[s]) return 0; int ok = star_on(s); static int n; if (n++ < 200) api->log("dl3: %d %s %d is hit by a player: %d\n", frames_, o->type + 27, s, ok); return 0; }
