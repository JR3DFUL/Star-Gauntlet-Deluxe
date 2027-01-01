/* k64_snd.c - plays what the original sounds like: two channels of some 32000 samples a second, as the machine gives them out, brought to 48000 and through a ring buffer into Windows' own sound output.
   k64_heard(words, count, rate) from the machine's thread; a thread of its own plays. The machine and the sound card do not go by the same clock: the pitch follows the stock by at most two thousandths, which nobody hears, so that it neither runs dry nor over.
   Follows Redream's volume (config\\graphics.ini) and SSBU_AUDIO_MUTE; silent while nothing comes in. Own code, after mods/DreamLand3/src_world/dl3_snd.c. */
#ifndef K64_SND
#define K64_SND
#ifndef K64_SND_INI
#define K64_SND_INI "config\\graphics.ini"
#endif
#ifndef K64_SND_LIBS
#define K64_SND_LIBS
__declspec(dllimport) void *LoadLibraryA(const char *); __declspec(dllimport) void *GetProcAddress(void *, const char *); __declspec(dllimport) void *CreateThread(void *, u64, u32 (*)(void *), void *, u32, u32 *);
__declspec(dllimport) void Sleep(u32); __declspec(dllimport) u32 GetEnvironmentVariableA(const char *, char *, u32);
__declspec(dllimport) void *CreateFileA(const char *, u32, u32, void *, u32, u32, void *); __declspec(dllimport) int ReadFile(void *, void *, u32, u32 *, void *); __declspec(dllimport) int CloseHandle(void *);
#endif
#define DS_N 480                 /* 10 ms a piece */
#define DS_RING 8192             /* frames; a power of two */
#define DS_KEEP 2400             /* a step gives 1600: one and a half in stock before it begins, so that a late picture is not heard */
typedef struct { char *data; u32 len, rec; u64 user; u32 flags, loops; void *next; u64 res; } DsHdr;
#pragma pack(push, 1)
typedef struct { u16 tag, ch; u32 rate, bps; u16 align, bits, extra; } DsFmt;
#pragma pack(pop)
static s16 ds_ring[DS_RING][2]; static volatile u32 ds_w, ds_r; static volatile int ds_vol = 100, ds_peak, ds_gaps, ds_over; static int (*ds_log)(const char *, ...);
static int ds_volume(void) {
    static char b[4097]; u32 n = 0; void *f = CreateFileA(K64_SND_INI, 0x80000000u, 3, 0, 3, 0, 0); if (f == (void *)-1) return 100; if (!ReadFile(f, b, 4096, &n, 0)) n = 0; CloseHandle(f); b[n] = 0;
    for (u32 i = 0; i + 6 < n; i++) if ((!i || b[i - 1] == '\n') && b[i] == 'v' && b[i + 1] == 'o' && b[i + 2] == 'l' && b[i + 3] == 'u' && b[i + 4] == 'm' && b[i + 5] == 'e') { u32 k = i + 6; int v = 0, d = 0; while (b[k] == ' ' || b[k] == '=') k++; while (b[k] >= '0' && b[k] <= '9') v = v * 10 + b[k++] - '0', d = 1; return !d || v > 100 ? 100 : v; }
    return 100; }
