/* dl3_hits.c - the blows of the 1997 Kirby in Deluxe's rooms: his eight abilities, the air he puffs out, his feet and his head. His feet and his head hurt bosses in the original too, with a quarter of a star. (A star he spits strikes by itself if the unseen Kirby has something in his mouth: that one spits a real one.
   If he has not, because Deluxe took it another way, the star strikes from here.)
   As in dl2_hits.c: Deluxe's own abilities strike by shapes that their scripts add to the player's contact object (Scn.Step.Chara.ObjColl: addAttack 0x7941c8 (object, part, node, radius, two points), setAttackTypeUint 0x7944d4,
   clearAttack 0x7944b8, renewAttack 0x794a48 = a new blow). The original keeps a list of everything of his that can strike in this step (C1:27D3) and tries it from the last entry to the first; the first that touches is the blow, and only that one
   (C1:1D2A). Each entry has its place, its size and its points. The list is given to Deluxe's object the same way, up to four at a time.
   How hard: his star has 32 points, which is Deluxe's kind 419 with 52; everything else by the same measure. The kind also says which part it was, so that the right points are counted: Deluxe reckons points x factor, and the factor is set to
   what the original's entry is worth. All kinds used are of class 2 or more, as a boss lets go every blow of class 1 (see dl2_hits.c). */
#ifndef HIT_AGAIN
#define HIT_AGAIN 63      /* so many steps one who was struck does not feel the next blow of this Kirby: the pause of the original's Dream Land 3 bosses is 51 to 111, that of all but one of its middle bosses 63 */
#endif
#define STAR_DL3 32
#define STAR_DX 52
static int star_with;      /* the unseen Kirby had something in his mouth too when this star came out: his own real star is on its way */
enum { H_ADD, H_KIND, H_CLEAR, H_RENEW, H_N }; static const u32 hit_fn[H_N] = {0x7941c8, 0x7944d4, 0x7944b8, 0x794a48}; static ImportFn hf[H_N];
static void hit_through(Ctx *c, void *u) { hf[(int)(u64)u](c); }
static void hcall(Ctx *c, int k, int n, const u64 *a) { if (!hf[k]) return; for (int i = 0; i < n; i++) pf_arg[2 + i] = a[i]; pf_frame.args = pf_arg + 2; pf_arg[1] = 0; px_plain(c, hf[k], (u64)&pf_ptr, c->x[1]); }
static u64 bits(f32 v) { union { f32 f; u32 u; } q = {v}; return q.u; }
static u64 hit_body(u64 h) { u64 o = dxg_peek(h + 448); return o && dxg_peek(dxg_peek(o + 16) + 4712) && dxg_peek(o + 8 + 4216) ? o + 8 : 0; }
enum { HIT_PARTS = 4 }; static const short part_kind[HIT_PARTS] = {419, 193, 6, 84};
static struct { int on, order, points, age; u8 slot; u16 serial, record; } part[HIT_PARTS]; static int hit_part_on[HIT_PARTS]; static u64 hits_of;      /* whose blows these are: the attacks of the object that hits() fills */
/* Deluxe tries one attacker's parts against one who can be struck (0x8e7bb0: the attacks, him) and notes every part that touches: his count at +1472, then 88 bytes each: kind +12, points +16, factor +24. Only the strongest note is used for the damage (0xafa178) */
static ImportFn orig_pair;
static void on_pair(Ctx *c, void *u) { u64 g = c->x[0], r = c->x[1]; (void)u; if (!hits_of || g != hits_of || !r) { orig_pair(c); return; }
    static struct { u64 id; int at; } reel[16]; u64 id = *(u64 *)(r + 32);      /* the number he got when he was made (0x8e87c0), never given twice: something new in the place of what is gone does not reel */
    int k = -1, old = 0; for (int i = 0; i < 16; i++) { if (id && reel[i].id == id) k = i; if (frames - reel[i].at > frames - reel[old].at) old = i; } if (k >= 0 && (u32)(frames - reel[k].at) < HIT_AGAIN) return;
    int was = *(int *)(r + 1472); orig_pair(c); int now = *(int *)(r + 1472), best = -1; u64 top = 0; if (was < 0 || now > 10 || now <= was) return; if (k < 0) k = old; reel[k].id = id; reel[k].at = frames;
    for (int i = was; i < now; i++) { u64 e = r + 1480 + 88 * (u64)i; int p = 0; while (p < HIT_PARTS && part_kind[p] != *(int *)(e + 12)) p++; if (p == HIT_PARTS || !part[p].on) continue; if (best < 0 || part[p].order > part[best].order) best = p, top = e; }
    if (best < 0) return; for (int i = was; i < now; i++) { u64 e = r + 1480 + 88 * (u64)i; if (e != top) *(f32 *)(e + 24) = 0; } int p = *(int *)(top + 16); if (p > 0) *(f32 *)(top + 24) = (part[best].points * (f32)STAR_DX / STAR_DL3 + .01f) / p;
    dl3_world_struck(&dl, part[best].slot); static int n; if (n++ < 200) api->log("dl3: %d his blow arrives: %s, object %d record %x, %d points (%d of Deluxe's)\n", frames, power_name[dl3_power()], part[best].slot, part[best].record, part[best].points, part[best].points * STAR_DX / STAR_DL3); }
