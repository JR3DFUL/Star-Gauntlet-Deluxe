/* depth.c : Star Allies' depth blur of the arena. Deluxe's program still holds the same blur (PostEffect.DepthOfField) but its Step scene never uses it: it is made here once and
   drawn where Star Allies draws it, after everything see-through and before the bloom.
   Star Allies has two kinds (the room file: @Dof, DofKind). Kind 2 (DofGather.cndbin, sa 2502d0): focus = distance of the camera + FocusPlaneOffset, sharp up to FarStartLength behind
   the focus, then blurred more and more over FarWidth up to rate 1. Kind 1 (Dof.cndbin, sa 25017c): from DofMinDepth behind the play plane to DofMaxDepth behind it.
   The numbers of a room stand in its boss header: DOF_GATHER offset, start, width or DOF_PLANE from, to; without one: "Default". Not here: what kind 2 blurs in front of the focus and the colour kind 1 lays over (DofBleedColor). */
#ifndef DOF_GATHER
#define DOF_GATHER -5, 22, 300
#endif
static void half_paint(Ctx *c); static ImportFn o_dof, o_dofnew, o_tone; static u64 dof; static int dof_log;
static f32 m_root(f32 v) { f32 r = v > 1 ? v : 1; for (int i = 0; i < 20; i++) r = .5f * (r + v / r); return r; }
static void dof_make(Ctx *c) {
    if (dof || !o_dofnew) return; u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; u64 a[] = {G + 0x1632668, 1920, 1080, 1920, 1080, 0}; for (int i = 0; i < 6; i++) argb[2 + i] = a[i];
    argb[1] = 0; fakef.args = argb + 2; c->x[0] = (u64)&fakep; o_dofnew(c); dof = argb[1]; for (int i = 0; i < 31; i++) c->x[i] = keep[i]; api->log("depth: blur made %d, size %d %d\n", dof != 0, dof ? AT(dof, 0, int) : 0, dof ? AT(dof, 4, int) : 0);
}
/* nobody else gives it back, nor its pictures of the whole size of the screen (made.c) */
static void dof_free(Ctx *c) { u64 d = dof; dof = 0; if (d) call(c, F_DOF_END, 1, (u64[]){d}); }
static void dof_draw(Ctx *c) {
    u64 r = c->x[19], cmd = c->x[1], pic = c->x[2]; if (!running || !dof || !sa_blur || c->x[30] != G + 0xb1ce14) return; u64 deep = AT(r, 16, u64), dof_cam = AT(AT(AT(r, 0, u64), 88, u64), 12264, u64); if (!deep || !pic || !dof_cam) return;      /* the room's drawing: +8 the picture, +16 the depths (as its own shade effect reads them) */
    f32 *m = &AT(dof, 11752, f32), *p = &AT(dof_cam, 0, f32); extern f32 sa_focus_z; f32 far = cam_far(), k = far > 1 ? (far - sa_focus_z) / far : 1; if (k > 0) far *= k;      /* the eye of view_ (star_whispy.c) */
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) m[4 * i + j] = p[4 * j + i];
    /* the blur counts what lies ahead of the camera as negative (measured: a range of 0 to -1 blurs everything, 0 to 1 nothing) */
#ifdef DOF_PLANE
    static const f32 plane[2] = {DOF_PLANE}; f32 z = AT(dof_cam, 272, f32), from = z + plane[0], to = z + plane[1];
#else
    static const f32 gather[3] = {DOF_GATHER}; f32 from = far + gather[0] + gather[1], to = from + gather[2];
#endif
    AT(dof, 11816, f32) = -from; AT(dof, 11820, f32) = -to; AT(dof, 11824, f32) = 1; if (dof_log++ % 600 == 0) api->log("depth: blur from %d to %d, camera %d away, near %d far %d\n", m_(from), m_(to), m_(far), m_(AT(dof_cam, 224, f32)), m_(AT(dof_cam, 228, f32)));
#ifdef DOF_CYCLE
    { static int n, was = -1; int k = n++ / 40 % 2; if (k != was) api->log("depth: blur %d\n", k); was = k; if (!k) return; }
#endif
#ifndef DOF_OFF
    u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = dof; c->x[1] = cmd; c->x[2] = c->x[3] = pic; c->x[4] = deep; o_dof(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i];
#endif
}
static void tone_in(Ctx *c, void *u) {
    half_paint(c); dof_draw(c); o_tone(c);
}
static void depth_hooks(void) { api->log("depth: hooks %d %d %d\n", api->hook(G + 0x901f0c, pass_on, &o_dof, &o_dof), api->hook(G + 0x6eb61c, pass_on, &o_dofnew, &o_dofnew), api->hook(G + 0x90454c, tone_in, 0, &o_tone)); }
