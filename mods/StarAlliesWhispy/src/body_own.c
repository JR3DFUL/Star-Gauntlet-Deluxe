/* Every character of Star Allies has a contact object of its own (Chara.Obj.objColl().bodyColl(), sa e5130), and so has every character of Deluxe: an object of 4984 bytes (dx b03d90 makes it, b03ef4 ends it) with room for ten
   shapes, its own memory of who has struck it, and its own list of this frame's blows. So each thing of the boss that can be struck gets one here, made by the game's own function; only the boss himself keeps the one that Deluxe's
   boss has brought along. The game's contact manager then tells for each one what has reached it: at any distance, and from several players at once */
enum { OWN_NEW, OWN_END, OWN_TOLD, OWN_FIRST, OWN_N }; static const u32 own_at[OWN_N] = {0xb03d90 /* the maker */, 0xb03ef4 /* the end */, 0xafa178 /* Chara.BodyColl.damageInfo: guard2.c */, 0xafa2b0 /* the first blow of this frame that hurts a boss */}; static ImportFn own_f[OWN_N];
enum { OWN_SIZE = 4992, BODY_MAX = 10, REC = 1688 /* the blows of this frame: how many; the first at + 8, 88 bytes each */ };
static struct { u64 cl; int id, shapes; } own_b[96]; static Obj *own_first; static u8 *own_mem;
static void blow_told(u64 out, u64 rec);      /* guard2.c */
static void own_through(Ctx *c, void *u) { u64 out = c->x[0], rec = c->x[1]; own_f[(int)(u64)u](c); if ((int)(u64)u == OWN_TOLD) blow_told(out, rec); }
static void own_hooks(void) { for (int i = 0; i < OWN_N; i++) if (!api->hook(G + own_at[i], own_through, (void *)(u64)i, &own_f[i])) api->log("star: contact function %d not found\n", i); }
/* the guard's numbers (guard2.c) go to the game through OWN_TOLD; where its address is another one they never reach it, and nothing else shows that */
static void guard_check(void) { int ok = own_at[OWN_TOLD] == 0xafa178 && own_f[OWN_TOLD] && own_at[OWN_FIRST] == 0xafa2b0 && own_f[OWN_FIRST] && orig_hurt;
    api->log("guard: hooks at the start: the blow as told %x, the first blow %x, player hurt f2e864: %s\n", own_at[OWN_TOLD], own_at[OWN_FIRST], ok ? "right" : "WRONG, the guard numbers do not reach the game"); }
static void own_call(Ctx *c, int k, const u64 *a, int n) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; for (int i = 0; i < n; i++) c->x[i] = a[i]; own_f[k](c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }
static void own_lose(Ctx *c, int i) { if (own_b[i].cl) own_call(c, OWN_END, &own_b[i].cl, 1); own_b[i].cl = 0; own_b[i].shapes = 0; }
/* before the room goes: the contact manager is still there and has to forget them */
static void own_end(Ctx *c) { for (int i = 0; i < 96; i++) own_lose(c, i); if (own_mem) mem_give(own_mem); own_mem = 0; }
static u64 own_of(Ctx *c, int i, u64 boss) {
    if (own_b[i].cl && own_b[i].id != pool_o[i].id) own_lose(c, i); if (own_b[i].cl) return own_b[i].cl;
    if (!own_f[OWN_NEW] || !own_f[OWN_END] || !own_f[OWN_TOLD]) return 0; if (!own_mem) own_mem = mem_take(96 * OWN_SIZE); if (!own_mem) return 0;
    u64 m = P(own_mem + i * OWN_SIZE); m_set((void *)m, 0, OWN_SIZE); own_call(c, OWN_NEW, (u64[]){m, AT(boss, 0, u64), AT(boss, 8, u64), AT(boss, 48, u32), 2, AT(boss, 24, u64)}, 6);
    AT(m, 64, u32) = AT(boss, 64, u32); for (int k = 40; k < 80; k += 4) AT(m, 216 + k, u32) = AT(boss, 216 + k, u32);      /* whose side, and by what it can be struck: as the boss himself */
    own_b[i].cl = m; own_b[i].id = pool_o[i].id; own_b[i].shapes = -1; static int n; if (n++ < 60) api->log("own: %d %s %d has a contact object of its own\n", frames_, pool_o[i].type + 15, pool_o[i].id); return m; }
/* what has reached it in this frame, asked for as Deluxe's living boss does (dx a94a2c): 1 and the blow, or 0. Every attack has a class (byte 9 of its row in the game's table); below 2 it does not hurt a boss. Chara.BodyColl.damageInfo
   (dx afa178) tells of those too: a player who only touched Pon or Con took 5 off him every 30 steps */
static u64 own_id;
static int own_told(Ctx *c, u64 cl, int *power) { static u8 d[256]; if (AT(cl, REC, int) <= 0) return 0; m_set(d, 0, sizeof d); own_call(c, OWN_FIRST, (u64[]){P(d), cl + 200}, 2); *power = *(int *)(d + 44); own_id = 0; int n = AT(cl, REC, int); for (int i = 0; i < n && i < 16 && !own_id; i++) { u64 at = cl + REC + 8 + 88 * i; if (peek(at) == *(u64 *)(d + 8) && AT(at, 12, int) == *(int *)(d + 36)) own_id = peek(at + 80); } return d[0]; }      /* the function does not tell the number: the note with the same place and the same row of the table has it */
/* whose blow it was: the attack's own number is the last word of the note of the blow (+ 80), and every set of attacks of a player has three (+ 72, + 80, + 88: dx 8e6aa0) */
static int own_who(u64 cl) {
    u64 id = own_id; int w = -1; for (int i = 0; i < nhero && i < 4 && w < 0; i++) { u64 k = own_(i) ? 0 : hero_cl(player_(i)); static const int set[] = {2576, 4184, 4984}; for (int j = 0; k && j < 3; j++) for (int q = 72; q <= 88; q += 8) if (peek(k + set[j] + q) == id) w = i; }
#ifdef OWNTEST      /* test builds only: the note as it is, and the players' numbers */
    static int n; if (n++ < 60) { api->log("ownt: %d note", frames_); for (int k = 0; k < 22; k++) api->log(" %x", (u32)peek(cl + REC + 8 + 4 * k)); for (int i = 0; i < nhero && i < 4; i++) { u64 k = own_(i) ? 0 : hero_cl(player_(i)); api->log(" | %d:", i + 1); static const int set[] = {2576, 4184, 4984}; for (int j = 0; k && j < 3; j++) for (int q = 72; q <= 88; q += 8) api->log(" %x", (u32)peek(k + set[j] + q)); } api->log(" -> %d\n", w + 1); }
#endif
    return w < 0 ? hitter() : w; }
