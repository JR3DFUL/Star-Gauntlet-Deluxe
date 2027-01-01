/* pix.c - see pix.h. The pictures become faces (pix_mesh.h) in the vertex memory of empty models that tools/dx_carrier.py made ("carriers"); the game draws those
   like any model of its own: lit, shadowed, hidden behind things. Each model holds the picture two or three times: written is only into a copy that has not been
   shown for a while, so nothing that is still being drawn changes, and a walk of three pictures is built once and then only switched. */
#include "pix.h"
#include "pix_mesh.h"
__declspec(dllimport) void *LoadLibraryA(const char *); __declspec(dllimport) void *GetProcAddress(void *, const char *);
#define PX_MAGIC 0x3158495051554144ull
static const KirbyModApi *px_api; void (*pix_frame)(Ctx *c); u64 pix_hero_shown = 1;

/* ---- the game's functions, called the way its scripts call them: a block of 8-byte arguments, the answer goes in front of it */
enum { PF_LOC, PF_RECIPE, PF_ENTRY, PF_SLOTS, PF_MODEL, PF_GETFILE, PF_WORLD, PF_N };
static const u32 pf_at[PF_N] = {0x779630, 0x779f08, 0x77a03c, 0x77a138, 0x779ae0, 0x73b600, 0x779ce8};
static ImportFn pf[PF_N]; static u64 pf_arg[16]; static struct { u64 pad[17]; u64 *args; } pf_frame; static void *pf_ptr = &pf_frame;
static void px_through(Ctx *c, void *u) { pf[(int)(u64)u](c); }
static void px_plain(Ctx *c, ImportFn f, u64 a, u64 b) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = a; c->x[1] = b; f(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }
static u64 px_call(Ctx *c, int k, int n, const u64 *a) { if (!pf[k]) return 0; for (int i = 0; i < n; i++) pf_arg[2 + i] = a[i]; pf_frame.args = pf_arg + 2; if (k != PF_GETFILE) pf_arg[1] = 0; px_plain(c, pf[k], (u64)&pf_ptr, c->x[1]); return pf_arg[1]; }
static int (*px_rpm)(void *, const void *, void *, u64, u64 *);
static u64 px_peek(u64 a) { u64 v = 0, got = 0; return a > 0xffff && px_rpm && px_rpm((void *)-1, (const void *)a, &v, 8, &got) && got == 8 ? v : 0; }      /* reads what may not be there */
__declspec(dllimport) u32 GetEnvironmentVariableA(const char *, char *, u32);
static int px_env(const char *name) { char b[8]; u32 n = GetEnvironmentVariableA(name, b, 8); return n == 1 && b[0] >= '0' && b[0] <= '9' ? b[0] - '0' : -1; }      /* one digit, -1 = not given */
static int px_want_look = -1, px_want_lit = -1, px_want_ortho = -1;
static u64 px_clock(u64 *rate) { static int (*now)(u64 *); static u64 r; if (!now) { void *k = LoadLibraryA("kernel32.dll"); now = (int (*)(u64 *))GetProcAddress(k, "QueryPerformanceCounter"); ((int (*)(u64 *))GetProcAddress(k, "QueryPerformanceFrequency"))(&r); } u64 t; now(&t); if (rate) *rate = r; return t; }

#ifdef PIX_LOG
static int px_no;
#include "dx_diag.inc"
#endif

