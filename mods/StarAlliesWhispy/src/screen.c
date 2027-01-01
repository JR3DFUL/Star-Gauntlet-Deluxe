/* the white picture and the blur at his defeat, and how long everything stands still: counted in pictures shown, since the game itself may stand still */
__declspec(dllimport) void *LoadLibraryA(const char *); __declspec(dllimport) void *GetProcAddress(void *, const char *);
#include "blur_curve.h"      /* Star Allies: gfx/Step/Rendering/RadialBlur, material animation BossDead */
extern int sa_blur_kind, sa_blur_end, sa_blur_from, beats_; static int beat_was, blur_at; static ImportFn orig_beat; static void beat_(Ctx *c, void *u) { (void)u; beats_++; orig_beat(c); }
#define drawn_ beats_
static int stop_end, blur_f; static int white_at; static u64 white_t; static f32 white, white_down, blur_uv[2]; static u64 comp_(void) { return AT(the_boss, 0, u64); }
static void white_set(f32 a) { u64 s = AT(comp_(), 512, u64); AT(s, 4296, f32) = AT(s, 4300, f32) = AT(s, 4304, f32) = 1; AT(s, 4308, f32) = a; AT(s, 4332, u8) = a > 0; if (a > 0) AT(s, 4335, u8) = 0; }
static void blur_set(f32 dist) { u64 rb = AT(comp_(), 568, u64), h = AT(AT(rb, 0, u64), 64, u64), g = AT(h, 224, u64); AT(g, 3136, f32) = blur_uv[0]; AT(g, 3140, f32) = blur_uv[1]; AT(g, 3144, f32) = dist; AT(g, 3148, f32) = 0; AT(g, 3152, f32) = dist > 0; AT(g, 3156, f32) = 0; AT(rb, 68, u8) = AT(h, 232, u8) = dist > 0; }
/* the list of the picture is asked for several times in one picture: counted once, by the clock (8 ms) */
#ifdef MEASURE
static void measure_(u64 now, u64 rate);
#endif
static void screen_frame(void) {
    static u64 rate, last; u64 now; static int (*clock)(u64 *); if (!rate) { void *k = LoadLibraryA("kernel32.dll"); clock = (int (*)(u64 *))GetProcAddress(k, "QueryPerformanceCounter"); ((int (*)(u64 *))GetProcAddress(k, "QueryPerformanceFrequency"))(&rate); } clock(&now); if ((now - last) * 125 < rate) return; last = now;
    int made_ = beats_ - beat_was; beat_was = beats_; if (made_ < 0) made_ = 0;      /* steps since the picture before */
#ifdef MEASURE
    measure_(now, rate);
#endif
#ifdef RB_ALT
    { extern int rb_pic; rb_pic = drawn_; }
#endif
    if (white > 0) { white -= white_down * made_; if (white < 0.001f) white = 0; white_set(white); if (!white) api->log("star: %d white picture gone after %d pictures, %d ms\n", frames_, drawn_ - white_at, (int)((now - white_t) * 1000 / rate)); else if (!white_t) white_t = now; }
    if (blur_f) { blur_f = beats_ - blur_at + 2; int on = blur_f <= BLURS[sa_blur_kind].n; f32 k = 1; if (sa_blur_end >= 0) { int gone_ = beats_ - sa_blur_from; if (gone_ >= sa_blur_end) on = 0; else k = 1 - (f32)gone_ / sa_blur_end; } blur_set(on ? BLURS[sa_blur_kind].dist[blur_f - 1] * k : 0); if (!on) { blur_f = 0; api->log("star: %d blur over\n", frames_); } }
}
/* the plate of the ability of Deluxe (its manager + 512: colour + 4296, on + 4332, at once + 4334, group + 20, its own + 16) shows what fade.c says; what it was before is put back after it */
extern f32 fade_out[4]; extern int fade_kind; static int dx_group(int sa); static int fade_was = -1; static f32 fade_own[4];
static void fade_show(void) { u64 s = AT(comp_(), 512, u64); if (!s) return; if (fade_kind < 0) { if (fade_was >= 0) { m_cpy((void *)(s + 4296), fade_own, 16); AT(s, 4332, u8) = AT(s, 4334, u8) = 0; AT(s, 20, int) = AT(s, 16, int); fade_was = -1; } return; }
    if (fade_was < 0) { m_cpy(fade_own, (void *)(s + 4296), 16); api->log("star: %d a plate of colour, kind %d, %d %d %d strength %d, Deluxe's group %d, %d away\n", frames_, fade_kind, m_(fade_out[0]), m_(fade_out[1]), m_(fade_out[2]), m_(fade_out[3]), AT(s, 16, int), m_(AT(s, 4336, f32))); }
    m_cpy((void *)(s + 4296), fade_out, 16); AT(s, 4332, u8) = AT(s, 4334, u8) = 1; AT(s, 4335, u8) = 0; AT(s, 20, int) = fade_kind == 1 ? dx_group(8) : fade_kind == 2 || fade_kind == 3 ? dx_group(1) : dx_group(14); fade_was = fade_kind; }
static void screen_start(Ctx *c) {
    if (W.white > 0) { white = W.white; white_down = W.white_down; W.white = 0; white_at = drawn_; white_t = 0; white_set(white); api->log("star: %d white picture %d\n", frames_, m_(white)); }
    if (W.blur || blur_f) { int first = W.blur != 0; W.blur = 0; static f32 off[2]; static V3 at; at = (V3){W.blur_at.x - OX, W.blur_at.y - OY, W.blur_at.z}; u64 rb = AT(comp_(), 568, u64); call(c, F_BLUR, 6, (u64[]){rb, P(&at), 0, 0, 0, P(off)}); blur_uv[0] = AT(rb, 72, f32); blur_uv[1] = AT(rb, 76, f32); if (first) blur_f = 1, blur_at = beats_, api->log("star: %d blur around %d %d\n", frames_, m_(blur_uv[0]), m_(blur_uv[1])); }
    if (white <= 0) fade_show();
}
static void screen_reset(void) { fade_was = -1; white = 0; blur_f = 0; beat_was = beats_; stop_end = 0; }
