/* bg_place.h : the place of the background (room file: @BgPosition), as Star Allies counts it.
   Star Allies (1c59f0): place = the room file's place + (1 - rate) * camera; the rate is 1 in both arenas, so the background stands still in the world: jumps, zoom and earthquakes only move the camera.
   Deluxe (b414e8): place = Translate + H * (start - left edge of the view) + V * (start - lower edge) + centre of the view. Rate 1/1 is its "stands still" as well, but half of the view's size
   and the start stay in the sum (measured: 12.9/8 at 12 tiles height, 16.6/10 at 16), so it would jump with the zoom. For the two ported arenas (rates 1/1 and the arena's own Translate) the sum is replaced by the place itself; all of Deluxe's rooms keep theirs.
   Object: +60 Translate, +72 CameraMoveRateH, +84 CameraMoveRateV; result: 12 floats, the last three are the place. */
static ImportFn o_bgplace; static int bgplace_n;
static int bg_is_ported(const f32 *t, const f32 *h, const f32 *v) {
    static const f32 P[][3] = {{17 - 90, 6.5f - 2, -33}, {-10 - 74, 6.5f - 1, -43}
#ifdef BG_PLACE
        , BG_PLACE
#endif
        };      /* which.py: bgpos - at */
    if (h[0] != 1 || h[1] != 0 || h[2] != 0 || v[0] != 0 || v[1] != 1 || v[2] != 0) return 0;
    for (int i = 0; i < (int)(sizeof P / sizeof *P); i++) if (t[0] == P[i][0] && t[1] == P[i][1] && t[2] == P[i][2]) return 1;
    return 0;
}
static void bg_place(Ctx *c, void *u) {
    u64 out = c->x[0], o = c->x[1]; o_bgplace(c); if (!bg_is_ported(&AT(o, 60, f32), &AT(o, 72, f32), &AT(o, 84, f32))) return;
    if (!bgplace_n++) api->log("star: background stands still at its own place\n");
    for (int i = 0; i < 3; i++) AT(out, 36 + 4 * i, f32) = AT(o, 60 + 4 * i, f32);
}
static int bg_place_hook(void) { return api->hook(G + 0xb414e8, bg_place, 0, &o_bgplace); }