/* ---- carriers */
#define PX_NFIG 24
#define PX_NBIG 4
#define PX_NLEV 12
#define PX_ONE (PX_NFIG + PX_NBIG + PX_NLEV)
#define PX_N (2 * PX_ONE)      /* first the flat ones (their colour is what is seen), then the lit ones */
static const char *const PX_FILES[2] = {"Step/Weapon/PixFlat/Model", "Step/Weapon/PixCarrier/Model"};
typedef struct { u64 res; PixVert *v; int cap; u64 hash; int quads, last; } PxCopy;
typedef struct { u64 loc, model; int n, now, id, used, made, bad; PxCopy copy[3]; } PxCarrier;
static PxCarrier px_car[PX_N]; static u64 px_file[2], px_comp, px_hero, px_last_hero; static int px_no, px_reset_wanted, px_made_now, px_rooms;
static PixVert px_temp[4 * 4096]; static u64 px_t0;
static void px_name(int i, char *o) { i %= PX_ONE; const char *p = i < PX_NFIG ? "Fig" : i < PX_NFIG + PX_NBIG ? "Big" : "Lev"; int k = i < PX_NFIG ? i : i < PX_NFIG + PX_NBIG ? i - PX_NFIG : i - PX_NFIG - PX_NBIG, n = 0; for (; p[n]; n++) o[n] = p[n]; if (p[0] != 'B') o[n++] = (char)('0' + k / 10); o[n++] = (char)('0' + k % 10); o[n] = 0; }
static void px_forget(void) { for (int i = 0; i < PX_N; i++) { for (unsigned k = 0; k < sizeof px_car[i]; k++) ((u8 *)&px_car[i])[k] = 0; px_car[i].id = -1; } px_file[0] = px_file[1] = 0; }
static int px_make(Ctx *c, int i) {
    PxCarrier *k = &px_car[i]; if (k->model) return 1; if (k->bad) return 0;
    int kind = i / PX_ONE; if (!px_file[kind]) { static u64 res; res = 0; pf_arg[1] = (u64)&res; px_call(c, PF_GETFILE, 3, (u64[]){DXAT(px_comp, 80, u64), (u64)PX_FILES[kind], 0}); px_file[kind] = res; if (!res) { static int n; if (n++ < 3) px_api->log("pix: %s is not there\n", PX_FILES[kind]); k->bad = 1; return 0; } px_api->log("pix: %s read\n", PX_FILES[kind]); }
    static f32 zero[3]; static u64 ref; static char name[8]; ref = px_file[kind]; px_name(i, name); u64 r = px_call(c, PF_RECIPE, 0, 0); px_call(c, PF_ENTRY, 2, (u64[]){r, (u64)name}); px_call(c, PF_SLOTS, 2, (u64[]){r, 1});
    k->loc = px_call(c, PF_LOC, 1, (u64[]){(u64)zero}); k->model = px_call(c, PF_MODEL, 3, (u64[]){r, (u64)&ref, k->loc}); if (!k->model) { k->bad = 1; return 0; }
    u64 g = k->model + 48, sh = px_peek(g + 256); k->n = DXAT(g, 240, u16); if (k->n > 3) k->n = 0;
    for (int s = 0; s < k->n; s++) { u64 q = px_peek(sh + 112 * (u64)s), ra = px_peek(q + 0x40); PxCopy *p = &k->copy[s]; if (px_peek(ra + 8) != PX_MAGIC) { px_api->log("pix: %s copy %d has no mark\n", name, s); k->bad = 1; return 0; }
        p->res = q; p->v = (PixVert *)px_peek(ra + 16); p->cap = (int)px_peek(ra + 32); p->quads = 0; p->hash = 0; p->last = -9; }
    k->made = 1; k->now = -1; px_made_now++; if (i % 12 == 0) px_api->log("pix: carrier %s made, %d copies of %d faces\n", name, k->n, k->copy[0].cap); return 1;
}
/* a copy that is not shown has no faces to draw (the visibility bits of a model belong to its bones, and all copies hang on one) */
static void px_count(PxCopy *p, int quads) { u64 me = DXAT(p->res, 0x18, u64); DXAT(me, 0x2c, u32) = 6 * quads; DXAT(DXAT(me, 0, u64), 4, u32) = 6 * quads; }
static void px_show(PxCarrier *k, int s) { if (k->now != s) for (int i = 0; i < k->n; i++) px_count(&k->copy[i], i == s ? k->copy[i].quads : 0); k->now = s; k->copy[s].last = px_no; }
/* the picture into the carrier; build() is only called when no copy holds it */
static PxCopy *px_fill(PxCarrier *k, u64 hash) {
    for (int i = 0; i < k->n; i++) if (k->copy[i].hash == hash) { px_show(k, i); return 0; }
    int s = 0; for (int i = 1; i < k->n; i++) if (k->copy[i].last < k->copy[s].last) s = i; k->copy[s].hash = hash; px_show(k, s); return &k->copy[s]; }
static void px_store(PxCopy *p, const PixMesh *m) {
    int n = m->n < p->cap ? m->n : p->cap; const u32 *a = (const u32 *)m->v; u32 *b = (u32 *)p->v; for (int i = 0; i < n * 24; i++) b[i] = a[i];
    p->quads = n; px_count(p, n); pix_stats.built++; pix_stats.lost += m->lost + m->n - n; }

/* ---- the camera */
static struct { f32 *m[2]; f32 right[3], up[3], back[3], pos[3], proj[16]; int seen; } px_cam; static int px_omode, px_w_as_is; static f32 px_oheight, px_oz; static ImportFn px_orig_cam;
/* the scene's three cameras (one for each group of things: comp + 88 = the scene) */
static u64 px_camera(u64 comp, int k) { u64 l = px_peek(px_peek(comp + 88) + 18864 + 8 * k); return px_peek(l + 16); }
static f32 px_height; static void px_bounds(u64 comp); static void px_find_hero(u64 comp); static int px_view_on; static f32 px_view_x, px_view_y;
/* a projection times any number gives the same picture, but w becomes that much larger, and Deluxe's shaders take 1 / (pixel's w) for the distance to the camera (Kirby's outline picks its
   light by it: near black at 1, gone at 2000). So w is made what it is with the game's camera: the distance d of the plane that is looked at */
