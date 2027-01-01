/* Star Allies' own music and sounds. Music: the original .bfstm, decoded here, with its own loop. Sounds: waves made from the original archive by render_se.py.
   Follows Redream's volume (config\graphics.ini) and SSBU_AUDIO_MUTE; silent while the game stands still. */
__declspec(dllimport) void *LoadLibraryA(const char *); __declspec(dllimport) void *GetProcAddress(void *, const char *); __declspec(dllimport) void *CreateThread(void *, u64, u32 (*)(void *), void *, u32, u32 *); __declspec(dllimport) void Sleep(u32); __declspec(dllimport) u32 GetEnvironmentVariableA(const char *, char *, u32); __declspec(dllimport) u32 GetTickCount(void);
typedef struct { char *data; u32 len, rec; u64 user; u32 flags, loops; void *next; u64 res; } WaveHdr;
#pragma pack(push, 1)
typedef struct { u16 tag, ch; u32 rate, bps; u16 align, bits, extra; } WaveFmt;
#pragma pack(pop)
/* Everything this mod reads while it runs lies in the folder "data" beside its own file (made by the setup program from the player's own games) */
static int mod_file(char *to, int size, const char *rel) {
    static char dir[400]; static volatile int state; if (!state) { static int at; void *k = LoadLibraryA("kernel32.dll"), *me = 0; int (*module)(u32, const void *, void **) = GetProcAddress(k, "GetModuleHandleExA"); u32 (*name)(void *, char *, u32) = GetProcAddress(k, "GetModuleFileNameA");
        u32 n = module && name && module(6, &at, &me) ? name(me, dir, 390) : 0; if (n >= 390) n = 0; while (n && dir[n - 1] != '\\') n--; dir[n] = 0; state = 1; }
    int q = 0; for (const char *p = dir; *p && q < size - 1;) to[q++] = *p++; for (const char *p = rel; *p && q < size - 1;) to[q++] = *p++; to[q] = 0; return dir[0] != 0; }
