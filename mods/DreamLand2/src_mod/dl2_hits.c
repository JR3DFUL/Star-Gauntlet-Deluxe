/* dl2_hits.c - the 1995 Kirby's abilities strike in Deluxe's rooms (a star he spits does by itself if the unseen Kirby has something in his mouth: that one spits a real one. If he has not, because Deluxe took it another way, or for the second half of a double star, the star strikes from here).
   As in dl1_hits.c: Deluxe's own abilities strike by shapes that their scripts add to the player's contact object (Scn.Step.Chara.ObjColl: addAttack 0x7941c8 (object, part, node, radius, two points), setAttackTypeUint 0x7944d4,
   clearAttack 0x7944b8, renewAttack 0x794a48 = a new blow). The original's boxes are put there the same way: his flying Cutter, and what his body or the air before him does (Burning, Parasol, Stone, Needle, Spark, Ice).
   How hard: his own points against those of his star (10), and a star of his is Deluxe's kind 419 (52 points): the kind with the nearest number of points is taken from the game's own table of attacks.
   A blow strikes once; an ability that is held strikes again after 50 steps, the rhythm of the original (tools/dl2often.c). */
#define HIT_STAR 419
#define HIT_STARS 430      /* 100 points, the last of the same row of stars: two things in his mouth make one star of 20 points in the original */
static int star_with;      /* the unseen Kirby had something in his mouth too when this star came out: his own real star is on its way */
#ifndef HIT_AGAIN
#define HIT_AGAIN 50
#endif
enum { H_ADD, H_KIND, H_CLEAR, H_RENEW, H_N }; static const u32 hit_fn[H_N] = {0x7941c8, 0x7944d4, 0x7944b8, 0x794a48}; static ImportFn hf[H_N];
static void hit_through(Ctx *c, void *u) { hf[(int)(u64)u](c); }
static int hits_start(const KirbyModApi *a) { int n = 0; for (int i = 0; i < H_N; i++) n += a->hook(DXG + hit_fn[i], hit_through, (void *)(u64)i, &hf[i]) != 0; return n; }
static void hcall(Ctx *c, int k, int n, const u64 *a) { if (!hf[k]) return; for (int i = 0; i < n; i++) pf_arg[2 + i] = a[i]; pf_frame.args = pf_arg + 2; pf_arg[1] = 0; px_plain(c, hf[k], (u64)&pf_ptr, c->x[1]); }
static u64 bits(f32 v) { union { f32 f; u32 u; } q = {v}; return q.u; }
static u64 hit_body(u64 h) { u64 o = dxg_peek(h + 448); return o && dxg_peek(dxg_peek(o + 16) + 4712) && dxg_peek(o + 8 + 4216) ? o + 8 : 0; }
/* his points 1..6 -> kind: 12, 12, 16, 20, 26, 32 points in Deluxe's table (rows of single blows of its Kirby), all of class 2 or more (byte 9 of the row): a boss lets go every blow of class 1 as long as he has health (afa2b0).
   Class 1 (kinds 5 and 15) is right for what the original's bosses do not feel either: a shot of kind 0 (0:2730, flag 5 of the thing) and a blow of kind 2 (0:26A9, flag 2); flags 2D and 3F are all a boss ever has. Everybody else takes class 1 as well. */
