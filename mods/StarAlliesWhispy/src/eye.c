/* eye.c : where the eye stands, for those who do not ask for the view. The renderer makes its camera out of the two answers of star_whispy.c (fov_, view_), and with it go the culling, the blur (depth.c) and most of the rest;
   but three places of the drawing ask Deluxe's own camera for its place (adb8c8) and take only the z: the colours of the picture (b1ccc8, b1ce84: depth + eye z against NearZ and FarZ of the room's table) and the
   range of the shadow maps (b26914: eye z less the room's ShadowMap...NearZ and FarZ). Star Allies has one eye for all of them. Included by star_whispy.c, after view_ */
/* the shadow maps' own camera (add69c: the piece of the view between two depths, for each map; asked for by ade21c) takes Deluxe's place, a direction from there to the middle of Deluxe's view at depth 0, and Deluxe's opening.
   Star Allies' (sa 1832bc) asks the one camera of the picture for all three (its + 56). In the sky the eye is up to 150 away from Deluxe's, and the shadows were made for a place nobody looks at */
static ImportFn orig_piece, orig_axes; static int in_piece; static int own_eye(u64 k) { return running && here_() && the_boss && k == camera_() && W.cam_open > 1 && W.cam_height > .1f; }
static void piece_(Ctx *c, void *u) {
    (void)u; u64 o = c->x[0]; if (!own_eye(AT(o, 16, u64))) { orig_piece(c); return; }
    u64 a = AT(o, 48, u64), b = AT(o, 56, u64), anim = AT(a, 128, u64); int set = AT(b, 768, int); f32 open = AT(b, 816, f32);      /* where it looks for the opening: a camera movement, a fixed one, else out of the view's size */
    AT(a, 128, u64) = 0; AT(b, 768, int) = 1; AT(b, 816, f32) = W.cam_open; in_piece = 1; orig_piece(c); in_piece = 0; AT(a, 128, u64) = anim; AT(b, 768, int) = set; AT(b, 816, f32) = open; }
static void axes_(Ctx *c, void *u) { (void)u; if (in_piece && c->x[30] - G == 0xadd78c) { V3 *v = (V3 *)c->x[0], f = W.cam_front, up = W.cam_up; f32 n = sq(SQ3(f)); if (n > .01f) v[0] = (V3){f.x / n, f.y / n, f.z / n}; if (!none3(up)) v[1] = up; } orig_axes(c); }
static ImportFn orig_place; static void place_(Ctx *c, void *u) {
    u64 k = c->x[0], back = c->x[30] - G; orig_place(c);
#ifdef MEASURE
    { static u64 seen[24]; static int n; int i = 0; if (running) { while (i < n && seen[i] != back) i++; if (i == n && n < 24) seen[n++] = back, api->log("eye: %d the place of the camera is asked for from %x\n", frames_, (u32)back); } }      /* test: who asks in this fight */
#endif
    if ((back == 0xadd714 || back == 0xade28c) && own_eye(k)) { V3 e = eye_(); f32 *s = &S0(c); s[0] = e.x - OX; s[4] = e.y - OY; s[8] = e.z; return; }
    if ((back != 0xb1cccc && back != 0xb1ce88 && back != 0xb26918) || !running || !here_() || !the_boss || k != camera_() || W.cam_open <= 1 || W.cam_height <= .1f) return;
    f32 *z = &S0(c) + 8, was = *z; *z = eye_().z; static int told; if (told++ % 6000 == 0) api->log("eye: %d for the picture's colours and shadow maps %d instead of %d\n", frames_, m_(*z), m_(was)); }      /* s2: the registers are 16 bytes each */
static void place_hook(void) { if (!api->hook(G + 0xadd69c, piece_, 0, &orig_piece) || !api->hook(G + 0x7cbbc8, axes_, 0, &orig_axes)) api->log("star: the shadows' own camera was not found\n"); if (!api->hook(G + 0xadb8c8, place_, 0, &orig_place)) api->log("star: the camera's place was not found\n"); }
