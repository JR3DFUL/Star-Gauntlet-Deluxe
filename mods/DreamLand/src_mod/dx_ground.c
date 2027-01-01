/* dx_ground.c - the ground of Deluxe's 3D levels as the game itself knows it, for a figure that is moved by somebody else's program.
   The step's context (the first pointer of the player's object; while scripts run also behind 1683000 + 1984) holds the land manager at +280; that one holds one grid per layer at +16 (0 = the plane Kirby walks in):
   width, height, then cells of 10 bytes, 288 to a row, counted from the lower left: +0 (64 bits) low byte = shape 0..51, bit 32.. what it is made of, bit 11 water (8c238c), +6 bit 0 ladder,
   +8 flags: any of 0x1ff = there is a block now (0x1ff without bit 4: not a pass-through one). Read as 8c2428 (isExistLand), 8c257c (isExistNoThroughLand), 8c21cc (searchLadder) do.
   Shapes: table 1329a0c, 84 bytes each: lower left, lower right, upper left, upper right corner (0..1), four edges, kind (0 solid, 1 and 2 only from above; 2 = shapes 39 to 51 can be dropped through).
   Land that moves, and the whole ground of the fights of Kirby 64, is not in the grid: up to 64 groups, their pointers 32 further behind the grid's list (+64). A group: +16, +20 its first cell, +24, +26 its size (16 bits each), +36 in use,
   +37 switched off, +48 its place (two floats), +104 its cells, 7 bytes each, the shape at +3, +136 for each place the cell's number (16 bits, ffff = none). Read as 8c30e4 and 8c37f0 write it.
   Own code; nothing of the game is in this file. */
#ifndef DX_GROUND
#define DX_GROUND
typedef struct { int land, shape, kind, ladder, water, block; f32 bl, br, tl, tr; } DxCell;      /* corner heights inside the cell, 0..1, y up */
__declspec(dllimport) int ReadProcessMemory(void *, const void *, void *, u64, u64 *);
static u64 dxg_peek(u64 p) { u64 v = 0, n = 0; if (p < 0x10000 || p >> 47) return 0; return ReadProcessMemory((void *)-1, (void *)p, &v, 8, &n) && n == 8 ? v : 0; }
static u64 dxg_grid; static int dxg_w, dxg_h;
/* the groups, as pieces of columns */
enum { DXG_PIECES = 768 }; static struct { int x, next, through, run /* one of a slope made of columns (k64_land.h: all of its groups begin in row 0) */; f32 lo, tl, tr, top /* the same as the group has it */; } dxg_piece[DXG_PIECES]; static int dxg_pieces, dxg_column[256];
/* a slope comes as columns side by side, each as high as the slope in its middle. Here it is a slope again: at the edge between two columns the height is the mean of both. More than a block apart is a step */
static f32 dxg_edge(const int p, int side) { f32 t = dxg_piece[p].top, best = 1.05f, to = t; for (int q = dxg_column[(dxg_piece[p].x + side) & 255]; q >= 0; q = dxg_piece[q].next) { f32 d = dxg_piece[q].top - t; if (d < 0) d = -d; if (dxg_piece[q].run && dxg_piece[q].x == dxg_piece[p].x + side && dxg_piece[q].through == dxg_piece[p].through && d < best) best = d, to = dxg_piece[q].top; } return (t + to) / 2; }
static void dxg_read(u64 man);
static void dxg_groups(u64 man) { dxg_read(man); for (int p = 0; p < dxg_pieces; p++) if (dxg_piece[p].run) { dxg_piece[p].tl = dxg_edge(p, -1); dxg_piece[p].tr = dxg_edge(p, 1); } }
/* the height of such land under x, the slope (flat 0) or the highest column his body touches (flat 1: Deluxe's own map check knows only those), if it is within a good half block of y; else y */
static f32 dxg_height(f32 x, f32 y, int flat) { f32 best = -1e9f; if (!dxg_pieces) return y; for (int s = flat ? -1 : 0; s <= (flat ? 1 : 0); s++) { f32 at = x + .35f * (f32)s; int c = (int)at; for (int p = dxg_column[c & 255]; p >= 0; p = dxg_piece[p].next) { if (dxg_piece[p].x != c) continue; f32 h = flat ? dxg_piece[p].top : dxg_piece[p].tl + (dxg_piece[p].tr - dxg_piece[p].tl) * (at - (f32)c); if (h - y < .6f && y - h < .6f && h > best) best = h; } } return best > -1e8f ? best : y; }
static void dxg_read(u64 man) { dxg_pieces = 0; for (int i = 0; i < 256; i++) dxg_column[i] = -1; static u64 man_was, seen[64]; if (!man) { man_was = 0; return; } if (man != man_was) { man_was = 0; for (int i = 0; i < 64; i++) { u64 g = dxg_peek(man + 64 + 8ull * i); seen[i] = g >= 0x10000 && dxg_peek(g + 36) && dxg_peek(g + 136) ? g : 0; } man_was = man; }      /* what has been found to be memory once is read straight after that: asking takes a thousandth of a millisecond each time */
    for (int n = 0; n < 64; n++) { u64 g = DXAT(man, 64 + 8 * n, u64); if (g != seen[n]) { u64 used = g < 0x10000 ? 0 : dxg_peek(g + 36); if (!used || !dxg_peek(g + 136)) continue; seen[n] = g; } if (!g || !DXAT(g, 36, u8) || DXAT(g, 37, u8)) continue; u64 size = DXAT(g, 24, u64), first = DXAT(g, 16, u64), cells = DXAT(g, 104, u64), which = DXAT(g, 136, u64); int w = (int)(size & 0xffff), h = (int)(size >> 16 & 0xffff), many = (int)(size >> 32); if (!cells || !which || w < 1 || h < 1 || w > 288 || h > 288) continue;
        union { u64 u; f32 f[2]; } at = {DXAT(g, 48, u64)}; f32 ox = (f32)(int)(u32)first + at.f[0], oy = (f32)(int)(u32)(first >> 32) + at.f[1]; if (!(ox > -1000 && ox < 5000 && oy > -1000 && oy < 5000)) continue; int x0 = (int)(ox + 1000.5f) - 1000;
        for (int x = 0; x < w; x++) for (int y = 0, open = -1; y < h; y++) { int k = ((const u16 *)which)[y * w + x]; u32 shape = k < many ? ((const u8 *)cells)[7 * k + 3] : 0; if (!shape || shape > 51) { open = -1; continue; }
            const u8 *t = (const u8 *)(DXG + 0x1329a0c + 84 * shape); const f32 *v = (const f32 *)t; int through = *(const int *)(t + 80) != 0; if (open >= 0 && !through && dxg_piece[open].through == 0 && v[1] <= .01f && v[3] <= .01f) { dxg_piece[open].tl = oy + (f32)y + v[5]; dxg_piece[open].tr = oy + (f32)y + v[7]; dxg_piece[open].top = dxg_piece[open].tl; if (v[5] < .99f || v[7] < .99f) open = -1; continue; }
            if (dxg_pieces == DXG_PIECES) return; int p = dxg_pieces++, c = (x0 + x) & 255; dxg_piece[p].x = x0 + x; dxg_piece[p].through = through; dxg_piece[p].lo = oy + (f32)y; dxg_piece[p].tl = oy + (f32)y + v[5]; dxg_piece[p].tr = oy + (f32)y + v[7]; dxg_piece[p].top = dxg_piece[p].tl; dxg_piece[p].run = (int)(first >> 32) == 0 && v[5] == v[7]; dxg_piece[p].next = dxg_column[c]; dxg_column[c] = p; open = v[5] < .99f || v[7] < .99f ? -1 : p; } } }
