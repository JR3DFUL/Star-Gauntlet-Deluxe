/* dl2_level.h - how far each 8x8 cell of the background stands out, in pixels: what carries or stops him 22, other pictures 4, the open sky 0. Used by dl2_deluxe.c and by tools/dl2mesh.c, which counts the faces offline.
   A cell full of single dots (a dithered sky) would need more side faces than there is room for (4096 for a piece of 5 x 6 cells), and would look like a brush: it stays flat. */
static int level_edges(const u8 *t) { int n = 0; for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) { int a = t[y * 8 + x] != 0; if (x < 7) n += a != (t[y * 8 + x + 1] != 0); if (y < 7) n += a != (t[y * 8 + x + 8] != 0); } return n; }      /* of 112 */
static u8 level_up(const Dl2View *v, int boss, int cy, int cx) {
    int y0 = DL2_ARENA_Y / 8 + cy, any = 0, s = v->solid[y0][cx]; const u8 *t = v->tile[v->cell[y0][cx]]; for (int k = 0; k < 64; k++) any |= t[k];
    if (!any) return 0;
    if (boss != DL2_DARK && (cy >= (DL2_GROUND_Y - DL2_ARENA_Y) / 8 || (boss && s >= 1 && s <= 3))) return 22;
    return level_edges(t) > LEVEL_BUSY ? 0 : 4; }
