/* k64_show.h - the original's machine on its own threads, and its pictures on the screens of k64_screen.h (included before). The game never waits: it says what its players do and asks for a step in every second of its frames;
   when a step is late the last picture stays for one frame more. Copyright (C) 2026 Star Gauntlet Deluxe contributors. SPDX-License-Identifier: GPL-3.0-or-later */
#include "../src/k64.h"
#include "../src/k64_draw.h"
__declspec(dllimport) void *CreateThread(void *, u64, u32 (*)(void *), void *, u32, u32 *); __declspec(dllimport) void Sleep(u32); __declspec(dllimport) void *CreateEventA(void *, int, int, const char *); __declspec(dllimport) int SetEvent(void *); __declspec(dllimport) u32 WaitForSingleObject(void *, u32);
__declspec(dllimport) u32 GetTickCount(void); __declspec(dllimport) void *VirtualAlloc(void *, u64, u32, u32); __declspec(dllimport) int VirtualFree(void *, u64, u32); __declspec(dllimport) int CloseHandle(void *);
void *k64_room(size_t n) { return VirtualAlloc(0, n, 0x3000, 4); } void k64_give_back(void *p) { if (p) VirtualFree(p, 0, 0x8000); }
enum { SH_HELPERS = 2, SH_BAND = 24, SH_WAY = 30 /* so many sixtieths of the way to the fight in one go */, SH_HURTS = 64 };
enum { SH_SHUT, SH_LOADING, SH_READY /* the fight stands at its beginning */, SH_FAILED };
static K64 *sh_k; static Draw *sh_d[4]; static K64View sh_view[SC_COPIES] /* what belongs to each pair of screens */, sh_last;
static volatile long sh_says /* the state after the last step: when the original leaves the fight it draws no picture any more that could tell it */, sh_lock, sh_state, sh_want, sh_done, sh_quit, sh_next, sh_ended; static K64Told sh_told; static K64Hurt sh_hurt[SH_HURTS]; static volatile long sh_hurt_in, sh_hurt_out; static const u8 *sh_rom; static u32 sh_rom_size; static int sh_fight, sh_size = 3, sh_threads;
static void *sh_go[SH_HELPERS], *sh_end[SH_HELPERS]; static int sh_job, sh_pair, sh_drawn; static Draw *sh_now; static int sh_scale; static volatile u32 sh_beat; static volatile long sh_writing;
#define SH_ALIVE 100      /* the game has told something within so many ms: its room is there, and with it the memory of the screens. Otherwise nothing is written */
static int sh_room_is_there(void) { return sc_open && GetTickCount() - sh_beat < SH_ALIVE; }
static struct { int steps, drawn, late /* steps that took longer than a picture lasts */; f32 machine, draw, write, most; } sh_stats; static f64 sh_slow;
static void sh_take(void) { while (__atomic_exchange_n(&sh_lock, 1, __ATOMIC_ACQUIRE)) __asm__("pause"); } static void sh_give(void) { __atomic_store_n(&sh_lock, 0, __ATOMIC_RELEASE); }
static f32 sh_ms(u64 a, u64 b) { static u64 rate; if (!rate) px_clock(&rate); return (f32)(b - a) * 1000 / (f32)rate; }
/* the drawing, and then the writing, in pieces: whoever is free takes the next */
static void sh_work(void) {
    const int s = sh_scale, h = 172 * s, all = (h + SH_BAND - 1) / SH_BAND, w = 320 * s; for (;;) { int i = (int)__atomic_fetch_add(&sh_next, 1, __ATOMIC_ACQ_REL); if (!sh_job) { if (i >= all) return; int a = i * SH_BAND, b = a + SH_BAND > h ? h : a + SH_BAND; draw_band(sh_now, 10 * s + a, 10 * s + b); continue; }
        if (i >= 2 * all) return; int front = i >= all, a = (i - front * all) * SH_BAND, b = a + SH_BAND > h ? h : a + SH_BAND; const DrawSplit *cut = draw_split(sh_now); int x, y; const u64 from = (u64)(10 * s) * (u64)w + (u64)(10 * s); const u32 *back = draw_picture(sh_now, &x, &y) + from;
        if (front && (!cut->model || !cut->fronts || 10 * s + b <= cut->y0 || 10 * s + a >= cut->y1)) sc_clear(sh_pair, a, b); else if (front) sc_write_front(sh_pair, draw_front(sh_now) + from, back, w, 300 * s, a, b); else sc_write(sh_pair, back, w, 300 * s, a, b); } }