/* once a frame: finds the grid of the room that is on; 0 = none */
static int dxg_frame(u64 ctx) { u64 man = ctx ? dxg_peek(ctx + 280) : 0; dxg_grid = man ? dxg_peek(man + 16) : 0; u64 wh = dxg_grid ? dxg_peek(dxg_grid) : 0; dxg_w = (int)(u32)wh; dxg_h = (int)(wh >> 32);
    if (dxg_w <= 0 || dxg_h <= 0 || dxg_w > 288 || dxg_h > 4096) dxg_grid = 0; dxg_groups(dxg_grid ? man : 0); return dxg_grid != 0; }
static DxCell dxg_cell(int x, int y) { DxCell c = {0}; if (!dxg_grid || x < 0 || y < 0 || x >= dxg_w || y >= dxg_h) return c;
    const u8 *p = (const u8 *)(dxg_grid + 8 + 10ull * ((u64)y * 288 + x)); u32 fl = *(const u16 *)(p + 8); c.shape = p[0]; c.ladder = p[6] & 1; c.water = p[1] >> 3 & 1; c.land = c.shape || (fl & 0x1ff); c.block = (fl & 0x1ff) != 0;
    if (c.shape && c.shape < 52) { const u8 *t = (const u8 *)(DXG + 0x1329a0c + 84 * c.shape); const f32 *v = (const f32 *)t; c.bl = v[1]; c.br = v[3]; c.tl = v[5]; c.tr = v[7]; c.kind = *(const int *)(t + 80); }
    if (fl & 0x1ff) { if (!c.shape || (fl & 0x1ef)) c.bl = c.br = 0, c.tl = c.tr = 1, c.kind = 0; }
    if (!c.land) for (int p = dxg_column[x & 255]; p >= 0; p = dxg_piece[p].next) { f32 lo = dxg_piece[p].lo - (f32)y, l = dxg_piece[p].tl - (f32)y, r = dxg_piece[p].tr - (f32)y; if (dxg_piece[p].x != x || lo > .98f || (dxg_piece[p].through && l > 1.02f && r > 1.02f) || (l < .02f && r < .02f)) continue; if (c.land && l + r <= c.tl + c.tr) continue;      /* the highest floor in this cell */
        c.land = 1; c.kind = dxg_piece[p].through ? 2 : 0; c.shape = dxg_piece[p].through ? 39 : 1; c.bl = c.br = lo > 0 ? lo : 0; c.tl = l > 1 ? 1 : l < 0 ? 0 : l; c.tr = r > 1 ? 1 : r < 0 ? 0 : r; }
    return c; }
#endif
