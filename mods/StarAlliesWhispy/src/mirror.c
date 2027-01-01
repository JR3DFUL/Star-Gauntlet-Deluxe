/* mirror.c : the sky's floor is a mirror in Star Allies (@PlaneReflection of its room, material MirrorM01): the whole scene is drawn once more, mirrored in the plane y = SPACE_MIRROR and cut off there, and where a surface
   is marked as a mirror the light step takes that picture in place of the surroundings (sa 1bb1c0; Deluxe b1b670 and the first program of its light step). Deluxe has the picture (G3d.Reflection, made with the renderer, never
   drawn into), the marked surfaces and the light step; only the drawing is missing. It is done here with Deluxe's own lists of models, before the normal picture as in Star Allies.
   The cut: Star Allies has a shader for it; the same cut is made by a near plane that lies in the mirror. No memory for a picture is needed: the two (colour, depths) are there in every Step scene. */
#if defined SPACE_FIELD && defined SPACE_MIRROR
enum { M_CAM, M_UPLOAD, M_INV, M_SIZE, M_SETUP, M_SOLID, M_CLEAR, M_FXVIEW, M_LAYER, M_FXPREP, M_XLU, M_BAR1, M_BAR2, M_N };
static const u32 m_at[M_N] = {0x865c8c, 0x866998, 0x89eb74, 0x73a980, 0x73a91c, 0xb215c0, 0xb22930, 0x8423f8, 0x832fb0, 0x84e2c4, 0x735de8, 0x505e14, 0x505e3c};
static ImportFn m_fn[M_N], orig_gbuf; static u8 m_cam[3][3 * 1504] __attribute__((aligned(16))); static int m_ready, m_drawn;
static void m_go(Ctx *c, int k, int n, const u64 *a) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; for (int i = 0; i < n; i++) c->x[i] = a[i]; m_fn[k](c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }
/* G3d.Reflection.Resize(int, int) and .SetupRender(CommandBuffer): what the game's own scripts would call; the first makes the two pictures anew in the memory they have, the second clears them and draws into them from then on */
static void m_native(Ctx *c, int k, u64 a, u64 b, u64 d) { static u64 args[3]; static struct { u64 pad[17]; u64 *args; } f; static void *fp = &f; args[0] = a; args[1] = b; args[2] = d; f.args = args; m_go(c, k, 1, (u64[]){(u64)&fp}); }
/* the camera of a scene seen in the mirror: matrices as Deluxe keeps them (columns): + 0 projection, 64 view, 112 the projection's inverse, 176 the view's inverse, 264 the eye; 866998 makes the rest and hands it to the shaders */
static void m_camera(Ctx *c, u64 mine, u64 own, f32 h) {
    m_cpy((void *)mine, (void *)own, 288); if (AT(own, 280, u64) == own) AT(mine, 280, u64) = 0; f32 *p = &AT(mine, 0, f32), *v = &AT(mine, 64, f32), *w = &AT(mine, 176, f32);
    for (int i = 0; i < 3; i++) { v[9 + i] += 2 * h * v[3 + i]; v[3 + i] = -v[3 + i]; } for (int i = 0; i < 4; i++) w[3 * i + 1] = -w[3 * i + 1]; w[10] += 2 * h; AT(mine, 268, f32) = 2 * h - AT(mine, 268, f32);
    /* the near plane in the mirror: what lies above it stays (its normal in the eye's space is the view's column of y) */
    f32 q[4], e[4] = {v[3], v[4], v[5], 0}, o[3]; for (int i = 0; i < 3; i++) o[i] = v[3 + i] * h + v[9 + i]; e[3] = -(e[0] * o[0] + e[1] * o[1] + e[2] * o[2]);
    q[0] = ((e[0] > 0) - (e[0] < 0) + p[8]) / p[0]; q[1] = ((e[1] > 0) - (e[1] < 0) + p[9]) / p[5]; q[2] = -1; q[3] = (1 + p[10]) / p[14]; f32 d = e[0] * q[0] + e[1] * q[1] + e[2] * q[2] + e[3] * q[3];
    if (d > 1e-6f || d < -1e-6f) { d = 2 / d; p[2] = e[0] * d; p[6] = e[1] * d; p[10] = e[2] * d + 1; p[14] = e[3] * d; }
    m_go(c, M_INV, 2, (u64[]){mine + 112, mine}); m_go(c, M_UPLOAD, 1, (u64[]){mine}); }