static u32 sh_helper(void *u) { int i = (int)(u64)u; for (;;) { WaitForSingleObject(sh_go[i], 0xffffffffu); if (sh_quit > 1) break; sh_work(); SetEvent(sh_end[i]); } SetEvent(sh_end[i]); return 0; }
static void sh_all(int job) { sh_job = job; __atomic_store_n(&sh_next, 0, __ATOMIC_RELEASE); for (int i = 0; i < SH_HELPERS; i++) SetEvent(sh_go[i]); sh_work(); for (int i = 0; i < SH_HELPERS; i++) WaitForSingleObject(sh_end[i], 0xffffffffu); }
static void sh_list(void *u, const u32 *ram, u32 list) { (void)u; u64 a = px_clock(0); if (!sh_room_is_there() || (sh_pair = sc_free()) < 0) return; if (!sh_d[sh_size] && !(sh_d[sh_size] = draw_new(sh_size))) return; sh_now = sh_d[sh_size]; sh_scale = sh_size; DrawSplit *c = draw_split(sh_now); c->model = ram[(0x800df4d0 & 0x3fffff) >> 2]; c->room = 1; draw_read(sh_now, ram, list); sh_drawn = 1; sh_stats.draw += sh_ms(a, px_clock(0)); }
static void (*sh_heard)(const u32 *pairs, int n, u32 rate);      /* the module: what it does with the sound. Only from the fight's beginning on */
static void sh_sound(void *u, const u32 *pairs, int n, u32 rate) { (void)u; if (sh_heard && sh_state == SH_READY) sh_heard(pairs, n, rate); }
#ifdef TEST_BOT      /* test only: K64_TAPE=<file>: all that the machine was told, a step after the other, so that the same fight can be played again offline (tools/tape.c). The last fight stays */
__declspec(dllimport) void *CreateFileA(const char *, u32, u32, void *, u32, u32, void *); __declspec(dllimport) int WriteFile(void *, const void *, u32, u32 *, void *); __declspec(dllimport) u32 GetEnvironmentVariableA(const char *, char *, u32);
static void *sh_file; static void sh_tape(const K64Told *t) { u32 n; if (!sh_file) { static char p[300]; u32 k = GetEnvironmentVariableA("K64_TAPE", p, 290); if (!k || k >= 290) { sh_file = (void *)-1; return; } p[k] = '.'; p[k + 1] = (char)('a' + sh_fight); p[k + 2] = 0; sh_file = CreateFileA(p, 0x40000000u, 1, 0, 2, 0x80, 0); } if (sh_file != (void *)-1) WriteFile(sh_file, t, sizeof *t, &n, 0); }
#endif
static u32 sh_main(void *u) {
    (void)u; if (!sh_k) sh_k = k64_room(k64_size()); if (!sh_k || !k64_start(sh_k, sh_rom, sh_rom_size, sh_fight, sh_list, 0)) { sh_state = SH_FAILED; sh_ended = 1; return 0; } if (sh_heard) k64_sound(sh_k, sh_sound, 0);
    for (int i = 0; !sh_quit && !k64_load(sh_k, SH_WAY); i++) if (i > 600) { sh_state = SH_FAILED; sh_ended = 1; return 0; } sh_state = SH_READY;
    while (!sh_quit) { if (sh_done >= sh_want) { Sleep(1); continue; } K64Told t; sh_take(); t = sh_told; sh_told.nstrike = 0; for (int i = 0; i < 4; i++) sh_told.p[i].fires = 0; sh_give();
#ifdef TEST_BOT
        sh_tape(&t);
#endif
        u64 a = px_clock(0); f32 was = sh_stats.draw; sh_drawn = 0; k64_step(sh_k, &t, &sh_last); __atomic_store_n(&sh_says, sh_last.state, __ATOMIC_RELEASE); u64 b = px_clock(0); sh_stats.machine += sh_ms(a, b) - (sh_stats.draw - was); sh_stats.steps++;
        for (int i = 0; i < sh_last.nhurt; i++) if (sh_hurt_in - sh_hurt_out < SH_HURTS) sh_hurt[sh_hurt_in % SH_HURTS] = sh_last.hurt[i], __atomic_fetch_add(&sh_hurt_in, 1, __ATOMIC_ACQ_REL);
        if (sh_drawn) { sh_all(0); u64 c = px_clock(0); sh_writing = 1; __sync_synchronize(); if (sh_room_is_there()) { sh_all(1); sh_view[sh_pair] = sh_last; if (sc_open) sc_done(sh_pair, sh_scale); } __atomic_store_n(&sh_writing, 0, __ATOMIC_RELEASE); sh_stats.draw += sh_ms(b, c); sh_stats.write += sh_ms(c, px_clock(0)); sh_stats.drawn++; }
        f32 all = sh_ms(a, px_clock(0)); if (all > sh_stats.most) sh_stats.most = all; sh_stats.late += all > 33; sh_slow += (all - sh_slow) / 60; if (sh_slow > 24 && sh_size > 2) { sh_size = 2; sh_slow = 0; px_api->log("k64: this PC needs too long for a picture, they are made smaller from now on\n"); }
        __atomic_fetch_add(&sh_done, 1, __ATOMIC_ACQ_REL); if (sh_want - sh_done > 2) sh_done = sh_want - 2; }
#ifdef TEST_BOT
    if (sh_file && sh_file != (void *)-1) CloseHandle(sh_file); sh_file = 0;
#endif
    sh_ended = 1; return 0; }