static void px_scale(f32 *P, f32 *I, f32 s) { if (px_w_as_is) return; for (int i = 0; i < 16; i++) P[i] *= s, I[i] /= s; }
static void px_no_perspective(u64 cam) {
    f32 *P = (f32 *)cam, *I = &DXAT(cam, 112, f32), *V = &DXAT(cam, 64, f32), *W = &DXAT(cam, 176, f32), *at = &DXAT(cam, 264, f32), n = DXAT(cam, 224, f32), f = DXAT(cam, 228, f32), aspect = DXAT(cam, 244, f32);
    f32 back = W[8] > .01f ? W[8] : 1, d = (W[11] - px_oz) / back, h = px_oheight > 0 ? px_oheight : 2 * d / P[5]; if (DXAT(cam, 232, u32) == 1 || DXAT(cam, 236, f32) < 1 || d < .1f || aspect < .1f) return; px_height = h;      /* d = how far away the plane z is, straight ahead */
    if (px_view_on) { f32 z = px_oz + d; for (int i = 0; i < 9; i++) W[i] = V[i] = i % 4 ? 0 : 1; W[9] = at[0] = px_view_x; W[10] = at[1] = px_view_y; W[11] = at[2] = z; V[9] = -px_view_x; V[10] = -px_view_y; V[11] = -z; }
    if (px_omode == 1) {
        for (int i = 0; i < 16; i++) P[i] = I[i] = 0; f32 k = 1 / (f - n); P[0] = 2 / (h * aspect); P[5] = 2 / h; P[10] = -2 * k; P[14] = -(f + n) * k; P[15] = 1; I[0] = 1 / P[0]; I[5] = 1 / P[5]; I[10] = 1 / P[10]; I[14] = -P[14] / P[10]; I[15] = 1;
        px_scale(P, I, d); DXAT(cam, 232, u32) = 1; DXAT(cam, 248, f32) = h / 2; DXAT(cam, 252, f32) = -h / 2; DXAT(cam, 256, f32) = -h * aspect / 2; DXAT(cam, 260, f32) = h * aspect / 2; return; }
    f32 far = 2000, more = far - d; for (int i = 0; i < 3; i++) W[9 + i] += W[6 + i] * more, at[i] = W[9 + i]; V[11] -= more; n += more; f += more;
    f32 p5 = 2 * far / h, k = 1 / (n - f); P[5] = p5; P[0] = p5 / aspect; P[10] = (n + f) * k; P[14] = 2 * n * f * k; for (int i = 0; i < 16; i++) I[i] = 0; I[0] = 1 / P[0]; I[5] = 1 / P[5]; I[11] = 1 / P[14]; I[14] = -1; I[15] = P[10] / P[14];
    DXAT(cam, 224, f32) = n; DXAT(cam, 228, f32) = f; DXAT(cam, 236, f32) = DXAT(cam, 240, f32) = h / far * 57.29578f; }
/* 0xb26764(component, group, k) is called for k = 0, 1, 2 right after the game has set the three cameras and before anything is made of them */
static void px_camera_set(Ctx *c, void *u) {
    u64 comp = px_peek(c->x[0]); (void)u;
    if (!(u32)c->x[2]) { u64 a = px_camera(comp, 0); 
#ifdef PIX_LOG
        dg_event("camera", 0, a);
#endif
        if (a) { if (px_omode) for (int k = 0; k < 3; k++) { u64 q = px_camera(comp, k); if (q) px_no_perspective(q); }
            f32 *W = &DXAT(a, 176, f32); for (int i = 0; i < 3; i++) px_cam.right[i] = W[i], px_cam.up[i] = W[3 + i], px_cam.back[i] = W[6 + i], px_cam.pos[i] = W[9 + i]; for (int i = 0; i < 16; i++) px_cam.proj[i] = DXAT(a, 4 * i, f32); px_cam.seen = 1; }
        px_no++; px_find_hero(comp); if (px_hero && pix_frame) pix_frame(c); if (px_hero && comp == px_comp) px_bounds(comp); }
    px_orig_cam(c); }
/* the sun's shadow is fitted to what a camera sees; the game makes that camera anew for it */
static ImportFn px_orig_sun; static void px_sun(Ctx *c, void *u) { (void)u; 
#ifdef PIX_LOG
    dg_event("sun", (u32)(c->x[30] - DXG), c->x[1]);
#endif
    if (px_omode && px_hero) px_no_perspective(c->x[1]); px_orig_sun(c); }
/* Deluxe's ambient occlusion (0x90a778, last argument bit 0 = on; off = its picture is filled with "nothing in the way") turns depth back into distance with a matrix the step makes
   itself out of the game camera's near, far and field of view (0xb1b4dc), not with the camera's real one: without perspective it sees cliffs where there are none and darkens parts of the
   picture and a rim around everything. No occlusion then */
