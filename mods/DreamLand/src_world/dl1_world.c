/* dl1_world.c - the world of the fight when Kirby's Dream Land's own program plays Whispy Woods (-DDL1): takes the place of Star Allies' scripts (mint_vm.c, sa_host.c).
   The original runs in src/dl1.c, a compile unit of its own. Every frame what it shows is written into the same W and pool_o that star_whispy.c already turns into Deluxe's things.
   Places: 16 room pixels = 1 block; the original's ground, y 368, is W.ground; room x 0 is dl_left. Nothing of a game is in this file. */
#include "../src/dl1.h"
#define PIX_USER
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
void sa_attacked(Obj *o) { (void)o; }      /* what has struck stays: pain() sees to the apples */
static int own_(int i) { (void)i; return 0; }      /* no player of Star Allies here */

/* ---- the original */
#define DL_X0 0
#define DL_BAR 100      /* a boss' health in W's points for each of the original's bars */
static int dl_boss;      /* DL1_WHISPY ... which of the game's bosses */
#define THE dl1_bosses[dl_boss]
enum { LOOKS = 3 };
static Dl1 dl; static Dl1View dv; static Dl1Hazard dl_haz[16]; static int dl_nhaz, dl_ok, dl_kirby, dl_look = 2, dl_on; static f32 dl_left; static f32 dl_part;      /* dl_part = share of the next bar that small hits have collected, 0..1 */
static u8 dl_bursts[16], dl_hittable[16]; static int dl_boss_at;      /* by slot: a touch ends it, a blow reaches it; the first boss' slot */
static struct { int hold; f32 x, y; } dl_held[16];      /* an apple that Deluxe's inhale has: where it is */
static f32 rx(s32 x) { return dl_left + (f32)x / 4096.f; } static f32 ry(s32 y) { return W.ground + ((f32)(DL1_GROUND_Y * 256) - (f32)y) / 4096.f; }      /* room 1/256 pixel -> world */
static s32 to_x(f32 x) { return (s32)((x - dl_left) * 4096.f); } static s32 to_y(f32 y) { return (s32)(DL1_GROUND_Y * 256 - (y - W.ground) * 4096.f); }
static Obj *obj_of(int slot) { return &pool_o[slot]; }      /* 0 = Whispy, 1..12 = the original's own slots */
static int slot_of(Obj *o) { return (int)(o - pool_o); }
/* moves one of the original's objects: its place in the room or on the picture, whichever it lives by (flag bit 0 at D190), and it stands still. For an apple on its way into Kirby's mouth */
static void dl_move(int s, s32 x, s32 y) {
    GB *g = &dl.gb; u8 *w = g->wram + 0x1000; if (!w[0x160 + s]) return; w[0x100 + 2 * s] = w[0x101 + 2 * s] = w[0x120 + 2 * s] = w[0x121 + 2 * s] = 0; x += 8 * 256; y += 16 * 256;
    if (w[0x190 + s] & 1) { for (int i = 0; i < 3; i++) w[0x0a0 + 3 * s + i] = (u8)(x >> 8 * i), w[0x0d0 + 3 * s + i] = (u8)(y >> 8 * i); }
    else { int px = (x >> 8) - ((w[0x51] - 1) * 16 + (w[0x53] & 15)), py = (y >> 8) - ((w[0x52] - 1) * 16 + (w[0x55] & 15)); w[0x140 + s] = (u8)(px < 1 ? 1 : px > 167 ? 167 : px); w[0x150 + s] = (u8)(py < 1 ? 1 : py > 150 ? 150 : py); } }
/* one box of an object, enlarged by the original Kirby's own half box: his middle inside it = touched, exactly the original's test */
static void box_of(Obj *o, const Dl1Hazard *h) { Branch *q = &o->atk[0]; f32 w = (f32)(h->hw + dv.kbox_hw) / 4096.f, t = (f32)(h->hh + dv.kbox_hh) / 4096.f, dx = rx(h->x) - o->pos.x, dy = ry(h->y) - o->pos.y; q->is_hit = 0; q->n = 1; q->active = 1; q->power = h->damage; q->box[0].lo = (V3){dx - w, dy - t, 0}; q->box[0].hi = (V3){dx + w, dy + t, 0}; }
static void dl_health(void) { Obj *o = obj_of(0); f32 v = (f32)dv.boss_health - (dv.boss_health > 0 ? dl_part : 0); o->hp = (int)(v * DL_BAR + .5f); if (dv.fight < DL1_F_WON && o->hp < 1) o->hp = 1; if (dv.fight >= DL1_F_WON) o->hp = 0; }
/* the View -> pool_o, for every boss but Whispy: whatever has a box that hurts, by what its kind in the original can do ("Apple" = can be inhaled, "Gust" = can only be hit, "Shot" = neither, "Partner" = the second of two bosses) */
static void things_(void) {
    Obj *b = obj_of(0); dl_nhaz = dl1_hazards(&dl, dl_haz, 16); static u8 seen[16]; for (int i = 0; i < 16; i++) seen[i] = 0; b->atk[0].active = 0; int first = 0;
    for (int i = 0; i < dl_nhaz; i++) if (dl_haz[i].kind == DL1_K_BOSS && (!first || dl_haz[i].slot == dl_boss_at)) first = dl_haz[i].slot; if (first) dl_boss_at = first;
    for (int i = 0; i < dl_nhaz; i++) { const Dl1Hazard *h = &dl_haz[i]; int s = h->slot, boss = h->kind == DL1_K_BOSS; if (s < 1 || s > 12 || h->kind == DL1_K_STAR || h->kind == DL1_K_AIR || h->kind == DL1_K_COPY) continue; if (s == first) { b->pos = (V3){rx(h->x), ry(h->y), 0}; box_of(b, h); continue; }
        Obj *o = obj_of(s); int id = 0x100000 | dl.serial[s] << 4 | s; seen[s] = 1; const char *t = boss ? "KirbyDreamLand1.Original...Partner" : h->inhalable ? "KirbyDreamLand1.Original...Apple" : h->hittable ? "KirbyDreamLand1.Original...Gust" : "KirbyDreamLand1.Original...Shot"; dl_bursts[s] = h->bursts; dl_hittable[s] = h->hittable;
        if (!o->live || o->id != id || !s_eq(o->type, t)) { m_set(o, 0, sizeof *o); o->live = 1; o->id = id; o->hp = o->hp_max = 1; o->body_attacks = o->body_hits = 1; o->visible = 1; o->scale = o->scale_base = o->scale_model = o->scale_state = 1; o->radius = .375f; dl_held[s].hold = 0; cp(o->type, t, 96); }
        V3 p = {rx(h->x), ry(h->y), 0}; o->age++; if (!dl_held[s].hold) { o->vel = o->age > 1 ? (V3){p.x - o->pos.x, p.y - o->pos.y, 0} : (V3){0}; o->pos = p; } o->vac_res = h->inhalable ? 0 : 2; box_of(o, h); }
    for (int s = 1; s <= 12; s++) if (!seen[s] && pool_o[s].live) pool_o[s].live = 0, dl_held[s].hold = 0;
    dl_health(); }
