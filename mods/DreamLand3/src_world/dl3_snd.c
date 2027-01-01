/* dl3_snd.c - plays what the original program sounds like: 48000 Hz, two channels, 800 samples each for every step of the fight, through a ring buffer into Windows' own sound output.
   dl3_sound(samples, frames) from the game's thread; a thread of its own plays. Follows Redream's volume (config\graphics.ini) and SSBU_AUDIO_MUTE; silent while nothing comes in.
   Included after dx.h; needs kernel32 only (winmm is loaded by hand). Own code. */
#ifndef DL3_SND
#define DL3_SND
#ifndef DL3_SND_INI
#define DL3_SND_INI "config\\graphics.ini"
#endif
#ifndef DL3_SND_LIBS
#define DL3_SND_LIBS
__declspec(dllimport) void *LoadLibraryA(const char *); __declspec(dllimport) void *GetProcAddress(void *, const char *); __declspec(dllimport) void *CreateThread(void *, u64, u32 (*)(void *), void *, u32, u32 *);
__declspec(dllimport) void Sleep(u32); __declspec(dllimport) u32 GetEnvironmentVariableA(const char *, char *, u32);
__declspec(dllimport) void *CreateFileA(const char *, u32, u32, void *, u32, u32, void *); __declspec(dllimport) int ReadFile(void *, void *, u32, u32 *, void *); __declspec(dllimport) int CloseHandle(void *);
#endif
#define DS_N 480                 /* 10 ms a piece */
#define DS_RING 8192             /* frames; a power of two */
#define DS_KEEP 1600             /* two steps in stock before it begins, so that a late picture is not heard */
typedef struct { char *data; u32 len, rec; u64 user; u32 flags, loops; void *next; u64 res; } DsHdr;
#pragma pack(push, 1)
typedef struct { u16 tag, ch; u32 rate, bps; u16 align, bits, extra; } DsFmt;
#pragma pack(pop)
static s16 ds_ring[DS_RING][2]; static volatile u32 ds_w, ds_r; static volatile int ds_vol = 100, ds_peak, ds_gaps, ds_over; static int (*ds_log)(const char *, ...);
static int ds_volume(void) {
    static char b[4097]; u32 n = 0; void *f = CreateFileA(DL3_SND_INI, 0x80000000u, 3, 0, 3, 0, 0); if (f == (void *)-1) return 100; if (!ReadFile(f, b, 4096, &n, 0)) n = 0; CloseHandle(f); b[n] = 0;
    for (u32 i = 0; i + 6 < n; i++) if ((!i || b[i - 1] == '\n') && b[i] == 'v' && b[i + 1] == 'o' && b[i + 2] == 'l' && b[i + 3] == 'u' && b[i + 4] == 'm' && b[i + 5] == 'e') { u32 k = i + 6; int v = 0, d = 0; while (b[k] == ' ' || b[k] == '=') k++; while (b[k] >= '0' && b[k] <= '9') v = v * 10 + b[k++] - '0', d = 1; return !d || v > 100 ? 100 : v; }
    return 100; }
static u32 ds_thread(void *u) {
    (void)u; int muted = GetEnvironmentVariableA("SSBU_AUDIO_MUTE", 0, 0) != 0; void *mm = muted ? 0 : LoadLibraryA("winmm.dll"), *dev = 0;
    u32 (*open_)(void **, u32, DsFmt *, u64, u64, u32) = mm ? GetProcAddress(mm, "waveOutOpen") : 0; u32 (*prep)(void *, DsHdr *, u32) = mm ? GetProcAddress(mm, "waveOutPrepareHeader") : 0; u32 (*write)(void *, DsHdr *, u32) = mm ? GetProcAddress(mm, "waveOutWrite") : 0;
    static s16 pcm[6][DS_N][2]; static DsHdr h[6]; DsFmt f = {1, 2, 48000, 192000, 4, 16, 0}; if (open_ && prep && write && open_(&dev, 0xffffffff, &f, 0, 0, 0)) dev = 0; if (ds_log) ds_log("dl3: sound %s\n", muted ? "muted (test run)" : dev ? "on" : "has no device");
    if (dev) for (int i = 0; i < 6; i++) { h[i].data = (char *)pcm[i]; h[i].len = sizeof pcm[i]; prep(dev, &h[i], sizeof h[i]); h[i].flags |= 1; }
    int runs = 0; s32 l = 0, r = 0; u32 t0 = GetTickCount();
    for (u32 beat = 0;; beat++) { int i = beat % 6; if (beat % 200 == 0) ds_vol = ds_volume(); if (dev) while (!(h[i].flags & 1)) Sleep(1); else while ((s32)(t0 + beat * 10 - GetTickCount()) > 0) Sleep(1);      /* without a device: as fast as one would play */
        u32 have = ds_w - ds_r; if (!runs && have >= DS_KEEP) runs = 1;
        for (int k = 0; k < DS_N; k++) { if (runs && ds_w != ds_r) { l = ds_ring[ds_r % DS_RING][0]; r = ds_ring[ds_r % DS_RING][1]; ds_r++; } else { if (runs) runs = 0, ds_gaps++; l = l * 250 / 256; r = r * 250 / 256; } /* runs dry: fades instead of a click */
            pcm[i][k][0] = (s16)(l * ds_vol / 100); pcm[i][k][1] = (s16)(r * ds_vol / 100); }
        if (dev) { h[i].flags &= ~1u; write(dev, &h[i], sizeof h[i]); } }
    return 0; }
static void dl3_sound_start(int (*log)(const char *, ...)) { static int once; if (once) return; once = 1; ds_log = log; CreateThread(0, 0, ds_thread, 0, 0, 0); }
static void dl3_sound(const s16 *pcm, int n) {
    for (int k = 0; k < n; k++) { if (ds_w - ds_r >= DS_RING - 1) { ds_over++; return; } int a = pcm[k * 2] < 0 ? -pcm[k * 2] : pcm[k * 2]; if (a > ds_peak) ds_peak = a; ds_ring[ds_w % DS_RING][0] = pcm[k * 2]; ds_ring[ds_w % DS_RING][1] = pcm[k * 2 + 1]; __asm__ volatile("" ::: "memory"); ds_w++; } }
#endif