static ImportFn px_orig_ao; static int px_ao_as_game, px_ao_calls, px_ao_on; static void px_ao(Ctx *c, void *u) { (void)u; px_ao_calls++; px_ao_on = (int)(c->x[3] & 1); if ((px_omode && px_hero && !px_ao_as_game) || px_ao_as_game < 0) c->x[3] = 0; px_orig_ao(c); }
/* the glow around bright places (0x90454c; the step has its own switch around this one call, 0xb1cd08): light places would colour the dark pixels next to them */
static ImportFn px_orig_glow; static int px_glow_as_game; static void px_glow(Ctx *c, void *u) { (void)u; if (px_omode && px_hero && !px_glow_as_game && c->x[30] == DXG + 0xb1ce14) return; px_orig_glow(c); }
static void pix_view(int on, f32 x, f32 y) { px_view_on = on; px_view_x = x; px_view_y = y; }
/* the game's own idea of what is in the picture (it keeps players and things inside): the same part, whatever its camera would like to do. As Star Allies' fight has it */
static void px_bounds(u64 comp) {
    u64 q = px_peek(comp + 144), cam = px_peek(q + 16), lock = px_peek(q + 24); if (!px_view_on || !px_omode || !cam || !lock) return; f32 h = px_height / 2, w = h * 16 / 9, x = px_view_x, y = px_view_y; if (h < .5f) return;
    for (int o = 120; o >= 16; o -= 104) { DXAT(cam, o, f32) = x - w; DXAT(cam, o + 4, f32) = y - h; DXAT(cam, o + 8, f32) = x + w; DXAT(cam, o + 12, f32) = y + h; } DXAT(lock, 32, f32) = DXAT(lock, 36, f32) = 2 * h;
    for (int o = 1816; o <= 1832; o += 16) { DXAT(lock, o, f32) = x - w; DXAT(lock, o + 4, f32) = y - h; DXAT(lock, o + 8, f32) = x + w; DXAT(lock, o + 12, f32) = y + h; } DXAT(lock, 2462, u8) = 1; DXAT(lock, 1800, u32) = DXAT(lock, 1804, u32) = DXAT(lock, 1808, u32) = 0; }
static ImportFn px_orig_lock; static void px_lock(Ctx *c, void *u) { (void)u; if (px_view_on && px_omode && px_hero && c->x[0] == px_peek(px_peek(px_comp + 144) + 24)) return; px_orig_lock(c); }
static void pix_ortho(int mode, f32 height, f32 z) { px_omode = mode && px_want_ortho >= 0 ? px_want_ortho : mode; px_oheight = height; px_oz = z; }
static int pix_screen(PixV3 p, f32 *x, f32 *y) {
    f32 d[3] = {p.x - px_cam.pos[0], p.y - px_cam.pos[1], p.z - px_cam.pos[2]}, v[3] = {0, 0, 0}; if (!px_cam.seen) return 0; for (int i = 0; i < 3; i++) v[0] += d[i] * px_cam.right[i], v[1] += d[i] * px_cam.up[i], v[2] += d[i] * px_cam.back[i];
    const f32 *P = px_cam.proj; f32 w = v[2] * P[11] + P[15]; if (w <= 0) return 0; *x = .5f + .5f * (v[0] * P[0] + P[12]) / w; *y = .5f - .5f * (v[1] * P[5] + P[13]) / w; return 1; }

/* ---- player 1: the first of the step's list of players (component + 384). Looked up once per frame in every room, and only believed when
   he names this component as his own (his first word). A new Kirby (his model's own maker, 0xf0f5b8), another component or another store of files means a new room: the old one's models are gone */
static ImportFn px_orig_new; static void pix_solid_off(void); static u64 px_boss, px_store_of;
#ifndef PX_WHO
#define PX_WHO 0      /* which player is the one it all is about: 0 the first; the module of Gooey (Dream Land 3) has 1 */
#endif
static void px_find_hero(u64 comp) {
    u64 list = px_peek(comp + 384), h = list && (int)px_peek(list + 312) > PX_WHO ? px_peek(list + 320 + 8 * PX_WHO) : 0, store = px_peek(comp + 80);
    if (!h || !store || px_peek(h) != comp || !px_peek(h + 264) || !px_peek(px_peek(h + 304) + 24)) { px_hero = 0; return; }
#ifdef PIX_LOG
    dg_event("hero", 1, h);
#endif
    if (px_reset_wanted || comp != px_comp || h != px_last_hero || store != px_store_of) { pix_solid_off(); px_boss = 0; px_forget(); px_reset_wanted = 0; px_rooms++; px_api->log("pix: a new room, frame %d\n", px_no); }
    px_comp = comp; px_hero = px_last_hero = h; px_store_of = store; }
static u64 px_body(void) { return px_hero ? px_peek(px_peek(px_hero + 304) + 24) : 0; }      /* Hero.Model: his body's model at +24, hats and weapons behind it */
static void px_new_kirby(Ctx *c, void *u) { u64 m = c->x[0]; (void)u; if (!px_hero || m == px_body() || !px_body()) pix_solid_off(), px_boss = 0, px_reset_wanted = 1, px_hero = 0; px_orig_new(c); }
static u64 pix_hero(void) { return px_hero; }
static PixV3 pix_hero_at(void) { f32 *l = px_hero ? (f32 *)(DXAT(px_hero, 264, u64) + 32) : 0; return l ? (PixV3){l[0], l[1], l[2]} : (PixV3){0, 0, 0}; }
static int pix_hero_right(void) { u64 m = px_body(), q = m ? px_peek(m + 5784) : 0; return q ? DXAT(q, 0, u8) : 1; }
static void pix_hero_put(PixV3 p) { if (!px_hero) return; f32 *l = (f32 *)(DXAT(px_hero, 264, u64) + 32); l[0] = p.x; l[1] = p.y; l[2] = p.z; u64 v = px_peek(px_hero + 280); if (v) { DXAT(v, 8, u64) = 0; DXAT(v, 16, f32) = 0; } }

