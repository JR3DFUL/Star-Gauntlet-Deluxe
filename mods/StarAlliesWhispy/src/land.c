/* land.c : land that moves, for the players the game itself moves (REAL_LAND in a boss's header). The groups of cells his script makes (sa_host.c: LandG) are made in Deluxe's own manager as well, which has the same 64 numbered
   groups with a place and a step each: from then on the game's own map check carries, stops and lifts everybody as it does on any moving land.
   manager: 32 behind the room's land; group n: its pointer at 32 + 8 n; group: 16, 20 first cell; 24, 26 size; 36 in use; 37 switched off; 48 place; 56 step of this frame */
enum { LD_NEW, LD_PUT, NLD }; static const u32 ld_at[NLD] = {0x8c30e4, 0x8c37f0}; static ImportFn ldf[NLD];
static void ld_through(Ctx *c, void *u) { ldf[(int)(u64)u](c); }
static void land_hooks(void) { land_real = 1; for (int i = 0; i < NLD; i++) if (!api->hook(G + ld_at[i], ld_through, (void *)(u64)i, &ldf[i])) api->log("land: function %d not found\n", i); }
static void ld_raw(Ctx *c, int k, u64 a0, u64 a1) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = a0; c->x[1] = a1; ldf[k](c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }
static struct { u64 g; int ver; } ld_[16]; static u64 ld_man;
static void land_gone(void) { for (int i = 0; i < 16; i++) { u64 g = ld_[i].g; ld_[i].g = 0; if (g && AT(g, 36, u8)) AT(g, 36, u8) = 0, AT(g, 37, u8) = 1; } ld_man = 0; }
static void land_step(Ctx *c) {
    u64 h = hero_(), m = h ? peek(h + 368) : 0, a = m ? peek(peek(peek(m)) + 280) : 0; if (!a) return; u64 man = a + 32; if (ld_man && ld_man != man) for (int i = 0; i < 16; i++) ld_[i].g = 0; ld_man = man;
    static int told;
    for (int i = 0; i < 16; i++) { LandG *q = &lg[i]; u64 g = ld_[i].g; if (!q->used) { if (g) { AT(g, 36, u8) = 0; AT(g, 37, u8) = 1; ld_[i].g = 0; } continue; }
        if (!g || ld_[i].ver != q->ver) { if (!g) { int n = 0; for (; n < 64; n++) { u64 t = peek(man + 32 + 8 * n); if (t > 0x10000 && !AT(t, 36, u8)) { g = t; break; } } if (!g) { if (told++ < 20) api->log("land: no free group\n"); continue; } }
            static struct { u16 x, y, w, h; u32 n; int ox, oy; u64 cells; int n2, pad; u64 p2; } d; static struct { u8 x, y, shape, attr; } cell[96]; _Static_assert(__builtin_offsetof(__typeof__(d), cells) == 24 && __builtin_offsetof(__typeof__(d), p2) == 40, "land"); int n = 0;
            for (int k = 0; k < q->n; k++) for (int y = 0; y < q->c[k].b; y++) for (int x = 0; x < q->c[k].a && n < 96; x++) cell[n].x = (u8)(q->c[k].x - q->x + x), cell[n].y = (u8)(q->c[k].y - q->y + y), cell[n].shape = (u8)q->c[k].shape, cell[n++].attr = 0;
            d.x = (u16)(q->x - (int)OX); d.y = (u16)(q->y - (int)OY); d.w = (u16)q->w; d.h = (u16)q->h; d.n = (u32)n; d.ox = d.oy = 0; d.cells = P(cell); d.n2 = 0; d.p2 = 0; ld_raw(c, LD_NEW, g, P(&d)); ld_[i].g = g; ld_[i].ver = q->ver; q->moved = 1;
            if (told++ < 40) api->log("land: %d group %d made, %d cells from %d %d, %d by %d, in use %d\n", frames_, i, n, d.x, d.y, d.w, d.h, AT(g, 36, u8)); }
        if (q->moved) { static V2 at, was; was = (V2){AT(g, 48, f32), AT(g, 52, f32)}; at = q->at; ld_raw(c, LD_PUT, g, P(&at)); if (q->moved == 2) AT(g, 56, f32) = at.x - was.x, AT(g, 60, f32) = at.y - was.y; q->moved = 0; } else AT(g, 56, f32) = AT(g, 60, f32) = 0;
        if (AT(g, 37, u8) != (q->off != 0)) { AT(g, 37, u8) = q->off != 0; if (told++ < 40) api->log("land: %d group %d %s at %d %d\n", frames_, i, q->off ? "off" : "on", m_(q->at.x), m_(q->at.y)); } } }