static int hits_start(const KirbyModApi *a) { int n = 0; for (int i = 0; i < H_N; i++) n += a->hook(DXG + hit_fn[i], hit_through, (void *)(u64)i, &hf[i]) != 0; if (n == H_N) a->hook(DXG + 0x8e7bb0, on_pair, 0, &orig_pair); return n; }
#ifdef GOOEY
#define HIT_WHO "Gooey"
#else
#define HIT_WHO "he"
#endif
static void hits(Ctx *c, u64 h, PixV3 at) {      /* once per step after the original's; at = where the unseen Kirby stands */
    u64 o = hit_body(h); hits_of = o ? o + 4184 : 0; if (!o) { static int n; if (n++ < 3) api->log("dl3: %d no contact object\n", frames); return; } Dl3Strike s[DL3_MAXSTRIKE]; int n = dl3_world_strikes(&dl, s, DL3_MAXSTRIKE), used[HIT_PARTS] = {0};
    for (int i = n; i-- > 0;) { if (s[i].points < 1 || (star_with && s[i].slot == 3 && s[i].record == 0x546)) continue; int p = -1, again = 0; for (int q = i + 1; q < n; q++) again |= s[q].slot == s[i].slot; if (again) continue;
        for (int q = 0; q < HIT_PARTS; q++) if (!used[q] && part[q].on && part[q].slot == s[i].slot && part[q].serial == s[i].serial) p = q; int new_ = p < 0; if (new_) for (int q = 0; q < HIT_PARTS && p < 0; q++) if (!used[q] && !part[q].on) p = q; if (p < 0) for (int q = 0; q < HIT_PARTS && p < 0; q++) if (!used[q]) p = q; if (p < 0) break;
        used[p] = 1; if (new_) part[p].age = 0; part[p].on = 1; part[p].order = i; part[p].slot = s[i].slot; part[p].serial = s[i].serial; part[p].record = s[i].record; part[p].points = s[i].points;
        f32 x = s[i].x / 16.f - at.x, y = -s[i].y / 16.f - at.y, w = s[i].hw / 16.f, t = s[i].hh / 16.f, r = w < t ? w : t; static f32 a[HIT_PARTS][2], b[HIT_PARTS][2]; if (r < .05f) r = .05f; a[p][0] = x - (w > t ? w - r : 0); b[p][0] = x + (w > t ? w - r : 0); a[p][1] = y - (t > w ? t - r : 0); b[p][1] = y + (t > w ? t - r : 0);
        if (new_ || ++part[p].age >= HIT_AGAIN) { hcall(c, H_RENEW, 1, (u64[]){o}); part[p].age = 0; static int m; if (new_ && m++ < 300) api->log("dl3: %d " HIT_WHO " strikes: %s, object %d record %x, %d points, at %d %d from his feet, half %d x %d\n", frames, power_name[dl3_power()], s[i].slot, s[i].record, s[i].points, wm(x), wm(y), wm(w), wm(t)); }
        hcall(c, H_CLEAR, 2, (u64[]){o, (u64)p}); hcall(c, H_ADD, 6, (u64[]){o, (u64)p, 0, bits(r), (u64)a[p], (u64)b[p]}); hcall(c, H_KIND, 3, (u64[]){o, (u64)p, (u64)part_kind[p]}); hit_part_on[p] = 1; }
    for (int p = 0; p < HIT_PARTS; p++) if (!used[p]) { part[p].on = 0; if (hit_part_on[p]) hit_part_on[p] = 0, hcall(c, H_CLEAR, 2, (u64[]){o, (u64)p}); } }
