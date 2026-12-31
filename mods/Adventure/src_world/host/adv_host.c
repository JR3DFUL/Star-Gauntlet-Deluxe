/* Star Allies' Whispy Woods in Kirby: Redream 1.0.0 (base game 1.0.0).
   His own scripts from Star Allies run here unchanged (mint_vm.c); sa_host.c answers what they ask of the engine. This file joins that to Deluxe:
   the pictures are Star Allies' models, drawn through the game's own model functions; Deluxe's Whispy is hidden and his attacks are switched off.
   Positions: Star Allies' arena minus (90, 2) = the ported room. */
#include "../adv_world.c"
#define ME (&heroes[who])
#undef G
#undef P
#define G 0x7100000000ull
#define AT(p, o, T) (*(T *)((u64)(p) + (o)))
#define OX 0.0f
#define OY 0.0f
#define VARIATION 1
#define MODEL 0
__declspec(dllimport) void *CreateFileA(const char *, u32, u32, void *, u32, u32, void *); __declspec(dllimport) int ReadFile(void *, void *, u32, u32 *, void *); __declspec(dllimport) u32 GetFileSize(void *, u32 *); __declspec(dllimport) int CloseHandle(void *); __declspec(dllimport) void *VirtualAlloc(void *, u64, u32, u32);
static const KirbyModApi *api;