/* ---- the room itself: its ground, its boss. Offsets as in Star Allies' fight (star_whispy.c) */
static int px_boss_off, px_boss_quiet, px_boss_moved; static PixV3 px_boss_at; static ImportFn px_orig_each, px_orig_move[9];
static const u32 PX_MOVES[9] = {0x7992d0, 0x79934c, 0x7993c8, 0x799444, 0x7994b4, 0x799524, 0x799594, 0x7995e8, 0x798eb8};      /* Boss.Whispy.SetNextState...: his attacks, and his calling of enemies */
static u64 px_boss_model(void) { return px_boss ? px_peek(px_peek(px_boss + 888) + 16) : 0; }
static void px_boss_step(Ctx *c, void *u) {      /* 0xab2c20: Whispy's script, once per frame */
    u64 b = px_peek(c->x[0] + 8); (void)u; px_orig_each(c); if (!b || !px_hero || px_peek(b) != px_comp) return; if (b != px_boss) px_api->log("pix: his boss is known, frame %d\n", px_no); px_boss = b; u64 cm = px_boss_model(); static u64 hid; if (cm && (px_boss_off || hid == cm)) DXAT(cm, 261, u8) = !px_boss_off, hid = px_boss_off ? cm : 0;      /* Chara.Model.setVisibility. Only who has hidden him shows him again: two modules may be at work, the fight's and that of an old Kirby */
    if (px_boss_moved) { u64 l = px_peek(b + 864); if (l) { DXAT(l, 32, f32) = px_boss_at.x; DXAT(l, 36, f32) = px_boss_at.y; } }
    if (px_boss_quiet) { u64 q = px_peek(px_comp + 408); if (q && (int)px_peek(q + 424) == 1 && DXAT(q, 1893, u8) == 1) DXAT(q, 1893, u8) = 0; } }      /* and no Helper Magolor */
static void px_boss_moves(Ctx *c, void *u) { int k = (int)(u64)u; if (px_boss_quiet && px_boss) return; px_orig_move[k](c); }
static void pix_hide_boss(int on) { px_boss_off = on; }
static void pix_boss_still(int on) { px_boss_quiet = on; }
static void pix_boss_put(int on, PixV3 at) { px_boss_moved = on; px_boss_at = at; }

/* the ground is a grid {width, height, cell[height][288]} of 10 bytes a cell, one cell = one block, cell (x, y) = the place x..x+1, y..y+1; kept twice. Reached through Kirby's own ground check */
#define PX_GW 64
#define PX_CELL(g, x, y) ((u8 *)(g) + 8 + ((y) * 288 + (x)) * 10)
static u64 px_grid[2]; static u8 px_was[2][PX_GW * PX_GW * 10], px_air[2][10], px_rock[2][10]; static int px_gw, px_gh, px_ground;
static void px_copy10(u8 *d, const u8 *s) { for (int i = 0; i < 10; i++) d[i] = s[i]; }
static int pix_solid_begin(void) {
    if (!px_hero) return 0; if (!px_ground) {
        u64 m = px_peek(px_hero + 368), a = px_peek(px_peek(px_peek(m)) + 280); if (!a) return 0; int fx = -1, fy = 0;
        for (int k = 0; k < 2; k++) { u64 g = px_peek(a + 16 + 8 * k); int w = (int)px_peek(g), h = (int)(px_peek(g) >> 32); if (g < 0x10000 || w < 4 || h < 4 || w > PX_GW || h > PX_GW || (k && (w != px_gw || h != px_gh))) { px_api->log("pix: ground list %d is %d by %d, not used\n", k, w, h); if (!k) return 0; px_grid[1] = 0; break; }
            px_grid[k] = g; px_gw = w; px_gh = h; if (!k) for (int y = 1; y < h && fx < 0; y++) for (int x = 2; x < w - 2; x++) if (*(u32 *)PX_CELL(g, x, y - 1) && !*(u32 *)PX_CELL(g, x, y)) { fx = x; fy = y; break; }
            if (fx < 0) { px_api->log("pix: no ground in this room\n"); return 0; } px_copy10(px_air[k], PX_CELL(g, fx, fy)); px_copy10(px_rock[k], PX_CELL(g, fx, fy - 1)); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) px_copy10(px_was[k] + 10 * (y * PX_GW + x), PX_CELL(g, x, y)); }
        px_ground = 1; px_api->log("pix: the room's ground is %d by %d blocks, its lowest top at %d %d\n", px_gw, px_gh, fx, fy); }
    for (int k = 0; k < 2; k++) if (px_grid[k]) for (int y = 0; y < px_gh; y++) for (int x = 0; x < px_gw; x++) px_copy10(PX_CELL(px_grid[k], x, y), px_air[k]); return 1; }