static int m_shown;      /* this picture has a mirrored one */
static u64 m_scene[3];
static void m_draw(Ctx *c) {
    u64 r = c->x[19], cmd = c->x[1], top = AT(r, 0, u64), refl = AT(r, 200, u64), S = AT(top, 88, u64); if (!refl || !S || !cmd) return;
    u64 g = peek(peek(peek(AT(G, 0x1632000 + 1224, u64) + 8) + 8) + 2760), q = peek(g + 435088); if (!q) return; u64 hand = peek(q + 16 + 8 * (u64)AT(q, 32, int)); if (!hand) return;
    if (!m_ready) { m_ready = 1; for (int i = 0; i < 9; i++) m_go(c, M_CAM, 1, (u64[]){P(m_cam[i / 3] + 1504 * (i % 3))}); }
    u64 keep[3], scene[3]; f32 h = SPACE_MIRROR - OY;
    for (int i = 0; i < 3; i++) { u64 s = scene[i] = AT(S, 18864 + 8 * i, u64), own; if (!s || !(own = AT(s, 16, u64))) return; keep[i] = own; }
    for (int i = 0; i < 3; i++) { for (int k = 1; k < 3 && k < AT(scene[i], 8, int); k++) m_cpy(m_cam[i] + 1504 * k, (void *)(keep[i] + 1504 * k), 1504); m_camera(c, P(m_cam[i]), keep[i], h); }
    for (int i = 0; i < 3; i++) m_scene[i] = scene[i];
    /* half the size of the picture both ways, as in Star Allies (sa 171f50) */
    u64 pic = AT(r, 8, u64); if (!pic) return; pic = AT(pic, 56, u64) + 488 * (u64)AT(pic, 68, int); int w = AT(refl, 72, int) / 2, t_ = AT(refl, 76, int) / 2;      /* + 72, + 76: the size it was made with, the whole screen */
    u64 col = AT(refl, 56, u64) + 488 * (u64)AT(refl, 68, int); if (AT(col, 24, int) != w || AT(col, 28, int) != t_) { m_native(c, M_SIZE, refl, (u64)w, (u64)t_); col = AT(refl, 56, u64) + 488 * (u64)AT(refl, 68, int); }
    m_native(c, M_SETUP, refl, cmd, 0);
    for (int i = 0; i < 3; i++) AT(scene[i], 16, u64) = P(m_cam[i]);
    static u64 x[18]; static int kind[3];
    /* the effects are drawn from the mirrored eye too (b1b0d0: projection, view, eye, near and far for the engine of the effects; it gets the normal eye again right after this, b1b1a0) */
    static u64 fxv[18], fx[4]; u64 fm = peek(peek(top + 112) + 312), my = P(m_cam[0]); fm = fm ? peek(fm + 16) : 0; for (int k = 0; k < 18; k++) fxv[k] = 0;
    m_cpy(fxv, (void *)my, 112); m_cpy(fxv + 14, (void *)(my + 264), 12); ((f32 *)fxv)[31] = AT(my, 224, f32); ((f32 *)fxv)[32] = AT(my, 228, f32); if (fm) { m_go(c, M_FXVIEW, 3, (u64[]){fm + 12496, 0, P(fxv)}); u64 st = AT(fm, 22536, u64); if (AT(st, 0, u32) - 1 < 2) { m_go(c, M_FXPREP, 4, (u64[]){fm + 12504, hand, 0, 0}); AT(st, 0, int) = 2; } }      /* b1b1b8: what depends on the view is made anew */
    /* What is drawn: the groups (Scn.Step.Core.GFXGroupKind) that Star Allies draws into its mirror (sa 1bbb40, 1bb5b0, 1bb9e4, 1bbc98, 1bc6e8, 1bc884): the map, the gimmicks and the four of the characters, solid and see-through, and their effects;
       not AfterPtcl (see-through and effects), WorldFade and what lies over the picture (Info ..): those it draws only for the normal picture (sa 1bd96c on).
       How: Deluxe's own calls for the normal picture: solid models (b23cb4: b215c0, kind 1), see-through ones (b25798: b22930, 3), and G3d.Group.DrawXlu for the characters, which Deluxe draws with WorldFade and Info in one call (b22930, 4, 2).
       0 as the place of the program draws a surface with all its light at once; 1 (the normal picture) would only write down what it is made of. */
    static const u8 lay[3][7] = {{1}, {5, 4, 3}, {15, 14, 13, 12, 10, 8}};      /* the scenes' groups with effects: MapFar; MapLandFore, MapLand, MapLandBack; CharaFront, CharaSpecial, Chara, CharaBack, Gimmick, SuperBackPicture */
    u64 grp = S + 18376, eff = AT(top, 112, u64) + 360, mode = peek(AT(top, 224, u64) + 16); int odd = mode ? AT(mode, 16, int) : -1, bare = odd > 14 || odd >= 0 && 6088 >> odd & 1;      /* bare: moments in which Deluxe leaves these groups out of the normal picture too (b22a08) */
    #define M_CTX(i) { for (int k = 0; k < 18; k++) x[k] = 0; x[0] = scene[i]; x[2] = x[14] = hand; x[16] = 0xffffffff; ((u8 *)x)[132] = 1; }      /* G3d.DrawContext: the scene, place 0, the list, camera 0, no nearer or farther shape, and the fronts are backs */
    #define M_FX(i, a, b, n) { fx[0] = (u64)(a) << 32; fx[1] = hand; fx[2] = b; fx[3] = P(x); for (const u8 *q_ = lay[i]; *q_; q_++) m_go(c, M_LAYER, 3, (u64[]){AT(eff, 8 * *q_, u64), P(fx), n}); }
    for (int i = 2; i >= 0; i--) { M_CTX(i) kind[0] = 1; kind[1] = i; kind[2] = 0; if (fm) { M_FX(i, 0, 1, 0xffffffff) M_FX(i, 1, 0x1000000, 4) } m_go(c, M_SOLID, 3, (u64[]){r, P(x), P(kind)}); }
    for (int i = 0; i < 3; i++) { M_CTX(i) m_go(c, M_CLEAR, 4, (u64[]){r, P(x), 3, (u64)i}); }
    for (int k = 13; k < 16 && !bare; k++) { M_CTX(2) m_native(c, M_XLU, AT(grp, 8 * k, u64), P(x), 0); }
    for (int k = 0; k < 6 && fm; k++) { int i = k % 3; M_CTX(i) if (k < 3) M_FX(i, 0, 0x1000000, 2) else { M_FX(i, 0, 0x10000, 0xffffffff) M_FX(i, 0, 0x1000000, 1) } }
    for (int i = 0; i < 3; i++) AT(scene[i], 16, u64) = keep[i];
    m_go(c, M_BAR1, 2, (u64[]){cmd, 384}); m_go(c, M_BAR2, 2, (u64[]){cmd, 32});
    m_shown = 1; m_drawn++; if (m_drawn == 1) { f32 *e = &AT(keep[0], 264, f32); api->log("mirror: %d drawn %d times, %d by %d, eye %d %d %d over the plane %d, pictures of the scenes %d %d %d, screen space instead: %d; screen %d by %d, the picture at + 8 %d by %d\n", frames_, m_drawn, AT(col, 24, int), AT(col, 28, int), m_(e[0]), m_(e[1]), m_(e[2]), m_(h), AT(scene[0], 5880, int), AT(scene[1], 5880, int), AT(scene[2], 5880, int), AT(r, 272, u8), AT(refl, 72, int), AT(refl, 76, int), AT(pic, 24, int), AT(pic, 28, int)); } }
