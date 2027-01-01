/* wipe.c : the star that closes the picture round the ship when it is lost (Star Allies: TwinkleShip.StateDead asks 145 steps after its beginning for Info.Wipe.startOutRot with the ship's place; the scene is left at 245).
   The original's own plate (gfx Resident/SceneSwitchSfx/StageWipe) with its own shader (tools/wipe_model.py), drawn over the finished picture and its interface (sa 169b4c), under Deluxe's own curtain, which is drawn at the
   same place (dx 9108c4) and takes over when the room is left. data/wipe.bin has the numbers of its three animations and of its settings file, taken from the original: WipeOut 41 x 7 (its star's strength, three times turn
   and size), Bg 121 x 2 (time and turn of the dots), ColorArena 4 x 3, and the speed of the dots: at the beginning, afterwards, how fast it goes from one to the other (a hundredth of it a step).
   Included by star_whispy.c behind halfpic.c. The natives are in fade.c's place (wipe_nat.c) */
static struct { u64 loc, model; u64 ref[13][3]; int n, at, told; f32 p, speed; } wp; static const f32 *wp_file; static u64 wp_scene; static ImportFn orig_curtain;
#define WP_MODEL "Resident/SceneSwitchSfx/StageWipe"
static const struct { const char *name; int n; } wp_par[13] = {{"Star_Alpha", 1}, {"StarA_UvRotDeg", 1}, {"StarA_UvScale", 1}, {"StarB_UvRotDeg", 1}, {"StarB_UvScale", 1}, {"StarMask_UvRotDeg", 1}, {"StarMask_UvScale", 1}, {"AnimTime", 1}, {"ScreenRotateDeg", 1}, {"BackColor", 3}, {"DotColor0", 3}, {"StarA_Color", 3}, {"StarB_Color", 3}};
static u64 wp_uv[3];
static void wipe_free(void) { m_set(&wp, 0, sizeof wp); wp_scene = 0; }
static void wipe_ahead(Ctx *c) { wipe_free(); if (!sa_file(WP_MODEL)) return; int n = 0; if (!wp_file) { wp_file = (const f32 *)mod_read("data\\wipe.bin", &n); if (n != 4 * (287 + 242 + 12 + 3)) wp_file = 0; } u64 f = file_of(c, the_boss, "StarAllies/" WP_MODEL); if (!f || !wp_file) { broken(WP_MODEL); return; }
    wp.model = hmake(c, f, "TopL", &wp.loc); if (!wp.model) { broken(WP_MODEL); return; } static u64 out[3], mat[2]; static char pn[32]; u64 g = wp.model + 48; mat[0] = g; mat[1] = AT(g, 264, u64); int miss = 0;
    for (int i = 0; i < 14; i++) { cp(pn, i < 13 ? wp_par[i].name : "UvOffsetNoKey", 32); out[0] = out[1] = out[2] = 0; plain(c, F_FINDCOL, P(out), P(mat), P(pn)); miss += !out[0] || !out[1]; for (int k = 0; k < 3; k++) (i < 13 ? wp.ref[i] : wp_uv)[k] = out[k]; }
    wp.n = miss ? 0 : 13; api->log("wipe: the star that closes the picture is ready, %d of its numbers not found\n", miss); if (miss) broken(WP_MODEL); }
/* one step of it: the star's 40, and the dots, which begin fast (169b4c) */
static void wipe_step(void) { if (!sa_wipe.on || !wp.n) { wp.at = -1; return; } if (wp.at < 0) { wp.at = 0; wp.p = 0; wp.speed = wp_file[541]; } else { wp.at++; wp.speed += (wp_file[542] - wp.speed) * wp_file[543]; wp.p += wp.speed; } }
static void wipe_pose(Ctx *c) { if (!wp.n || wp.at < 0) return; const f32 *w = wp_file, *b = w + 287, *q = b + 242; int i = wp.at > 40 ? 40 : wp.at; for (int k = 0; k < 7; k++) set_number(wp.ref[k], w[7 * i + k]);
    f32 t = wp.p / 100; int turns = (int)t; f32 fr = (t - turns) * 120; int j = (int)fr; if (j > 119) j = 119; for (int k = 0; k < 2; k++) set_number(wp.ref[7 + k], b[2 * j + k] + (b[2 * j + 2 + k] - b[2 * j + k]) * (fr - j)); int s = turns & 1;
    set_some(wp.ref[9], q + (s ? 3 : 0), 3); set_some(wp.ref[10], q + (s ? 0 : 3), 3); set_some(wp.ref[11], q + 6, 3); set_some(wp.ref[12], q + 9, 3);
    V3 x[3], e = cam_axes(x); f32 *l = &AT(wp.loc, 32, f32); l[3] = l[0]; l[4] = l[1]; l[5] = l[2]; l[0] = e.x - 10 * x[2].x - OX; l[1] = e.y - 10 * x[2].y - OY; l[2] = e.z - 10 * x[2].z; call(c, F_WORLD, 1, (u64[]){wp.model}); }
