/* dl2_portrait.c - the bosses and mid bosses of Kirby's Dream Land 2 in their stages, for the "up next" display of the rest rooms. The original program plays the fight from
   the player's own ROM; taken is a real moment of it: the pose the boss shows most often, in the place that fits the display best, with the stage around him and
   without Kirby and the things that fly about. Colours: 1..4 = the Game Boy's shades, light to dark. */
#include "dl2.h"
static Dl2 pd; static Dl2View pv; static struct { u32 h; int n; } pose[64];
/* the cloud round the big Kracko is an object of its own (CB, pictures 0..2) */
static int figure(const Dl2Group *g, int boss) { return g->kind == DL2_K_BOSS || (boss == DL2_KRACKO && g->pic >= 0xCB00 && g->pic <= 0xCB02); }
static int boss_box(int boss, int *b, u32 *hash) {
    int n = 0; b[0] = b[1] = 9999; b[2] = b[3] = -9999; *hash = 0;
    for (int i = 0; i < pv.ngroup; i++) { Dl2Group *g = &pv.group[i]; if (!figure(g, boss)) continue; int x = g->x >> 8, y = g->y >> 8; n++; *hash = *hash * 31 + g->hash;
        if (x + g->minx < b[0]) b[0] = x + g->minx; if (y + g->miny < b[1]) b[1] = y + g->miny; if (x + g->maxx > b[2]) b[2] = x + g->maxx; if (y + g->maxy > b[3]) b[3] = y + g->maxy; }
    return n; }
static u8 bg_at(int x, int y) { x += pv.bg_dx; y += pv.bg_dy; if (x < 0) x = 0; if (x >= DL2_ROOM_CW * 8) x = DL2_ROOM_CW * 8 - 1; if (y < 0) y = 0; if (y >= DL2_ROOM_CH * 8) y = DL2_ROOM_CH * 8 - 1; return 1 + pv.bgp[pv.tile[pv.cell[y / 8][x / 8]][(y % 8) * 8 + x % 8]]; }
static int ab_(int v) { return v < 0 ? -v : v; }
/* out: 160 x 128 bytes, the whole picture; box = the boss in it: left, top, right, bottom. 1 = done, 0 = not the known ROM or no figure */
__declspec(dllexport) int dl2_portrait(const u8 *rom, u32 size, int boss, u8 *out, int *box) {
    int best = 0, cost = 1 << 30, low = 0, seen = 0; for (int j = 0; j < 64; j++) pose[j].n = 0;
    for (int pass = 0; pass < 2; pass++) {
        if (!dl2_start_boss(&pd, rom, size, boss, 0)) return 0;
        for (u32 i = 0; i < sizeof pv; i++) ((u8 *)&pv)[i] = 0;
        for (int i = 0, run = 0; i < 9000 && run < 1500; i++) {
            dl2_outside(&pd, 1, 24 * 256, (DL2_GROUND_Y - 8) * 256); dl2_step(&pd, 0, &pv); if (pv.fight != DL2_F_RUN) continue; if (boss == DL2_KRACKO && pd.kills < 1) { if (i % 60 == 0) dl2_hit_boss(&pd, 1); continue; } run++;      /* Kracko: the big one, his second form */
            int b[4]; u32 k; int n = boss_box(boss, b, &k); if (!n || (boss == DL2_SHINE && n < 2) || pv.boss_reeling) continue;
            if (b[0] < 0 || b[1] < DL2_ARENA_Y || b[2] > 160 || b[3] > DL2_ARENA_Y + 128) continue; if (!pass) { seen++; if (b[3] >= DL2_GROUND_Y - 2) low++; int j = 0; while (j < 63 && pose[j].n && pose[j].h != k) j++; if (!pose[j].n) pose[j].h = k; pose[j].n++; continue; }
            if (k != pose[best].h && boss != DL2_SHINE) continue;
            b[1] -= DL2_ARENA_Y; b[3] -= DL2_ARENA_Y; if (b[0] < 0 || b[1] < 0 || b[2] > 160 || b[3] > 128) continue;
            int ground = low * 3 > seen, c = ground ? ab_((b[0] + b[2]) / 2 - 96) + 3 * ab_(b[3] - (DL2_GROUND_Y - DL2_ARENA_Y)) : boss == DL2_SHINE ? 4 * (b[2] - b[0]) + 4 * (b[3] - b[1]) : ab_((b[0] + b[2]) / 2 - 96) + ab_((b[1] + b[3]) / 2 - 72); if (c >= cost) continue; cost = c;      /* in the right half of the display, and not at the picture's edge */
            for (int q = 0; q < 4; q++) box[q] = b[q];
            for (int y = 0; y < 128; y++) for (int x = 0; x < 160; x++) out[y * 160 + x] = bg_at(x, y + DL2_ARENA_Y);
            for (int gi = pv.ngroup - 1; gi >= 0; gi--) { Dl2Group *g = &pv.group[gi]; if (!figure(g, boss)) continue; int gx = g->x >> 8, gy = (g->y >> 8) - DL2_ARENA_Y; u8 done[DL2_MAXCELL] = {0};
                for (int m = 0; m < g->ncell; m++) { int a = -1; for (int e = 0; e < g->ncell; e++) if (!done[e] && (a < 0 || g->cell[e].dx > g->cell[a].dx || (g->cell[e].dx == g->cell[a].dx && g->cell[e].oam > g->cell[a].oam))) a = e;
                    Dl2Cell *l = &g->cell[a]; done[a] = 1; for (int p = 0; p < 64; p++) if (l->px[p]) { int x = gx + l->dx + p % 8, y = gy + l->dy + p / 8; if (x >= 0 && y >= 0 && x < 160 && y < 128) out[y * 160 + x] = 1 + pv.obp[l->pal][l->px[p]]; } } } }
        if (!pass) { for (int j = 1; j < 63; j++) if (pose[j].n > pose[best].n) best = j; if (!pose[best].n) return 0; } }
    return cost < 1 << 30; }