static int px_floor(f32 v) { int i = (int)v; return i - (v < i); }
static int px_shelf; static void pix_solid(f32 x0, f32 y0, f32 x1, f32 y1) { if (!px_ground) return; int a = px_floor(x0 + .5f), b = px_floor(x1 + .5f), l = px_floor(y0 + .5f), h = px_floor(y1 + .5f); for (int k = 0; k < 2; k++) if (px_grid[k]) for (int y = l < 0 ? 0 : l; y < h && y < px_gh; y++) for (int x = a < 0 ? 0 : a; x < b && x < px_gw; x++) px_copy10(PX_CELL(px_grid[k], x, y), px_rock[k]), PX_CELL(px_grid[k], x, y)[0] = px_shelf ? 39 : px_rock[k][0]; }
static void pix_shelf(f32 x0, f32 y0, f32 x1, f32 y1) { px_shelf = 1; pix_solid(x0, y0, x1, y1); px_shelf = 0; }
static void pix_solid_off(void) { if (px_ground) for (int k = 0; k < 2; k++) if (px_grid[k] && (int)px_peek(px_grid[k]) == px_gw && (int)(px_peek(px_grid[k]) >> 32) == px_gh) for (int y = 0; y < px_gh; y++) for (int x = 0; x < px_gw; x++) px_copy10(PX_CELL(px_grid[k], x, y), px_was[k] + 10 * (y * PX_GW + x)); px_ground = 0; px_grid[0] = px_grid[1] = 0; }

/* ---- drawing: every frame the game puts its models on lists. Wherever Kirby's body is put, the carriers go too */
/* what belongs to the stage is known by the place in the game that puts it on a list: scenery, land, sunbeams, the far background's planes */
static int px_stage_off; static void pix_hide_stage(int on) { px_stage_off = on; }
static int px_is_stage(u32 from) { return from == 0xb44b30 || from == 0xb44b60 || from == 0xb44bbc || from == 0xb44bf4 || from == 0xb69240 || from == 0xb4a27c || from == 0x8eb990; }
static ImportFn px_orig_add; static int px_on[PX_N], px_pass /* the hub keeps Kirby off the lists, behind all modules: another module beside this one hangs its own carriers on the same call */;
static void px_add(Ctx *c, void *u) {
    u64 g = c->x[0], list = c->x[1], m = px_body(); (void)u;
#ifdef PIX_LOG
    dg_add((u32)(c->x[30] - DXG), g, list);
#endif
    if (px_stage_off && m && px_is_stage((u32)(c->x[30] - DXG))) return;

    if (!m || g < m || g >= m + 0x20000) { px_orig_add(c); return; }
    if (g == m + 72) for (int i = 0; i < PX_N; i++) if (px_on[i] && px_car[i].model) px_plain(c, px_orig_add, px_car[i].model + 48, list);
    if (pix_hero_shown || px_pass) px_orig_add(c); }

/* ---- one frame */
static void px_put(Ctx *c, PxCarrier *k, PixV3 at, f32 scale, const f32 *right, const f32 *up, const f32 *back) {
    f32 *m = &DXAT(k->model, 4608, f32), *l = &DXAT(k->loc, 32, f32), *s = &DXAT(k->model, 4656, f32); for (int i = 0; i < 3; i++) m[i] = right[i], m[3 + i] = up[i], m[6 + i] = back[i], m[9 + i] = 0, s[i] = scale; l[3] = l[0]; l[4] = l[1]; l[5] = l[2]; l[0] = at.x; l[1] = at.y; l[2] = at.z;
    px_call(c, PF_WORLD, 1, (u64[]){k->model}); }
static Ctx *px_c;
static void pix_begin(Ctx *c) { px_c = c; px_t0 = px_clock(0); for (int i = 0; i < PX_N; i++) px_on[i] = 0; pix_stats.frames++; pix_stats.quads = pix_stats.shown = 0; px_made_now = 0; }
static u64 px_mix(u64 h, const void *p, int n) { const u8 *b = p; for (; n >= 8; n -= 8, b += 8) { h = (h ^ *(const u64 *)b) * 0x9E3779B97F4A7C15ull; h ^= h >> 29; } for (; n > 0; n--) h = (h ^ *b++) * 0x100000001B3ull; return h; }
static u16 px_565(f32 r, f32 g, f32 b) { return (u16)((int)(r * 31 + .5f) << 11 | (int)(g * 63 + .5f) << 5 | (int)(b * 31 + .5f)); }
static void px_palette(const u32 *pal, int n, int shades, PixPal o) {
#ifdef PIX_RAW      /* measuring: the palette holds places in the colour table */
    for (int d = 0; d < PIX_DIMS; d++) for (int i = 0; i < 256; i++) o[d][i] = (u16)(i < n ? pal[i] : 0); return;
#endif
    for (int d = 0; d < PIX_DIMS; d++) for (int i = 0; i < 256; i++) { u32 v = i && i < n ? pal[i] : 0; f32 k = shades ? 1 - .06f * d : 1; o[d][i] = px_565((v >> 16 & 255) / 255.f * k, (v >> 8 & 255) / 255.f * k, (v & 255) / 255.f * k); } }