/* ---- functions of the game, called the way its own scripts call them: a block of 8-byte arguments, the answer goes in front of it */
enum { F_LOC, F_RECIPE, F_ENTRY, F_SLOTS, F_MODEL, F_ANIM, F_PLAY, F_SETFRAME, F_GETFILE, F_UPDATE, F_WORLD, F_VISIBLE, F_HURT, F_MAKE, F_KILL, F_HITONLY, F_KSHOW, F_OVER, F_QUAKE, F_SUB, F_SUBBIND, F_SUBCLEAR, F_SUBFRAME, F_STOP, F_BLUR, F_FINDCOL, F_SETCOL, F_INHALE, F_ANIMMEM, F_PLAYB, F_WON, F_TIME, F_ANIMNOW, F_ANIMPLAY, F_SAFE, F_UNSAFE, F_SHIELD, F_FALL, F_STARS, F_ONEUP, F_SENAME, F_SEID, F_ANIMAT, F_ANIMALL, F_ANIMRATE, F_ANIMBL, F_BARS, F_BARS_OFF, F_BARS_CUT, F_HUD_OUT, F_HUD_IN, F_DEMO, F_DEMO_END, F_MAPCOLL, F_GETTEX, F_GAUGE, F_GAUGE_UP, F_POWER, F_POWER_ON, F_POWER_NAME, NF };
static const u32 fn_at[NF] = {0x779630, 0x779f08, 0x77a03c, 0x77a138, 0x779ae0, 0x777278, 0x777718, 0x778418, 0x73b600, 0x7784b0, 0x779ce8, 0x793a04, 0x76c4cc, 0x784360, 0x78411c, 0x794888, 0x76c280, 0x796d90, 0x7955fc, 0x777784, 0x7785c8, 0x778a78, 0x778a1c, 0x765bbc, 0x78fca4, 0x873848, 0x884de0, 0xf7de10, 0x77a158, 0x777730, 0x796ef8, 0x796d68, 0x7782ac, 0x777a40, 0x76cd38, 0x76cd48, 0x76cc3c, 0x772f78, 0xf41cb8, 0xfaa608, 0x74cc64, 0x74cbb4, 0x778370, 0x7783c0, 0x778510, 0x777aa0, 0x769708, 0x76971c, 0x769788, 0x7699d0, 0x769a60, 0x76aae8, 0x76ab10, 0x76d998, 0x73b648, 0xfa8344, 0x7eb1a4, 0xe18108, 0xe19330, 0xfa8d70};
static ImportFn fn[NF]; static u64 argb[16]; static struct { u64 pad[17]; u64 *args; } fakef; static void *fakep = &fakef;
static void through(Ctx *c, void *u) { fn[(int)(u64)u](c); }
static u64 call(Ctx *c, int k, int n, const u64 *a) {
    u64 keep[31]; if (!fn[k]) return 0; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; for (int i = 0; i < n; i++) argb[2 + i] = a[i]; fakef.args = argb + 2; if (k != F_GETFILE && k != F_GETTEX && k != F_MAKE) argb[1] = 0;
    c->x[0] = (u64)&fakep; fn[k](c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; return argb[1];
}
#define P(x) ((u64)(x))
static void plain(Ctx *c, int k, u64 a, u64 b, u64 d) { u64 keep[31]; if (!fn[k]) return; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = a; c->x[1] = b; c->x[2] = d; fn[k](c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }      /* an inner function of the game: arguments in the registers */
static u64 fl(f32 v) { union { f32 f; u32 u; } q = {v}; return q.u; }
static u64 file_of(Ctx *c, u64 boss, const char *path) { static u64 res; u64 repos = AT(AT(boss, 0, u64), 80, u64); res = 0; argb[1] = P(&res); call(c, F_GETFILE, 3, (u64[]){repos, P(path), 0}); return res; }
/* a motion file together with the file that holds its pictures (G3d.ResFileRepos.Get(string, ref ResFileRef), dx 8834dc -> 4f3304): the face animations only name their pictures, this attaches them. Without it a face stays empty */
static u64 motion_of(Ctx *c, u64 boss, const char *path, const char *model) { static u64 res, ref; ref = file_of(c, boss, model); if (!ref) return file_of(c, boss, path); u64 repos = AT(AT(boss, 0, u64), 80, u64); res = 0; argb[1] = P(&res); call(c, F_GETTEX, 3, (u64[]){repos, P(path), P(&ref)}); return res; }

static int m_(f32 f) { return (int)(f * 1000.0f); }
static u64 the_boss, his_ability, boss_home; static int who;      /* the player whose turn it is */
static u64 player_(int i) { u64 hm = AT(AT(the_boss, 0, u64), 384, u64); return hm && i < 4 && i < AT(hm, 312, int) ? AT(hm, 320 + 8 * i, u64) : 0; } static u64 hero_(void) { return player_(who); }
/* a player's health bar is not read from his health: whoever changes the health tells the bar (the game: hurt 0xecaa84, setLost 0xf7b574 -> 0xfa8344; healing 0xf7cc00, 0xee3080 -> 0x7eb1a4 on the gauge inside). So every
   place here that writes the health itself must do the same */
static u64 peek(u64 a); static void bar_(Ctx *c, u64 h, int up) { if (!c) return;
    u64 all = h ? peek(peek(peek(h) + 232) + 208) : 0, g = all ? peek(all + (u64)AT(h, 148, int) * 4448 + 26256) : 0; int *hp = h ? &AT(AT(h, 592, u64), 0, int) : 0; if (!g || hp[1] <= 0 || !fn[F_GAUGE] || !fn[F_GAUGE_UP]) return;
    f32 *v = (f32 *)(c->x + 32), keep_v[128], was = AT(g, 644, f32); u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; for (int i = 0; i < 128; i++) keep_v[i] = v[i];      /* the vector registers follow x[] in the whole Ctx */
    v[0] = (f32)hp[0] / (f32)hp[1]; v[1] = v[2] = v[3] = 0; c->x[0] = up ? g + 16 : g; fn[up ? F_GAUGE_UP : F_GAUGE](c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; for (int i = 0; i < 128; i++) v[i] = keep_v[i];
    static int n; if (n++ < 60) api->log("star: health bar told %d of %d, it stood at %d, now %d thousandths\n", hp[0], hp[1], m_(was), m_(AT(g, 644, f32)));
}
static struct Down { int on, over, left, charge, fresh; } down[4];
/* ---- pictures */
typedef struct { int id; u64 loc, model, anim, motion; char shown[96]; int bad; char pre[32]; int eye, tinted, nplay, started;  int bind; /* 1 + the bone his animations begin at, 0: all */} Pic; static Pic pic[96];
typedef struct { u64 loc, model, anim; char name[32]; int busy, ncol, naura; u64 col[16][3], aura[16][3]; int npar; struct { const char *name; u64 ref[3]; f32 def, now; } par[24]; const char *off; } Spare; static Spare spare[256]; static int nspare;       /* models are kept and used again: the game's own lists stay as they are */
static u64 callback, group; static Obj *whispy; static int running, frames_, errs;
/* is this still his fight? The players are asked every frame, he resets the count every frame; a pause stops both, leaving the room only him */
static int idle; static u64 known[4]; static int here_(void) { return running && idle < 240; }
static const char *tail(const char *s) { const char *r = s; for (; *s; s++) if (*s == '/') r = s + 1; return r; }

__declspec(dllimport) int ReadProcessMemory(void *, const void *, void *, u64, u64 *);
static u64 peek(u64 a) { u64 v = 0, got = 0; return ReadProcessMemory((void *)-1, (void *)a, &v, 8, &got) && got == 8 ? v : 0; }       /* reading what may not be there */
/* ---- carriers: what Kirby touches, hits and swallows. Each is an enemy of the game's engine with no picture of its own; Star Allies' script says where it is */
typedef struct { int id; u64 e; u32 oid; f32 x, y; int pull, off, made, shut, eaten; int struck; } Carrier; static Carrier car[96];
static u64 enemies(void) { return AT(AT(the_boss, 0, u64), 400, u64); }
static int alive(Carrier *k) { u64 m = enemies(); int n = AT(m, 424, int); for (int i = 0; i < n && i < 20; i++) if (AT(m, 432 + 8 * i, u64) == k->e) return AT(k->e, 24, u32) == k->oid && !AT(k->e, 72, u8); return 0; }
static void lose(Ctx *c, Carrier *k) { if (k->e && alive(k)) call(c, F_KILL, 1, (u64[]){k->e}); k->id = 0; k->e = 0; k->pull = k->off = k->made = k->shut = k->eaten = k->struck = 0; }
static int partner_wait;
static int carried(Obj *o) { return o != whispy && (has(o->type, "Apple") || has(o->type, "Gust") || (has(o->type, "Partner") && frames_ >= partner_wait)); }      /* both can be hit in the original (their type, bit 0); only the apple can be inhaled */
/* the contact object of an enemy: known by the collision manager it shares with the boss's (his is at +1080; the body part at +200, its manager at +24, its state at +40) */
static u64 contact(u64 e) {
    static int at = -1, in; u64 mg = peek(peek(the_boss + 1080) + 224); if (!mg) return 0;
    if (at < 0) { at = 0; for (int q = 24; q < 2400 && !at; q += 8) { u64 v = peek(e + q); if (v > 0x10000 && !(v & 7) && !(v >> 47) && v != the_boss && peek(v + 224) == mg && peek(v + 216) == peek(peek(the_boss + 1080) + 216)) at = q, in = 0; }
        for (int q = 24; q < 2400 && !at; q += 8) { u64 w = peek(e + q); if (w <= 0x10000 || w & 7 || w >> 47) continue; for (int r = 16; r < 1600 && !at; r += 8) { u64 v = peek(w + r); if (v > 0x10000 && !(v & 7) && !(v >> 47) && v != the_boss && v != peek(the_boss + 1080) && peek(v + 224) == mg && peek(v + 216) == peek(peek(the_boss + 1080) + 216)) at = q, in = r; } }
        api->log("star: contact object at %d %d\n", at, in); }
    if (!at) return 0; u64 v = peek(e + at); if (in) v = peek(v + in); return v && peek(v + 224) == mg ? v : 0;
}
#ifdef ATK_DUMP
__declspec(dllimport) int WriteFile(void *, const void *, u32, u32 *, void *);
static void show_attacks(const char *w, u64 cl) { for (int k = 0; k < 4; k++) { u64 q = peek(cl + 4216 + 8 * k); if (!q) continue; u8 b[56]; u64 got; ReadProcessMemory((void *)-1, (void *)(q + 104), b, 56, &got); api->log("atk: %s part %d type %d, words %x %x %x %x %x %x %x\n", w, k, *(int *)(b + 4), *(u32 *)b, *(u32 *)(b + 8), *(u32 *)(b + 12), *(u32 *)(b + 16), *(u32 *)(b + 20), *(u32 *)(b + 24), *(u32 *)(b + 28)); }
    { u64 q = peek(cl + 200 + 2408); api->log("atk: %s body attack %d type %d, first %d now %d locked %d\n", w, q != 0, (int)peek(q + 108), (int)peek(cl + 200 + 3176), (int)peek(cl + 200 + 3180), (int)(peek(cl + 200 + 3184) & 255)); }
    u8 st[48]; u64 got; ReadProcessMemory((void *)-1, (void *)(cl + 200), st, 48, &got); api->log("atk: %s state %d %d\n", w, st[40], st[41]); }
static void atk_table(void) { static int once; if (once) return; once = 1; u64 t = peek(peek(G + 0x169c000 + 3640) + 18512), e = peek(t + 16), v = peek(t + 40); u32 n; void *f = CreateFileA("C:\\Games\\StarAllies\\dev\\out\\atk.bin", 0x40000000u, 0, 0, 2, 0, 0); static u8 row[60]; u64 got;
    for (int i = 0; i < 2000; i++) { for (int k = 0; k < 60; k++) row[k] = 0; if (!ReadProcessMemory((void *)-1, (void *)(v + i), row, 1, &got)) break; row[1] = 0; if (row[0] == 1) ReadProcessMemory((void *)-1, (void *)(e + 56 * i), row + 4, 56, &got); WriteFile(f, row, 60, &n, 0); } CloseHandle(f); api->log("atk: table %llx %llx %llx %llx\n", peek(G + 0x169c000 + 3640), t, e, v); show_attacks("his Deluxe body", peek(the_boss + 1080)); }
#endif
/* the ability is given at birth (+53 = 'its own ability', +56 = which): without it the game makes one that carries Cutter, with everything that belongs to it */
static int put_carrier(Ctx *c, Carrier *k, V3 p, int ability) {
    static u32 d[24]; static u64 out[8]; m_set(d, 0, sizeof d); d[0] = 126; ((u8 *)d)[52] = 1;
#ifndef HALO_OLD
    ((u8 *)d)[53] = 1; d[14] = ability;
#endif
    ((f32 *)d)[7] = ((f32 *)d)[9] = p.x; ((f32 *)d)[8] = ((f32 *)d)[10] = p.y;
    m_set(out, 0, sizeof out); argb[1] = P(out); call(c, F_MAKE, 2, (u64[]){enemies(), P(d)}); if (!out[1]) { k->e = 0; k->made = 0; return 0; }
    k->e = out[1]; k->oid = AT(k->e, 24, u32); k->made = 1; k->x = p.x; k->y = p.y; return 1;
}
/* his attacks with a reach of their own (growing puffs, leftover fire, his landing): where one of his boxes meets Kirby, a hidden carrier is put
   on Kirby, so that the game itself hurts him, with its flinch and its moment of safety */
static Carrier striker_[4]; static Obj *struck_by_[4]; static int struck_at_[4];
#define striker striker_[who]
#define struck_by struck_by_[who]
#define struck_at struck_at_[who]
#define REACH 1e-6f
static int idle_[4], wait_[4];      /* put back to 0 before every fight (fresh) */
static void strikes(Ctx *c) {
    int wait = wait_[who]; if (frames_ < 5) { striker = (Carrier){0}; idle_[who] = wait_[who] = 0; return; } u64 h = hero_(); Obj *k = ME, *by = 0; if (!h || own_(who)) return; if (down[who].on || k->state[0]) { if (striker.made) { lose(c, &striker); striker = (Carrier){0}; } return; } f32 x = k->pos.x, y = k->pos.y + .5f; int safe = (int)(peek(peek(h + 560) + 24) & 255);
    for (int i = 0; i < 96 && !by; i++) { Obj *o = &pool_o[i]; if (!o->live || o->dying || car[i].pull) continue;      /* what he is swallowing does not hurt him */
        for (int b = 0; b < 9 && !by; b++) { Branch *t = b < 8 ? &o->atk[b] : &o->root; if (t->is_hit || !t->active || t->power <= 0 || t->power >= 999 || (b == 8 && o->sflag[0].on && !o->body_attacks)) continue;
            for (int q = 0; q < t->n && q < 8; q++) { f32 cx = o->pos.x + o->center.x, cy = o->pos.y + o->center.y, dx = x < cx + t->box[q].lo.x ? cx + t->box[q].lo.x - x : x > cx + t->box[q].hi.x ? x - cx - t->box[q].hi.x : 0, dy = y < cy + t->box[q].lo.y ? cy + t->box[q].lo.y - y : y > cy + t->box[q].hi.y ? y - cy - t->box[q].hi.y : 0; if (dx * dx + dy * dy < REACH) { by = o; break; } } } }
    if (striker.made && !alive(&striker)) striker = (Carrier){0};
    if (by && !safe && !k->captor) {
        idle_[who] = 0; if (!striker.made && frames_ >= wait) { striker.id = 1; put_carrier(c, &striker, (V3){x - OX, k->pos.y - OY, 0}, 0); { u64 q = striker.made ? peek(striker.e + 544) : 0; if (q && peek(q + 40) == striker.e) { if (AT(q, 48, u8) & 1) plain(c, F_INHALE, q, 0, 0); } } wait_[who] = frames_ + 15; static int n; if (n++ < 40) api->log("star: %d %s reaches Kirby at %d %d\n", frames_, by->type + 27, m_(x), m_(k->pos.y)); sa_attacked(by); struck_by = by; struck_at = frames_; }
        if (striker.made) { f32 *l = &AT(AT(striker.e, 200, u64), 32, f32); l[0] = x - OX; l[1] = k->pos.y - OY; AT(AT(AT(striker.e, 224, u64), 16, u64), 261, u8) = 0; }
    } else if (striker.made && (safe || idle_[who]++ > 2)) { lose(c, &striker); striker = (Carrier){0}; }
}
static int ability_of(Obj *o);
/* Deluxe's Kirby strikes a small enemy by walking into it, and both are hurt. In the original a touch costs only Kirby, and its own test (strikes, above) decides when. The record of the hit names the kind of attack:
   receiver = contact object + 200; +1488 how many hits, +1508 the first one's kind = row of the game's table of attacks (as 0xafa178 reads it). Row 0 is the plain touch of a body, 4 points; every weapon has a row of its own */
static int touch_only(u64 cl) { u64 r = cl + 200; int n = (int)peek(r + 1488), kind = (int)peek(r + 1508); static int m; if (m++ < 200) api->log("adv: %d a hit of kind %d\n", frames_, n > 0 ? kind : -1); return n > 0 && !kind; }
/* what his scripts say about inhaling, given to the stand-in: the resist level (0 = caught at once, as any small enemy; his air balls, and fruit that cools
   or bursts, have 2 = not at all). The stand-in's own kind would be a heavy one that has to be tugged. The game keeps both in the enemy's receiver:
   open at +48, resist level at +120 / +124. The ability it gives is seen to in extras.c */
static int can_inhale(Obj *o) { return !o->vac_off && o->vac_res < 2; }
static void inhaling(Ctx *c, Carrier *k, Obj *o) {
    u64 q = peek(k->e + 544); if (!q || peek(q + 40) != k->e) { static int n; if (n++ < 3) api->log("star: no receiver found for %s\n", o->type + 27); return; }
    int yes = can_inhale(o), on = AT(q, 48, u8) & 1; { static int n; if (n++ < 6) api->log("star: receiver of %s: open %d, resist %d %d, need %d %d %d, counts %d %d %d %d\n", o->type + 27, on, AT(q, 120, int), AT(q, 124, int), AT(q, 128, int), AT(q, 132, int), AT(q, 136, int), AT(k->e, 48, int), AT(k->e, 52, u8), AT(k->e, 64, int), AT(k->e, 68, int)); }
#ifdef HALO_OLD
    AT(q, 120, int) = AT(q, 124, int) = o->vac_res;
#else
    AT(k->e, 68, int) = ability_of(o); AT(q, 120, int) = AT(q, 124, int) = o->vac_res;                                             /* the game shuts it itself while Kirby swallows: only what was shut here is opened here */
#endif
#ifdef BONE_DUMP
    { static int n; if (n < 3 && k->x != 0) { n++; for (int i = 0; i < 920; i += 8) { u64 a = peek(k->e + i); for (int j = 0; j < 400 && a > 0x10000; j += 8) { u64 b = peek(a + j); for (int z = 0; z < 3; z++) { u64 t = z == 0 ? b : z == 1 ? peek(b) : peek(b + 8); u64 w = t > 0x10000 ? peek(t) : 0; if ((u32)w == 0x70657453) { static char x[64]; u64 g; ReadProcessMemory((void *)-1, (void *)t, x, 60, &g); x[60] = 0; api->log("halo: stand-in +%d +%d %d: %s\n", i, j, z, x); } } } } } }
#endif
    if (yes ? k->shut && !on : on) { static int n; if (n++ < 60) api->log("star: %d %s %s be inhaled\n", frames_, o->type + 27, yes ? "can" : "cannot"); if (yes) { lose(c, k); return; } /* never opened again: that stops the game (seen in every one of six runs). A new stand-in, open from its birth, comes in the next frame */ plain(c, F_INHALE, q, 0, 0); k->shut = 1; } }
static int kirby_hits(Obj *o); static int blow_;
#ifdef TEST_STANDIN
#define ALL_HARMLESS (i & 1)
#else
#define ALL_HARMLESS 1
#endif
#define FOLLOWS(o, on) { int s_ = slot_of(o); dl_held[s_].hold = on; dl_held[s_].x = o->pos.x; dl_held[s_].y = o->pos.y; }
#define own_run(...)
static void carriers(Ctx *c) {
    static int logs, again[96]; if (frames_ < 5) logs = 0; for (int i = 0; i < 96; i++) {
        Obj *o = &pool_o[i]; Carrier *k = &car[i]; if (k->id && (!o->live || k->id != o->id)) lose(c, k); if (!o->live || !carried(o)) continue;
        V3 p = {o->pos.x + o->center.x - OX, o->pos.y + (o->center.y > 0 ? o->center.y - .5f : -.5f) - OY, 0};
        if (!k->id) {
            if ((o->sflag[0].on && o->hp <= 0) || (again[i] && (o->pos.x < W.view.lo.x - 1 || o->pos.x > W.view.hi.x + 1))) continue; if (frames_ < again[i] && again[i] - frames_ <= 15) continue;
            k->id = o->id; k->shut = 0; int ok = put_carrier(c, k, p, ability_of(o)); if (logs < 40 && logs++ < 40) api->log("star: carrier for %s: %d\n", o->type + 27, ok); if (!ok) { k->id = 0; again[i] = frames_ + 15; continue; }     /* the game has no room for one more: try again shortly */
        }
        if (!k->made) continue; if (!alive(k)) { int in = k->eaten || k->pull; k->made = 0; k->e = 0; if (logs < 400 && logs++ < 400) api->log("star: %d %s was %s\n", frames_, o->type + 27, in ? "swallowed" : k->struck ? "destroyed" : "left without a stand-in"); if (in) o->dying = 1; else if (!k->struck || !kirby_hits(o)) { k->id = 0; again[i] = frames_ + 15; } k->struck = 0; continue; }      /* a stand-in that ends without its crash was not struck: Deluxe takes away what is far outside the picture. His thing itself goes on, as its script has it */
        if (o->sflag[0].on && o->hp <= 0) { lose(c, k); k->id = o->id; continue; }      /* knocked away by player two: nobody touches it any more */
        /* Kirby's blows (from the newer Star Allies fight): the thrown cutter that stands in is a weapon (5 in its contact object, 0xd06a10), which his attacks pass; the game's enemies have 4 (0xc16818).
           Its health is at +464 {now, most}: any blow destroys an apple or a puff, as the original's star does */
        if (!k->pull) { u64 cl = contact(k->e), v = peek(peek(k->e + 464)); if (cl && AT(cl, 256, int) == 5) AT(cl, 256, int) = 4; if ((int)(u32)v < (int)(v >> 32) && touch_only(cl)) { int *hp = &AT(AT(k->e, 464, u64), 0, int); static int n; if (n++ < 60) api->log("adv: %d Kirby's body has touched %s: no blow\n", frames_, o->type + 27); hp[0] = hp[1]; v = peek(peek(k->e + 464)); }
          if ((int)(u32)v < (int)(v >> 32)) { api->log("adv: %d Kirby's blow takes %d of %d\n", frames_, (int)(v >> 32) - (int)(u32)v, (int)(v >> 32)); blow_ = (int)(v >> 32) - (int)(u32)v; int y = kirby_hits(o); lose(c, k); if (y) k->id = o->id; continue; } }
        inhaling(c, k, o); if (!k->made) continue;
        u64 cm = AT(AT(k->e, 224, u64), 16, u64), loc = AT(k->e, 200, u64), mv = AT(k->e, 216, u64); f32 *l = &AT(loc, 32, f32);
        /* once Kirby's inhale has caught it (the receiver then names Kirby's mouth, +80), it is the game's alone: it is only followed */
        { u64 q = peek(k->e + 544); int caught = q && peek(q + 40) == k->e && peek(q + 80); if (caught && !k->pull) { static int n; if (n++ < 200) api->log("star: %d Kirby's inhale has %s, %d %d from him\n", frames_, o->type + 27, m_(o->pos.x - heroes[0].pos.x), m_(o->pos.y - heroes[0].pos.y)); if (has(o->type, "Como.Como")) { own_run(o, "Scn.Step.Chara.Como.Como.Utility", "CreateThreadConstraint(Scn.Step.Chara.Obj)"); own_run(o, "Scn.Step.Chara.Como.Como.Utility", "CutThread(Scn.Step.Chara.Obj)"); } } k->pull = caught; }      /* the spider's thread tears: his own CaptureReceive */
        if (k->pull) { o->pos.x = l[0] + OX; o->pos.y = l[1] + (o->center.y > 0 ? .5f - o->center.y : .5f) + OY; o->vel = (V3){0, 0, 0}; k->x = l[0]; k->y = l[1]; FOLLOWS(o, 1) continue; } FOLLOWS(o, 0)
        AT(cm, 261, u8) = 0;
        l[0] = k->x = p.x; l[1] = k->y = p.y; AT(mv, 8, f32) = AT(mv, 12, f32) = 0;
#ifdef ATK_DUMP
        atk_table(); { static int n; static int last; if (last != k->id && n++ < 6) { last = k->id; show_attacks(o->type + 27, contact(k->e)); } }
#endif
#ifdef ATK_DUMP
        { f32 ox = heroes[0].pos.x - o->pos.x, oy = heroes[0].pos.y + .5f - (o->pos.y + o->center.y), rr = o->radius + .45f; static int n; if (ox * ox + oy * oy < rr * rr && n++ < 120) { u64 h = hero_(), iv = peek(h + 560); api->log("atk: %d touch %s %s, attacks %d, Kirby %d %d hp %d, invincible %d, carrier at %d %d, state %d %d\n", frames_, o->type + 27, o->state + 15, o->body_attacks, m_(heroes[0].pos.x), m_(heroes[0].pos.y), heroes[0].hp, (int)(peek(iv + 24) & 255), m_(l[0] + OX), m_(l[1] + OY), (int)(peek(contact(k->e) + 240) & 255), (int)(peek(contact(k->e) + 240) >> 8 & 255)); } }
#endif
        int harmless = ALL_HARMLESS || has(o->type, "DropStar") || !o->body_attacks; if (harmless && !k->off) { u64 cl = contact(k->e); if (cl) call(c, F_HITONLY, 1, (u64[]){cl}); k->off = o->sflag[0].on ? 2 : 1; }
        else if (!harmless && k->off == 2) lose(c, k);      /* it was only hurt and is back on its feet: a new stand-in, one that hurts again */
    }
}

/* the kind of enemy that stands in for his things (126) is a mini-boss's thrown cutter: a ring. The game shows it again whenever Kirby's inhale takes or
   loses it, so ring and shadow are put out right before every drawing of enemies (0xc7dc8c), in the way the game's own code hides one (0xbf0544) */
static ImportFn orig_show;
/* only while they are drawn: Kirby's inhale passes over things that are not shown */
static u8 *put_out[400]; static int nput; static void out(u8 *p) { if (*p && nput < 400) { *p = 0; put_out[nput++] = p; } }
static void unseen(Carrier *k) { if (!k->made || !k->e || !alive(k)) return; u64 cm = peek(peek(k->e + 224) + 16), s = peek(peek(k->e + 688) + 8); static int n;
    if (cm && AT(cm, 261, u8)) { out(&AT(cm, 261, u8)); if (n++ < 60) api->log("star: %d the stand-in's own picture was showing%s\n", frames_, k->pull ? ", in Kirby's inhale" : ""); }
#ifndef NO_OUT
    if (s) { static int q; if (AT(s, 320, u8) && q++ < 5) api->log("star: %d the stand-in's shadow was showing\n", frames_); out(&AT(s, 320, u8)); out(&AT(s, 296, u8)); }
#endif
    }
/* what the cutter ring starts for itself (0xd06a60...): its trail (effect 238, the pale yellow swooshes) and its spinning sound; when it ends
   (0xd06b10) effect 239 and a crash sound. None of it belongs to his things. */
static ImportFn orig_trail, orig_spin, orig_crash; static int hushed;
static void no_trail(Ctx *c, void *u) { (void)u; if (here_() && c->x[30] == G + 0xd06a78) { if (hushed++ < 3) api->log("star: %d a stand-in starts without the cutter's trail (effect %d)\n", frames_, (int)(u32)c->x[1]);
#ifndef KEEP_TRAIL    /* test only: the trail as it was */
        return;
#endif
        } orig_trail(c); }
static int unseen_sound(u64 source);      /* the module: this source belongs to a Kirby who only goes along unseen */
static void no_spin(Ctx *c, void *u) { (void)u; if (here_() && (c->x[30] == G + 0xd06adc || unseen_sound(c->x[0]))) return; orig_spin(c); }
static void no_crash(Ctx *c, void *u) { (void)u; if (here_()) { static int n; if (n++ < 3) api->log("star: %d a stand-in ends without the cutter's crash\n", frames_); u64 e = peek(c->x[0] + 8); for (int i = 0; i < 96; i++) if (car[i].made && car[i].e == e) car[i].struck = 1; c->x[0] = 1; return; } orig_crash(c); }
/* Deluxe's own Whispy script clears its enemies away when he is badly hurt (Enemy.Manager.reqDeadAllEnemyForBoss). Which of his things end then is Star Allies' script's to say (StateDamage: BossStagingUtil.ReqDeadAll...), and being cleared away is no blow of Kirby's */
static ImportFn orig_sweep; static int beaten; static void no_sweep(Ctx *c, void *u) { (void)u; if (here_() && !beaten) { static int n; if (n++ < 20) api->log("star: %d Deluxe wants to clear the enemies away: not here\n", frames_); return; } orig_sweep(c); }
#ifdef DRAW_LOG       /* test only: who draws models, from which frame on, and whether one of them is a stand-in's */
static ImportFn orig_add; static void add_w(Ctx *c, void *u) { (void)u; if (running) { static struct { u32 from; int n; } t[300]; static int tn; u32 f = (u32)(c->x[30] - G); int i = 0; while (i < tn && t[i].from != f) i++;
    if (i == tn && tn < 300) { t[tn++].from = f; api->log("draw: from frame %d on: caller %x\n", frames_, f); } if (i < tn) t[i].n++;
    for (int k = 0; k < 97; k++) { Carrier *q = k < 96 ? &car[k] : &striker; if (!q->made || !q->e) continue; u64 cm = peek(peek(q->e + 224) + 16); if (cm && peek(cm + 352) + 48 == c->x[0]) { static int z; if (z++ < 30) api->log("draw: %d A STAND-IN'S MODEL is drawn by %x\n", frames_, f); } } } orig_add(c); }
#endif
static void show_enemies(Ctx *c, void *u) { (void)u; nput = 0; if (running && the_boss && (!boss_home || peek(the_boss) == boss_home)) { for (int i = 0; i < 96; i++) if (car[i].id) unseen(&car[i]); unseen(&striker); } orig_show(c); while (nput) *put_out[--nput] = 1; }


/* ---- files */
static u8 *slurp(const char *path, int *n) { void *f = CreateFileA(path, 0x80000000u, 1, 0, 3, 0, 0); if (f == (void *)-1) return 0; u32 got = 0, z = GetFileSize(f, 0); u8 *b = VirtualAlloc(0, z + 16, 0x3000, 4); int ok = b && ReadFile(f, b, z, &got, 0); CloseHandle(f); *n = (int)got; return ok ? b : 0; }
__declspec(dllimport) int VirtualFree(void *, u64, u32); static void unslurp(u8 *b) { VirtualFree(b, 0, 0x8000); } static int mcmp_(const void *a, const void *b, int n) { const u8 *x = a, *y = b; for (int i = 0; i < n; i++) if (x[i] != y[i]) return 1; return 0; }
static int beaten;
#include "../adv_players.c"
static int held_[4], lost_[4];
#define held held_[who]
#define lost lost_[who]
static int hitter(void) { for (int i = 0; i < nhero; i++) { u64 h = player_(i), q = h ? peek(h + 496) : 0; int n = q ? (int)peek(q) : 0; if (n >= 1 && n <= 30) return i; } return 0; }      /* who has just hit him: the one who pauses */
//       /* what the game took from Kirby in this frame */
static int spat_at[4];
/* what his script asks of sound, music and camera */
static u64 bgm; static ImportFn orig_bgm;
static void t_bgm(Ctx *c, void *u) { bgm = c->x[0]; if (GetTickCount() - (u32)last_tick > 500) AT(bgm, 2059, u8) = 0;     /* the fight is over or was left: Deluxe's music again */
    static int n; if (n++ < 12) api->log("star: Deluxe asks for music %d\n", (int)c->x[2]); orig_bgm(c); }
#ifndef TEST_PAD
#define TEST_PAD "C:\\Games\\StarAllies\\fight\\test_pad"
#endif
#ifndef TEST_HITS
#define TEST_HITS "C:\\Games\\StarAllies\\fight\\test_hits.txt"
#endif
static int ready, plan[16][2], nplan;

/* ---- the fight */
static void hero_in(void) {
    u64 h = hero_(); ME->live = h != 0; if (!h) return; if (own_(who)) { lost = 0; return; } f32 *l = &AT(AT(h, 264, u64), 32, f32); Obj *o = ME; V3 was = o->pos; o->hero = 1; o->id = who + 1; o->pos = (V3){l[0] + OX, l[1] + OY, o->state[0] ? l[2] : 0}; o->vel = (V3){o->pos.x - was.x, o->pos.y - was.y, 0}; o->center = (V3){0, .5f, 0}; o->radius = .5f; { int now = AT(AT(h, 592, u64), 0, int); static int n; lost = frames_ > 5 && now < o->hp ? o->hp - now : 0; if (lost && n++ < 40) api->log("star: %d Kirby hurt for %d, %d left, at %d %d\n", frames_, o->hp - now, now, m_(o->pos.x), m_(o->pos.y)); o->hp = now; } o->hp_max = AT(AT(h, 592, u64), 4, int); if (o->vel.x > .01f) o->right = 1; if (o->vel.x < -.01f) o->right = 0; o->air = o->pos.y > W.ground + .1f; o->age++;
}
static void heroes_in(void) { u64 hm = AT(AT(the_boss, 0, u64), 384, u64); nhero = hm ? AT(hm, 312, int) : 0; if (nhero > 4) nhero = 4; for (who = 0; who < 4; who++) { if (who < nhero) hero_in(); else heroes[who].live = 0; } who = 0; }
static u64 camera_(void) { return AT(AT(AT(the_boss, 0, u64), 144, u64), 16, u64); }
static int last_hp; static f32 unit = 1;
static ImportFn orig_wait_begin, orig_wait, orig_each, orig_brain;
__declspec(dllimport) void Sleep(u32);
/* his health. The game takes every hit off its own counter {now, max, least, ...}, and Star Allies' script decides what follows; what the counter and the bar show is his script's health.
   The counter never stops a hit short (its least value is far below nothing), and right after each hit, when the game tells the bar (0xf9873c), the hit is read off and the counter put right again */
static ImportFn orig_gauge; static int struck_; static u64 the_gauge; static f32 gauge_was;
#define S0(c) (*(f32 *)((u8 *)(c) + 256))
static f32 share_(void) { return !whispy || whispy->hp <= 0 ? 0 : (f32)whispy->hp / whispy->hp_max; }
static void read_off(void) { u32 *h = AT(the_boss, 1032, u32 *); int now = (int)h[0]; if (now != last_hp) { if (now < last_hp && whispy->hp > 0) struck_ += last_hp - now; h[0] = last_hp; } }
static void gauge(Ctx *c, void *u) { if (running && whispy && !beaten && the_boss && c->x[0] == peek(peek(peek(peek(the_boss) + 232) + 208) + 10800)) { the_gauge = c->x[0]; read_off(); f32 v = share_() - (whispy->invincible > 0 ? 0 : struck_ * unit / whispy->hp_max); S0(c) = gauge_was = v > 0 ? v : 0; } orig_gauge(c); }
static void counter(Ctx *c) {      /* counter and bar as his script has it */
    u32 *h = AT(the_boss, 1032, u32 *); if (!h || !whispy || beaten) return; int on = whispy->hp > 0; h[2] = (u32)(on ? -1000000 : 1); h[6] = on; f32 n = whispy->hp / unit; int k = (int)n; if (k < n) k++; h[0] = k < 1 ? 1 : k; last_hp = (int)h[0];
    f32 v = share_(); if (orig_gauge && the_gauge && v != gauge_was) { gauge_was = v; u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = the_gauge; S0(c) = v; orig_gauge(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; } }
/* the arena's own controller, a part of the boss manager */
static u64 arena(void) { return peek(peek(the_boss) + 408) + 616; }
#include "../adv_deluxe.c"