/* a fight is prepared: the rest happens on the module's threads. The rom stays the caller's */
static void sh_open(const u8 *rom, u32 size, int fight) {
    if (sh_state != SH_SHUT) return; sh_rom = rom; sh_rom_size = size; sh_fight = fight; sh_want = sh_done = sh_quit = sh_ended = sh_hurt_in = sh_hurt_out = sh_says = 0; for (u32 i = 0; i < sizeof sh_told; i++) ((u8 *)&sh_told)[i] = 0; for (u32 i = 0; i < sizeof sh_last; i++) ((u8 *)&sh_last)[i] = 0; sh_state = SH_LOADING;
    for (int i = 0; i < SH_HELPERS; i++) { if (!sh_go[i]) sh_go[i] = CreateEventA(0, 0, 0, 0), sh_end[i] = CreateEventA(0, 0, 0, 0); CloseHandle(CreateThread(0, 0, sh_helper, (void *)(u64)i, 0, 0)); } CloseHandle(CreateThread(0, 0, sh_main, 0, 0, 0)); sh_threads = 1; }
/* the fight is over: the threads end by themselves. 1: they have, and another may be opened */
static int sh_close(void) { if (sh_state == SH_SHUT) return 1; if (!sh_quit) sh_quit = 1; if (!sh_ended) return 0; if (sh_threads) { sh_threads = 0; sh_quit = 2; for (int i = 0; i < SH_HELPERS; i++) SetEvent(sh_go[i]); return 0; } for (int i = 0; i < SH_HELPERS; i++) if (WaitForSingleObject(sh_end[i], 0)) return 0; for (int i = 0; i < 4; i++) if (sh_d[i]) draw_free(sh_d[i]), sh_d[i] = 0; k64_give_back(sh_k); sh_k = 0; sh_state = SH_SHUT; return 1; }
/* once a frame: what the players do now (strikes are added to those not heard yet), and in every second frame a step */
static void sh_leave(void) { sc_open = 0; sc_ready = -1; __sync_synchronize(); while (sh_writing) Sleep(0); }      /* the room ends: nobody writes any more when this returns */
static void sh_tell(const K64Told *t, int step) { sh_beat = GetTickCount(); sh_take(); K64Strike k[8]; int n = sh_told.nstrike, f[4]; for (int i = 0; i < 4; i++) f[i] = sh_told.p[i].fires; for (int i = 0; i < n; i++) k[i] = sh_told.strike[i]; sh_told = *t; for (int i = 0; i < 4; i++) sh_told.p[i].fires |= f[i];      /* a press is not lost between two steps */ for (int i = 0; i < t->nstrike && n < 8; i++) k[n++] = t->strike[i]; for (int i = 0; i < n; i++) sh_told.strike[i] = k[i]; sh_told.nstrike = n; sh_give(); if (step && sh_state == SH_READY && sh_want - sh_done < 2) __atomic_fetch_add(&sh_want, 1, __ATOMIC_ACQ_REL); }
static int sh_hurts(K64Hurt *h) { if (sh_hurt_out >= sh_hurt_in) return 0; *h = sh_hurt[sh_hurt_out % SH_HURTS]; sh_hurt_out++; return 1; }
