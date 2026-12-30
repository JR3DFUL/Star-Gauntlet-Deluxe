/* adv_world.c - the world of the fight when the program of Kirby's Adventure (1993) plays the boss: takes the place of Star Allies' scripts for adv_host.c, as dl1_world.c does for Kirby's Dream Land.
   The original runs in src/adv.c, a compile unit of its own. Every frame what it shows is written into the same W and pool_o that adv_host.c turns into Deluxe's things.
   Places: 16 room pixels = 1 block. Deluxe's room is only 34 x 40 blocks, the original's may be longer: the original's block (org_x, org_y) lies at (OX0, OY0) of Deluxe's room; when its picture
   comes to the edge of Deluxe's room, org moves by whole blocks (rebase). Nothing of a game is in this file. */
#include "../src/adv.h"
#define GB_CORE_INCLUDED      /* the types are there */
#include "../src_dx/pix.c"
#include "host/sa_host.h"
int _fltused = 1;
void *memcpy(void *d, const void *s, unsigned long long n) { void *r = d; __asm__ volatile("rep movsb" : "+D"(d), "+S"(s), "+c"(n) : : "memory"); return r; }
void *memset(void *d, int v, unsigned long long n) { void *r = d; __asm__ volatile("rep stosb" : "+D"(d), "+c"(n) : "a"(v) : "memory"); return r; }
void m_set(void *d, int v, int n) { memset(d, v, (unsigned long long)n); }
int s_len(const char *a) { int n = 0; while (a[n]) n++; return n; }
int s_eq(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
static void cp(char *d, const char *s, int n) { int i = 0; if (s) for (; s[i] && i < n - 1; i++) d[i] = s[i]; d[i] = 0; }
static int has(const char *s, const char *q) { for (; *s; s++) { int i = 0; while (q[i] && s[i] == q[i]) i++; if (!q[i]) return 1; } return 0; }
World W; Obj pool_o[96]; Obj heroes[4]; int nhero; static int sa_hitter;
static V3 mid(Obj *o) { return (V3){o->pos.x + o->center.x, o->pos.y + o->center.y, 0}; }
void sa_attacked(Obj *o) { (void)o; }
static int own_(int i) { (void)i; return 0; }      /* no player of Star Allies here */

/* ---- the original */
#define DL_FULL 10000      /* a boss' full health in W's points: what the bar shows */
#define SLOTS ADV_SLOTS
static int dl_boss;      /* ADV_POPPY ... which of the game's bosses */
#define THE adv_bosses[dl_boss]
enum { LOOKS = 3 };
static Adv dl; static AdvView dv; static AdvHazard dl_haz[24]; static int dl_nhaz, dl_ok, dl_kirby, dl_look = 2, dl_on; static f32 dl_part;      /* dl_part = points that small hits have collected and the original has not taken yet */
static u8 dl_bursts[SLOTS], dl_hittable[SLOTS]; static int dl_boss_at;      /* by slot: a touch ends it, a blow reaches it; the first boss' slot */
static struct { int hold; f32 x, y; } dl_held[SLOTS];      /* a thing that Deluxe's inhale has: where it is */
#define PIC_ROWS (ADV_PIC_H / 16)
static f32 OX0, OY0; static int org_x, org_y;
static f32 rx(s32 x) { return OX0 + (f32)(x - (org_x << 12)) / 4096.f; } static f32 ry(s32 y) { return OY0 - (f32)(y - (org_y << 12)) / 4096.f; }      /* room 1/256 pixel -> world */
static s32 to_x(f32 x) { return (s32)((x - OX0) * 4096.f) + (org_x << 12); } static s32 to_y(f32 y) { return (org_y << 12) - (s32)((y - OY0) * 4096.f); }
static f32 pic_l(void) { return rx(dv.cam_x); } static f32 pic_t(void) { return ry(dv.cam_y); } static f32 pic_b(void) { return ry(dv.cam_y + (ADV_PIC_H << 8)); }      /* the picture's left, top and lower edge */
#define GRID_W 34
#define GRID_H 40
/* keeps the picture inside Deluxe's room; -> 1 and by how many blocks everything has moved. first: a new fight */
static int rebase(int first, int *mx, int *my) {
    int bx = dv.cam_x >> 12, by = (dv.cam_y + (ADV_PIC_H << 8)) >> 12, ox = org_x, oy = org_y, l = (int)OX0 + bx - org_x, b = (int)OY0 + org_y - by; *mx = *my = 0;
    if (first) { org_x = bx; org_y = by; return 1; }
    if (l < 1) org_x = bx - ((GRID_W - 18) - (int)OX0); else if (l > GRID_W - 17) org_x = bx - (1 - (int)OX0); if (b < 3) org_y = by + (GRID_H - 16) - (int)OY0; else if (b > GRID_H - 14) org_y = by + 4 - (int)OY0;
    *mx = ox - org_x; *my = org_y - oy; return *mx || *my; }
static Obj *obj_of(int slot) { return &pool_o[slot]; }      /* 0 = the boss, 6..17 = the original's own slots */
static int slot_of(Obj *o) { return (int)(o - pool_o); }
/* one box of an object, enlarged by the original Kirby's own half box: his middle inside it = touched, exactly the original's test. Deluxe's test point is half a block above his feet, the original's its own */
static void box_of(Obj *o, const AdvHazard *h) { Branch *q = &o->atk[0]; f32 w = (f32)(h->hw + dv.kbox_hw) / 4096.f, t = (f32)(h->hh + dv.kbox_hh) / 4096.f, up = .5f - (f32)((dv.ky + (ADV_FEET << 8)) - dv.kbox_y) / 4096.f, dx = rx(h->x) - o->pos.x, dy = ry(h->y) - o->pos.y + up; q->is_hit = 0; q->n = 1; q->active = h->damage > 0; q->power = h->damage; q->box[0].lo = (V3){dx - w, dy - t, 0}; q->box[0].hi = (V3){dx + w, dy + t, 0}; }
static void dl_health(void) { Obj *o = obj_of(0); f32 v = (f32)dv.boss_health - (dv.boss_health > 0 ? dl_part : 0); int m = dv.boss_health_max; o->hp = m > 0 ? (int)(v * DL_FULL / m + .5f) : 1; if (dv.fight < ADV_F_WON && o->hp < 1) o->hp = 1; if (dv.fight == ADV_F_WON || dv.fight == ADV_F_WON_OVER) o->hp = 0; }
/* the View -> pool_o: whatever has a box, by what its kind in the original can do ("Apple" = can be inhaled, "Gust" = can only be hit, "Shot" = neither, "Partner" = the second of two bosses) */
static void dl_objects(void) {
    Obj *b = obj_of(0); dl_nhaz = adv_hazards(&dl, dl_haz, 24); static u8 seen[SLOTS]; for (int i = 0; i < SLOTS; i++) seen[i] = 0; b->atk[0].active = 0; int first = 0;
    for (int i = 0; i < dl_nhaz; i++) if (dl_haz[i].kind == ADV_K_BOSS && (!first || dl_haz[i].slot == dl_boss_at)) first = dl_haz[i].slot; if (first) dl_boss_at = first;
    for (int i = 0; i < dl_nhaz; i++) { const AdvHazard *h = &dl_haz[i]; int s = h->slot, boss = h->kind == ADV_K_BOSS; if (s < 6 || s >= SLOTS || h->kind == ADV_K_SHOT || h->kind == ADV_K_ITEM || h->kind == ADV_K_KIRBY || seen[s]) continue; if (s == first) { b->pos = (V3){rx(h->x), ry(h->y), 0}; box_of(b, h); seen[s] = 1; continue; }
        Obj *o = obj_of(s); int id = 0x100000 | dl.serial[s] << 5 | s; seen[s] = 1; const char *t = boss ? "KirbyAdventure0.Original...Partner" : h->inhalable ? "KirbyAdventure0.Original...Apple" : h->hittable ? "KirbyAdventure0.Original...Gust" : "KirbyAdventure0.Original...Shot"; dl_bursts[s] = h->bursts; dl_hittable[s] = h->hittable;
        if (!o->live || o->id != id || !s_eq(o->type, t)) { m_set(o, 0, sizeof *o); o->live = 1; o->id = id; o->hp = o->hp_max = 1; o->body_attacks = o->body_hits = 1; o->visible = 1; o->scale = o->scale_base = o->scale_model = o->scale_state = 1; o->radius = .375f; dl_held[s].hold = 0; cp(o->type, t, 96); }
        V3 p = {rx(h->x), ry(h->y), 0}; o->age++; if (!dl_held[s].hold) { o->vel = o->age > 1 ? (V3){p.x - o->pos.x, p.y - o->pos.y, 0} : (V3){0}; o->pos = p; } o->vac_res = h->inhalable ? 0 : 2; box_of(o, h); }
    for (int s = 6; s < SLOTS; s++) if ((!seen[s] || s == first) && pool_o[s].live) pool_o[s].live = 0, dl_held[s].hold = 0;
    dl_health(); }
/* the world of the fight begins anew; the machine itself has been brought to the start of the fight long before (adv_start_boss, once) */
void sa_reset(void) { for (int i = 0; i < 96; i++) pool_o[i].live = 0; for (int i = 0; i < SLOTS; i++) dl_held[i].hold = 0; m_set(&W, 0, sizeof W); dl_on = 0; dl_part = 0; }
static Obj *dl_begin(void) {
    if (!dl_ok || !adv_retry(&dl)) return 0; m_set(&dv, 0, sizeof dv); s32 x, y; adv_kirby_at(&dl, &x, &y); adv_outside(&dl, !dl_kirby, x, y); dl_on = 1; dl_part = 0; Obj *b = obj_of(0); m_set(b, 0, sizeof *b); b->live = 1; b->id = 1; b->hp = 1; b->hp_max = b->hp_full = DL_FULL; dl_boss_at = 0; b->visible = 1; b->body_attacks = 1; cp(b->type, "KirbyAdventure0.Original...Boss", 96); return b; }
static s16 dl_pcm[1024]; static u32 dl_events; static int dl_buttons;
void sa_frame(void) {      /* one step of the original; the buttons are only heard when the original Kirby plays */
    W.frame++; W.nev = 0; for (int s = 6; s < SLOTS; s++) if (dl_held[s].hold && pool_o[s].live) adv_put(&dl, s, to_x(dl_held[s].x), to_y(dl_held[s].y));
    adv_step(&dl, (u8)dl_buttons, &dv); dl_events = dv.events; }
