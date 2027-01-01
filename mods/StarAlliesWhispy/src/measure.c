/* measure.c : test games only (MEASURE): pictures a second and the memory that is left, for every section of the battle. Included by star_whispy.c after space.c.
   A section is the state of the boss that leads (sa_phase, space or room). A picture that took longer than half a second is counted apart: loading, not drawing. */
#ifdef MEASURE
enum { NHEAP = 5 }; static const u32 ms_heap[NHEAP] = {0x1632690, 0x1632668, 0x16428d8, 0x1642818, 0x1632508}; static const char *const ms_name[NHEAP] = {"files", "scene", "sequence", "storage", "system"};      /* App.Memory.get_Heap.. (74ba10 ff.) */
static struct { char what[64]; int pics, slow, longs, from; u64 ticks, worst; u64 free[NHEAP]; } ms; static u64 ms_last, ms_rate;
/* a heap that is filled from both ends: +80 size, +88 place, +96 filled up to here, +104 and from above. Anything else is not read */
static u64 ms_free(int i) { u64 h = G + ms_heap[i], size = AT(h, 80, u64), at = AT(h, 88, u64), lo = AT(h, 96, u64), hi = AT(h, 104, u64); return size && at && lo >= at && hi >= lo && hi <= at + size ? hi - lo : ~0ull; }
/* how much of the battle in space is on the screen: the models made and the models put on a draw list, the most at once in one phase (space or room, and the script's own number of the phase) */
enum { G_SHIP, G_GIANT, G_WEAPON, G_SKY, G_OTHER, NG_ }; static const char *const mg_name[NG_] = {"ship", "giant", "weapons", "sky", "others"}; static struct { int made[NG_], drawn[NG_], pics[NG_], lists, phase; } mg = {.phase = -1}; static int mg_now[NG_];
static int mg_of(const char *p) { return has(p, "TwinklestarLastBoss") ? G_SHIP : has(p, "FinalOutside") ? G_SKY : has(p, "Enemy/LastBoss/Model") ? G_GIANT : has(p, "Enemy/LastBoss/") ? G_WEAPON : G_OTHER; }
static void ms_model(const char *p, int drawn) { static char told[80][96]; static int n; mg_now[mg_of(p)] += drawn; for (int i = 0; i < n; i++) if (s_eq(told[i], p)) return; if (n < 80) { cp(told[n++], p, 96); api->log("measure: %d drawn for the first time: %s\n", frames_, p); } }
static void mg_tell(void) { if (mg.phase < 0 || !mg.lists) return; for (int g = 0; g < NG_; g++) api->log("measure: phase %s %d: %s: at most %d made, %d drawn at once, in %d of %d lists\n", mg.phase & 8 ? "space" : "room", mg.phase & 7, mg_name[g], mg.made[g], mg.drawn[g], mg.pics[g], mg.lists); }
/* before every list: the count of the one before is closed */
static void ms_models(void) { for (int g = 0; g < NG_; g++) { if (mg_now[g] > mg.drawn[g]) mg.drawn[g] = mg_now[g]; if (mg_now[g]) mg.pics[g]++; mg_now[g] = 0; } mg.lists++; int ph = (space_now == 2 ? 8 : 0) + (sa_phase & 7); if (ph != mg.phase) { mg_tell(); m_set(&mg, 0, sizeof mg); mg.phase = ph; }
    int made[NG_] = {0}; u64 m; for (int i = 0, z; (z = gpic_model(i, &m)); i++) if (m) made[mg_of(gpic_path(i))]++; for (int g = 0; g < NG_; g++) if (made[g] > mg.made[g]) mg.made[g] = made[g]; }
static void ms_tell(void) { if (ms.pics) { int avg = ms.ticks ? (int)(ms_rate * 10 * (u64)ms.pics / ms.ticks) : 0, low = ms.worst ? (int)(ms_rate * 10 / ms.worst) : 0;
        api->log("measure: %s from %d: %d pictures, %d.%d a second, slowest one %d.%d, below 50: %d, over half a second: %d\n", ms.what, ms.from, ms.pics, avg / 10, avg % 10, low / 10, low % 10, ms.slow, ms.longs);
        for (int i = 0; i < NHEAP; i++) if (ms.free[i] != ~0ull) api->log("measure: heap %s: at least %d KB free\n", ms_name[i], (int)(ms.free[i] >> 10)); }
    m_set(&ms, 0, sizeof ms); for (int i = 0; i < NHEAP; i++) ms.free[i] = ~0ull; }
/* once for every picture shown; now = the clock */
static void measure_(u64 now, u64 rate) { ms_rate = rate; u64 d = ms_last ? now - ms_last : 0; ms_last = now; const char *s = pool_o[0].live ? pool_o[0].state : "none"; char w[64]; cat(w, space_now == 2 ? "space " : "room ", s, 64);
    if (!s_eq(w, ms.what)) { ms_tell(); if (mg.phase >= 0) mg_tell(); cp(ms.what, w, 64); ms.from = frames_; }
    if (d) { if (d * 2 > rate) ms.longs++; else { ms.pics++; ms.ticks += d; if (d > ms.worst) ms.worst = d; if (d * 50 > rate) ms.slow++; } }
    for (int i = 0; i < NHEAP; i++) { u64 f = ms_free(i); if (f < ms.free[i]) ms.free[i] = f; } }
#endif