/* The original Kirby himself, for the player's face in the health display and in the character select. out: 4 pictures of 32 x 32 (0 = nothing, 1..4 = the shades, light to dark):
   standing, ducking, hurt, beaten; each the pose of that state seen longest. box: 4 x left, top, right, bottom. 1 = all four found */
__declspec(dllexport) int dl2_kirby(const u8 *rom, u32 size, u8 *out, int *box) {
    static const int want[4] = {DL2_KS_STAND, DL2_KS_DUCK, DL2_KS_HURT, DL2_KS_DEAD}; static struct { u32 h; int n; u8 px[32 * 32]; int b[4]; } f[4][16]; int all = 1;
    for (u32 i = 0; i < sizeof f; i++) ((u8 *)f)[i] = 0;
    if (!dl2_start_boss(&pd, rom, size, DL2_BLOCKY, 0)) return 0;
    for (u32 i = 0; i < sizeof pv; i++) ((u8 *)&pv)[i] = 0;
    for (int i = 0; i < 9000 && pv.fight != DL2_F_LOST_OVER; i++) {
        dl2_step(&pd, i % 400 > 300 && i % 400 < 360 ? GB_DOWN : 0, &pv);
        for (int s = 0; s < 4; s++) if (pv.kstate == want[s]) for (int gi = 0; gi < pv.ngroup; gi++) { Dl2Group *g = &pv.group[gi]; if (g->kind != DL2_K_KIRBY || !g->ncell) continue;
            int j = 0; while (j < 15 && f[s][j].n && f[s][j].h != g->hash) j++; if (f[s][j].n++ && f[s][j].h == g->hash) continue; if (f[s][j].n > 1) continue; f[s][j].h = g->hash;
            u8 done[DL2_MAXCELL] = {0}; int *b = f[s][j].b; b[0] = b[1] = 32; b[2] = b[3] = 0;
            for (int m = 0; m < g->ncell; m++) { int a = -1; for (int e = 0; e < g->ncell; e++) if (!done[e] && (a < 0 || g->cell[e].dx > g->cell[a].dx || (g->cell[e].dx == g->cell[a].dx && g->cell[e].oam > g->cell[a].oam))) a = e;
                Dl2Cell *l = &g->cell[a]; done[a] = 1; for (int p = 0; p < 64; p++) if (l->px[p]) { int x = 16 + l->dx + p % 8, y = 16 + l->dy + p / 8; if (x < 0 || y < 0 || x > 31 || y > 31) continue; f[s][j].px[y * 32 + x] = 1 + pv.obp[l->pal][l->px[p]];
                    if (x < b[0]) b[0] = x; if (y < b[1]) b[1] = y; if (x >= b[2]) b[2] = x + 1; if (y >= b[3]) b[3] = y + 1; } } } }
    for (int s = 0; s < 4; s++) { int best = 0; for (int j = 1; j < 16; j++) if (f[s][j].n > f[s][best].n) best = j; if (!f[s][best].n) all = 0; for (int p = 0; p < 32 * 32; p++) out[s * 1024 + p] = f[s][best].px[p]; for (int q = 0; q < 4; q++) box[s * 4 + q] = f[s][best].b[q]; }
    return all; }
