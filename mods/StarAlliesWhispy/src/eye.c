/* eye.c : where the eye stands, for those who do not ask for the view. The renderer makes its camera out of the two answers of star_whispy.c (fov_, view_), and with it go the culling, the blur (depth.c) and most of the rest;
   but three places of the drawing ask Deluxe's own camera for its place (adb8c8) and take only the z: the colours of the picture (b1ccc8, b1ce84: depth + eye z against NearZ and FarZ of the room's table) and the
   range of the shadow maps (b26914: eye z less the room's ShadowMap...NearZ and FarZ). Star Allies has one eye for all of them. Included by star_whispy.c, after view_ */
static ImportFn orig_place; static void place_(Ctx *c, void *u) {
    u64 k = c->x[0], back = c->x[30] - G; orig_place(c); if ((back != 0xb1cccc && back != 0xb1ce88 && back != 0xb26918) || !running || !here_() || !the_boss || k != camera_() || CAM_OPEN <= 1 || W.cam_height <= .1f) return;
    f32 *z = &S0(c) + 8, was = *z; *z = eye_().z; static int told; if (told++ % 6000 == 0) api->log("eye: %d for the picture's colours and shadow maps %d instead of %d\n", frames_, m_(*z), m_(was)); }      /* s2: the registers are 16 bytes each */
static void place_hook(void) { if (!api->hook(G + 0xadb8c8, place_, 0, &orig_place)) api->log("star: the camera's place was not found\n"); }
