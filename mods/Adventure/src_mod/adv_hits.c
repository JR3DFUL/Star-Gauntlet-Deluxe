/* adv_hits.c - the 1993 Kirby's abilities strike in Deluxe's rooms (a star he spits does by itself if the unseen Kirby has something in his mouth: that one spits a real one. If he has not, the star strikes from here).
   As in dl2_hits.c: Deluxe's own abilities strike by shapes that their scripts add to the player's contact object (Scn.Step.Chara.ObjColl: addAttack 0x7941c8 (object, part, node, radius, two points), setAttackTypeUint 0x7944d4,
   clearAttack 0x7944b8, renewAttack 0x794a48 = a new blow; the object has four parts, 8e72c8). The original's boxes are put there the same way: parts 0 to 2 his shots (star, puff, Cutter, Laser, flames ...), part 3 what he has in his hand or is himself.
   How hard: his own points against those of his star (10), and a star of his is Deluxe's kind 419 (52 points): the kind with the nearest number of points is taken from the game's own table of attacks.
   A blow strikes once; what is held or comes again and again strikes at most every 30 steps, the shortest pause the original gives one that has been hit, a held one every 50.
   A shot that breaks on what it hits in the original does so here: afa178 (…, record: +1488 more than 0 = hit, +1508 the kind) tells which kind has reached somebody. */
#define HIT_STAR 419
static int star_with;      /* the unseen Kirby had something in his mouth too when this star came out: his own real star is on its way */
enum { H_ADD, H_KIND, H_CLEAR, H_RENEW, H_N }; static const u32 hit_fn[H_N] = {0x7941c8, 0x7944d4, 0x7944b8, 0x794a48}; static ImportFn hf[H_N];
static void hit_through(Ctx *c, void *u) { hf[(int)(u64)u](c); }
static void hcall(Ctx *c, int k, int n, const u64 *a) { if (!hf[k]) return; for (int i = 0; i < n; i++) pf_arg[2 + i] = a[i]; pf_frame.args = pf_arg + 2; pf_arg[1] = 0; px_plain(c, hf[k], (u64)&pf_ptr, c->x[1]); }
static u64 bits(f32 v) { union { f32 f; u32 u; } q = {v}; return q.u; }
static u64 hit_body(u64 h) { u64 o = dxg_peek(h + 448); return o && dxg_peek(dxg_peek(o + 16) + 4712) && dxg_peek(o + 8 + 4216) ? o + 8 : 0; }
/* what the original's bosses and mid bosses (flags C0 of the hit record) do not feel: the puff (shot 5, 39:80E0), the slide (1, 39:8366) and 6 (39:83A7). It keeps class 1 (byte 9 of the row in the table of attacks), which a boss of Deluxe lets go as long as he has health (afa2b0); everybody else takes it */
static int hit_soft(const AdvHazard *s) { return s->slot >= 6 ? s->type == 5 : s->type == 1 || s->type == 6; }
/* his points -> kind, all of class 2 or more: 12, 16, 20, 26, 32, 36, 42, 52, 82, 94, 120, 150 points in Deluxe's table (blows of its Kirby) */
static int hit_kind(int d) { static const short t[][2] = {{2, 193}, {3, 6}, {4, 84}, {5, 178}, {6, 90}, {7, 279}, {8, 264}, {10, HIT_STAR}, {16, 436}, {18, 439}, {25, 327}, {29, 322}}; int n = sizeof t / sizeof *t, i = 0; while (i < n - 1 && t[i][0] < d) i++; return t[i][1]; }
enum { HIT_PARTS = 4 }; static int hit_part_on[HIT_PARTS], hit_part_kind[HIT_PARTS];
static ImportFn orig_rec; static void on_rec(Ctx *c, void *u) { u64 r = c->x[1]; (void)u; if (on && r && (int)dxg_peek(r + 1488) > 0) { int k = (int)dxg_peek(r + 1508), hit = 0;
        for (int p = 0; p < 3; p++) if (hit_part_on[p] && hit_part_kind[p] == k) { hit = 1; if (dl.serial[6 + p]) adv_world_shot_gone(&dl, 6 + p); } if (hit_part_on[3] && hit_part_kind[3] == k) hit = 1;
        static int last, lk; if (hit && (frames - last > 3 || k != lk)) { static int n; if (n++ < 400) api->log("adv: %d a blow of kind %d reaches %x\n", frames, k, (u32)r); last = frames; lk = k; } } orig_rec(c); }
