/* depth.c : Star Allies' depth blur of the arena. Deluxe's program still holds the same blur (PostEffect.DepthOfField) but its Step scene never uses it: it is made here once and
   drawn where Star Allies draws it, after everything see-through and before the bloom.
   Star Allies' room: Dof kind 2 "GrassMedium" / "Default": focus = play plane - 5, sharp up to 22 behind the focus, then blurred more and more over 300 up to rate 1. */
static ImportFn o_dof, o_dofnew, o_tone; static u64 dof; static int dof_log;
static f32 m_root(f32 v) { f32 r = v > 1 ? v : 1; for (int i = 0; i < 20; i++) r = .5f * (r + v / r); return r; }
static void dof_make(Ctx *c) {
    if (dof || !o_dofnew) return; u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; u64 a[] = {G + 0x1632668, 1920, 1080, 1920, 1080, 0}; for (int i = 0; i < 6; i++) argb[2 + i] = a[i];
    argb[1] = 0; fakef.args = argb + 2; c->x[0] = (u64)&fakep; o_dofnew(c); dof = argb[1]; for (int i = 0; i < 31; i++) c->x[i] = keep[i]; api->log("depth: blur made %d, size %d %d\n", dof != 0, dof ? AT(dof, 0, int) : 0, dof ? AT(dof, 4, int) : 0);
}
static void dof_draw(Ctx *c) {
    u64 r = c->x[19], cmd = c->x[1], pic = c->x[2]; if (!running || !dof || !sa_blur || c->x[30] != G + 0xb1ce14) return; u64 deep = AT(r, 16, u64), dof_cam = AT(AT(AT(r, 0, u64), 88, u64), 12264, u64); if (!deep || !pic || !dof_cam) return;      /* the room's drawing: +8 the picture, +16 the depths (as its own shade effect reads them) */
    f32 *m = &AT(dof, 11752, f32), *p = &AT(dof_cam, 0, f32), dx = AT(dof_cam, 264, f32) - (W.cam_target.x - OX), dy = AT(dof_cam, 268, f32) - (W.cam_target.y - OY), dz = AT(dof_cam, 272, f32), far = m_root(dx * dx + dy * dy + dz * dz);
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) m[4 * i + j] = p[4 * j + i];
    /* the blur counts what lies ahead of the camera as negative (measured: a range of 0 to -1 blurs everything, 0 to 1 nothing) */
    AT(dof, 11816, f32) = -(far - 5 + 22); AT(dof, 11820, f32) = -(far - 5 + 22 + 300); AT(dof, 11824, f32) = 1; if (dof_log++ % 600 == 0) api->log("depth: blur from %d on, camera %d away, near %d far %d\n", m_(far + 17), m_(far), m_(AT(dof_cam, 224, f32)), m_(AT(dof_cam, 228, f32)));
#ifdef DOF_CYCLE
    { static int n, was = -1; int k = n++ / 40 % 2; if (k != was) api->log("depth: blur %d\n", k); was = k; if (!k) return; }
#endif
#ifndef DOF_OFF
    u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = dof; c->x[1] = cmd; c->x[2] = c->x[3] = pic; c->x[4] = deep; o_dof(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i];
#endif
}
static void tone_in(Ctx *c, void *u) {
    dof_draw(c); o_tone(c);
}
static void depth_hooks(void) { api->log("depth: hooks %d %d %d\n", api->hook(G + 0x901f0c, pass_on, &o_dof, &o_dof), api->hook(G + 0x6eb61c, pass_on, &o_dofnew, &o_dofnew), api->hook(G + 0x90454c, tone_in, 0, &o_tone)); }
