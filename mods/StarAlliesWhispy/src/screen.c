/* the white picture and the blur at his defeat, and how long everything stands still: counted in pictures shown, since the game itself may stand still */
__declspec(dllimport) void *LoadLibraryA(const char *); __declspec(dllimport) void *GetProcAddress(void *, const char *);
#include "blur_curve.h"      /* Star Allies: gfx/Step/Rendering/RadialBlur, material animation BossDead */
static int drawn_, stop_end, blur_f; static int white_at; static u64 white_t; static f32 white, white_down, blur_uv[2]; static u64 comp_(void) { return AT(the_boss, 0, u64); }
static void white_set(f32 a) { u64 s = AT(comp_(), 512, u64); AT(s, 4296, f32) = AT(s, 4300, f32) = AT(s, 4304, f32) = 1; AT(s, 4308, f32) = a; AT(s, 4332, u8) = a > 0; if (a > 0) AT(s, 4335, u8) = 0; }
static void blur_set(f32 dist) { u64 rb = AT(comp_(), 568, u64), h = AT(AT(rb, 0, u64), 64, u64), g = AT(h, 224, u64); AT(g, 3136, f32) = blur_uv[0]; AT(g, 3140, f32) = blur_uv[1]; AT(g, 3144, f32) = dist; AT(g, 3148, f32) = 0; AT(g, 3152, f32) = dist > 0; AT(g, 3156, f32) = 0; AT(rb, 68, u8) = AT(h, 232, u8) = dist > 0; }
/* the list of the picture is asked for several times in one picture: counted once, by the clock (8 ms) */
#ifdef MEASURE
static void measure_(u64 now, u64 rate);
#endif
static void screen_frame(void) {
    static u64 rate, last; u64 now; static int (*clock)(u64 *); if (!rate) { void *k = LoadLibraryA("kernel32.dll"); clock = (int (*)(u64 *))GetProcAddress(k, "QueryPerformanceCounter"); ((int (*)(u64 *))GetProcAddress(k, "QueryPerformanceFrequency"))(&rate); } clock(&now); if ((now - last) * 125 < rate) return; last = now;
    drawn_++;
#ifdef MEASURE
    measure_(now, rate);
#endif
#ifdef RB_ALT
    { extern int rb_pic; rb_pic = drawn_; }
#endif
    if (white > 0) { white -= white_down; if (white < 0.001f) white = 0; white_set(white); if (!white) api->log("star: %d white picture gone after %d pictures, %d ms\n", frames_, drawn_ - white_at, (int)((now - white_t) * 1000 / rate)); else if (drawn_ - white_at == 1) white_t = now; }
    if (blur_f) { blur_f++; int on = blur_f <= BLUR_N; blur_set(on ? blur_curve[blur_f - 1] : 0); if (!on) { blur_f = 0; api->log("star: %d blur over\n", frames_); } }
}
static void screen_start(Ctx *c) {
    if (W.white > 0) { white = W.white; white_down = W.white_down; W.white = 0; white_at = drawn_; white_set(white); api->log("star: %d white picture %d\n", frames_, m_(white)); }
    if (W.blur) { W.blur = 0; static f32 off[2]; static V3 at; at = (V3){W.blur_at.x - OX, W.blur_at.y - OY, W.blur_at.z}; u64 rb = AT(comp_(), 568, u64); call(c, F_BLUR, 6, (u64[]){rb, P(&at), 0, 0, 0, P(off)}); blur_uv[0] = AT(rb, 72, f32); blur_uv[1] = AT(rb, 76, f32); blur_f = 1; api->log("star: %d blur around %d %d\n", frames_, m_(blur_uv[0]), m_(blur_uv[1])); }
}
static void screen_reset(void) { white = 0; blur_f = 0; drawn_ = stop_end = 0; }
