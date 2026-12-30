/* dx_ground.c - the ground of Deluxe's 3D levels as the game itself knows it, for a figure that is moved by somebody else's program.
   The step's context (the first pointer of the player's object; while scripts run also behind 1683000 + 1984) holds the land manager at +280; that one holds one grid per layer at +16 (0 = the plane Kirby walks in):
   width, height, then cells of 10 bytes, 288 to a row, counted from the lower left: +0 (64 bits) low byte = shape 0..51, bit 32.. what it is made of, bit 11 water (8c238c), +6 bit 0 ladder,
   +8 flags: any of 0x1ff = there is a block now (0x1ff without bit 4: not a pass-through one). Read as 8c2428 (isExistLand), 8c257c (isExistNoThroughLand), 8c21cc (searchLadder) do.
   Shapes: table 1329a0c, 84 bytes each: lower left, lower right, upper left, upper right corner (0..1), four edges, kind (0 solid, 1 and 2 only from above; 2 = shapes 39 to 51 can be dropped through).
   Own code; nothing of the game is in this file. */
#ifndef DX_GROUND
#define DX_GROUND
typedef struct { int land, shape, kind, ladder, water, block; f32 bl, br, tl, tr; } DxCell;      /* corner heights inside the cell, 0..1, y up */
__declspec(dllimport) int ReadProcessMemory(void *, const void *, void *, u64, u64 *);
static u64 dxg_peek(u64 p) { u64 v = 0, n = 0; if (p < 0x10000 || p >> 47) return 0; return ReadProcessMemory((void *)-1, (void *)p, &v, 8, &n) && n == 8 ? v : 0; }
static u64 dxg_grid; static int dxg_w, dxg_h;
/* once a frame: finds the grid of the room that is on; 0 = none */
static int dxg_frame(u64 ctx) { u64 man = ctx ? dxg_peek(ctx + 280) : 0; dxg_grid = man ? dxg_peek(man + 16) : 0; u64 wh = dxg_grid ? dxg_peek(dxg_grid) : 0; dxg_w = (int)(u32)wh; dxg_h = (int)(wh >> 32);
    if (dxg_w <= 0 || dxg_h <= 0 || dxg_w > 288 || dxg_h > 4096) dxg_grid = 0; return dxg_grid != 0; }
static DxCell dxg_cell(int x, int y) { DxCell c = {0}; if (!dxg_grid || x < 0 || y < 0 || x >= dxg_w || y >= dxg_h) return c;
    const u8 *p = (const u8 *)(dxg_grid + 8 + 10ull * ((u64)y * 288 + x)); u32 fl = *(const u16 *)(p + 8); c.shape = p[0]; c.ladder = p[6] & 1; c.water = p[1] >> 3 & 1; c.land = c.shape || (fl & 0x1ff); c.block = (fl & 0x1ff) != 0;
    if (c.shape && c.shape < 52) { const u8 *t = (const u8 *)(DXG + 0x1329a0c + 84 * c.shape); const f32 *v = (const f32 *)t; c.bl = v[1]; c.br = v[3]; c.tl = v[5]; c.tr = v[7]; c.kind = *(const int *)(t + 80); }
    if (fl & 0x1ff) { if (!c.shape || (fl & 0x1ef)) c.bl = c.br = 0, c.tl = c.tr = 1, c.kind = 0; } return c; }
#endif