/* the View -> pool_o */
static void dl_objects(void) {
    if (dl_boss) { things_(); return; }
    Obj *b = obj_of(0); dl_nhaz = dl1_hazards(&dl, dl_haz, 16); static u8 seen[16]; for (int i = 0; i < 16; i++) seen[i] = 0; b->atk[0].active = 0;
    for (int i = 0; i < dv.ngroup; i++) { const Dl1Group *g = &dv.group[i]; int s = g->slot; if (s < 1 || s > 12 || (g->kind != DL1_K_APPLE && g->kind != DL1_K_GUST)) continue; Obj *o = obj_of(s); int id = 0x100000 | g->serial << 4 | s; seen[s] = 1;
        if (!o->live || o->id != id) { m_set(o, 0, sizeof *o); o->live = 1; o->id = id; o->hp = o->hp_max = 1; o->body_attacks = o->body_hits = 1; o->visible = 1; o->scale = o->scale_base = o->scale_model = o->scale_state = 1; o->radius = .375f; o->vac_res = 2; dl_held[s].hold = 0; cp(o->type, g->kind == DL1_K_APPLE ? "KirbyDreamLand1.Original...Apple" : "KirbyDreamLand1.Original...Gust", 96); }
        o->age++; if (!dl_held[s].hold) o->pos = (V3){rx(g->x), ry(g->y), 0}; o->vel = (V3){(f32)g->vx / 4096.f, (f32)-g->vy / 4096.f, 0}; o->atk[0].active = 0; }
    for (int s = 1; s <= 12; s++) if (!seen[s] && pool_o[s].live) pool_o[s].live = 0, dl_held[s].hold = 0;
    for (int i = 0; i < dl_nhaz; i++) { const Dl1Hazard *h = &dl_haz[i]; Obj *o = h->kind == DL1_K_BOSS ? b : h->slot >= 1 && h->slot <= 12 ? obj_of(h->slot) : 0; if (!o || !o->live) continue; if (o != b) o->vac_res = h->inhalable ? 0 : 2; box_of(o, h); }
    dl_health(); }
/* the world of the fight begins anew; the machine itself has been brought to the start of the fight long before (dl1_start_fight, once) */
void sa_reset(void) { for (int i = 0; i < 96; i++) pool_o[i].live = 0; for (int i = 0; i < 16; i++) dl_held[i].hold = 0; m_set(&W, 0, sizeof W); dl_on = 0; dl_part = 0; }
static s32 dl_startx, dl_starty; static Obj *dl_begin(V3 home) {
    if (!dl_ok || !dl1_retry(&dl)) return 0; m_set(&dv, 0, sizeof dv); dl1_place(&dl, &dl_startx, &dl_starty); dl1_outside(&dl, !dl_kirby, dl_startx, dl_starty); dl_on = 1; dl_part = 0; Obj *b = obj_of(0); m_set(b, 0, sizeof *b); b->live = 1; b->id = 1; b->hp = 1; b->hp_max = b->hp_full = THE.bars * DL_BAR; dl_boss_at = 0; b->pos = home; b->visible = 1; b->body_attacks = 1; cp(b->type, dl_boss ? "KirbyDreamLand1.Original...Boss" : "KirbyDreamLand1.Original...Whispy", 96); return b; }
static s16 dl_pcm[2 * 1024]; static u32 dl_events; static int dl_buttons;
void sa_frame(void) {      /* one step of the original; the buttons are only heard when the original Kirby plays */
    W.frame++; W.nev = 0; for (int s = 1; s <= 12; s++) if (dl_held[s].hold && pool_o[s].live) dl_move(s, to_x(dl_held[s].x), to_y(dl_held[s].y));
    dl1_step(&dl, (u8)dl_buttons, &dv); dl_events = dv.events; dl_objects(); }