static u8 *mod_read(const char *rel, int *n) { char p[500]; mod_file(p, 500, rel); u8 *b = slurp(p, n); if (!b) api->log("star: cannot read %s\n", p); return b; }
#ifndef SOUND_LOOPS
#define SOUND_LOOPS {1717, 1723, 1725, 0}
#endif
static int loops_(int id) { static const int L[] = SOUND_LOOPS; for (int i = 0; L[i]; i++) if (L[i] == id) return 1; return 0; }
#define SFRAMES 480
typedef struct { int id, frames; short *pcm; int asked; } Wave; static Wave waves[192]; static volatile int nwaves;
typedef struct { volatile int on; Wave *w; int at, loop, owner; f32 g, fade; } Voice; static Voice voices[24];
typedef struct { u8 *b; int id, seen; f32 g, dg; u8 *data; int ch, loop, start, end, blocks, bsize, bsamp, lpad; short co[2][16], l1[2], l2[2]; int lps[2]; int block, at, n; f32 part; short buf[2][16384]; int y1[2], y2[2]; } Deck; static Deck deck[2], *mp = deck;      /* two pieces at once: the old one goes while the new one comes (Snd.FadeFrame) */
#define mus (*mp)
/* a piece begins where the script says (samples), comes up in fade_in frames while the old one goes in fade_out frames, after wait frames; a plain start has 0 for all of them */
static volatile int want_music = -1, now_music = -1, last_tick, quiet = 1, mus_cut, want_pos, want_in, want_out, want_wait; static volatile f32 master = 1, want_pitch = 1; static u8 *music_list; static int music_len;
static short rd16(const u8 *p) { return (short)(p[0] | p[1] << 8); } static u32 rdu32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static void block_in(int k) {
    int last = k == mus.blocks - 1, start = k * mus.bsamp, n = last ? mus.end - start : mus.bsamp; if (n > 16384) n = 16384;
    for (int c = 0; c < mus.ch; c++) { const u8 *p = mus.data + (u64)k * mus.bsize * mus.ch + c * (last ? mus.lpad : mus.bsize); int y1 = mus.y1[c], y2 = mus.y2[c], i = 0;
        while (i < n) { int h = *p++, sc = 1 << (h & 15), a = mus.co[c][(h >> 4 & 7) * 2], b = mus.co[c][(h >> 4 & 7) * 2 + 1]; for (int j = 0; j < 14 && i < n; j++) { int x = p[j >> 1]; x = j & 1 ? x & 15 : x >> 4; if (x > 7) x -= 16; int v = (x * sc * 2048 + 1024 + a * y1 + b * y2) >> 11; v = v > 32767 ? 32767 : v < -32768 ? -32768 : v; mus.buf[c][i++] = (short)v; y2 = y1; y1 = v; } p += 7; }
        mus.y1[c] = y1; mus.y2[c] = y2; }
    mus.block = k; mus.n = n;
}
static volatile int mus_pos;
static int music_path(int id, char *path) {
    int i = 0, n = music_len, vol = 0; const u8 *t = music_list; path[0] = 0;
    while (i < n) { int v = 0; while (i < n && t[i] >= '0' && t[i] <= '9') v = v * 10 + t[i++] - '0'; i++; int w = 0; while (i < n && t[i] >= '0' && t[i] <= '9') w = w * 10 + t[i++] - '0'; i++; int s = i; while (i < n && t[i] != '\r' && t[i] != '\n') i++; if (v == id) { char rel[120] = "data\\"; int k = 5; for (int q = s; q < i && k < 118; q++) rel[k++] = t[q]; rel[k] = 0; mod_file(path, 500, rel); vol = w; break; } while (i < n && (t[i] == '\r' || t[i] == '\n')) i++; }
    return vol;
}
/* the marks of a piece (Snd.BgmPlayer.readStreamSoundRegionInfo(id, "_")): the place of the mark "_00" to "_63", 0 for one that is not there (267840) */
static void music_marks(int id, int *at) {
    for (int i = 0; i < 64; i++) at[i] = 0; char path[500]; path[0] = 0; music_path(id, path); int len; u8 *b = path[0] ? slurp(path, &len) : 0; if (!b) return; u8 *info = 0, *reg = 0; int ns = rd16(b + 16);
    for (int k = 0; k < ns; k++) { u32 ty = (u16)rd16(b + 20 + 12 * k), o = rdu32(b + 24 + 12 * k); if (ty == 0x4000) info = b + o + 8; if (ty == 0x4003) reg = b + o + 0x20; }
    if (info && reg) { int n = info[rdu32(info + 4) + 3]; for (int k = 0; k < n; k++) { u8 *r = reg + 256 * k, *s = r + 0xc0; if (s[0] == '_' && s[1] >= '0' && s[1] <= '9' && s[2] >= '0' && s[2] <= '9' && !s[3]) { int m = (s[1] - '0') * 10 + s[2] - '0'; if (m < 64) at[m] = rdu32(r); } } }
    unslurp(b);
}
static int music_open(int id, int from) {
    char path[500]; int vol = music_path(id, path);
    if (!path[0]) return 0; int len; u8 *b = slurp(path, &len); if (!b) { api->log("star: no music %d\n", id); return 0; } u8 *info = 0, *dat = 0; int ns = rd16(b + 16); for (int k = 0; k < ns; k++) { u32 ty = (u16)rd16(b + 20 + 12 * k), o = rdu32(b + 24 + 12 * k); if (ty == 0x4000) info = b + o + 8; if (ty == 0x4002) dat = b + o + 8; }
    if (!info || !dat) return 0; u8 *s = info + rdu32(info + 4), *ct = info + rdu32(info + 20); if (s[0] != 2 || s[2] < 1 || s[2] > 2) { api->log("star: music %d is of another kind (%d, %d parts)\n", id, s[0], s[2]); return 0; }
    mus.b = b; mus.loop = s[1]; mus.ch = s[2]; mus.start = rdu32(s + 8); mus.end = rdu32(s + 12); mus.blocks = rdu32(s + 16); mus.bsize = rdu32(s + 20); mus.bsamp = rdu32(s + 24); mus.lpad = rdu32(s + 36); mus.data = dat + rdu32(s + 52);
    for (int c = 0; c < mus.ch; c++) { u8 *ci = ct + rdu32(ct + 4 + 8 * c + 4), *ad = ci + rdu32(ci + 4); for (int k = 0; k < 16; k++) mus.co[c][k] = rd16(ad + 2 * k); mus.y1[c] = rd16(ad + 34); mus.y2[c] = rd16(ad + 36); mus.l1[c] = rd16(ad + 40); mus.l2[c] = rd16(ad + 42); }
    mus.id = id; mus.g = vol / 127.f; mus.at = 0; mus.part = 0; if (from > 0 && from < mus.end) { int k = from / mus.bsamp; u8 *sk = 0; for (int q = 0; q < ns; q++) if ((u16)rd16(b + 20 + 12 * q) == 0x4001) sk = b + rdu32(b + 24 + 12 * q) + 8; if (sk) for (int c = 0; c < mus.ch; c++) { mus.y1[c] = rd16(sk + 4 * (k * mus.ch + c)); mus.y2[c] = rd16(sk + 4 * (k * mus.ch + c) + 2); } block_in(k); mus.at = from - k * mus.bsamp; } else block_in(0);
    api->log("star: music %d on from sample %d, %d s, again from %d s\n", id, from, mus.end / 48000, mus.start / 48000); return 1;
}
static void mix(short *o) {
    static f32 L[SFRAMES], R[SFRAMES]; for (int i = 0; i < SFRAMES; i++) L[i] = R[i] = 0;
    /* the speed of the music (setPitch): from the last one to the new one within this piece of sound; a piece that begins has the new one at once. At 1 every sample is taken as it is */
    static f32 pitch = 1; f32 to = want_pitch, was = pitch; if (!(to > 0)) to = 0; if (to > 4) to = 4; pitch = to;
    /* a new fight begins: what the last one left is off at once, the same piece starts from its beginning */
    if (mus_cut) { mus_cut = 0; now_music = -1; for (int k = 0; k < 2; k++) if (deck[k].b) { unslurp(deck[k].b); deck[k].b = 0; } }
    if (want_music != now_music && want_wait > 0) { static f32 w; w += SFRAMES * 60 / 48000.f; if (w >= want_wait) { w = 0; want_wait = 0; } }
    if (want_music != now_music && want_wait <= 0) {
        int w = want_music, in = want_in, out = want_out; if (mp->b) { mp->dg = out > 0 ? -1.f / (out * 800) : -1; }
        if (w >= 0) { mp = mp == deck ? deck + 1 : deck; if (mp->b) { unslurp(mp->b); mp->b = 0; } if (music_open(w, want_pos)) { was = to; mp->seen = 0; mp->dg = in > 0 ? 1.f / (in * 800) : 1; now_music = w; } else { mp->b = 0; now_music = want_music = -1; } } else now_music = -1;
    }
    Deck *cur = mp; for (int q = 0; q < 2; q++) { mp = deck + q; if (!mus.b) continue; static f32 level[2]; if (!mus.seen) { level[q] = 0; mus.seen = 1; }
        for (int i = 0; i < SFRAMES; i++) {
            if (mus.at >= mus.n) { int k = mus.block + 1; mus.at = 0; if (k >= mus.blocks) { if (!mus.loop) { if (mp == cur) now_music = want_music = -1; unslurp(mus.b); mus.b = 0; break; } k = mus.start / mus.bsamp; for (int c = 0; c < 2; c++) { mus.y1[c] = mus.l1[c]; mus.y2[c] = mus.l2[c]; } block_in(k); mus.at = mus.start - k * mus.bsamp; } else block_in(k); }
            level[q] += mus.dg; if (level[q] > 1) level[q] = 1; if (level[q] < 0) level[q] = 0; f32 g = mus.g * level[q]; f32 p = was + (to - was) * i / SFRAMES;
            if (p == 1 && mus.part == 0) { L[i] += mus.buf[0][mus.at] * g; R[i] += mus.buf[mus.ch - 1][mus.at] * g; mus.at++; continue; }
            for (int c = 0; c < 2; c++) { short *b = mus.buf[c ? mus.ch - 1 : 0]; f32 v = b[mus.at], w = mus.at + 1 < mus.n ? b[mus.at + 1] : v; (c ? R : L)[i] += (v + (w - v) * mus.part) * g; }
            mus.part += p; int whole = (int)mus.part; mus.at += whole; mus.part -= whole; }
        if (mus.b && mus.dg < 0 && level[q] <= 0) { unslurp(mus.b); mus.b = 0; } }
    mp = cur; if (mus.b) mus_pos = mus.block * mus.bsamp + mus.at;
    for (int v = 0; v < 24; v++) { Voice *x = &voices[v]; if (!x->on || !x->w->pcm) continue; for (int i = 0; i < SFRAMES; i++) { if (x->at >= x->w->frames) { if (x->loop) x->at = x->w->frames / 3; else { x->on = 0; break; } } if (x->fade < 1) { x->fade -= 1.f / 4800; if (x->fade <= 0) { x->on = 0; break; } } f32 g = x->g * x->fade; L[i] += x->w->pcm[2 * x->at] * g; R[i] += x->w->pcm[2 * x->at + 1] * g; x->at++; } }
    /* many effects at once: turned down smoothly instead of cut off */
    static f32 lim = 1; f32 top = 1; for (int i = 0; i < SFRAMES; i++) { f32 a = L[i] < 0 ? -L[i] : L[i], b = R[i] < 0 ? -R[i] : R[i]; if (a > top) top = a; if (b > top) top = b; }
    f32 want = top * .8f > 30000 ? 30000 / (top * .8f) : 1, from = lim; lim = want < lim ? want : lim + (want - lim) * .06f;
    for (int i = 0; i < SFRAMES; i++) for (int c = 0; c < 2; c++) { f32 g = want < from ? (i < 64 ? from + (lim - from) * i / 64 : lim) : from + (lim - from) * i / SFRAMES, v = (c ? R[i] : L[i]) * g * master * .8f; o[2 * i + c] = (short)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }
}
static void read_volume(void) { int n; char p[500]; mod_file(p, 500, "..\\..\\config\\graphics.ini"); u8 *b = slurp(p, &n); if (!b) return; for (int i = 0; i + 8 < n; i++) if ((!i || b[i - 1] == '\n') && !mcmp_(b + i, "volume", 6)) { int k = i + 6; while (k < n && (b[k] == ' ' || b[k] == '=')) k++; int v = 0, d = 0; while (k < n && b[k] >= '0' && b[k] <= '9') { v = v * 10 + b[k++] - '0'; d = 1; } master = d ? (v > 100 ? 100 : v) / 100.f : 1; } unslurp(b); }
static volatile int sound_over;      /* mod_stop: the thread below ends itself */
static u32 player(void *u) {
    int muted = GetEnvironmentVariableA("SSBU_AUDIO_MUTE", 0, 0) != 0; void *mm = muted ? 0 : LoadLibraryA("winmm.dll"); u32 (*op)(void **, u32, WaveFmt *, u64, u64, u32) = mm ? GetProcAddress(mm, "waveOutOpen") : 0; u32 (*pre)(void *, WaveHdr *, u32) = mm ? GetProcAddress(mm, "waveOutPrepareHeader") : 0; u32 (*wr)(void *, WaveHdr *, u32) = mm ? GetProcAddress(mm, "waveOutWrite") : 0;
    static short pcm[8][SFRAMES * 2]; static WaveHdr h[8]; void *dev = 0; WaveFmt f = {1, 2, 48000, 192000, 4, 16, 0}; if (op && op(&dev, 0xffffffff, &f, 0, 0, 0)) dev = 0; api->log("star: sound %s\n", muted ? "muted (test run)" : dev ? "on" : "has no device"); f32 peak = 0; int beat = 0;
    if (dev) for (int i = 0; i < 8; i++) { h[i].data = (char *)pcm[i]; h[i].len = sizeof pcm[i]; pre(dev, &h[i], sizeof h[i]); h[i].flags |= 1; }
    for (int i = 0; !sound_over; i = (i + 1) & 7) {
        if (beat++ % 200 == 0) read_volume(); for (int k = 0; k < nwaves; k++) if (waves[k].asked == 1) { waves[k].asked = 2; char p[500], r[40] = "data\\snd\\"; int q = 9, v = waves[k].id, t = 1; while (v / t > 9) t *= 10; while (t) { r[q++] = '0' + v / t % 10; t /= 10; } r[q++] = '.'; r[q++] = 'r'; r[q++] = 'a'; r[q++] = 'w'; r[q] = 0; mod_file(p, 500, r); int n = 0; short *b = (short *)slurp(p, &n); waves[k].frames = n / 4; waves[k].pcm = b; if (!b) api->log("star: no wave for sound %d\n", waves[k].id); }
        if (dev) while (!(h[i].flags & 1) && !sound_over) Sleep(1); else Sleep(10); if (sound_over) break;
        if ((int)(GetTickCount() - (u32)last_tick) > 150) { for (int k = 0; k < SFRAMES * 2; k++) pcm[i][k] = 0; } else { mix(pcm[i]); for (int k = 0; k < SFRAMES * 2; k++) if (pcm[i][k] > peak) peak = pcm[i][k]; }
        if (beat % 1000 == 0 && peak > 0) { api->log("star: loudest in 10 s: %d %%\n", (int)(peak / 327.67f)); peak = 0; }
        if (dev) { h[i].flags &= ~1u; wr(dev, &h[i], sizeof h[i]); }
    }
    if (dev) { u32 (*rs)(void *) = GetProcAddress(mm, "waveOutReset"), (*cl)(void *) = GetProcAddress(mm, "waveOutClose"), (*un)(void *, WaveHdr *, u32) = GetProcAddress(mm, "waveOutUnprepareHeader"); if (rs) rs(dev); if (un) for (int i = 0; i < 8; i++) un(dev, &h[i], sizeof h[i]); if (cl) cl(dev); }
    return 0;
}
static void *sound_thread;
/* 1 = the thread of the sound has ended (or never was) */
static int sound_end(void) { if (!sound_thread) return 1; sound_over = 1; u32 (*wait)(void *, u32) = GetProcAddress(LoadLibraryA("kernel32.dll"), "WaitForSingleObject"); if (!wait || wait(sound_thread, 2000)) return 0; CloseHandle(sound_thread); sound_thread = 0; return 1; }
static int music_at(void) { return mus_pos; }
static void sound_start(void) { sa_marks = music_marks; sa_music_at = music_at; static int once; if (once) return; once = 1; music_list = mod_read("data\\music.txt", &music_len); sound_thread = CreateThread(0, 0, player, 0, 0, 0); }
static void sound_play(int id, int owner, f32 g) {
    id &= 0xffffff; if (!id) return;      /* none: the voice of whom he throws up; Kirby has his own here */
    Wave *w = 0; for (int i = 0; i < nwaves; i++) if (waves[i].id == id) w = &waves[i]; if (!w) { if (nwaves >= 192) return; w = &waves[nwaves]; w->id = id; w->asked = 1; nwaves++; }
    for (int i = 0; i < 24; i++) if (!voices[i].on) { voices[i].w = w; voices[i].at = 0; voices[i].loop = loops_(id); voices[i].owner = owner; voices[i].g = g; voices[i].fade = 1; voices[i].on = 1; return; }
}
static void sound_stop(int owner, int loops_only) { for (int i = 0; i < 24; i++) if (voices[i].on && (owner < 0 || voices[i].owner == owner) && (!loops_only || voices[i].loop) && voices[i].fade == 1) voices[i].fade = .999f; }
