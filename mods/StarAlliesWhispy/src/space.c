/* space.c : the two sceneries of the last battle (Gimmick.LastBattleField.ModeCtrl): the room of the cores is the scenery that is added (addDecoExt), and while the battle is in space it is off (setIsDecoExtActive) and the
   map's own one is there: its background, its effect and its light. Included by star_whispy.c, only with SPACE_FIELD */
#ifdef SPACE_FIELD
static u64 camera_(void);
extern int deco_inside, deco_field; static int space_now;      /* what the picture shows: 0 nothing done yet, 1 the room, 2 space */
static void space_light(int zone) { u64 s[2]; if (!zones || !light_sets(s)) return; for (int i = 0; i < 6; i++) { la[i].live = 0; const f32 *t = zones + zone * 39 + (i >> 1) * 13 + (i & 1 ? 6 : 0); light_write(s[0], i, t); light_write(s[1], i, t); } }
/* the fog and the strength of the bloom stand in the light's settings, which the picture reads anew every frame (b456e4: colour, from, to, least, most at 229884) */
static void space_fog(const f32 *v) { u64 s[2]; if (!light_sets(s)) return; for (int i = 0; i < 2; i++) { for (int k = 0; k < 8; k++) AT(s[i], 229884 + 4 * k, u32) = ((const u32 *)v)[k]; AT(s[i], 229920, f32) = v[8]; } }
#include "env.c"
static f32 *space_file; extern f32 deco_fog[9], deco_bg[12]; extern int deco_shaken;
static void space_step(void) {
    u64 d = the_boss ? AT(AT(the_boss, 0, u64), 288, u64) : 0; if (!d) return; u64 im = AT(d, 352, u8) && AT(d, 344, u64) ? AT(d, 344, u64) : d + 16; int k = deco_inside ? 1 : 2;
    if (deco_field) { extern int sa_land; AT(im, 200, u8) = k == 1; AT(im, 201, u8) = k == 1 && sa_land; }      /* DecoManager.setIsDrawBg, setIsDrawLand (78eb30, 78eb50) */
    { static f32 own[2]; static u64 of; u64 k = camera_(); if (k && k != of) of = k, own[0] = AT(k, 100, f32), own[1] = AT(k, 112, f32), api->log("star: Deluxe's camera sees from %d to %d\n", m_(own[0]), m_(own[1]));      /* how near and how far it sees (b1d728) */
      if (k && deco_field) AT(k, 100, f32) = space_now == 2 && W.cam_near > 0 ? W.cam_near : own[0], AT(k, 112, f32) = space_now == 2 && W.cam_far > 1 ? W.cam_far : own[1]; }
    if (deco_field && space_file) space_fog(k == 1 ? space_file : deco_fog);
    if (deco_shaken) { deco_shaken = 0; u64 g = AT(im, 56, u64); if (g) for (int i = 0; i < 12; i++) AT(g, 14008 + 4 * i, f32) = deco_bg[i]; }      /* Bg.setModelRTMtx (78ee44) */
    env_step(); if (k == space_now || !deco_field) return; int first = !space_now; space_now = k; if (!first || k == 2) space_light(k - 1);
    if (k == 2) { static const struct { const char *set; V3 at; f32 size; } R[] = SPACE_FX; for (int i = 0; i < (int)(sizeof R / sizeof *R); i++) { FxReq *q = fx_ask(1, 0, 0, R[i].at, R[i].size); q->holder = 8; q->set = R[i].set; } } else fx_ask(3, 0, 0, (V3){0, 0, 0}, 1)->holder = 8;
    api->log("star: %d the fight is %s\n", frames_, k == 1 ? "in the room" : "in space"); }
static void space_reset(void) { env_was = -1; space_now = 0; int n = 0; if (!space_file) { space_file = (f32 *)mod_read("data\\space.bin", &n); if (n != 72) space_file = 0; } if (space_file) for (int i = 0; i < 9; i++) deco_fog[i] = space_file[9 + i]; }
static int space_room(void) { return space_now == 1; }
#else
static int space_room(void) { return 0; }
#define space_step()
#define space_reset()
#define env_ahead(c)
#define env_reset()
#define env_hooks()
#endif
