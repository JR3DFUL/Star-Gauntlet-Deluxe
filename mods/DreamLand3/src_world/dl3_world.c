/* dl3_world.c - the world of the fight when the program of Kirby's Dream Land 3 (1997) plays the boss: takes the place of Star Allies' scripts for dl3_host.c, as adv_world.c does for Kirby's Adventure.
   The original runs in src/dl3.c, a compile unit of its own. Every frame what it shows is written into the same W and pool_o that dl3_host.c turns into Deluxe's things.
   Places: 16 points of the room = 1 block. Deluxe's room is only 34 x 40 blocks, the original's may be longer: the original's block (org_x, org_y) lies at (OX0, OY0) of Deluxe's room; when its picture
   comes to the edge of Deluxe's room, org moves by whole blocks (rebase). Nothing of a game is in this file. */
#include "../src/dl3.h"
#define GB_CORE_INCLUDED      /* the types are there */
#include "../src_dx/pix.c"
#include "../src_dx/pix_sheets.c"
#include "host/sa_host.h"
int _fltused = 1;
void *memcpy(void *d, const void *s, unsigned long long n) { void *r = d; __asm__ volatile("rep movsb" : "+D"(d), "+S"(s), "+c"(n) : : "memory"); return r; }
void *memset(void *d, int v, unsigned long long n) { void *r = d; __asm__ volatile("rep stosb" : "+D"(d), "+c"(n) : "a"(v) : "memory"); return r; }
int memcmp(const void *a, const void *b, unsigned long long n) { const u8 *p = a, *q = b; for (; n >= 8; n -= 8, p += 8, q += 8) if (*(const u64 *)p != *(const u64 *)q) break; for (; n; n--, p++, q++) if (*p != *q) return *p - *q; return 0; }
void m_set(void *d, int v, int n) { memset(d, v, (unsigned long long)n); }
int s_len(const char *a) { int n = 0; while (a[n]) n++; return n; }
int s_eq(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
static void cp(char *d, const char *s, int n) { int i = 0; if (s) for (; s[i] && i < n - 1; i++) d[i] = s[i]; d[i] = 0; }
static int has(const char *s, const char *q) { for (; *s; s++) { int i = 0; while (q[i] && s[i] == q[i]) i++; if (!q[i]) return 1; } return 0; }
#include "../src_dx/dl3_look.c"
World W; Obj pool_o[96]; Obj heroes[4]; int nhero;
void sa_attacked(Obj *o) { (void)o; }
static int own_(int i) { (void)i; return 0; }      /* no player of Star Allies here */

/* ---- the original */
#define DL_FULL 10000      /* a boss' full health in W's points: what the bar shows */
#define SLOTS 64           /* the original's objects; 0 = the boss of Deluxe's side, 20 to 63 = the original's own slots */
#define PIC_W 256
#define PIC_H 168          /* lines of the stage, below them lies the original's own bar, which is Deluxe's here */
#define FEET 12            /* so many points his feet are below him */
static int dl_boss;        /* DL3_WHISPY ... which of the fights */
#define THE dl3_bosses[dl_boss]
enum { LOOKS = 3 };
static Dl3 dl; static Dl3View dv; static int dl_ok, dl_kirby, dl_look = 2, dl_on; static Dl3With dl_with = {0, -1, 0};
static int dl_boss_at;     /* the slot of the part that Deluxe's unseen boss stands for */
static u8 dl_hittable[SLOTS]; static struct { int hold; f32 x, y; } dl_held[SLOTS];      /* a blow reaches it now; a thing that Deluxe's inhale has: where it is */
static f32 OX0, OY0; static int org_x, org_y;
static f32 rx(f32 x) { return OX0 + (x - (f32)(org_x * 16)) / 16.f; } static f32 ry(f32 y) { return OY0 - (y - (f32)(org_y * 16)) / 16.f; }      /* room point -> world */
static int to_x(f32 x) { return px_floor((x - OX0) * 16.f + .001f) + org_x * 16; } static int to_y(f32 y) { return org_y * 16 - px_floor((y - OY0) * 16.f + .5f); }
static f32 pic_l(void) { return rx(dv.cam_x); } static f32 pic_t(void) { return ry(dv.cam_y); } static f32 pic_b(void) { return ry((f32)(dv.cam_y + PIC_H)); }      /* the picture's left, top and lower edge */
#define GRID_W 34
#define GRID_H 40
/* keeps the picture inside Deluxe's room; -> 1 and by how many blocks everything has moved. first: a new fight */
static int rebase(int first, int *mx, int *my) {
    int bx = dv.cam_x >> 4, by = (dv.cam_y + PIC_H) >> 4, ox = org_x, oy = org_y, l = (int)OX0 + bx - org_x, b = (int)OY0 + org_y - by; *mx = *my = 0;
    if (first) { org_x = bx; org_y = by; return 1; }
    if (l < 1) org_x = bx - ((GRID_W - 18) - (int)OX0); else if (l > GRID_W - 17) org_x = bx - (1 - (int)OX0); if (b < 3) org_y = by + (GRID_H - 16) - (int)OY0; else if (b > GRID_H - 14) org_y = by + 4 - (int)OY0;
    *mx = ox - org_x; *my = org_y - oy; return *mx || *my; }
static int slot_of(Obj *o) { return (int)(o - pool_o); }
static void dl_health(void) { Obj *o = &pool_o[0]; int m = dv.boss_health_max; o->hp = m > 0 ? (int)((f32)dv.boss_health * DL_FULL / (f32)m + .5f) : DL_FULL; if (o->hp > DL_FULL) o->hp = DL_FULL; if (dv.fight < DL3_F_WON && o->hp < 1) o->hp = 1; if (dv.fight == DL3_F_WON || dv.fight == DL3_F_WON_OVER) o->hp = 0; }
/* a part of the boss that carries his health. Pon and Con are the parts 0 and 2 of theirs; what runs along behind them has the same kind of object, comes again when it is hit and takes nothing from the bar */
static int is_big(const Dl3Open *o) { if (o->type != T_BOSS && o->type != T_MIDBOSS) return 0; if (dl_boss != DL3_PONCON) return 1; int n = o->number & 255; return n == 0 || n == 2; }
static int can_be_hit(const Dl3Open *o) { return o->by_star && !(o->by_star & 0x8000); }
static const Dl3Open *the_part(void) { for (int i = 0; i < dl.nopen; i++) if (dl.open[i].slot == dl_boss_at && is_big(&dl.open[i]) && can_be_hit(&dl.open[i])) return &dl.open[i]; for (int i = 0; i < dl.nopen; i++) if (is_big(&dl.open[i]) && can_be_hit(&dl.open[i])) return &dl.open[i]; return 0; }
/* the View -> pool_o: whatever can touch or be hit, by what its kind in the original can do ("Apple" = can be inhaled, "Gust" = can only be hit, "Shot" = neither, "Partner" = another part of the boss that carries health) */
static void dl_objects(void) {
    Obj *b = &pool_o[0]; static u8 seen[SLOTS]; m_set(seen, 0, sizeof seen); const Dl3Open *part = the_part(); if (part) dl_boss_at = part->slot;
    for (int i = 0; i < dl.nopen; i++) { const Dl3Open *h = &dl.open[i]; int s = h->slot; if (s < 20 || s >= SLOTS || seen[s]) continue; V3 p = {rx(h->x), ry(h->y), 0}; if (s == dl_boss_at && is_big(h)) { b->pos = p; seen[s] = 1; continue; }
        Obj *o = &pool_o[s]; int id = 0x1000000 | dl.serial[s] << 6 | s, take = dl3_can_take(&dl, s), hit = can_be_hit(h) || (h->type == T_BOSS && dl_boss == DL3_PONCON && !h->by_star && !h->touch); seen[s] = 1; dl_hittable[s] = (u8)hit;
        const char *t = is_big(h) ? "KirbyDreamLand3.Original...Partner" : take ? "KirbyDreamLand3.Original...Apple" : hit ? "KirbyDreamLand3.Original...Gust" : "KirbyDreamLand3.Original...Shot"; if (dl_held[s].hold && o->live && o->id == id) t = o->type;      /* what a breath has stays what it is */
        if (!o->live || o->id != id || !s_eq(o->type, t)) { m_set(o, 0, sizeof *o); o->live = 1; o->id = id; o->hp = o->hp_max = 1; o->body_attacks = o->body_hits = 1; o->visible = 1; o->scale = o->scale_base = o->scale_model = o->scale_state = 1; o->radius = .375f; dl_held[s].hold = 0; cp(o->type, t, 96); }
        o->age++; if (!dl_held[s].hold) { o->vel = o->age > 1 ? (V3){p.x - o->pos.x, p.y - o->pos.y, 0} : (V3){0}; o->pos = p; } o->vac_res = has(o->type, "Apple") ? 0 : 2; }
    for (int s = 20; s < SLOTS; s++) { Obj *o = &pool_o[s]; if (!o->live || seen[s]) continue; if (dl_held[s].hold && dl.serial[s] == (u16)(o->id >> 6 & 0xffff)) continue; o->live = 0; dl_held[s].hold = 0; }
    dl_health(); }
void sa_reset(void) { for (int i = 0; i < 96; i++) pool_o[i].live = 0; for (int i = 0; i < SLOTS; i++) dl_held[i].hold = 0; m_set(&W, 0, sizeof W); dl_on = 0; }
static const u8 *dl_rom, *dl_start; static int dl_rom_n, dl_start_n, dl_new /* started and not a step made yet */;
static int dl_fight(void) { dl_new = dl_ok = dl_rom && dl_start && dl3_start_boss(&dl, dl_rom, (u32)dl_rom_n, dl_start, (u32)dl_start_n, dl_boss, &dl_with); return dl_ok; }      /* a tenth of a second */
static Obj *dl_begin(void) {
    if (!dl_new && !dl_fight()) return 0; dl_new = 0; m_set(&dv, 0, sizeof dv); dl_on = 1; Obj *b = &pool_o[0]; m_set(b, 0, sizeof *b); b->live = 1; b->id = 1; b->hp = 1; b->hp_max = b->hp_full = DL_FULL; dl_boss_at = 0; b->visible = 1; b->body_attacks = 1; cp(b->type, "KirbyDreamLand3.Original...Boss", 96); return b; }
static s16 dl_pcm[2400]; static int dl_buttons;
void sa_frame(void) {      /* one step of the original; the buttons are only heard when the original Kirby plays */
    W.frame++; W.nev = 0; for (int s = 20; s < SLOTS; s++) if (dl_held[s].hold && pool_o[s].live) dl3_put(&dl, s, to_x(dl_held[s].x), to_y(dl_held[s].y));
    dl3_step(&dl, dl_kirby ? (u16)dl_buttons : 0, &dv); }
