/* dl3_bot_sums.h - test builds only: what dl3_bot.c adds up in a fight */
static struct { int given, points, early, hurt, taken, nothing, missed, spat, run_hp, run_max, hurts[4], frames, slow17, slow33, shown, dark, aid, out, own_at, own3, own8; f32 worst, sum, own, own_worst; u64 at; } sm;
/* our own part of every picture, piece by piece, by the clock and by the processor's cycles (these stand still while another program has the core) */
enum { SL_GO = -1, SL_GAME, SL_ROOM, SL_MACHINE, SL_SOUND, SL_AFTER, SL_DRAW, SL_N };
static struct { u64 t, k, rate; u32 us[SL_N], cy[SL_N]; int n, over3, over8, run3, told; u32 most[SL_N], most_cy[SL_N], worst, worst_cy; } sl; static int (*sl_cycles)(void *, u64 *); static f32 sl_ghz;
static void sl_mark(int p) { u64 r, k = 0, t = px_clock(&r); if (!sl_cycles) sl_cycles = (int (*)(void *, u64 *))GetProcAddress(LoadLibraryA("kernel32.dll"), "QueryThreadCycleTime"); if (sl_cycles) sl_cycles((void *)-2, &k); if (p >= 0 && sl.t) sl.us[p] += (u32)((t - sl.t) * 1000000 / r), sl.cy[p] += (u32)(k - sl.k); sl.t = t; sl.k = k; }
#define MARK(p) sl_mark(p)