/* nearer to the camera without a change on screen: everything shrinks towards the eye (without perspective: simply forward) */
static void px_front(PixV3 *a, f32 *scale, f32 d) {
    f32 *b = px_cam.back, *e = px_cam.pos; if (px_omode == 1) { a->x += b[0] * d; a->y += b[1] * d; a->z += b[2] * d; return; }
    f32 far = (e[0] - a->x) * b[0] + (e[1] - a->y) * b[1] + (e[2] - a->z) * b[2]; if (far < d + 1) return; f32 k = (far - d) / far;
    a->x = e[0] + (a->x - e[0]) * k; a->y = e[1] + (a->y - e[1]) * k; a->z = e[2] + (a->z - e[2]) * k; *scale *= k; }
static void pix_draw(int id, const PixThing *t) {
    PixThing own; if (px_want_look >= 0 || px_want_lit >= 0) { own = *t; if (px_want_look >= 0) own.look = px_want_look; if (px_want_lit >= 0) own.lit = px_want_lit; t = &own; }
    if (!t->px || t->w < 1 || t->h < 1 || t->w > PIX_MAXW || t->h > PIX_MAXH || !px_comp) return; int thick = t->thick > 0 ? (int)(t->thick + .5f) : 4; int kind = t->lit != 0, base = kind * PX_ONE; int backs = t->turn > .8f || t->turn < -.8f, key[4] = {t->w, t->h, t->look + 8 * kind + 64 * backs, thick};
    u64 hash = px_mix(t->hash ? t->hash : px_mix(px_mix(7, t->pal, 4 * t->ncol), t->px, t->w * t->h), key, 16) | 1; PxCarrier *k = 0;
    for (int i = base; i < base + PX_NFIG + PX_NBIG; i++) if (px_car[i].id == id && px_car[i].model) { k = &px_car[i]; break; }
    int have = 0; if (k) for (int i = 0; i < k->n; i++) have |= k->copy[i].hash == hash;
    if (!have) {      /* build it, and find a carrier with enough room */
        static PixPal pal; px_palette(t->pal, t->ncol, !kind, pal); PixMesh m = {px_temp, 0, 4096, 0}; pix_figure(&m, t->px, t->w, t->h, pal, t->look, thick, backs);
        if (k && k->copy[0].cap < m.n && k < px_car + base + PX_NFIG) { k->id = -1; k = 0; }
        if (!k) { int from = base + (m.n > 1024 ? PX_NFIG : 0), best = -1; for (int i = from; i < base + PX_NFIG + PX_NBIG; i++) { if (px_car[i].bad || (px_car[i].id >= 0 && px_no - px_car[i].used < 3)) continue; if (best < 0 || (px_car[i].id < 0 && px_car[best].id >= 0)) best = i; } if (best < 0) { if (t->look == PIX_LOOK_VOXEL) { PixThing slab = *t; slab.look = PIX_LOOK_EXTRUDED; int keep = px_want_look; px_want_look = -1; pix_draw(id, &slab); px_want_look = keep; } else pix_stats.lost += m.n; return; }      /* no room for so many faces: a slab instead */
            if (!px_make(px_c, best)) return; k = &px_car[best]; k->id = id; }
        PxCopy *p = px_fill(k, hash); if (p) px_store(p, &m); }
    else px_fill(k, hash);
    k->used = px_no; px_on[k - px_car] = 1; pix_stats.quads += k->copy[k->now].quads; pix_stats.shown++;
    PixV3 at = t->at; f32 scale = t->scale; if (t->front) px_front(&at, &scale, t->front);
    if (t->look == PIX_LOOK_SPRITE) { px_put(px_c, k, at, scale, px_cam.right, px_cam.up, px_cam.back); return; }
    f32 a = t->turn, q = a * a, s = a * (1 - q / 6 * (1 - q / 20 * (1 - q / 42 * (1 - q / 72 * (1 - q / 110))))), co = 1 - q / 2 * (1 - q / 12 * (1 - q / 30 * (1 - q / 56 * (1 - q / 90 * (1 - q / 132)))));
    px_put(px_c, k, at, scale, (f32[]){co, 0, -s}, (f32[]){0, 1, 0}, (f32[]){s, 0, co}); }
