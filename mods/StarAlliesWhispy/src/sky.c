/* sky.c : what the last battle's sky needs beside space.c (its room and its background are already changed there): the range of the scenery's shadow maps and one angle of its light. The renderer asks the active room for it in every picture
   (Deluxe b4a6bc, b4a978; Star Allies 1d2628, 1d2814, of the scenery 1e5ab8 returns): in Star Allies that is the added scenery while the fight is on the ground (0 and -100) and the map's own in the sky
   (SPACE_SHADOW: -50 and -200). Deluxe has one room here, with the numbers of the ground. Included by star_whispy.c after space.c */
#if defined SPACE_FIELD && defined SPACE_SHADOW
static ImportFn orig_shfar, orig_shnear; static const f32 space_shadow[2] = {SPACE_SHADOW}; static int shade_asked;
static void shfar_(Ctx *c, void *u) { (void)u; orig_shfar(c); if (space_now == 2 && running && here_()) { S0(c) = space_shadow[1]; shade_asked++; } }
static void shnear_(Ctx *c, void *u) { (void)u; orig_shnear(c); if (space_now == 2 && running && here_()) S0(c) = space_shadow[0]; }
static void sky_hooks(void) { if (!api->hook(G + 0xb4a6bc, shfar_, 0, &orig_shfar) || !api->hook(G + 0xb4a978, shnear_, 0, &orig_shnear)) api->log("star: the range of the scenery's shadows was not found\n"); }
/* light.c changes colour, strength and direction; the angle of the light from below on the fighters stands beside them (b5e844: + 68 in the setting of an ambient light) and differs between room and sky */
static void sky_light(void) { static const f32 low[2] = {SPACE_LOWDEG}; u64 s[2]; if (!space_now || !light_sets(s)) return; for (int i = 0; i < 2; i++) light_at(s[i], 4)[17] = low[space_now - 1]; }
#else
#define sky_hooks()
#define sky_light()
#endif
#ifdef SKYLOG      /* test builds only: the engine's own numbers of the scenery, once in five seconds */
#ifdef SPACE_FIELD
#define SHOWN space_now
#else
#define SHOWN 0
#endif
static ImportFn orig_bones, orig_part, orig_mstep, orig_tube, orig_slice; static struct { u64 x; const char *what; f32 first[64][16]; int nb; int told; } skm[24]; static int nskm;
static f32 at2(f32 y, f32 x) { f32 best = 0, b = -9; for (int i = 0; i < 3600; i++) { f32 a = i * .001745329f - 3.14159265f, d = m_sin(a) * y + m_sin(a + 1.5707963f) * x; if (d > b) b = d, best = a; } return best * 57.29578f; }
/* part: 0 a model stepped by 870530 (the model at + 48), 1 by 887cbc (at + 72), 2 only seen where its bones are placed, 876e38 (the model itself) */
static void step_log(u64 x, int part) { if (!running || !here_() || !the_boss) return; int k = 0; while (k < nskm && skm[k].x != x + (part == 2 ? 0 : part ? 72 : 48)) k++; u64 g = x + (part == 2 ? 0 : part ? 72 : 48);
    if (k == nskm) { if (nskm >= 24 || frames_ % 60) return; const char *w = 0; int nm = peek(g + 240) >> 16 & 0xffff; if (nm > 40) return; for (int i = 0; i < nm; i++) { u64 q = peek(peek(g + 264) + 128 * (u64)i), z = q ? peek(q + 8) : 0; if (!z || !peek(z)) continue; const char *n = (const char *)(z + 2); if (has(n, "MeatM")) w = "room's background"; else if (has(n, "AshibaM")) w = "foothold"; else if (has(n, "MirrorM")) w = "sky"; } if (!w && part == 1 && nskm < 8) w = "another part of the room"; if (!w) return; m_set(&skm[k], 0, sizeof skm[k]); skm[k].x = g; skm[k].what = w; nskm++; }
    if (frames_ % (skm[k].what[0] == 's' ? 300 : 120) || skm[k].told == frames_) return; skm[k].told = frames_; u64 mt = peek(peek(g + 248) + 32); f32 m[16]; u64 got; int said = 0;
    api->log("sky: %d %s %d: the engine's number %d, step %d\n", frames_, skm[k].what, k, m_(AT(g, 2008, f32)), part == 2 ? -1 : m_(AT(x, part ? 4148 : 4560, f32)));
    if (part == 1) api->log("sky: %d   its movement: picture %d, speed %d, bones %d, materials %d\n", frames_, m_(AT(x, 2212, f32)), m_(AT(x, 2216, f32)), AT(x, 3776, u64) != 0, AT(x, 3920, u64) != 0);
    for (int i = 0; mt && i < 64 && said < 3; i++) { if (!ReadProcessMemory((void *)-1, (void *)(mt + 64 * (u64)i), m, 64, &got)) break; if (i >= skm[k].nb) { m_cpy(skm[k].first[i], m, 64); skm[k].nb = i + 1; continue; } f32 d = 0; for (int e = 0; e < 11; e++) { f32 q = m[e] - skm[k].first[i][e]; d += q < 0 ? -q : q; } if (d < 1e-4f) continue; said++;
        api->log("sky: %d   bone %d turned to %d, size %d %d %d, at %d %d %d\n", frames_, i, m_(at2(m[1], m[0])), m_(sq(m[0] * m[0] + m[1] * m[1] + m[2] * m[2])), m_(sq(m[4] * m[4] + m[5] * m[5] + m[6] * m[6])), m_(sq(m[8] * m[8] + m[9] * m[9] + m[10] * m[10])), m_(m[12]), m_(m[13]), m_(m[14])); } }