static int hits_start(const KirbyModApi *a) { int n = 0; for (int i = 0; i < H_N; i++) n += a->hook(DXG + hit_fn[i], hit_through, (void *)(u64)i, &hf[i]) != 0; return n + (a->hook(DXG + 0xafa178, on_rec, 0, &orig_rec) != 0); }
static void hits(Ctx *c, u64 h, PixV3 at) {      /* once per frame after the original's step; at = where the unseen Kirby stands */
    u64 o = hit_body(h); if (!o) { static int n; if (n++ < 3) api->log("adv: %d no contact object\n", frames); return; }
    { static int told; if (!told) { told = 1; api->log("adv: %d the contact object's parts: %d%d%d%d\n", frames, dxg_peek(o + 4216) != 0, dxg_peek(o + 4224) != 0, dxg_peek(o + 4232) != 0, dxg_peek(o + 4240) != 0); } }
    static u16 serial[HIT_PARTS]; static int age[HIT_PARTS], due, blow = -100; static f32 a[HIT_PARTS][2], b[HIT_PARTS][2]; AdvHazard s[4]; int n = adv_world_shots(&dl, s, 4), used[HIT_PARTS] = {0};
    for (int i = 0; i < n; i++) { int p = s[i].slot >= 6 && s[i].slot <= 8 ? s[i].slot - 6 : 3, star = p < 3 && (s[i].type == 0 || s[i].type == 9); if (used[p] || s[i].damage < 1 || (p == 3 && s[i].type == 3) /* the breath of Back Drop and Throw: it draws in, no boss of the original loses anything by it */ || (star && star_with) || !dxg_peek(o + 4216 + 8 * (u64)p)) continue; { f32 dx = s[i].x / 4096.f - at.x; if (dx > 64 || dx < -64) continue; }      /* what he has just caught lies outside of everything for one step, before the original puts it into his hands */
        used[p] = 1; age[p]++;
        f32 x = s[i].x / 4096.f - at.x, y = -s[i].y / 4096.f - at.y, w = s[i].hw / 4096.f, t = s[i].hh / 4096.f, r = w < t ? w : t; if (r < .05f) r = .05f; a[p][0] = x - (w > t ? w - r : 0); b[p][0] = x + (w > t ? w - r : 0); a[p][1] = y - (t > w ? t - r : 0); b[p][1] = y + (t > w ? t - r : 0);
        if (!hit_part_on[p] || age[p] >= 50 || (p < 3 && serial[p] != dl.serial[s[i].slot])) due = 1, age[p] = 0, serial[p] = dl.serial[s[i].slot];
        if (due && frames - blow >= 30) { hcall(c, H_RENEW, 1, (u64[]){o}); due = 0; blow = frames; static int m; if (m++ < 400) api->log("adv: %d a blow with %s (slot %d type %d), %d points, at %d %d from him, half %d x %d\n", frames, adv_power() < 0 ? "nothing" : power_name[adv_power()], s[i].slot, s[i].type, s[i].damage, wm(x), wm(y), wm(w), wm(t)); }
        int k = hit_part_kind[p] = hit_soft(&s[i]) ? (s[i].damage < 3 ? 5 : 15) : hit_kind(s[i].damage); hcall(c, H_CLEAR, 2, (u64[]){o, (u64)p}); hcall(c, H_ADD, 6, (u64[]){o, (u64)p, 0, bits(r), (u64)a[p], (u64)b[p]}); hcall(c, H_KIND, 3, (u64[]){o, (u64)p, (u64)k}); hit_part_on[p] = 1; }
    for (int p = 0; p < HIT_PARTS; p++) if (hit_part_on[p] && !used[p]) hit_part_on[p] = 0, hcall(c, H_CLEAR, 2, (u64[]){o, (u64)p}); }