static void gbuf_(Ctx *c, void *u) { (void)u; if (c->x[30] == G + 0xb1afb0 && running && here_() && the_boss && space_now == 2) { m_draw(c); } orig_gbuf(c); }
/* the mirror has a camera of its own and also shows what the normal one does not see; Deluxe throws such a model out before anything is drawn (871e28, x4 = 1: may be thrown out). In the sky none is */
static ImportFn orig_see; static void m_see(Ctx *c, void *u) { (void)u; if (c->x[4] & 1 && space_now == 2 && running && the_boss && m_ready) { u64 cams = AT(c->x[2], 112, u64); for (int i = 0; i < 3; i++) if (cams && cams == m_scene[i]) c->x[4] = 0; } orig_see(c); }
/* the light step over the whole picture (9010dc) has four versions of its program, and which one is asked for comes last but three on the stack (+ 24). A battle room always asks for number 3 (b1b8f0), which knows the pull into another
   dimension but not the mirror; number 0 is the one that looks into the mirrored picture. All else is the same in both (worked out for 400 surfaces: no difference without the mark of a mirror), and the numbers and pictures are laid out for number 0 anyway */
static ImportFn orig_lit; static void m_lit(Ctx *c, void *u) { (void)u; u64 k = c->x[31] + 24; if (m_shown && c->x[30] == G + 0xb1b910 && AT(k, 0, int) == 3) AT(k, 0, int) = 0; m_shown = 0; orig_lit(c); }
static void mirror_hooks(void) { int ok = 1;
    if (!api->hook(G + 0x871e28, m_see, 0, &orig_see)) api->log("star: no 871e28\n");
    ok &= api->hook(G + 0x9010dc, m_lit, 0, &orig_lit) != 0;
    for (int i = 0; i < M_N; i++) ok &= api->hook(G + m_at[i], pass_on, &m_fn[i], &m_fn[i]) != 0; if (!ok || !api->hook(G + 0x900e3c, gbuf_, 0, &orig_gbuf)) api->log("star: the mirror's drawing was not found\n"); }
#else
#define mirror_hooks()
#endif
