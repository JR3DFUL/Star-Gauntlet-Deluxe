/* k64_world.c - the world of the fight when the program of Kirby 64 (2000) plays the boss: takes the place of Star Allies' scripts for k64_host.c, as dl3_world.c does for Dream Land 3.
   The original runs on threads of its own (src_dx/k64_show.h). What belongs to the picture that is to be seen is written into W and pool_o, which k64_host.c turns into Deluxe's things.
   Places: Deluxe's world is the plane of the original's picture (src/k64_place.h). Nothing of a game is in this file. Copyright (C) 2026 Star Gauntlet Deluxe contributors. SPDX-License-Identifier: GPL-3.0-or-later */
#include "../../DreamLand/src_dx/pix.c"
#include "../src_dx/k64_screen.h"
#include "../src_dx/k64_show.h"
#include "../src/k64_place.h"
#include "../src_dx/k64_land.h"
#include "host/sa_host.h"
int _fltused = 1;
void *memcpy(void *d, const void *s, unsigned long long n) { void *r = d; __asm__ volatile("rep movsb" : "+D"(d), "+S"(s), "+c"(n) : : "memory"); return r; }
void *memset(void *d, int v, unsigned long long n) { void *r = d; __asm__ volatile("rep stosb" : "+D"(d), "+c"(n) : "a"(v) : "memory"); return r; }
int memcmp(const void *a, const void *b, unsigned long long n) { const u8 *p = a, *q = b; for (; n; n--, p++, q++) if (*p != *q) return *p - *q; return 0; }
void m_set(void *d, int v, int n) { memset(d, v, (unsigned long long)n); }
int s_len(const char *a) { int n = 0; while (a[n]) n++; return n; }
int s_eq(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
static void cp(char *d, const char *s, int n) { int i = 0; if (s) for (; s[i] && i < n - 1; i++) d[i] = s[i]; d[i] = 0; }
static int has(const char *s, const char *q) { for (; *s; s++) { int i = 0; while (q[i] && s[i] == q[i]) i++; if (!q[i]) return 1; } return 0; }
World W; Obj pool_o[96]; Obj heroes[4]; int nhero;
void sa_attacked(Obj *o) { (void)o; }
static int own_(int i) { (void)i; return 0; }      /* no player of Star Allies here */

/* ---- the original's things as Deluxe's */
#define KW_FULL 10000      /* a boss' full health in W's points: what the bar shows */
#define SLOTS 64           /* 0 = the boss of Deluxe's side, 20 to 63 = things of the original, each in the place that it got when it came */
static K64View kv, kv_was;      /* what belongs to the picture that is to be seen, and the one before */
static KpMap map; static int kw_fight, kw_mapped, kw_main /* the place (20 ...) of the thing that Deluxe's unseen boss stands for */, kw_main_hit; static f32 kw_main_r;
static struct { int slot, serial, used; } kw_thing[SLOTS]; static u8 kw_hittable[SLOTS]; static struct { int hold; f32 x, y; } kw_held[SLOTS] /* a player's breath has it */; static u8 kw_power[SLOTS] /* the original's ability that it gives */;
static f32 pic_l(void) { return kp_x(&map, 10); } static f32 pic_r(void) { return kp_x(&map, 310); } static f32 pic_t(void) { return kp_y(&map, 10); } static f32 pic_b(void) { return kp_y(&map, 182); }
static int slot_of(Obj *o) { return (int)(o - pool_o); }
static void kw_health(void) { Obj *o = &pool_o[0]; f32 m = kv.hp_max; o->hp = m > 0 ? (int)(kv.hp * KW_FULL / m + .5f) : KW_FULL; if (o->hp > KW_FULL) o->hp = KW_FULL; if (kv.state < K64_WON && o->hp < 1) o->hp = 1; if (kv.state == K64_WON || kv.state == K64_OVER) o->hp = 0; }
/* the boss of a step: the thing that carries the bar if it can be struck, else what can be struck and has the most health */
static const K64Thing *the_part(void) { const K64Thing *b = 0; for (int i = 0; i < kv.nthing; i++) { const K64Thing *t = &kv.thing[i]; if (!t->hit || !(t->hp > 0)) continue; if (t->slot == kv.boss) return t; if (!b || t->hp > b->hp) b = t; } return b; }
static int kw_place(const K64Thing *t) { int f = -1; for (int i = 20; i < SLOTS; i++) { if (kw_thing[i].used && kw_thing[i].slot == t->slot && kw_thing[i].serial == t->serial) return i; if (!kw_thing[i].used && f < 0) f = i; } if (f > 0) kw_thing[f].slot = t->slot, kw_thing[f].serial = t->serial, kw_thing[f].used = 1; return f; }
/* the view -> pool_o. "Partner" = another part that has health, "Gust" = can only be struck, "Shot" = neither */
static void kw_objects(void) {
    Obj *b = &pool_o[0]; static u8 seen[SLOTS]; static int serial; m_set(seen, 0, sizeof seen); const K64Thing *part = the_part(); kw_main_hit = part != 0;
    for (int i = 0; i < kv.nthing; i++) { const K64Thing *t = &kv.thing[i]; int s = kw_place(t); if (s < 0) continue; seen[s] = 1; V3 p = {kp_x(&map, t->sx), kp_y(&map, t->sy), 0}; f32 r = t->sr / map.per; if (r < .2f) r = .2f; if (t == part) { b->pos = p; kw_main = s; kw_main_r = r; }
        Obj *o = &pool_o[s]; const char *k = t == part ? "KirbySixtyFour.Original....Shot" : t->hit && t->hp > 0 ? "KirbySixtyFour.Original....Partner" : t->hit ? "KirbySixtyFour.Original....Gust" : "KirbySixtyFour.Original....Shot"; kw_hittable[s] = (u8)t->hit; kw_power[s] = (u8)t->ability; int held = kw_held[s].hold && o->live; if (o->dying && ++o->dying > 120) o->live = held = 0;      /* swallowed here, and the original will not part with it: it goes on */
        if (!o->live || (!held && !s_eq(o->type, k))) { m_set(o, 0, sizeof *o); kw_held[s].hold = 0; o->live = 1; o->id = 0x1000000 | (++serial & 0x3ffff) << 6 | s; o->hp = o->hp_max = 1; o->body_attacks = o->body_hits = 1; o->visible = 1; o->scale = o->scale_base = o->scale_model = o->scale_state = 1; cp(o->type, k, 96); }
        o->age++; o->radius = r; o->vel = o->age > 1 ? (V3){p.x - o->pos.x, p.y - o->pos.y, 0} : (V3){0}; o->pos = p; if (!held && !t->caught) o->vac_res = t->eat && t != part ? 0 : 2; }
    for (int s = 20; s < SLOTS; s++) if (!seen[s] && !(pool_o[s].live && kw_held[s].hold && !pool_o[s].dying) /* the original has it in its Kirby's mouth already, here it is still on its way */) { kw_held[s].hold = 0; kw_thing[s].used = 0; pool_o[s].live = 0; } kw_health(); }
void sa_reset(void) { for (int i = 0; i < 96; i++) pool_o[i].live = 0; for (int i = 0; i < SLOTS; i++) kw_held[i].hold = 0, kw_thing[i].used = 0; m_set(&W, 0, sizeof W); m_set(&kv, 0, sizeof kv); m_set(&kv_was, 0, sizeof kv_was); kw_mapped = 0; }
void sa_frame(void) { W.frame++; W.nev = 0; }
static Obj *kw_begin(void) { Obj *b = &pool_o[0]; m_set(b, 0, sizeof *b); b->live = 1; b->id = 1; b->hp = b->hp_max = b->hp_full = KW_FULL; b->visible = 1; b->body_attacks = 1; cp(b->type, "KirbySixtyFour.Original....Boss", 96); return b; }