static void pix_level(const PixLevel *l) {
    PixLevel own; if (px_want_look >= 0 || px_want_lit >= 0) { own = *l; if (px_want_look >= 0) own.look = px_want_look; if (px_want_lit >= 0) own.lit = px_want_lit; l = &own; }
    static int16_t f[PIX_MAXW * PIX_MAXH]; int W = l->cols * 8, H = l->rows * 8, ready = 0, kind = l->lit != 0; static PixPal pal; if (!px_comp || W > PIX_MAXW || H > PIX_MAXH || W < 8 || H < 8) return; u64 base = px_mix(l->look * 1000 + l->sky + 77 + W * 4096, l->pal, 4 * l->ncol);
    /* parts of 5 x 6 cells; a part is built again when one of its cells, or one beside it, has changed */
    const int pw = W > 160 ? 48 : 40;      /* a wider picture (it scrolls) in wider parts: there are only 12 */
    for (int j = 0; j < 3; j++) for (int i = 0; i < 4; i++) {
        int x0 = pw * i, y0 = 48 * j, w = W - x0 < pw ? W - x0 : pw, h = H - y0 < 48 ? H - y0 : 48, n = kind * PX_ONE + PX_NFIG + PX_NBIG + 4 * j + i; if (w <= 0 || h <= 0 || !px_make(px_c, n)) continue; PxCarrier *k = &px_car[n];
        int ax = x0 - 8 < 0 ? 0 : x0 - 8, bx = x0 + w + 8 > W ? W : x0 + w + 8, ay = y0 - 8 < 0 ? 0 : y0 - 8, by = y0 + h + 8 > H ? H : y0 + h + 8; u64 hash = base + n; for (int y = ay; y < by; y++) hash = px_mix(hash, l->px + y * W + ax, bx - ax); for (int y = ay >> 3; y < by >> 3; y++) hash = px_mix(hash, l->up + y * l->cols + (ax >> 3), (bx - ax) >> 3); hash |= 1;
        PxCopy *p = px_fill(k, hash); if (p) { if (!ready) { px_palette(l->pal, l->ncol, !kind, pal); pix_level_field(f, l->px, l->up, W, H, l->look, l->sky); ready = 1; } PixMesh m = {px_temp, 0, 4096, 0}; pix_level_part(&m, f, l->px, pal, W, H, x0, y0, w, h); px_store(p, &m); }
        px_on[n] = 1; pix_stats.quads += k->copy[k->now].quads; pix_stats.shown++;
        px_put(px_c, k, (PixV3){l->at.x + x0 * l->scale, l->at.y - y0 * l->scale, l->at.z}, l->scale, (f32[]){1, 0, 0}, (f32[]){0, 1, 0}, (f32[]){0, 0, 1}); } }
/* two layers. The one that is seen is flat, and flat pictures only exist in the step's last drawing (after the lighting). Behind it a lit one: only lit things write the buffers with the
   surfaces' properties, the step does not empty them, and with the stage hidden nobody else fills them - later passes then colour the picture by whatever an old picture left there */
static int px_one_layer; static void pix_backdrop(u32 colour, f32 z) { static const u8 one[1] = {1}; int a = px_want_look, b = px_want_lit; px_want_look = px_want_lit = -1;
    for (int k = px_one_layer; k < 2; k++) { u32 pal[2] = {0, k ? colour : 0}; PixThing t = {one, 1, 1, pal, 2, 0, {px_cam.pos[0], px_cam.pos[1] - 100, k ? z : z - 1}, 200, 0, PIX_LOOK_SPRITE, 0, !k}; pix_draw(9998 + k, &t); }
    px_want_look = a; px_want_lit = b; }
static PixV3 pix_place(PixV3 at, f32 scale, f32 x, f32 y) { return (PixV3){at.x + x * scale, at.y - y * scale, at.z}; }
static void pix_end(Ctx *c) { u64 r, t = px_clock(&r); (void)c; pix_stats.ms = (f32)(t - px_t0) * 1000 / (f32)r; if (pix_stats.ms > pix_stats.ms_max) pix_stats.ms_max = pix_stats.ms; if (px_made_now) px_api->log("pix: frame %d, %d carriers made, %d us\n", px_no, px_made_now, (int)(pix_stats.ms * 1000)); }

static void pix_start(const KirbyModApi *a) {
    px_api = a; px_rpm = (int (*)(void *, const void *, void *, u64, u64 *))GetProcAddress(LoadLibraryA("kernel32.dll"), "ReadProcessMemory"); px_forget(); int bad = 0;
    px_want_look = px_env("PIX_LOOK"); px_want_lit = px_env("PIX_LIT"); px_want_ortho = px_env("PIX_ORTHO");
    for (int i = 0; i < PF_N; i++) bad += !a->hook(DXG + pf_at[i], px_through, (void *)(u64)i, &pf[i]);
    bad += !a->hook(DXG + 0xb26764, px_camera_set, 0, &px_orig_cam); bad += !a->hook(DXG + 0x8660a8, px_sun, 0, &px_orig_sun); bad += !a->hook(DXG + 0xf0f5b8, px_new_kirby, 0, &px_orig_new); bad += !a->hook(DXG + 0xada9b4, px_lock, 0, &px_orig_lock); bad += !a->hook(DXG + 0xab2c20, px_boss_step, 0, &px_orig_each); for (int i = 0; i < 9; i++) bad += !a->hook(DXG + PX_MOVES[i], px_boss_moves, (void *)(u64)i, &px_orig_move[i]);
    bad += !a->hook(DXG + 0x878208, px_add, 0, &px_orig_add); bad += !a->hook(DXG + 0x90a778, px_ao, 0, &px_orig_ao); bad += !a->hook(DXG + 0x90454c, px_glow, 0, &px_orig_glow);
    a->log("pix: ready, %d of the game's functions not found\n", bad); }
