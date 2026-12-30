/* dl1_portrait.c - the bosses of Kirby's Dream Land as cut-out figures, for the "up next" display of the rest rooms. The original program plays
   the fight from the player's own ROM; taken is the pose the boss shows most often. Colours: 0 = nothing, 1..4 = the Game Boy's shades, light to dark. */
#include "dl1.h"
static Dl1 pd; static Dl1View pv; static struct { u32 h; int n, w, hh; } pose[64];
/* King Dedede's figure is not marked as the boss: it is the one with the most pieces beside Kirby's */
static int figure(const Dl1Group *g, int boss) { if (boss != DL1_DEDEDE) return g->kind == DL1_K_BOSS; if (g->kind == DL1_K_KIRBY || g->ncell < 9) return 0; for (int i = 0; i < pv.ngroup; i++) if (pv.group[i].kind != DL1_K_KIRBY && pv.group[i].ncell > g->ncell) return 0; return 1; }
static int boss_box(int boss, int *x0, int *y0, int *x1, int *y1, u32 *hash) {
    int n = 0; *x0 = *y0 = 9999; *x1 = *y1 = -9999; *hash = 0;
    for (int i = 0; i < pv.ngroup; i++) { Dl1Group *g = &pv.group[i]; if (!figure(g, boss)) continue; int x = g->x >> 8, y = g->y >> 8; n++; *hash = *hash * 31 + g->hash;
        if (x + g->minx < *x0) *x0 = x + g->minx; if (y + g->miny < *y0) *y0 = y + g->miny; if (x + g->maxx > *x1) *x1 = x + g->maxx; if (y + g->maxy > *y1) *y1 = y + g->maxy; }
    return n; }
static u8 bg_at(int x, int y) { return x < 0 || y < 0 || x >= 160 || y >= DL1_ROOM_CH * 8 ? 0 : 1 + pv.bgp[pv.tile[pv.cell[y / 8][x / 8]][(y % 8) * 8 + x % 8]]; }
/* out: room for 160 x 128 bytes; *w, *h = size. 1 = done, 0 = not the known ROM or no figure */
__declspec(dllexport) int dl1_portrait(const u8 *rom, u32 size, int boss, u8 *out, int *w, int *h) {
    int best = 0; for (int j = 0; j < 64; j++) pose[j].n = 0;
    for (int pass = 0; pass < 2; pass++) {
        if (!dl1_start_boss(&pd, rom, size, boss, 0)) return 0;
        for (u32 i = 0; i < sizeof pv; i++) ((u8 *)&pv)[i] = 0;
        for (int i = 0, run = 0; i < 6000 && run < 1500; i++) {
            dl1_outside(&pd, 1, 24 * 256, (DL1_GROUND_Y - 8) * 256); dl1_step(&pd, 0, &pv); if (pv.fight != DL1_F_RUN) continue; run++;
            int x0, y0, x1, y1; u32 k; int n = boss_box(boss, &x0, &y0, &x1, &y1, &k); if (!n || (boss == DL1_LOLALA && n < 2) || pv.boss_reeling) continue;
            if (!pass) { int j = 0; while (j < 63 && pose[j].n && pose[j].h != k) j++; if (!pose[j].n) pose[j].h = k; pose[j].n++; continue; }
            if (k != pose[best].h) continue;
            if (boss == DL1_WHISPY) { x0 = DL1_TREE_X - 8; x1 = 160; int m = (y0 + y1) / 2; y0 = m - 26; y1 = m + 26; }      /* his face is laid over the tree, which is part of the ground's picture */
            int cw = x1 - x0, ch = y1 - y0; if (boss == DL1_LOLALA) { cw = 40; ch = 0; } if (cw <= 0 || cw > 160 || ch > 128) return 0;
            for (int q = 0; q < 160 * 128; q++) out[q] = 0;
            if (boss == DL1_WHISPY) { for (int y = 0; y < ch; y++) { int in = 0; for (int x = 0; x < cw; x++) { u8 c = bg_at(x0 + x, y0 + y); if (c != 1) in = 1; if (in) out[y * cw + x] = c; } } }
            int at = 0;
            for (int gi = 0; gi < pv.ngroup; gi++) { Dl1Group *g = &pv.group[gi]; if (!figure(g, boss)) continue; int gx = (g->x >> 8) - x0, gy = (g->y >> 8) - y0;
                if (boss == DL1_LOLALA) { gx = at - g->minx; gy = -g->miny; at += 22; if (g->maxy - g->miny > ch) ch = g->maxy - g->miny; }      /* the two side by side */
                u8 done[DL1_MAXCELL] = {0};
                for (int n = 0; n < g->ncell; n++) { int b = -1; for (int c = 0; c < g->ncell; c++) if (!done[c] && (b < 0 || g->cell[c].dx > g->cell[b].dx || (g->cell[c].dx == g->cell[b].dx && g->cell[c].oam > g->cell[b].oam))) b = c;
                    Dl1Cell *c = &g->cell[b]; done[b] = 1; for (int p = 0; p < 64; p++) if (c->px[p]) { int x = gx + c->dx + p % 8, y = gy + c->dy + p / 8; if (x >= 0 && y >= 0 && x < cw && y < 128) out[y * cw + x] = 1 + pv.obp[c->pal][c->px[p]]; } } }
            *w = cw; *h = ch; return 1; }
        if (!pass) { for (int j = 1; j < 63; j++) if (pose[j].n > pose[best].n) best = j; if (!pose[best].n) return 0; } }
    return 0; }