#ifdef TEST_BOT      /* test only: how loud each second is that the machine gives (in), and each that goes to the sound card (out); in, with a sum over every sample, to be held against the same fight played again offline */
static struct { f64 in[2], out[2]; u32 hash; int clip; } ds_sec[1200]; static volatile u32 ds_in, ds_out;
static f32 ds_root(f64 x) { __asm__("sqrtsd %0, %0" : "+x"(x)); return (f32)x; }
#endif
static u32 ds_thread(void *u) {
    (void)u; int muted = GetEnvironmentVariableA("SSBU_AUDIO_MUTE", 0, 0) != 0; void *mm = muted ? 0 : LoadLibraryA("winmm.dll"), *dev = 0;
    u32 (*open_)(void **, u32, DsFmt *, u64, u64, u32) = mm ? GetProcAddress(mm, "waveOutOpen") : 0; u32 (*prep)(void *, DsHdr *, u32) = mm ? GetProcAddress(mm, "waveOutPrepareHeader") : 0; u32 (*write)(void *, DsHdr *, u32) = mm ? GetProcAddress(mm, "waveOutWrite") : 0;
    static s16 pcm[6][DS_N][2]; static DsHdr h[6]; DsFmt f = {1, 2, 48000, 192000, 4, 16, 0}; if (open_ && prep && write && open_(&dev, 0xffffffff, &f, 0, 0, 0)) dev = 0; if (ds_log) ds_log("k64: sound %s\n", muted ? "muted (test run)" : dev ? "on" : "has no device");
    if (dev) for (int i = 0; i < 6; i++) { h[i].data = (char *)pcm[i]; h[i].len = sizeof pcm[i]; prep(dev, &h[i], sizeof h[i]); h[i].flags |= 1; }
    int runs = 0; s32 l = 0, r = 0; u32 t0 = GetTickCount();
    for (u32 beat = 0;; beat++) { int i = beat % 6; if (beat % 200 == 0) ds_vol = ds_volume(); if (dev) while (!(h[i].flags & 1)) Sleep(1); else while ((s32)(t0 + beat * 10 - GetTickCount()) > 0) Sleep(1);      /* without a device: as fast as one would play */
        u32 have = ds_w - ds_r; if (!runs && have >= DS_KEEP) runs = 1;
        for (int k = 0; k < DS_N; k++) { if (runs && ds_w != ds_r) { l = ds_ring[ds_r % DS_RING][0]; r = ds_ring[ds_r % DS_RING][1]; ds_r++; } else { if (runs) runs = 0, ds_gaps++; l = l * 250 / 256; r = r * 250 / 256; } /* runs dry: fades instead of a click */
            pcm[i][k][0] = (s16)(l * ds_vol / 100); pcm[i][k][1] = (s16)(r * ds_vol / 100);
#ifdef TEST_BOT
            if (runs) { u32 z = ds_out++ / 48000; if (z < 1200) ds_sec[z].out[0] += (f64)l * l, ds_sec[z].out[1] += (f64)r * r, ds_sec[z].clip += l > 32766 || l < -32767 || r > 32766 || r < -32767; }
#endif
        }
        if (dev) { h[i].flags &= ~1u; write(dev, &h[i], sizeof h[i]); } }
    return 0; }
static void k64_sound_start(int (*log)(const char *, ...)) { static int once; if (once) return; once = 1; ds_log = log; CreateThread(0, 0, ds_thread, 0, 0, 0); }
static void k64_heard(const u32 *w, int n, u32 rate) {      /* between four samples each time, on a smooth line through them */
    static f32 p[4][2], at, slow; if (!rate) return; s32 over = (s32)(ds_w - ds_r) - DS_KEEP; f32 more = (f32)over / DS_KEEP * .002f; more = more > .002f ? .002f : more < -.002f ? -.002f : more; slow += (more - slow) / 40; const f32 go = (f32)rate / 48000 * (1 + slow);
    for (int k = 0; k < n; k++) { for (int i = 0; i < 3; i++) p[i][0] = p[i + 1][0], p[i][1] = p[i + 1][1]; p[3][0] = (f32)(s16)(w[k] >> 16); p[3][1] = (f32)(s16)w[k];
#ifdef TEST_BOT
        { u32 z = ds_in++ / rate; if (z < 1200) ds_sec[z].in[0] += (f64)p[3][0] * p[3][0], ds_sec[z].in[1] += (f64)p[3][1] * p[3][1], ds_sec[z].hash = (ds_sec[z].hash ^ w[k]) * 16777619u; }
#endif

        for (; at < 1; at += go) { if (ds_w - ds_r >= DS_RING - 1) { ds_over++; continue; } for (int c = 0; c < 2; c++) { const f32 a = p[0][c], b = p[1][c], d = p[2][c], e = p[3][c]; f32 v = b + .5f * at * (d - a + at * (2 * a - 5 * b + 4 * d - e + at * (3 * (b - d) + e - a))); s16 x = (s16)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); int q = x < 0 ? -x : x; if (q > ds_peak) ds_peak = q; ds_ring[ds_w % DS_RING][c] = x; } __asm__ volatile("" ::: "memory"); ds_w++; }
        at -= 1; } }
#endif