#ifndef HIT_KINDS
#define HIT_KINDS {193, 193, 6, 84, 178, 90}
#endif
static const short hit_kind[6] = HIT_KINDS; static int hit_soft(const Dl2Hazard *s) { return s->kind == DL2_K_POWER && s->bursts == (s->slot ? 0 : 2); }
enum { HIT_PARTS = 2 }; static int hit_part_on[HIT_PARTS];      /* 0 a shot, 1 his body */
static void hits(Ctx *c, u64 h, PixV3 at) {      /* once per frame after the original's step; at = where the unseen Kirby stands */
    u64 o = hit_body(h); if (!o) { static int n; if (n++ < 3) api->log("dl2: %d no contact object\n", frames); return; } static u16 serial[HIT_PARTS]; static int age[HIT_PARTS]; Dl2Hazard s[4]; int n = dl2_world_shots(&dl, s, 4), used[HIT_PARTS] = {0};
    for (int i = 0; i < n; i++) { int p = s[i].slot ? 0 : 1; int star = p == 0 && s[i].kind == DL2_K_STAR; if (used[p] || (s[i].kind != DL2_K_POWER && !star) || s[i].damage < 1 || (star && star_with && s[i].damage < 20)) continue; used[p] = 1; age[p]++;
        f32 x = s[i].x / 4096.f - at.x, y = -s[i].y / 4096.f - at.y, w = s[i].hw / 4096.f, t = s[i].hh / 4096.f, r = w < t ? w : t; static f32 a[HIT_PARTS][2], b[HIT_PARTS][2]; if (r < .05f) r = .05f; a[p][0] = x - (w > t ? w - r : 0); b[p][0] = x + (w > t ? w - r : 0); a[p][1] = y - (t > w ? t - r : 0); b[p][1] = y + (t > w ? t - r : 0);
        int fresh_ = !hit_part_on[p] || age[p] >= HIT_AGAIN || (p == 0 && serial[p] != dl.serial[s[i].slot]); if (fresh_) { hcall(c, H_RENEW, 1, (u64[]){o}); serial[p] = dl.serial[s[i].slot]; age[p] = 0; static int m; if (m++ < 200) api->log("dl2: %d a blow with %s, %d points, at %d %d from him, half %d x %d\n", frames, dl2_power(&dl) < 0 ? "?" : power_name[dl2_power(&dl)], s[i].damage, wm(x), wm(y), wm(w), wm(t)); }
        int q = s[i].damage > 6 ? 5 : s[i].damage - 1; hcall(c, H_CLEAR, 2, (u64[]){o, (u64)p}); hcall(c, H_ADD, 6, (u64[]){o, (u64)p, 0, bits(r), (u64)a[p], (u64)b[p]}); hcall(c, H_KIND, 3, (u64[]){o, (u64)p, s[i].damage >= 20 && !star_with ? HIT_STARS : hit_soft(&s[i]) ? (s[i].damage < 3 ? 5 : 15) : s[i].damage > 6 ? HIT_STAR : hit_kind[q]}); hit_part_on[p] = 1; }
    for (int p = 0; p < HIT_PARTS; p++) if (hit_part_on[p] && !used[p]) hit_part_on[p] = 0, hcall(c, H_CLEAR, 2, (u64[]){o, (u64)p});
#ifdef HIT_LOG      /* test only: the game's table of attacks, 56 bytes a row */
    { static int told; if (!told) { told = 1; u64 t = dxg_peek(dxg_peek(o + 200 + 24) + 18512), e = dxg_peek(t + 16); for (int i = 0; i < 480; i++) api->log("row %d %016llx %016llx %016llx %016llx %016llx %016llx %016llx\n", i, dxg_peek(e + 56 * i), dxg_peek(e + 56 * i + 8), dxg_peek(e + 56 * i + 16), dxg_peek(e + 56 * i + 24), dxg_peek(e + 56 * i + 32), dxg_peek(e + 56 * i + 40), dxg_peek(e + 56 * i + 48)); } }
#endif
}
#ifdef HIT_LOG      /* test only: the kind of every blow that reaches somebody */
static ImportFn orig_rec; static void on_rec(Ctx *c, void *u) { u64 r = c->x[1]; (void)u; if (r && (int)dxg_peek(r + 1488) > 0) { static int last, lk; int k = (int)dxg_peek(r + 1508); static u64 lr; if (frames - last > 3 || k != lk || r != lr) { static int n; if (n++ < 400) api->log("dl2: %d a blow of kind %d reaches %x (%d points)\n", frames, k, (u32)r, (int)(dxg_peek(dxg_peek(dxg_peek(dxg_peek(r + 24) + 18512) + 16) + 56 * (u64)k + 4) & 65535)); } last = frames; lk = k; lr = r; } orig_rec(c); }
#endif
