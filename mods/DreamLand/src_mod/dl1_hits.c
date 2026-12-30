/* dl1_hits.c - the original Kirby's fire, bomb and shout strike in Deluxe's rooms (his star does by itself: the unseen Kirby spits a real one).
   Deluxe's own abilities strike by shapes that their scripts add to the player's contact object (Scn.Step.Chara.ObjColl: addAttack 0x7941c8 (object, part, node, radius, two points), setAttackTypeUint 0x7944d4,
   clearAttack 0x7944b8, renewAttack 0x794a48 = a new blow, which may strike the same enemy again). The original's boxes are put there the same way; a blow of his is worth a star, so its kind is the star's (row HIT_STAR of the
   game's table of attacks). The object: [player + 448] + 8 (Hero.objColl 0x76c130, 0x76fa14); its parts from +4216 on; +4288 > 0 = something was struck (0x792c94).
   The Mike: everything in the picture is gone but bosses, as in the original: per enemy what Enemy.Manager.reqDeadAllEnemyForBoss (0x7844a4) does for all: 0xc17d8c shows it, Enemy.dead 0x78411c. */
#ifndef HIT_STAR
#define HIT_STAR 419      /* 52 points: seen when his star with one thing in it met Deluxe's Whispy; the rows after it, 60 to 105, are the stars of more things at once */
#endif
enum { H_ADD, H_KIND, H_CLEAR, H_RENEW, H_DEAD, H_SHOWN, H_N }; static const u32 hit_fn[H_N] = {0x7941c8, 0x7944d4, 0x7944b8, 0x794a48, 0x78411c, 0xc17d8c}; static ImportFn hf[H_N];
static void hit_through(Ctx *c, void *u) { hf[(int)(u64)u](c); }
static int hits_start(const KirbyModApi *a) { int n = 0; for (int i = 0; i < H_N; i++) n += a->hook(DXG + hit_fn[i], hit_through, (void *)(u64)i, &hf[i]) != 0; return n; }
static void hcall(Ctx *c, int k, int n, const u64 *a) { if (!hf[k]) return; for (int i = 0; i < n; i++) pf_arg[2 + i] = a[i]; pf_frame.args = pf_arg + 2; pf_arg[1] = 0; px_plain(c, hf[k], (u64)&pf_ptr, c->x[1]); }
static u64 bits(f32 v) { union { f32 f; u32 u; } q = {v}; return q.u; }
static u64 hit_body(u64 h) { u64 o = dxg_peek(h + 448); return o && dxg_peek(dxg_peek(o + 16) + 4712) && dxg_peek(o + 8 + 4216) ? o + 8 : 0; }
#define HIT_PART 0
static int hit_part_on[2];
static void hits(Ctx *c, u64 h, PixV3 at) {      /* once per frame after the original's step; at = where the unseen Kirby stands */
    u64 o = hit_body(h); if (!o) { static int n; if (n++ < 3) api->log("dl1: %d no contact object\n", frames); return; } static u16 serial[2]; static u8 kind[2]; static int age[2]; Dl1Hazard s[2]; int n = dl1_world_shots(&dl, s, 2), used[2] = {0};
    for (int i = 0; i < n; i++) { int p = s[i].slot - 13; if (p < 0 || p > 1 || (s[i].kind != DL1_K_FIRE && s[i].kind != DL1_K_BOMB && s[i].kind != DL1_K_BLAST)) continue; used[p] = 1; age[p]++;
        f32 x = s[i].x / 4096.f - at.x, y = -s[i].y / 4096.f - at.y, w = s[i].hw / 4096.f, t = s[i].hh / 4096.f, r = w < t ? w : t; static f32 a[2][2], b[2][2]; if (r < .05f) r = .05f; a[p][0] = x - (w > t ? w - r : 0); b[p][0] = x + (w > t ? w - r : 0); a[p][1] = y - (t > w ? t - r : 0); b[p][1] = y + (t > w ? t - r : 0);
        int fresh = !hit_part_on[p] || serial[p] != dl.serial[s[i].slot] || kind[p] != s[i].kind; if (fresh) { hcall(c, H_RENEW, 1, (u64[]){o}); serial[p] = dl.serial[s[i].slot]; kind[p] = s[i].kind; age[p] = 0; static int m; if (m++ < 200) api->log("dl1: %d %s at %d %d from him, half %d x %d\n", frames, s[i].kind == DL1_K_FIRE ? "fire" : s[i].kind == DL1_K_BOMB ? "bomb" : "blast", wm(x), wm(y), wm(w), wm(t)); }
        else if (s[i].kind == DL1_K_BOMB && dxg_peek(o + 4288) << 32) { static int m; if (m++ < 40) api->log("dl1: %d the bomb has met something\n", frames); dl1_take(&dl, s[i].slot, 1); }      /* it goes off, by the original's own routine for a shot that has hit */
        hcall(c, H_CLEAR, 2, (u64[]){o, (u64)(HIT_PART + p)}); hcall(c, H_ADD, 6, (u64[]){o, (u64)(HIT_PART + p), 0, bits(r), (u64)a[p], (u64)b[p]}); hcall(c, H_KIND, 3, (u64[]){o, (u64)(HIT_PART + p), HIT_STAR}); hit_part_on[p] = 1; }
    for (int p = 0; p < 2; p++) if (hit_part_on[p] && !used[p]) hit_part_on[p] = 0, hcall(c, H_CLEAR, 2, (u64[]){o, (u64)(HIT_PART + p)});
    if (dv.events & DL1_E_SHOUT) { u64 m = dxg_peek(dxg_peek(h) + 400); int k = m ? (int)dxg_peek(m + 424) : 0, gone = 0; u64 list[64]; if (k > 64) k = 64; for (int i = 0; i < k; i++) list[i] = dxg_peek(m + 432 + 8 * i);
        for (int i = 0; i < k; i++) { u64 e = list[i], l = e ? dxg_peek(e + 200) : 0; f32 x, y; if (!l || DXAT(e, 72, u8) || DXAT(e, 28, int) == 145 || (dxg_peek(dxg_peek(e + 880)) & 2)) continue; PixV3 q = {DXAT(l, 32, f32), DXAT(l, 36, f32), DXAT(l, 40, f32)}; if (!pix_screen(q, &x, &y) || x < 0 || x > 1 || y < 0 || y > 1) continue; px_plain(c, hf[H_SHOWN], e, 0); hcall(c, H_DEAD, 1, (u64[]){e}); gone++; }
        api->log("dl1: %d his shout: %d of %d enemies were in the picture\n", frames, gone, k); }
#ifdef HIT_LOG
    { static int told; if (!told) { told = 1; for (int i = 0; i < 6; i++) api->log("dl1: part %d: %d\n", i, dxg_peek(o + 4216 + 8 * i) != 0); u64 t = dxg_peek(dxg_peek(o + 200 + 24) + 18512), e = dxg_peek(t + 16); for (int i = 0; i < 700; i++) { u64 q = dxg_peek(e + 56 * i + 4); if (i % 12 == 0) api->log("\ndl1: kinds from %d:", i); api->log(" %d", (int)(q & 65535)); } api->log("\n"); } }
#endif
}
#ifdef HIT_LOG      /* test only: the kind of every blow that reaches somebody */
static ImportFn orig_rec; static void on_rec(Ctx *c, void *u) { u64 r = c->x[1]; (void)u; if (r && (int)dxg_peek(r + 1488) > 0) { static int last, lk; int k = (int)dxg_peek(r + 1508); static u64 lr; if (frames - last > 3 || k != lk || r != lr) { static int n; if (n++ < 400) api->log("dl1: %d a blow of kind %d reaches %x (%d points)\n", frames, k, (u32)r, (int)(dxg_peek(dxg_peek(dxg_peek(dxg_peek(r + 24) + 18512) + 16) + 56 * (u64)k + 4) & 65535)); } last = frames; lk = k; lr = r; } orig_rec(c); }
#endif