static u8 wp_ring[8 * 0x800 + 256], wp_sc[6016], wp_cam[1504], wp_ctx[160];
static void wipe_draw(Ctx *c) { u64 req = c->x[1], cmd = req ? AT(req, 8, u64) : 0; if (wp.at < 0 || !wp.n || room_gone || !running || !wp_scene || !cmd) return; static int turn; f32 *v = (f32 *)(((P(wp_ring) + 255) & ~255ull) + 0x800 * (u64)(turn++ & 7));
    u64 s = wp_scene, cs = AT(s, 16, u64); int size = AT(cs, 552, int); if (size > 0x700) size = 0x700; const f32 *o = AT(cs, 1472, f32 *); m_cpy(v, o, size);
    /* where the ship was, in the picture as the camera shows it now (23a40c); 1 = the whole width or height, no further out than the picture's edge */
    f32 w[4] = {sa_wipe.at.x - OX, sa_wipe.at.y - OY, sa_wipe.at.z, 1}, e[4] = {0, 0, 0, 1}, k[4]; for (int i = 0; i < 3; i++) e[i] = o[16 + 4 * i] * w[0] + o[17 + 4 * i] * w[1] + o[18 + 4 * i] * w[2] + o[19 + 4 * i]; for (int i = 0; i < 4; i++) k[i] = o[4 * i] * e[0] + o[4 * i + 1] * e[1] + o[4 * i + 2] * e[2] + o[4 * i + 3];
    f32 uv[2]; for (int i = 0; i < 2; i++) { uv[i] = k[3] ? .5f * k[i] / k[3] : 0; if (uv[i] < -.5f) uv[i] = -.5f; if (uv[i] > .5f) uv[i] = .5f; } set_some(wp_uv, uv, 2);
    /* a view that has the plate (1920 x 1180) lying over the whole picture: its shader takes the place in the picture from there */
    for (int i = 0; i < 28; i++) v[i] = 0; v[0] = 1 / 940.f; v[5] = 1 / 560.f; v[11] = .5f; v[15] = 1; f32 *l = &AT(wp.loc, 32, f32); v[16] = v[21] = v[26] = 1; v[19] = -l[0]; v[23] = -l[1]; v[27] = -l[2];
    m_cpy(wp_sc, (void *)s, 6016); m_cpy(wp_cam, (void *)cs, 1504); AT(P(wp_cam), 1472, u64) = P(v); AT(P(wp_sc), 16, u64) = P(wp_cam); m_set(wp_ctx, 0, sizeof wp_ctx); u64 t = P(wp_ctx); AT(t, 0, u64) = P(wp_sc); AT(t, 16, u64) = AT(t, 32, u64) = cmd; AT(t, 128, int) = -1;
    hcall(c, HF_MODEL, wp.model + 48, t, 0); if (wp.told++ % 20 == 0 && wp.told < 200) api->log("wipe: %d step %d, round %d %d of the picture, the star %d, dots at %d speed %d\n", frames_, wp.at, m_(uv[0]), m_(uv[1]), m_(wp_file[7 * (wp.at > 40 ? 40 : wp.at) + 6]), m_(wp.p), m_(wp.speed)); }
static void curtain_(Ctx *c, void *u) { (void)u; wipe_draw(c); orig_curtain(c); }
static void wipe_hooks(void) { if (!api->hook(G + 0x9108c4, curtain_, 0, &orig_curtain)) api->log("wipe: Deluxe's curtain was not found\n"); }