static void mstep_(Ctx *c, void *u) { u64 x = c->x[0]; (void)u; step_log(x, 0); orig_mstep(c); }
static void part_(Ctx *c, void *u) { u64 x = c->x[0]; (void)u; step_log(x, 1); orig_part(c); }
static void bones_(Ctx *c, void *u) { u64 x = c->x[0]; (void)u; orig_bones(c); step_log(x, 2); }      /* 887cbc: the room's own models (background, land, parts) are stepped here, not by 870530 */
static void tube_(Ctx *c, void *u) { u64 o = c->x[0]; (void)u; orig_tube(c); static int n; if (n++ > 12) return; f32 v[12]; for (int k = 0; k < 4; k++) { u64 p = AT(o, 56 + 144 * k + 32, u64); for (int e = 0; e < 3; e++) v[3 * k + e] = p ? AT(p, 16 + 4 * e, f32) : -999; } u64 q = AT(o, 1064 - 144 + 32, u64);
    api->log("sky: tube light made: at %d %d %d, from %d %d %d to %d %d %d, radius %d, strength %d\n", m_(v[0]), m_(v[1]), m_(v[2]), m_(v[3]), m_(v[4]), m_(v[5]), m_(v[6]), m_(v[7]), m_(v[8]), m_(v[9]), m_(q ? AT(q, 16, f32) : -999)); }
static void slice_(Ctx *c, void *u) { f32 a = S0(c), b = *(f32 *)((u8 *)c + 256 + 16); int way = AT(c->x[0], 8, int); (void)u; orig_slice(c); (void)way; if (!running || !here_() || !the_boss || W.cam_open <= 1) return; static int at = -999, n; if (at != frames_ && frames_ % 300) return; if (at != frames_) at = frames_, n = 0; if (n++ > 3) return;
    f32 *v = (f32 *)((u8 *)c + 256); u64 k = camera_(); V3 e = eye_(), f = W.cam_front; f32 z = v[8], t = f.z ? (z - e.z) / f.z : 0;
    api->log("sky: %d (%d) shadow slice %d..%d of near %d far %d: middle %d %d %d; on his line of sight at that depth %d %d; eye %d\n", frames_, way, m_(a), m_(b), m_(AT(k, 100, f32)), m_(AT(k, 112, f32)), m_(v[0]), m_(v[4]), m_(z), m_(e.x - OX + f.x * t), m_(e.y - OY + f.y * t), m_(e.z)); }
static void sky_step(void) { sky_light(); if (frames_ % 300 == 0) api->log("sky: %d shown %d\n", frames_, SHOWN); if (frames_ < 2) nskm = 0; }
static void sky_logs(void) { if (!api->hook(G + 0x870530, mstep_, 0, &orig_mstep) || !api->hook(G + 0x887cbc, part_, 0, &orig_part) || !api->hook(G + 0x876e38, bones_, 0, &orig_bones) || !api->hook(G + 0xb5b540, tube_, 0, &orig_tube) || !api->hook(G + 0xadd69c, slice_, 0, &orig_slice)) api->log("sky: not all hooks\n"); }
#else
#define sky_step() sky_light()
#define sky_logs()
#endif
