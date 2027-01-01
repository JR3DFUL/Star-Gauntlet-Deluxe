/* Star Allies' Whispy Woods in Kirby: Redream 1.0.0 (base game 1.0.0).
   His own scripts from Star Allies run here unchanged (mint_vm.c); sa_host.c answers what they ask of the engine. This file joins that to Deluxe:
   the pictures are Star Allies' models, drawn through the game's own model functions; Deluxe's Whispy is hidden and his attacks are switched off.
   Positions: Star Allies' arena minus (90, 2) = the ported room. */
#ifdef SA_BOSS
#include SA_BOSS      /* which boss: names, places, files. Without it Whispy Woods (or Yggy) */
#ifndef MODEL_INIT
#define MODEL_INIT "Normal"      /* his ModelDesc: InitNormal, or plain Init with "" */
#endif
#endif
#ifndef IS_BODY
#define IS_BODY(o) whole((o)->type, BOSS_BODY)      /* who can be struck. The whole name counts: "PonKon.PonKon" also stands in "PonKon.PonKonJr", and their young are enemies of their own */
#endif
#define VM_STEPS
#include "mint_vm.c"
#include "sa_host.c"
#define ME (&heroes[who])
#define S0(c) (*(f32 *)((u8 *)(c) + 256))      /* register s0 */
typedef struct { u64 x[32]; } Ctx; typedef void (*ImportFn)(Ctx *c);
typedef struct { int version; int (*hook)(u64, void (*)(Ctx *, void *), void *, ImportFn *); int (*hook_name)(const char *, void (*)(Ctx *, void *), void *, ImportFn *); int (*unhook)(int); int (*log)(const char *, ...); } KirbyModApi;
#undef G
#undef P
#define G 0x7100000000ull
#define AT(p, o, T) (*(T *)((u64)(p) + (o)))
#ifndef OX
#define OX 90.0f
#define OY 2.0f
#endif
#ifdef SA_BOSS
#elif defined(YGGY)      /* Yggy Woods: Star Allies' room Boss04 has the same boss as variation Ex with the other model */
#define VARIATION 3
#define MODEL 1
#else
#define VARIATION 1
#define MODEL 0
#endif
__declspec(dllimport) void *CreateFileA(const char *, u32, u32, void *, u32, u32, void *); __declspec(dllimport) int ReadFile(void *, void *, u32, u32 *, void *); __declspec(dllimport) u32 GetFileSize(void *, u32 *); __declspec(dllimport) int CloseHandle(void *); __declspec(dllimport) void *VirtualAlloc(void *, u64, u32, u32);
/* what this file takes from Windows is written down, so that it can leave the memory again (mod_stop, at the end) */
__declspec(dllimport) int VirtualFree(void *, u64, u32); enum { TOOK = 1024 }; static struct { void *p; u64 n; } took[TOOK]; static volatile long took_busy;
__declspec(dllimport) u32 GetTickCount(void);
/* at addresses nobody has had before (the place follows the clock), so that an old address of somebody else's, left over anywhere, never happens to lie in a block of ours: whatever points there means us */
static void *mem_at(u64 n, u32 how) { static u64 next; if (!next) __sync_val_compare_and_swap(&next, 0, 0x40000000000ull + ((u64)(GetTickCount() >> 4 & 0xffff) << 20)); void *p = 0; for (int i = 0; i < 64 && !p; i++) p = VirtualAlloc((void *)__sync_fetch_and_add(&next, (n + 0x1ffff) & ~0xffffull), n, how, 4); return p ? p : VirtualAlloc(0, n, how, 4); }
static void *mem_take(u64 n) { void *p = mem_at(n, 0x3000); if (!p) return 0; while (__sync_lock_test_and_set(&took_busy, 1)) {} int i = 0; while (i < TOOK && took[i].p) i++; if (i < TOOK) took[i].p = p, took[i].n = n; __sync_lock_release(&took_busy); return p; }
/* the scripts' memory: 48 MB of addresses, real only as far as it is used */
static int vm_more(int to) { if (!pool) { pool = mem_at(POOL, 0x2000); if (!pool) return 0; while (__sync_lock_test_and_set(&took_busy, 1)) {} int i = 0; while (i < TOOK && took[i].p) i++; if (i < TOOK) took[i].p = pool, took[i].n = POOL; __sync_lock_release(&took_busy); } to = (to + 0xfffff) & ~0xfffff; if (to > POOL) to = POOL; if (!VirtualAlloc(pool + pool_in, to - pool_in, 0x1000, 4)) return 0; pool_in = to; return 1; }
static void mem_give(void *p) { while (__sync_lock_test_and_set(&took_busy, 1)) {} for (int i = 0; i < TOOK; i++) if (took[i].p == p) { took[i].p = 0; break; } __sync_lock_release(&took_busy); VirtualFree(p, 0, 0x8000); }

static const KirbyModApi *api;

/* ---- functions of the game, called the way its own scripts call them: a block of 8-byte arguments, the answer goes in front of it */
enum { F_LOC, F_RECIPE, F_ENTRY, F_SLOTS, F_MODEL, F_ANIM, F_PLAY, F_SETFRAME, F_GETFILE, F_UPDATE, F_WORLD, F_VISIBLE, F_HURT, F_MAKE, F_KILL, F_HITONLY, F_KSHOW, F_OVER, F_QUAKE, F_SUB, F_SUBBIND, F_SUBCLEAR, F_SUBFRAME, F_STOP, F_BLUR, F_FINDCOL, F_SETCOL, F_INHALE, F_ANIMMEM, F_PLAYB, F_WON, F_TIME, F_ANIMNOW, F_ANIMPLAY, F_SAFE, F_UNSAFE, F_SHIELD, F_FALL, F_STARS, F_ONEUP, F_SENAME, F_SEID, F_ANIMAT, F_ANIMALL, F_ANIMRATE, F_ANIMBL, F_BARS, F_BARS_OFF, F_BARS_CUT, F_HUD_OUT, F_HUD_IN, F_DEMO, F_DEMO_END, F_MAPCOLL, F_GETTEX, F_GAUGE, F_GAUGE_UP, F_BGM_STOP, F_SKIP_ON, F_FADE_COL, F_FADE_OFF, F_FADE_IN, F_FADE_OUT, F_BAR_AWAY, F_ANIMCLEAR, F_NODEMTX, F_MTX, F_HUD_CUT, F_HUD_SET, F_SH_BASE, F_SH_TIE, F_SH_NEW, F_SH_DELETE, F_SH_MAN, F_SIGN_ON, F_SIGN_PRESS, F_SIGN_OFF, F_SIGN_DONE, F_LOC_END, F_RECIPE_END, F_MODEL_END, F_ANIM_END, F_DOF_END, F_VIBFILE, F_VIBYAML, F_VIBSTOP, F_VIBVOL, F_VIBREAD, F_HOLD, F_HOLD_END, F_FORE, F_FORE_OFF, NF };
static const u32 fn_at[NF] = {0x779630, 0x779f08, 0x77a03c, 0x77a138, 0x779ae0, 0x777278, 0x777718, 0x778418, 0x73b600, 0x7784b0, 0x779ce8, 0x793a04, 0x76c4cc, 0x784360, 0x78411c, 0x794888, 0x76c280, 0x796d90, 0x7955fc, 0x777784, 0x7785c8, 0x778a78, 0x778a1c, 0x765bbc, 0x78fca4, 0x873848, 0x884de0, 0xf7de10, 0x77a158, 0x777730, 0x796ef8, 0x796d68, 0x7782ac, 0x777a40, 0x76cd38, 0x76cd48, 0x76cc3c, 0x772f78, 0xf41cb8, 0xfaa608, 0x74cc64, 0x74cbb4, 0x778370, 0x7783c0, 0x778510, 0x777aa0, 0x769708, 0x76971c, 0x769788, 0x7699d0, 0x769a60, 0x76aae8, 0x76ab10, 0x76d998, 0x73b648, 0xfa8344, 0x7eb1a4, 0x10f9944, 0x776630, 0x76a05c, 0x769f94, 0x769fec, 0x76a034, 0x7696b4 /* Info.BossPanel.disappear */, 0x7782c4 /* Gobj.Anim.clear() */, 0x77a1dc /* Gobj.ModelRecipe.useNodeLocalMatrix */, 0x739250 /* G3d.Model.UpdateWorldMtx */, 0x769af0 /* InfoGameStatus.disappearFast */, 0x769b80 /* appearFast */, 0x869494, 0xafebd4 /* a shadow's client: its base part, its model (under.c) */, 0x531a90, 0x532430 /* the game's new and delete */, 0xafb4a4 /* a manager of shadows */, 0x7697fc, 0x769868, 0x76980c, 0x7698d4 /* Info.HeroPanel.helpShake*: tempt.c */, 0x779718, 0x779f34, 0x779b1c, 0x7772b0 /* the deletes of the first, second, fifth and sixth: made.c */, 0x6ebe24 /* and of the depth blur: depth.c */, 0x8a58e0, 0x8a5644, 0x8a430c, 0x715b70, 0x110a7b0 /* the shaking of the controllers (vib.c) */, 0x765c5c, 0x765d44 /* OStop.Manager.requestStopNormal, releaseStopNormal */, 0x76f754, 0x76f764 /* Hero.Model.setRenderFore, unsetRenderFore: tempt.c, rec_game */};
static ImportFn fn[NF]; static u64 argb[16]; static struct { u64 pad[17]; u64 *args; } fakef; static void *fakep = &fakef;
static void through(Ctx *c, void *u) { fn[(int)(u64)u](c); }
static void made(int k, u64 p);      /* made.c */
static u64 call(Ctx *c, int k, int n, const u64 *a) {
    u64 keep[31]; if (!fn[k]) return 0; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; for (int i = 0; i < n; i++) argb[2 + i] = a[i]; fakef.args = argb + 2; if (k != F_GETFILE && k != F_GETTEX && k != F_MAKE && k != F_HOLD) argb[1] = 0;
    c->x[0] = (u64)&fakep; fn[k](c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; made(k, argb[1]); return argb[1];
}
#define P(x) ((u64)(x))
static void plain(Ctx *c, int k, u64 a, u64 b, u64 d) { u64 keep[31]; if (!fn[k]) return; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = a; c->x[1] = b; c->x[2] = d; fn[k](c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }      /* an inner function of the game: arguments in the registers */
static u64 fl(f32 v) { union { f32 f; u32 u; } q = {v}; return q.u; }
static u64 file_of(Ctx *c, u64 boss, const char *path) { static u64 res; u64 repos = AT(AT(boss, 0, u64), 80, u64); res = 0; argb[1] = P(&res); call(c, F_GETFILE, 3, (u64[]){repos, P(path), 0}); return res; }
/* a motion file together with the file that holds its pictures (G3d.ResFileRepos.Get(string, ref ResFileRef), dx 8834dc -> 4f3304): the face animations only name their pictures, this attaches them. Without it a face stays empty */
static u64 motion_of(Ctx *c, u64 boss, const char *path, const char *model) { static u64 res, ref; ref = file_of(c, boss, model); if (!ref) return file_of(c, boss, path); u64 repos = AT(AT(boss, 0, u64), 80, u64); res = 0; argb[1] = P(&res); call(c, F_GETTEX, 3, (u64[]){repos, P(path), P(&ref)}); return res; }

static int m_(f32 f) { return (int)(f * 1000.0f); }
/* What of Deluxe's is still there. home_: the room's contents (a component of the stage) the boss belongs to. Deluxe takes the boss away in 99330c and the whole room in b0cc14; from then on their memory is somebody
   else's (room.c of the hub even empties it at once), so nothing may be read through them any more: boss_gone, room_gone, and room_end() below forgets the rest */
static u64 the_boss, his_ability, boss_home, home_; static int boss_gone, room_gone, room_over; static int who;      /* the player whose turn it is */
static u64 player_(int i) { u64 hm = home_ && !room_gone ? AT(home_, 384, u64) : 0; return hm && i < 4 && i < AT(hm, 312, int) ? AT(hm, 320 + 8 * i, u64) : 0; } static u64 hero_(void) { return player_(who); }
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
typedef struct { int id; u64 loc, model, anim, motion; char shown[96]; int bad; char pre[32]; int eye, tinted, nplay, started;  int bind; /* 1 + the bone his animations begin at, 0: all */ int sa, eye2, edit; } Pic; static Pic pic[96];
#define NPAR 48
typedef struct { u64 loc, model, anim; char name[32]; int busy, mem, ncol, naura; u64 col[16][3], aura[16][3]; int npar; struct { const char *name, *mat; u64 ref[3]; f32 def, now; int vec; f32 d[4]; } par[NPAR]; const char *off[NMESH]; } Spare;
#ifdef SA_BOSS
#define NSPARE 512
#else
#define NSPARE 256
#endif
static Spare spare[NSPARE]; static int nspare;       /* models are kept and used again: the game's own lists stay as they are */
static u64 callback, group; static Obj *whispy; static int running, frames_, errs;
/* is this still his fight? The players are asked every frame, he resets the count every frame; a pause stops both, leaving the room only him */
static int idle; static u64 known[4]; static int here_(void) { return running && idle < 240; }
static const char *tail(const char *s) { const char *r = s; for (; *s; s++) if (*s == '/') r = s + 1; return r; }
/* the tint each material of the game can take: where it is kept */
static void colours(Ctx *c, Spare *s) {
    u64 g = s->model + 48; s->ncol = 0; if (!s->model || !AT(g, 56, u64)) return; int n = AT(g, 242, u16); static u64 out[3], mat[2];
    for (int i = 0; i < n && s->ncol < 16; i++) { out[0] = out[1] = out[2] = 0; mat[0] = g; mat[1] = AT(g, 264, u64) + 128 * (u64)i; plain(c, F_FINDCOL, P(out), P(mat), P("colorAnimColor")); if (!out[0] || !out[1]) continue; for (int k = 0; k < 3; k++) s->col[s->ncol][k] = out[k]; s->ncol++; }
    s->naura = 0; if (s_eq(s->name, "TopL")) for (int i = 0; i < n && s->naura < 16; i++) { out[0] = out[1] = out[2] = 0; mat[0] = g; mat[1] = AT(g, 264, u64) + 128 * (u64)i; plain(c, F_FINDCOL, P(out), P(mat), P("DarkAuraSwitch")); if (!out[0] || !out[1]) continue; for (int k = 0; k < 3; k++) s->aura[s->naura][k] = out[k]; if (s->naura < 3) { u64 q = AT(AT(out[1], 0, u64), 80, u64) + 32 * (u64)(int)out[2]; api->log("star: aura value kind %d, now %d\n", AT(q, 16, u8), m_(AT(AT(out[1], 72, u64) + AT(q, 18, u16), 0, f32))); } s->naura++; }
    if (s->naura) api->log("star: dark aura on %d of his materials\n", s->naura);
    /* the values his scripts set themselves ("NoKey": no animation drives them) */
    static const char *own_[] = {"DarkAura_NoKey", "FireDamageCtrlNoKey", "ColorAnimNoKey", "ColorChangeNoKey", "ScaleVNoKey", "ScrollRandomizeNoKey", 0}; s->npar = 0;
    for (int w = 0; own_[w]; w++) for (int i = 0; i < n && s->npar < 24; i++) {
        static char pn[32]; cp(pn, own_[w], 32); out[0] = out[1] = out[2] = 0; mat[0] = g; mat[1] = AT(g, 264, u64) + 128 * (u64)i; plain(c, F_FINDCOL, P(out), P(mat), P(pn)); if (!out[0] || !out[1]) continue;
        int j = s->npar++; s->par[j].name = own_[w]; s->par[j].mat = 0; s->par[j].vec = 1; for (int k = 0; k < 3; k++) s->par[j].ref[k] = out[k]; u64 q = AT(AT(out[1], 0, u64), 80, u64) + 32 * (u64)(int)out[2]; s->par[j].def = s->par[j].now = AT(AT(out[1], 72, u64) + AT(q, 18, u16), 0, f32);
        static int tell; if (tell++ < 24) api->log("star: %s has %s, built in %d\n", s->name, own_[w], m_(s->par[j].def));
    }
    static int told; if (told++ < 16) api->log("star: %s can be tinted in %d of %d materials\n", s->name, s->ncol, n);
}
static void tint(Ctx *c, Pic *p, f32 r, f32 g, f32 b, f32 a) { static f32 v[4]; v[0] = r; v[1] = g; v[2] = b; v[3] = a; for (int i = 0; i < nspare; i++) if (spare[i].model == p->model) for (int k = 0; k < spare[i].ncol; k++) plain(c, F_SETCOL, P(spare[i].col[k]), P(v), 0); p->tinted = a != 0; }
/* a single number of a material, written the way the game's own function (884de0) writes a colour */
static void set_number(const u64 *r, f32 v) {
    u64 x = r[1], T = AT(AT(x, 0, u64), 80, u64); int i = (int)r[2]; u64 q = T + 32 * (u64)i; int dep = AT(q, 24, u16);
    if (AT(q, 20, int) >= 0) { AT(AT(x, 16, u64), i / 32 * 4, u32) |= 1u << (i & 31); AT(x, 44, u8) |= 1; } if (AT(T + 32 * (u64)dep, 20, int) >= 0) { AT(AT(x, 16, u64), dep / 32 * 4, u32) |= 1u << (dep & 31); AT(x, 44, u8) |= 1; }
    AT(AT(x, 72, u64) + AT(q, 18, u16), 0, f32) = v;
}
static void set_some(const u64 *r, const f32 *v, int n) { set_number(r, v[0]); u64 x = r[1], q = AT(AT(x, 0, u64), 80, u64) + 32 * (u64)(int)r[2]; for (int i = 1; i < n; i++) AT(AT(x, 72, u64) + AT(q, 18, u16) + 4 * i, 0, f32) = v[i]; }
static const char *mat_name(u64 g, int i) { u64 m = AT(AT(g, 264, u64) + 128 * (u64)i, 0, u64), n = m ? AT(m, 8, u64) : 0; return n ? (const char *)(n + 2) : ""; }      /* ResMaterial: its name, a string with its length before it */
#include "aura_curve.h"
static f32 aura_now; static void aura(Pic *p, Obj *o, int fresh) {
    f32 v = fresh ? 0 : aura_now; if (!fresh && s_eq(o->anim_name, "Angry")) v = aura_on[o->frame < 0 ? 0 : o->frame > 100 ? 100 : (int)o->frame]; if (!fresh && o->eye.on && s_eq(o->eye.name, "DarkAuraDisappear")) { f32 e = o->eye.frame; v = aura_off[e < 0 ? 0 : e > 40 ? 40 : (int)e]; if (v > aura_now) v = aura_now; }
    if (v == aura_now && !fresh) return; aura_now = v; for (int i = 0; i < nspare; i++) if (spare[i].model == p->model) for (int k = 0; k < spare[i].naura; k++) set_number(spare[i].aura[k], v);
    static int told; if (!fresh && (v == 1 || v == 0) && told++ < 8) api->log("star: %d dark aura %s\n", frames_, v ? "full" : "gone");
}
/* a part of the model by name on or off, the way G3d does it: one bit for each shape at 200, its number at 84 of the shape's data. The model has a mesh once per material: "R_LeafSideM__Leaf1C" */
static int part(u64 g, const char *want, int on) { int n = AT(g, 240, u16), hit = 0; u64 sh = AT(g, 256, u64), bits = AT(g, 200, u64); if (!AT(g, 56, u64) || !sh || !bits) return 0;
    for (int i = 0; i < n; i++) { u64 r = AT(sh, 112 * (u64)i, u64); const char *q = r ? AT(r, 8, const char *) : 0; if (!q) continue; q += 2; int k = 0; while (want[k] && q[k] == want[k]) k++; if (want[k] || (q[k] && !(q[k] == '_' && q[k + 1] == '_'))) continue;
        int x = AT(r, 84, u16); u32 *b = &AT(bits, x >> 5 << 2, u32); *b = on ? *b | 1u << (x & 31) : *b & ~(1u << (x & 31)); hit++; } return hit; }
static void parts(Pic *p, Obj *o, int fresh) {
    Spare *s = 0; for (int i = 0; i < nspare && !s; i++) if (spare[i].model == p->model) s = &spare[i]; if (!s) return;
    for (int z = 0; z < NMESH; z++) { const char *want = fresh ? 0 : o->no_mesh[z], **off = &s->off[z]; if (!want && !*off) continue; if (*off && *off != want) { int also = 0; for (int q = 0; q < NMESH && !fresh; q++) also |= o->no_mesh[q] && s_eq(o->no_mesh[q], *off); if (!also) part(s->model + 48, *off, 1); }
        int n = want ? part(s->model + 48, want, 0) : 0; if (want != *off) { static int told; if (told++ < 200) api->log("star: %d %s: %d pieces of %s hidden\n", frames_, s->name, n, want ? want : "-"); } *off = want; } }
/* what his scripts have set for this one goes to its materials; before they set anything, what the model has built in */
static void values(Pic *p, Obj *o, int fresh) {
    parts(p, o, fresh);
    for (int i = 0; i < nspare; i++) if (spare[i].model == p->model) { Spare *s = &spare[i]; for (int j = 0; j < s->npar; j++) {
        f32 v = s->par[j].def, x; const char *n; if (!fresh) for (int k = 0; (n = sa_material(o, k, &x)); k++) if (s_eq(n, s->par[j].name)) v = x;
        if (v == s->par[j].now) continue; s->par[j].now = v; set_number(s->par[j].ref, v); static int told; if (told++ < 30) api->log("star: %d %s %s is %d\n", frames_, s->name, s->par[j].name, m_(v)); } }
}
#include "cast.h"
/* swinging parts (swing.c): the arithmetic runs on the picture's own bones, once a frame after its animation, and then the model is worked out once more (sa 197ab0 -> 24040 -> 4ab50).
   While a thing stands still after a blow (HitStop) it is not stepped; what was set stays. A room model steps when its script says so (Gimmick.Dynamics.update) */
static unsigned char *swing_mem, *swing_end; static unsigned char *swing_take(int n) { if (swing_mem + n > swing_end) return 0; unsigned char *p = swing_mem; swing_mem += n; return p; }
static void swing_draw(Ctx *c, Pic *p, void *o, int still) { Swing *s = swing_of(o, 0); if (!s || !s->d.nask || !p->model || p->bad || (s->gm && !s->want && s->model)) return; u64 m = p->model + 48;
    if (s->model != m) { if (!s->mem) s->mem = mem_take(32 * DY_TREE); if (!s->mem) return; swing_mem = s->mem; swing_end = swing_mem + 32 * DY_TREE; s->d.take = swing_take; s->d.bad = 0; dyna_clear(m); dyna_make(c, m, &s->d); s->model = m; s->d.told = 0; s->frame = -1;
        static int t; if (t++ < 60) { int j = 0; for (int i = 0; i < s->d.n; i++) j += AT(s->d.tree[i], 56, int); api->log("star: %d swinging parts of %s: %d chains, %d joints%s\n", frames_, s->gm ? ((GModel *)o)->path : ((Obj *)o)->type, s->d.n, j, s->d.bad == 1 ? ", its model has no table for turned bones" : s->d.bad ? ", settings file not found" : ""); } }
    if (!s->d.n) return; for (int k = 0; k < 3; k++) if (s->d.told >> k & 1) dyna_set(c, &s->d, k); s->d.told = 0; if (still || s->frame == frames_) return; s->frame = frames_; s->want = 0; if (dyna_step(c, &s->d)) call(c, F_MTX, 1, (u64[]){m}); }
static void swing_reset(void) { for (int i = 0; i < 24; i++) { if (swing[i].mem) mem_give(swing[i].mem); m_set(&swing[i], 0, sizeof swing[i]); } }
#ifdef SA_BOSS
static int sa_picture(Ctx *c, Pic *p, Obj *o); static void sa_draw(Ctx *c, Pic *p, Obj *o), sa_turn_bone(Ctx *c, Pic *p, Obj *o);
#endif
static int make(Ctx *c, Pic *p, Obj *o) {
    p->sa = 0;
#ifdef SA_BOSS
    if (o == whispy && !o->model_path[0]) return 0; if (sa_picture(c, p, o)) return 1;
#endif
    char file[96], name[32]; int own = o == whispy; cp(p->pre, own ? "SA_" : tail(o->model_path), 32); if (!own) cat(p->pre, p->pre, "_", 32);
    int star_item = has(o->type, "Scn.Step.Item.") || has(o->type, "Kibidango"); int dee = 0; const char *fm = 0, *fa = 0, *fn = 0; for (int k = 0; k < NCAST; k++) { if (s_eq(o->type, cast[k].type)) dee = 1, fm = cast[k].model, fa = cast[k].motion, fn = cast[k].pool; else if (cast[k].gear && has(o->type, cast[k].gear)) dee = 1, fm = cast[k].gear_model, fa = cast[k].gear_motion, fn = cast[k].gear_pool; }
    /* the enemies Whispy and Yggy drop and what they hold, by type */
    static const struct { const char *type, *m, *a, *n; } FOLK[] = {
#ifndef YGGY
        {"Chara.GearModel", "Step/Chara/StarSword/Model", "Step/Chara/StarSword/Motion", "SwordFolk"}, {"Burningleo.Burningleo", "Step/Chara/StarBurningleo/Model", "Step/Chara/StarBurningleo/Motion", "LeoFolk"},
        {"Bladeknight.Bladeknight", "Step/Chara/StarBladeknight/Model", "Step/Chara/StarBladeknight/Motion", "KnightFolk"}, {"Chilly.Chilly", "Step/Chara/StarChilly/Model", "Step/Chara/StarChilly/Motion", "ChillyFolk"},
#else
        {"Burningleo.Burningleo", "Step/Chara/StarBurningleo/Model", "Step/Chara/StarBurningleo/Motion", "LeoFolk"}, {"WaterEnemy.WaterEnemy", "Step/Chara/StarWaterEnemy/Model", "Step/Chara/StarWaterEnemy/Motion", "WaterFolk"},
#endif
        {"Chara.GearModel", "Step/Chara/StarStickGear/Model", "Step/Chara/StarStickGear/Motion", "StaffFolk"}, {"Como.Como", "Step/Chara/StarComo/Model", "Step/Chara/StarComo/Motion", "ComoFolk"}, {"Como.Thread", "Step/Chara/StarComoThread/Model", "Step/Chara/StarComo/Motion", "ThreadFolk"}, {"StickEnemy", "Step/Chara/StarStick/Model", "Step/Chara/StarStick/Motion", "StickFolk"}};
    for (int k = 0; k < (int)(sizeof FOLK / sizeof *FOLK) && !dee; k++) if (has(o->type, FOLK[k].type)) dee = 1, fm = FOLK[k].m, fa = FOLK[k].a, fn = FOLK[k].n;
    if (!dee && has(o->type, "Waddledee")) dee = 1, fm = cast[0].model, fa = cast[0].motion, fn = cast[0].pool; if (!dee && has(o->type, "Gordo")) dee = 1, fm = "Step/Chara/StarGordo/Model", fa = "Step/Chara/StarGordo/Motion", fn = "GordoFolk"; if (dee) cp(p->pre, "SA_", 32); if (own || dee) { cp(file, dee ? fm : "Step/Chara/WhispyWoods/Model", 96); cp(name, "TopL", 32); } else { cp(file, star_item ? "Step/Chara/StarItems/Model" : "Step/Weapon/Whispy/Breath/Model", 96); cp(name, tail(o->model_path), 32); if (has(o->entry, "Vine")) cat(name, name, "Vine", 32); }
    for (int i = 0; i < nspare; i++) if (!spare[i].busy && s_eq(spare[i].name, dee ? fn : name)) { spare[i].busy = 1; p->loc = spare[i].loc; p->model = spare[i].model; p->anim = spare[i].anim; goto got; }
    if (nspare >= NSPARE) return 0; if (o->hero) o->anim_mem = 0; u64 f = file_of(c, the_boss, file); if (!f) { api->log("star: file not loaded: %s\n", file); return 0; }
    static const char *known[] = {"TopL", "AirBall", "Apple", "Cherry", "CherryGold", "BurstFruitBig", "BurstFruitBigVine", "BurstFruit", "BurstFruitVine", "DarkAirBall", "Tear", "DropStar", "DropStarMini", "DarkStar", "Blado", 0}; int ok = star_item; for (int i = 0; known[i]; i++) ok |= s_eq(known[i], name); if (has(o->type, "RestFire") || has(o->type, "RestIce") || (has(o->type, "Kibidango") && !o->model_path[0]) || has(o->type, "AbilityFighter.") || has(o->type, "MuscleChangeEffect")) return 0;      /* only an effect in the original too: fx.c, ride_put */
    if (!ok) { api->log("star: no picture yet for %s (%s %s)\n", o->type, o->model_path, o->entry); return 0; }
    static V3 zero; u64 r = call(c, F_RECIPE, 0, 0); call(c, F_ENTRY, 2, (u64[]){r, P(name)}); call(c, F_SLOTS, 2, (u64[]){r, 1 + (o->sub_slots > 0 ? o->sub_slots : own)});
    if (swing_of(o, 0)) call(c, F_NODEMTX, 2, (u64[]){r, 1});      /* its bones are turned from outside (Burning Leo, the water enemy) */
    if (o->anim_mem > 0) call(c, F_ANIMMEM, 2, (u64[]){r, o->anim_mem});      /* his long animations need more room than usual: without it they are not played at all */
    api->log("star: %s asks for %d bytes per animation, %d on top\n", o->type + 15, o->anim_mem, o->sub_slots);
    static u64 ref; ref = f;       /* his eyes have an animation of their own */
    p->loc = call(c, F_LOC, 1, (u64[]){P(&zero)}); p->model = call(c, F_MODEL, 3, (u64[]){r, P(&ref), p->loc}); p->anim = call(c, F_ANIM, 1, (u64[]){p->model}); 
    { Spare *s = &spare[nspare++]; s->loc = p->loc; s->model = p->model; s->anim = p->anim; s->busy = 1; cp(s->name, dee ? fn : name, 32); colours(c, s); }
    api->log("star: picture %s for %s\n", name, o->type + 15);
got: { const char *mo = dee ? fa : own ? "Step/Chara/WhispyWoods/Motion" : "Step/Weapon/Whispy/Breath/Motion"; p->motion = star_item ? file_of(c, the_boss, mo) : motion_of(c, the_boss, mo, file); } p->shown[0] = 0; p->eye = 0; p->started = 0; p->nplay = 0; tint(c, p, 0, 0, 0, 0); values(p, o, 1); if (own) aura(p, o, 1); return 1;
}
static void drop(Pic *p) { for (int i = 0; i < nspare; i++) if (spare[i].model == p->model) spare[i].busy = 0; if (p->loc) AT(p->loc, 36, f32) = -500; p->id = 0; p->model = 0; p->bad = 0; }
static int has_anim(const char *n) { static const char *w[] = {"AirBall_Main", "Apple_Appear", "Apple_Shake", "Cherry_Appear", "Cherry_Shake", "CherryGold_Appear", "CherryGold_Shake", "BurstFruitBig_Appear", "BurstFruitBig_CoolWait", "BurstFruitBig_PreExplosion", "BurstFruitBig_Wait", "BurstFruit_Appear", "BurstFruit_CoolWait", "BurstFruit_PreExplosion", "BurstFruit_Wait", "DarkAirBall_Main", "Tear_TearAppear", "Tear_TearDisappear", "Tear_TearWait", 0}; if (n[0] == 'D' && n[4] == 'S' && n[8] == '_') return 1; if (n[0] == 'S' && n[1] == 'A') return 1; for (int i = 0; w[i]; i++) if (s_eq(w[i], n)) return 1; return 0; }
static int shown(Obj *o) { return o->visible || (o->inst && o->age - o->mtx_age <= 1); }       /* or drawn in a group, as his falling apples are */
#ifdef BONE_DUMP
__declspec(dllimport) int WriteFile(void *, const void *, u32, u32 *, void *);
static void bone_dump(Pic *p, Obj *o) { static void *f; if (!f) f = CreateFileA("C:\\Games\\StarAllies\\dev\\out\\bones.bin", 0x40000000u, 0, 0, 2, 0, 0); static struct { char name[32], eye[32]; f32 fr, efr; int at, n; f32 m[80][16]; } r; u64 mt = AT(AT(p->model, 48 + 248, u64), 32, u64); if (!mt || (o != whispy && frames_ % 3)) return;
    m_set(&r, 0, sizeof r); cp(r.name, o->anim_name, 32); if (o == whispy && o->eye.on) cp(r.eye, o->eye.name, 32); if (o != whispy) { cp(r.eye, o->type + (s_len(o->type) > 30 ? s_len(o->type) - 30 : 0), 31); r.eye[31] = 1; } r.fr = o->frame; r.efr = o->eye.frame; r.at = frames_; r.n = 60; u64 got; ReadProcessMemory((void *)-1, (void *)mt, r.m, 60 * 64, &got); u32 w; WriteFile(f, &r, sizeof r, &w, 0); }
#endif
static void thread(Ctx *c, Pic *p, Obj *o);
#ifdef ALL_DUMP      /* test only: every bone of everything that is drawn, and the frames the game's own animation slots stand at (they drive the faces and colours too) */
__declspec(dllimport) int WriteFile(void *, const void *, u32, u32 *, void *);
static void face_dump(Pic *p, Obj *o) { static void *f; static int one; int who = o->hero ? 1 : has(o->type, "Waddledee.Waddledee") ? 2 : 0; if (!running || !who || o->owner || !p->anim) return; if (who == 2) { if (one && one != o->id) { static int seen; if (frames_ - seen < 5) return; one = o->id; } one = o->id; }
    if (!f) f = CreateFileA("C:\\Games\\StarAllies\\dev\\out\\face.bin", 0x40000000u, 0, 0, 2, 0, 0); static struct { char name[48]; int at, id, who; f32 fr, slot; u32 v[40][16]; } r; m_set(&r, 0, sizeof r); cp(r.name, p->shown, 48); r.at = frames_; r.id = o->id; r.who = who; r.fr = o->frame;
    u64 in = AT(p->anim, 0, u64), t = in ? AT(in, 2120, u64) : 0, q = t ? AT(t, 112, u64) : 0, g = q ? AT(q, 688, u64) : 0, got; if (!g) return; r.slot = AT(q, 76, f32); for (int z = 0; z < 40; z++) { u64 x = peek(g + 8 * z); if (x > 0x10000) ReadProcessMemory((void *)-1, (void *)x, r.v[z], 64, &got); else r.v[z][0] = (u32)x; } u32 w; WriteFile(f, &r, sizeof r, &w, 0); }
static void all_dump(Pic *p, Obj *o) { static void *f; if (!running || (o != whispy && frames_ % 2)) return; if (!f) f = CreateFileA("C:\\Games\\StarAllies\\dev\\out\\all.bin", 0x40000000u, 0, 0, 2, 0, 0);
    static struct { char type[32], name[48], eye[32]; f32 fr, efr, blend, rate, slot[4], srate[4], len, view[3], pos[3]; int at, id, nplay, hitstop, eyeon, hero, started, loop; u32 face; f32 m[80][16]; } r; m_set(&r, 0, sizeof r); int l = s_len(o->type); cp(r.type, o->type + (l > 31 ? l - 31 : 0), 32); cp(r.name, p->shown, 48); cp(r.eye, o->eye.name, 32);
    r.fr = o->frame; r.efr = o->eye.frame; r.blend = o->blend; r.rate = o->rate; r.len = o->anim_len; r.pos[0] = o->pos.x; r.pos[1] = o->pos.y; r.pos[2] = o->pos.z; r.at = frames_; r.id = o->id; r.nplay = o->nplay; r.hitstop = o->hitstop; r.eyeon = o->eye.on; r.hero = o->hero; r.started = p->started; r.loop = o->anim_loop;
    u64 in = p->anim ? AT(p->anim, 0, u64) : 0, t = in ? AT(in, 2120, u64) : 0; for (int i = 0; t && i < AT(t, 104, int) && i < 4; i++) { u64 q = AT(t, 112 + 8 * i, u64); if (!q) continue; r.slot[i] = AT(q, 76, f32); r.srate[i] = AT(q, 80, f32); u64 g = AT(q, 688, u64); r.face |= (u32)((AT(q, 264, u64) != 0) | (g && AT(g, 16, u64) ? 2 : 0) | (g && AT(g, 296, u64) ? 4 : 0)) << (4 * i); }
    u64 mt = peek(peek(p->model + 48 + 248) + 32), got; if (mt) for (int i = 0; i < 80; i++) if (!ReadProcessMemory((void *)-1, (void *)(mt + 64 * i), r.m[i], 64, &got)) break; u32 w; WriteFile(f, &r, sizeof r, &w, 0); }
#endif
static void draw(Ctx *c, Pic *p, Obj *o) {
    V3 at = o->pos; f32 *m = &AT(p->model, 4608, f32), sc = o->visible ? o->scale * o->scale_base * o->scale_model * o->scale_state : 0.0001f;
    if (o->rt_on && o->rt_own) { for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) m[3 * i + j] = o->rt[j][i]; at = (V3){o->rt[0][3], o->rt[1][3], o->rt[2][3]}; }
    else if (o->inst && o->age - o->mtx_age <= 1) { for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) m[3 * i + j] = o->mtx[j][i]; at = (V3){o->mtx[0][3], o->mtx[1][3], o->mtx[2][3]}; sc = o->mtx_sc; }
    else {
        V3 e[3]; sa_seen(o, e); for (int i = 0; i < 3; i++) { m[3 * i] = e[i].x; m[3 * i + 1] = e[i].y; m[3 * i + 2] = e[i].z; }
        at.x += o->view_off.x; at.y += o->view_off.y; at.z += o->view_off.z;
    }
    if (o->sq_n > 0 && o->sq_i > 0) { f32 k = o->sq_amt * m_sin(1.570796f * o->sq_i / o->sq_n); for (int i = 0; i < 3; i++) m[3 * i] *= 1 + .4f * k, m[3 * i + 1] *= 1 - k, m[3 * i + 2] *= 1 + .4f * k; }
    m[9] = m[10] = m[11] = 0; f32 *s = &AT(p->model, 4656, f32); s[0] = s[1] = s[2] = sc; if (o->st3.x != 0) { s[0] *= o->st3.x; s[1] *= o->st3.y; s[2] *= o->st3.z; } if (o->gsc.x != 0 && !(o->rt_on && o->rt_own)) { s[0] *= o->gsc.x; s[1] *= o->gsc.y; s[2] *= o->gsc.z; } for (int i = 0; i < 2; i++) if (o->nscale[i].x != 0) { s[0] *= o->nscale[i].x; s[1] *= o->nscale[i].y; s[2] *= o->nscale[i].z; }
#ifdef SA_BOSS
    if (o->con_on) { M34 q; obj_mtx(o, &q, 0); at = (V3){q.m[0][3], q.m[1][3], q.m[2][3]}; }
#endif
    at.x += o->shk.x; at.y += o->shk.y; at.z += o->shk.z;
    f32 *l = &AT(p->loc, 32, f32); l[3] = l[0]; l[4] = l[1]; l[5] = l[2]; l[0] = at.x - OX; l[1] = at.y - OY; l[2] = at.z;
#ifdef SA_BOSS
    if (p->sa) sa_draw(c, p, o); else {
#else
    {
#endif
    if (o->anim_name[0]) { char n[96]; cat(n, p->pre, o->anim_name, 96); if (has_anim(n)) { if (!s_eq(n, p->shown) || o->nplay != p->nplay) { p->nplay = o->nplay; static u64 ref; ref = p->motion; cp(p->shown, n, 96); static char nn[96]; cp(nn, n, 96); if (o == whispy) { static int k; if (k++ < 400) api->log("star: %d plays %s, %d frames\n", frames_, nn, (int)o->anim_len); } /* the point animations are bound from when none is named (888dd0 reads it at +32 to +48; Star Allies 5dd30 sets it from setAnimDefaultBindNodeIndex) */
        if (p->bind) { AT(p->anim, 40, u64) = AT(p->anim, 0, u64) + 48; AT(p->anim, 48, u64) = (u64)(p->bind - 1); AT(p->anim, 32, u64) = p->anim + 8; } if (o->blend > 0 && p->started) call(c, F_PLAYB, 4, (u64[]){p->anim, P(&ref), P(nn), fl(o->blend)}); else call(c, F_PLAY, 3, (u64[]){p->anim, P(&ref), P(nn)}); if (p->bind) AT(p->anim, 32, u64) = AT(p->anim, 40, u64) = AT(p->anim, 48, u64) = 0; p->started = 1; } call(c, F_SETFRAME, 2, (u64[]){p->anim, fl(o->frame)}); } } else if (p->started && p->shown[0]) { call(c, F_ANIMCLEAR, 1, (u64[]){p->anim}); p->shown[0] = 0; p->started = 0; }      /* ended without another (stick.c: gears_clear): it hangs as it was built */
    if (o == whispy && o->eye.on != p->eye && (!o->eye.on || !s_eq(o->eye.name, "DarkAuraDisappear"))) {      /* that one is of his materials only: aura() */      /* another animation on some of his bones */
        static const char *bone[] = {"TopL", "ControlL_P", "RootJ", "C_BodyToLeg_P", "C_BodyRotJ", "C_Body1J", "C_Body2J", "C_MouthJ", "R_EyeRootJ", "R_EyeTopJ", "R_EyeBottomJ", "L_EyeRootJ", "L_EyeTopJ", "L_EyeBottomJ"};
        if (!o->eye.on) call(c, F_SUBCLEAR, 2, (u64[]){p->anim, 0});
        else { static u64 ref; ref = p->motion; static char nn[96]; cat(nn, p->pre, o->eye.name, 96); call(c, F_SUB, 5, (u64[]){p->anim, 1, P(&ref), P(nn), P(bone[o->eye.node[0] < 14 ? o->eye.node[0] : 0])}); for (int i = 1; i < o->eye.n; i++) if (o->eye.node[i] < 14) call(c, F_SUBBIND, 3, (u64[]){p->anim, 1, P(bone[o->eye.node[i]])}); static int told; if (told++ < 20) api->log("star: %d own animation %s on %d bones, %d frames\n", frames_, nn, o->eye.n, (int)o->eye.len); }
        p->eye = o->eye.on; }
    if (o == whispy && o->eye.on && !s_eq(o->eye.name, "DarkAuraDisappear")) call(c, F_SUBFRAME, 3, (u64[]){p->anim, 0, fl(o->eye.frame)});
    values(p, o, 0); if (o == whispy) aura(p, o, 0); }
    Obj *fl_ = o->flash_of && o->flash_of->live && !o->flash.live ? o->flash_of : o;      /* FlashCtrl.setParent */
    if (fl_->flash.live) tint(c, p, fl_->flash.r, fl_->flash.g, fl_->flash.b, fl_->flash.a * fl_->flash.rate); else if (p->tinted) tint(c, p, 0, 0, 0, 0);
    /* our side steps the frames itself, where the original does: after the scripts, before the picture (players sa 218b30, all others 196adc -> 1aa62c). The game must not step them once more: every slot (body, own bones, face, colours) shows the frame it is told */
    if (p->started) { u64 in = AT(p->anim, 0, u64), l = in ? AT(in, 2120, u64) : 0; for (int i = 0; l && i < AT(l, 104, int) && i < 8; i++) { u64 q = AT(l, 112 + 8 * i, u64); if (q) AT(q, 80, f32) = 0; } }
    call(c, F_UPDATE, 1, (u64[]){p->anim}); call(c, F_WORLD, 1, (u64[]){p->model}); swing_draw(c, p, o, o->hitstop > 0); if (o->bone_on) thread(c, p, o);
#ifdef SA_BOSS
    if (p->sa && (o->node_dir_on || o->node_deg_on)) sa_turn_bone(c, p, o);
#endif
#ifdef ALL_DUMP
    all_dump(p, o); face_dump(p, o);
#ifdef TEST_VAC_RIGHT
    if (o == whispy && has(o->anim_name, "VacuumStart")) o->right = 1;
#endif
#endif
#ifdef BONE_DUMP
    bone_dump(p, o);
#endif
}
#include "glow.c"
#include "made.c"
static void pictures(Ctx *c) {
    for (int i = 0; i < 96; i++) { Obj *o = &pool_o[i]; Pic *p = &pic[i]; if (p->id && p->sa && !p->bad && o->edited && !p->edit) drop(p);      /* now it needs the table for turned bones */
        glow_step(c, i, o, o->visible ? o->scale * o->scale_base * o->scale_model * o->scale_state : .0001f); if (p->id && (!o->live || p->id != o->id)) drop(p); if (!o->live) continue; if (!p->id) { p->id = o->id; p->bad = !make(c, p, o); } if (!p->bad) draw(c, p, o); }
}

__declspec(dllimport) int ReadProcessMemory(void *, const void *, void *, u64, u64 *);
#ifdef TEST_VEH      /* test: where a fault in this file comes from (a fault on the game's own stacks ends the program without a word) */
__declspec(dllimport) void *LoadLibraryA(const char *); __declspec(dllimport) void *GetProcAddress(void *, const char *); __declspec(dllimport) int WriteFile(void *, const void *, u32, u32 *, void *); extern char __ImageBase;
static int veh_hex(char *b, u64 v) { for (int i = 0; i < 16; i++) b[i] = "0123456789abcdef"[v >> (60 - 4 * i) & 15]; b[16] = ' '; return 17; }
static long veh_(void **ep) { u8 *r = ep[0], *x = ep[1]; static int n; if (AT(r, 0, u32) != 0xC0000005u && AT(r, 0, u32) != 0xC00000FDu) return 0; u64 rip = AT(r, 16, u64), b = (u64)&__ImageBase; int mine = rip >= b && rip < b + 0x4000000; if (!mine && rip > 0x10000) { int k = 0; u64 sp = AT(x, 152, u64), v, g; for (int i = 0; i < 64 && !k; i++) if (ReadProcessMemory((void *)-1, (void *)(sp + 8 * i), &v, 8, &g)) k = v >= b && v < b + 0x4000000; if (!k) return 0; } if (n++ > 6) return 0;
    static char t[2400]; int l = veh_hex(t, AT(r, 0, u32)); l += veh_hex(t + l, rip - b); l += veh_hex(t + l, AT(r, 40, u64)); u64 sp = AT(x, 152, u64), v, g; int w = 0; for (int i = 0; i < 600 && w < 40; i++) if (ReadProcessMemory((void *)-1, (void *)(sp + 8 * i), &v, 8, &g) && v >= b && v < b + 0x4000000) l += veh_hex(t + l, v - b), w++; for (const char *s = vm_from; *s && l < 2000; s++) t[l++] = *s; t[l++] = ' '; for (const char *s = vm_last; *s && l < 2200; s++) t[l++] = *s; for (int i = 0; i < 6; i++) { t[l++] = ' '; for (const char *s = pool_o[i].state; *s && l < 2380; s++) t[l++] = *s; } t[l++] = '\n';
    void *f = CreateFileA("C:\\Games\\StarAllies\\work\\bosses4\\hi\\veh.txt", 4, 3, 0, 4, 0, 0); u32 q; WriteFile(f, t, (u32)l, &q, 0); __declspec(dllimport) int CloseHandle(void *); CloseHandle(f); return 0; }
static void veh_on(void) { static int on; if (!on++) ((void *(*)(u32, void *))GetProcAddress(LoadLibraryA("kernel32.dll"), "AddVectoredExceptionHandler"))(1, veh_); }
#endif
static u64 peek(u64 a) { u64 v = 0, got = 0; return ReadProcessMemory((void *)-1, (void *)a, &v, 8, &got) && got == 8 ? v : 0; }       /* reading what may not be there */
static int own_(int i);
/* ---- carriers: what Kirby touches, hits and swallows. Each is an enemy of the game's engine with no picture of its own; Star Allies' script says where it is */
typedef struct { int id; u64 e; u32 oid; f32 x, y; int pull, off, made, shut, eaten; int struck, hp, hurt; int seen, born; /* born: it could not be inhaled from its first frame on */ } Carrier; static Carrier car[96];
static u64 enemies(void) { return AT(home_, 400, u64); }
static int alive(Carrier *k) { u64 m = enemies(); int n = AT(m, 424, int); for (int i = 0; i < n && i < 20; i++) if (AT(m, 432 + 8 * i, u64) == k->e) return AT(k->e, 24, u32) == k->oid && !AT(k->e, 72, u8); return 0; }
static void lose(Ctx *c, Carrier *k) { if (k->e && alive(k)) call(c, F_KILL, 1, (u64[]){k->e}); k->id = 0; k->e = 0; k->pull = k->off = k->made = k->shut = k->eaten = k->struck = k->seen = k->born = 0; }
static int folk_a(Obj *o);
static int carried(Obj *o) { return o != whispy && (folk_a(o) || has(o->type, "AirBall") || has(o->type, ".Apple") || (has(o->type, "BurstFruit") && !has(o->type, "Vine") && !has(o->type, "RestFire")) || has(o->type, "Waddledee") || has(o->type, "StickEnemy.StickEnemy") || has(o->type, "Como.Como") || has(o->type, "DropStar")); }
/* the contact object of an enemy: known by the collision manager it shares with the boss's (his is at +1080; the body part at +200, its manager at +24, its state at +40) */
static u64 contact_at(u64 e, int *at_, int *in_);
static u64 contact(u64 e) { static int at = -1, in; return contact_at(e, &at, &in); }
/* the game's own player keeps his inside a block of his (hero + 448, there from + 8: dx ec0c6c to ec0d00), with one more set of attacks behind it (block + 4992) */
static u64 hero_cl(u64 h) { u64 b = h ? peek(h + 448) : 0; return b && the_boss && peek(b + 8 + 224) == peek(peek(the_boss + 1080) + 224) ? b + 8 : 0; }
static u64 contact_at(u64 e, int *at_, int *in_) {
#define at (*at_)
#define in (*in_)
    u64 mg = peek(peek(the_boss + 1080) + 224); if (!mg) return 0;
    if (at < 0) { at = 0; for (int q = 24; q < 2400 && !at; q += 8) { u64 v = peek(e + q); if (v > 0x10000 && !(v & 7) && !(v >> 47) && v != the_boss && peek(v + 224) == mg && peek(v + 216) == peek(peek(the_boss + 1080) + 216)) at = q, in = 0; }
        for (int q = 24; q < 2400 && !at; q += 8) { u64 w = peek(e + q); if (w <= 0x10000 || w & 7 || w >> 47) continue; for (int r = 16; r < 1600 && !at; r += 8) { u64 v = peek(w + r); if (v > 0x10000 && !(v & 7) && !(v >> 47) && v != the_boss && v != peek(the_boss + 1080) && peek(v + 224) == mg && peek(v + 216) == peek(peek(the_boss + 1080) + 216)) at = q, in = r; } }
        api->log("star: contact object at %d %d\n", at, in); }
    if (!at) return 0; u64 v = peek(e + at); if (in) v = peek(v + in); return v && peek(v + 224) == mg ? v : 0;
#undef at
#undef in
}
/* the game's own player strikes with a sword (Sword, its great form, Meta Knight): Star Allies gives exactly those attacks the element Counteract (Hero.Sword.AbilityStateBase, Hero.Metaknight.AbilityState), and its bosses have boxes that meet nothing else
   (sa_host.c: subHit). Where his attacks are now: the contact object's second collection (+4184), four branches from +32, of each the count (+16) and the shapes (+24): a line in the room (from, way) with a thickness (0x8e8238) */
static void swings(void) {
    u64 h = hero_(); if (!h || own_(who) || ME->captor || down[who].on || hxg[who].on) return; int kind = (int)(peek(peek(h + 544) + 48) & 0xffffffff), sword = kind == 1 || kind == 28 || kind == 35;
#ifdef TEST_CLASH
    int test = frames_ % 7 == 0; static int nt;
#else
    enum { test = 0 };
#endif
    if (!sword && !test) return; u64 cl = hero_cl(h); f32 S[33][5]; int n = 0;
    for (int k = 0; cl && k < 4; k++) { u64 b = peek(cl + 4216 + 8 * k); int m = b ? (int)(u32)peek(b + 16) : 0; for (int i = 0; i < m && i < 16 && n < 32; i++) { u64 s = peek(b + 24 + 8 * (u64)i); if (s < 0x10000) continue; f32 r[5]; u64 got = 0; if (!ReadProcessMemory((void *)-1, (void *)s, r, 20, &got) || got != 20) continue; S[n][0] = r[0] + OX; S[n][1] = r[1] + OY; S[n][2] = r[2]; S[n][3] = r[3]; S[n++][4] = r[4]; } }
#ifdef TEST_CLASH
    if (n && nt++ < 60) api->log("clash: %d ability %d, %d shapes, first %d %d way %d %d thick %d, player at %d %d\n", frames_, kind, n, m_(S[0][0]), m_(S[0][1]), m_(S[0][2]), m_(S[0][3]), m_(S[0][4]), m_(ME->pos.x), m_(ME->pos.y)); S[n][0] = ME->pos.x; S[n][1] = ME->pos.y + .5f; S[n][2] = S[n][3] = 0; S[n++][4] = 3;
#endif
    for (int t = 0; n && t < 96; t++) { Obj *o = &pool_o[t]; static Box3 ar[32]; int m = o->live && !o->dying && !o->owner ? sub_areas(o, 0x1000001, ar) : 0, hit = 0;
        for (int j = 0; j < m && !hit; j++) for (int i = 0; i < n && !hit; i++) for (int q = 0; q <= 16 && !hit; q++) { f32 x = S[i][0] + S[i][2] * q / 16, y = S[i][1] + S[i][3] * q / 16, px = x < ar[j].lo.x ? ar[j].lo.x : x > ar[j].hi.x ? ar[j].hi.x : x, py = y < ar[j].lo.y ? ar[j].lo.y : y > ar[j].hi.y ? ar[j].hi.y : y; if ((x - px) * (x - px) + (y - py) * (y - py) > S[i][4] * S[i][4]) continue;
            hit = 1; sub_struck(o, 1, 0x1000001, (V3){px, py, 0}, mid(ME), 0, who); static int told; if (told++ < 60) api->log("star: %d swords meet: player %d and %s at %d %d\n", frames_, who + 1, o->type + 15, m_(px), m_(py)); } } }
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
    k->e = out[1]; k->oid = AT(k->e, 24, u32); k->made = 1; k->x = p.x; k->y = p.y; k->hp = (int)(u32)peek(peek(k->e + 464)); k->hurt = 0; return 1;
}
/* his attacks with a reach of their own (growing puffs, leftover fire, his landing): where one of his boxes meets Kirby, a hidden carrier is put
   on Kirby, so that the game itself hurts him, with its flinch and its moment of safety */
static Carrier striker_[4]; static Obj *struck_by_[4]; static int struck_at_[4]; static Branch struck_q[4];
#define striker striker_[who]
#define struck_by struck_by_[who]
#define struck_at struck_at_[who]
#ifdef REACTIONS
static int beam(Ctx *c, Obj *by, Branch *t, f32 mx, f32 my, int safe);
#endif
static int tempt_hit(Ctx *c, int i, Obj *by, Branch *t, int safe); static Obj *tempt_blow(int to, f32 x, f32 y, Branch **q, f32 *mx, f32 *my); static int tempt_on(int i); static int tempt_state(int i, int take);      /* tempt.c */
static void strikes(Ctx *c) {
    Branch *hit_by = 0; f32 mx = 0, my = 0;
    static int idle_[4], wait_[4]; int wait = wait_[who]; if (frames_ < 5) { striker = (Carrier){0}; idle_[who] = wait_[who] = 0; return; } u64 h = hero_(); Obj *k = ME, *by = 0; if (!h || own_(who)) return; if (down[who].on || k->state[0]) { if (striker.made) { lose(c, &striker); striker = (Carrier){0}; } return; } f32 x = k->pos.x; int safe = (int)(peek(peek(h + 560) + 24) & 255), size = hero_body(who); if (hxg[who].on && safe_now(&ghosts[who]) >= 1) safe = 1;      /* a state that is done to him protects him as its own script says */
    for (int i = 0; i < 96 && !by; i++) { Obj *o = &pool_o[i]; if (!o->live || o->dying || car[i].pull) continue;      /* what he is swallowing does not hurt him */
        for (int b = 0; b < 9 && !by; b++) { Branch *t = b < 8 ? &o->atk[b] : &o->root; if (t->is_hit || !t->active || t->power <= 0 || t->power >= 999 || (b == 8 && o->sflag[0].on && !o->body_attacks)) continue;
            for (int q = 0; q < t->n && q < 8; q++) if (body_meets(o, t, q, x, k->pos.y, size)) { by = o; hit_by = t; mx = BOX_X(o, t, q); my = BOX_Y(o, t, q); break; } } }
    if (!by) by = tempt_blow(who, x, k->pos.y, &hit_by, &mx, &my); if (by && !k->captor && tempt_hit(c, who, by, hit_by, safe)) { if (striker.made) { lose(c, &striker); striker = (Carrier){0}; } return; }
#ifdef REACTIONS      /* series of hits and what they do to the player: a stage of its own, together with thrown, frozen, paralysed and pressed flat */
    if (beam(c, by, hit_by, mx, my, safe)) { if (striker.made) { lose(c, &striker); striker = (Carrier){0}; } return; }
#endif
    if (striker.made && !alive(&striker)) striker = (Carrier){0};
    if (by && !safe && !k->captor) {
        idle_[who] = 0; if (!striker.made && frames_ >= wait) { striker.id = 1; put_carrier(c, &striker, (V3){x - OX, k->pos.y - OY, 0}, 0); { u64 q = striker.made ? peek(striker.e + 544) : 0; if (q && peek(q + 40) == striker.e) { if (AT(q, 48, u8) & 1) plain(c, F_INHALE, q, 0, 0); } } wait_[who] = frames_ + 15; static int n; if (n++ < 40) api->log("star: %d %s reaches Kirby at %d %d\n", frames_, by->type + 27, m_(x), m_(k->pos.y)); sa_attacked(by); struck_by = by; struck_at = frames_; }
        struck_q[who] = *hit_by;
        if (striker.made) { f32 *l = &AT(AT(striker.e, 200, u64), 32, f32); l[0] = x - OX; l[1] = k->pos.y - OY; AT(AT(AT(striker.e, 224, u64), 16, u64), 261, u8) = 0; }
    } else if (striker.made && (safe || idle_[who]++ > 2)) { lose(c, &striker); striker = (Carrier){0}; }
}
static int ability_of(Obj *o);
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
    if (!k->seen) { k->seen = 1; k->born = !yes; }
    /* a stand-in that was shut from its first frame has no receiver the game could open (it reads through a null pointer and ends): what can be inhaled only later in its life gets a new, open one */
    if (yes && k->born) { static int n; if (n++ < 60) api->log("star: %d %s can be inhaled from now on: a new stand-in\n", frames_, o->type + 27); lose(c, k); return; }
    if (yes ? k->shut && !on : on) { static int n; if (n++ < 60) api->log("star: %d %s %s be inhaled\n", frames_, o->type + 27, yes ? "can" : "cannot"); if (yes) { lose(c, k); return; } /* never opened again: that stops the game (in all seven runs where it came up). A new stand-in, open from its birth, comes in the next frame */ plain(c, F_INHALE, q, 0, 0); k->shut = 1; } }
/* Kirby's blow has reached a stand-in (its health, at enemy+464, went down; the game itself would play its own half second of defeat first, his thing answers at once, as in Star Allies): who struck (the nearest of the game's own players), with what (fire as for Whispy), from his middle. The blow itself is an ability's plain one (sa_hit), with the power the game took off; a stand-in with nothing left means defeated. What no attack can reach
   in Star Allies (his air balls have no body to hit, the stars only one for the cook's pot: areas()) is not touched by it either, and gets a new stand-in */
static int kirby_hits(Obj *o, int power) {
    int w = 0; f32 best = 1e9f; for (int i = 0; i < nhero; i++) { if (own_(i) || !heroes[i].live) continue; f32 x = heroes[i].pos.x - o->pos.x, y = heroes[i].pos.y - o->pos.y, d = x * x + y * y; if (d < best) best = d, w = i; }
    if (tempt_on(w)) return 0; int keep = who; who = w; int kind = (int)(peek(peek(hero_() + 544) + 48) & 0xffffffff); who = keep; int fire = kind == 5 || kind == 29; Box3 ar[32]; if (!areas(o, fire ? 5 : 1, ar)) return 0;
    sa_break = 0; sa_element = fire ? 4 : 1; sa_hit(o, power, mid(o), (V3){heroes[w].pos.x, heroes[w].pos.y + .5f, 0}, 0, w); return 1; }
static void carriers(Ctx *c) {
    static int logs, again[96]; if (frames_ < 5) logs = 0; for (int i = 0; i < 96; i++) {
        Obj *o = &pool_o[i]; Carrier *k = &car[i]; if (!o->live) again[i] = 0; if (k->id && (!o->live || k->id != o->id)) lose(c, k); if (!o->live || !carried(o)) continue;
        V3 p = {o->pos.x + o->center.x - OX, o->pos.y + (o->center.y > 0 ? o->center.y - .5f : -.5f) - OY, 0};
        if (!k->id) {
            if ((o->sflag[0].on && o->hp <= 0) || (again[i] && (o->pos.x < W.view.lo.x - 1 || o->pos.x > W.view.hi.x + 1))) continue; if (frames_ < again[i] && again[i] - frames_ <= 15) continue;
            k->id = o->id; k->shut = 0; int ok = put_carrier(c, k, p, ability_of(o)); if (logs < 40 && logs++ < 40) api->log("star: carrier for %s: %d\n", o->type + 27, ok); if (!ok) { k->id = 0; again[i] = frames_ + 15; continue; }     /* the game has no room for one more: try again shortly */
        }
        if (!k->made) continue; if (!alive(k)) { int in = k->eaten || k->pull; k->made = 0; k->e = 0; if (logs < 400 && logs++ < 400) api->log("star: %d %s was %s\n", frames_, o->type + 27, in ? "swallowed" : k->struck ? "destroyed" : "left without a stand-in"); if (in) o->dying = 1; else if (k->hurt) { k->id = 0; again[i] = 0; } else if (!k->struck || !kirby_hits(o, 9999)) { k->id = 0; again[i] = frames_ + 15; } k->struck = 0; continue; }      /* a stand-in that ends without its crash was not struck: Deluxe takes away what is far outside the picture. His thing itself goes on, as its script has it */
        if (o->sflag[0].on && o->hp <= 0) { lose(c, k); k->id = o->id; continue; }      /* knocked away by player two: nobody touches it any more */
        if (!k->pull) { int h = (int)(u32)peek(peek(k->e + 464)); if (h < k->hp) { int d = k->hp - h; k->hp = h; api->log("star: %d Kirby's blow takes %d from %s's stand-in, %d left\n", frames_, d, o->type + 27, h); int y = kirby_hits(o, h > 0 ? d : 9999); k->hurt = 1;      /* the game ends a stand-in after any blow, his thing may live on: then it gets a new one, and that end is no second blow */
            if (h <= 0) { lose(c, k); if (y) k->id = o->id; else again[i] = frames_ + 15; continue; } } else k->hp = h; }
        inhaling(c, k, o); if (!k->made) continue;
        u64 cm = AT(AT(k->e, 224, u64), 16, u64), loc = AT(k->e, 200, u64), mv = AT(k->e, 216, u64); f32 *l = &AT(loc, 32, f32);
        /* once Kirby's inhale has caught it (the receiver then names Kirby's mouth, +80), it is the game's alone: it is only followed */
        { u64 q = peek(k->e + 544); int caught = q && peek(q + 40) == k->e && peek(q + 80); if (caught && !k->pull) { static int n; if (n++ < 200) api->log("star: %d Kirby's inhale has %s, %d %d from him\n", frames_, o->type + 27, m_(o->pos.x - heroes[0].pos.x), m_(o->pos.y - heroes[0].pos.y)); if (has(o->type, "Como.Como")) { own_run(o, "Scn.Step.Chara.Como.Como.Utility", "CreateThreadConstraint(Scn.Step.Chara.Obj)"); own_run(o, "Scn.Step.Chara.Como.Como.Utility", "CutThread(Scn.Step.Chara.Obj)"); } } k->pull = caught; }      /* the spider's thread tears: his own CaptureReceive */
        if (k->pull) { o->pos.x = l[0] + OX; o->pos.y = l[1] + (o->center.y > 0 ? .5f - o->center.y : .5f) + OY; o->vel = (V3){0, 0, 0}; k->x = l[0]; k->y = l[1]; continue; }
        AT(cm, 261, u8) = 0;
        l[0] = k->x = p.x; l[1] = k->y = p.y; AT(mv, 8, f32) = AT(mv, 12, f32) = 0;
#ifdef ATK_DUMP
        atk_table(); { static int n; static int last; if (last != k->id && n++ < 6) { last = k->id; show_attacks(o->type + 27, contact(k->e)); } }
#endif
#ifdef ATK_DUMP
        { f32 ox = heroes[0].pos.x - o->pos.x, oy = heroes[0].pos.y + .5f - (o->pos.y + o->center.y), rr = o->radius + .45f; static int n; if (ox * ox + oy * oy < rr * rr && n++ < 120) { u64 h = hero_(), iv = peek(h + 560); api->log("atk: %d touch %s %s, attacks %d, Kirby %d %d hp %d, invincible %d, carrier at %d %d, state %d %d\n", frames_, o->type + 27, o->state + 15, o->body_attacks, m_(heroes[0].pos.x), m_(heroes[0].pos.y), heroes[0].hp, (int)(peek(iv + 24) & 255), m_(l[0] + OX), m_(l[1] + OY), (int)(peek(contact(k->e) + 240) & 255), (int)(peek(contact(k->e) + 240) >> 8 & 255)); } }
#endif
        /* whom Kirby's attacks can strike: the game's enemies carry a 4 in their contact object (0xc16818), the thrown cutter that stands in changes it to 5 when it starts (0xd06a10: a weapon, a spat star flies through it).
           In Star Allies the thing's own hit boxes decide (areas(): apples and Waddle Dees have them, his air balls and the stars do not) */
        { u64 cl = contact(k->e); Box3 hb[32]; int to = areas(o, 1, hb) ? 4 : 5; if (cl && AT(cl, 256, int) != to && (AT(cl, 256, int) == 4 || AT(cl, 256, int) == 5)) { AT(cl, 256, int) = to; static int n; if (n++ < 40) api->log("star: %d %s %s be struck\n", frames_, o->type + 27, to == 4 ? "can" : "cannot"); } }
        int bare = o->no_body && !o->root.n; /* its script took its body's shapes away (BodyColl.clearNode): an apple that has bounced and rolls towards the picture's front (StateBoundNear) touches nobody any more */
        int harmless = has(o->type, "DropStar") || !o->body_attacks || bare; if (harmless && !k->off) { u64 cl = contact(k->e); if (cl) call(c, F_HITONLY, 1, (u64[]){cl}); k->off = o->sflag[0].on || bare ? 2 : 1; { static int n; if (bare && n++ < 20) api->log("star: %d %s has no body any more, at %d %d\n", frames_, o->type + 27, m_(o->pos.x), m_(o->pos.y)); } }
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
/* While Star Allies' entrance may be skipped, Deluxe's own fight script, which is through with its own entrance long before (frame 213), must not take the button away. Its calls for that (798328, 75cd50, 776630)
   switch the part off and then let its picture go with 8a7da0; that is where it is switched on again. When the picture goes because nobody has pressed for 180 frames, the part is still on, and it goes */
static ImportFn orig_skip; static void keep_skip(Ctx *c, void *u) { (void)u; if (here_() && SC.able && home_ && !room_gone) { u64 sk = peek(peek(home_ + 232) + 0x27b50); if (sk && c->x[0] == sk + 3592 && !AT(sk, 3628, u8)) { AT(sk, 3628, u8) = 1; AT(sk, 3624, int) = 1; static int n; if (n++ < 6) api->log("star: %d Deluxe's own end of the skip button left out\n", frames_); return; } } orig_skip(c); }
static ImportFn orig_trail, orig_spin, orig_crash; static int hushed;
static void no_trail(Ctx *c, void *u) { (void)u; if (here_() && c->x[30] == G + 0xd06a78) { if (hushed++ < 3) api->log("star: %d a stand-in starts without the cutter's trail (effect %d)\n", frames_, (int)(u32)c->x[1]);
#ifndef KEEP_TRAIL    /* test only: the trail as it was */
        return;
#endif
        } orig_trail(c); }
static void no_spin(Ctx *c, void *u) { (void)u; if (here_() && c->x[30] == G + 0xd06adc) return; orig_spin(c); }
static void no_crash(Ctx *c, void *u) { (void)u; if (here_()) { static int n; if (n++ < 3) api->log("star: %d a stand-in ends without the cutter's crash\n", frames_); u64 e = peek(c->x[0] + 8);
#ifdef TEST_LOOK      /* test only: who ends it */
    { static int m; if (m++ < 24) { u64 fp = c->x[29]; api->log("star: %d ends by %x", frames_, (u32)(c->x[30] - G)); for (int i = 0; i < 9 && fp > 0x10000; i++) { api->log(" %x", (u32)(peek(fp + 8) - G)); fp = peek(fp); } api->log("\n"); } }
#endif
    for (int i = 0; i < 96; i++) if (car[i].made && car[i].e == e) car[i].struck = 1; c->x[0] = 1; return; } orig_crash(c); }
/* Deluxe's own Whispy ends every enemy when he is badly hurt (the start of that state of his, 0xab50a8). Which of his things end then is Star Allies' script's to say (StateDamage: BossStagingUtil.ReqDeadAllWeapon, ReqDeadAllEnemyWeapon;
   apples and Waddle Dees stay), and being cleared away is no blow of Kirby's: the stand-ins stay */
static ImportFn orig_end; static void no_sweep(Ctx *c, void *u) { (void)u; if (here_() && c->x[30] == G + 0xab5104) for (int i = 0; i < 96; i++) if (car[i].made && car[i].e == c->x[0]) { static int n; if (n++ < 20) api->log("star: %d Deluxe wants to clear the enemies away: a stand-in stays\n", frames_); return; } orig_end(c); }
#ifdef DRAW_LOG       /* test only: who draws models, from which frame on, and whether one of them is a stand-in's */
static ImportFn orig_add; static void add_w(Ctx *c, void *u) { (void)u; if (running) { static struct { u32 from; int n; } t[300]; static int tn; u32 f = (u32)(c->x[30] - G); int i = 0; while (i < tn && t[i].from != f) i++;
    if (i == tn && tn < 300) { t[tn++].from = f; api->log("draw: from frame %d on: caller %x\n", frames_, f); } if (i < tn) t[i].n++;
    for (int k = 0; k < 97; k++) { Carrier *q = k < 96 ? &car[k] : &striker; if (!q->made || !q->e) continue; u64 cm = peek(peek(q->e + 224) + 16); if (cm && peek(cm + 352) + 48 == c->x[0]) { static int z; if (z++ < 30) api->log("draw: %d A STAND-IN'S MODEL is drawn by %x\n", frames_, f); } } } orig_add(c); }
#endif
static void under_all(Ctx *c); static void show_enemies(Ctx *c, void *u) { (void)u; nput = 0; if (running && home_ && !room_gone) { for (int i = 0; i < 96; i++) if (car[i].id) unseen(&car[i]); unseen(&striker); } orig_show(c); while (nput) *put_out[--nput] = 1; under_all(c); }

static int friend_shown(int i); static Pic fpic[2];
#ifdef SA_BOSS
static int gpic_model(int i, u64 *m); static const char *gpic_path(int i); static int gpic_group(int i);
#ifdef MEASURE
static void ms_model(const char *path, int drawn); static void ms_models(void);
#else
#define ms_model(p, d) (void)0
#define ms_models() (void)0
#endif
#endif
/* ---- on screen: every frame the game puts its models on lists to draw. In the place of Deluxe's Whispy go Star Allies' models */
static u64 dx_model; static ImportFn orig_list;
#include "screen.c"
/* a model may be drawn when each of its materials has its block of numbers for the graphics card (87e23c takes it without looking): one that has none yet is left out and named */
static int mats_ready(u64 model) { u64 g = model + 48; int n = AT(g, 242, u16), bad = 0; for (int i = 0; i < n; i++) { u64 m = AT(g, 264, u64) + 128 * (u64)i; if (!AT(m, 64, u64) || !(AT(m, 8, u16) & 1)) bad = 1 + i; } if (!bad) return 1;
    static int k; if (k++ < 40) { const char *w = "?"; for (int i = 0; i < nspare; i++) if (spare[i].model == model) w = spare[i].name; api->log("star: %d NOT READY to be drawn: %s, material %d of %d, flags %x, block %d\n", frames_, w, bad, n, AT(AT(g, 264, u64) + 128 * (u64)(bad - 1), 8, u16), AT(AT(g, 264, u64) + 128 * (u64)(bad - 1), 64, u64) != 0); } return 0; }
/* the draw order. Both games sort models and effects into numbered groups and draw them one after the other; the names are the same, Deluxe has a few more between them. Star Allies: Scn.Step.Core.GFXGroupKind (MapFar, FarFade, MapLand,
   MapLandFore, GimmickBack, Gimmick, Shadow, CharaBack, Chara, CharaSpecial, CharaFront, AfterPtcl, Halftone, FixedScreen, WorldFade, Fore, InfoModel, HeavyDemoForeBack, HeavyDemoFore, InfoBackEft, InfoEft); InfoModel comes straight after
   Fore (1bd9a8, 1bd9c0), so it goes to the end of Fore here. The dotted picture (12) is drawn by halfpic.c. Deluxe's groups: scene + 88, + 18376 + 8 times the number */
static int dx_group(int sa) { static const signed char t[21] = {1, 9, 4, 5, -1, 10, -1, 12, 13, 14, 15, 16, -1, -1, 17, 19, 19, 18, 20, 21, 23}; return sa >= 0 && sa < 21 ? t[sa] : -1; }
static u64 group_for(u64 g, int sa) {      /* g: the group Deluxe's own Whispy is put into; anything else than one of these groups is left as it is (shadows) */
    int k = dx_group(sa); u64 t = peek(peek(the_boss) + 88); if (k < 0 || !t) return g; int was = 0; while (was < 25 && peek(t + 18376 + 8 * (u64)was) != g) was++; if (was == 25 || was == k) return g;
    u64 to = peek(t + 18376 + 8 * (u64)k); static u8 said[21]; if (!said[sa]) { said[sa] = 1; api->log("star: %d draw group %d: Deluxe's %d instead of %d%s\n", frames_, sa, k, was, to ? "" : ", NOT THERE"); } return to ? to : g;
}
static u64 ride_group(u64 x, u64 g);
/* what stands outside the picture is left out one model at a time (878a14; the switch in what it is given: 120) */
static ImportFn orig_cull; static void cull_(Ctx *c, void *u) { (void)u; if (!cull_off || !running) { orig_cull(c); return; } u64 q = c->x[1]; u8 was = AT(q, 120, u8); if (was) AT(q, 120, u8) = 0; orig_cull(c); if (was) AT(q, 120, u8) = was; }
static void listed(Ctx *c, void *u) {
    static u64 seen[8]; static int ns, other; if (!dx_model || c->x[0] != dx_model + 48 || !running || boss_gone || room_gone) { if (running && the_boss) c->x[1] = ride_group(c->x[0], c->x[1]); orig_list(c); return; }
    u64 g = c->x[1], keep[31]; if (ns && g == seen[0]) screen_frame(); for (int i = 0; i < 31; i++) keep[i] = c->x[i]; int n = 0; for (int i = 0; i < 96; i++) if (pic[i].id && pic[i].model && !pic[i].bad && pool_o[i].live && shown(&pool_o[i]) && mats_ready(pic[i].model)) { for (int j = 0; j < 31; j++) c->x[j] = keep[j]; c->x[0] = pic[i].model + 48; c->x[1] = group_for(g, gfx_of(&pool_o[i])); orig_list(c); n++; if (glow[i].id && pool_o[i].visible) { for (int j = 0; j < 31; j++) c->x[j] = keep[j]; c->x[0] = glow[i].model + 48; c->x[1] = group_for(g, gfx_of(&pool_o[i])); orig_list(c); } }
    for (int i = 0; i < 2; i++) if (friend_shown(i)) { for (int j = 0; j < 31; j++) c->x[j] = keep[j]; c->x[0] = fpic[i].model + 48; c->x[1] = group_for(g, gfx_of(i ? &hxs[1].gear[1] : &heroes[1])); orig_list(c); n++; }
#ifdef SA_BOSS
    { u64 m; ms_models(); for (int i = 0, z; (z = gpic_model(i, &m)); i++) if (z > 1 && mats_ready(m)) { ms_model(gpic_path(i), 1); for (int j = 0; j < 31; j++) c->x[j] = keep[j]; c->x[0] = m + 48; c->x[1] = group_for(g, gpic_group(i)); orig_list(c); n++; } }
#endif
    for (int j = 0; j < 31; j++) c->x[j] = keep[j]; int k = 0; while (k < ns && seen[k] != g) k++; if (k == ns && ns < 8) { seen[ns++] = g; api->log("star: %d of his models on draw list %d\n", n, ns); }
}

/* ---- files */
static u8 *slurp(const char *path, int *n) { void *f = CreateFileA(path, 0x80000000u, 1, 0, 3, 0, 0); if (f == (void *)-1) return 0; u32 got = 0, z = GetFileSize(f, 0); u8 *b = mem_take(z + 16); int ok = b && ReadFile(f, b, z, &got, 0); CloseHandle(f); *n = (int)got; return ok ? b : 0; }
static void unslurp(u8 *b) { mem_give(b); } static int mcmp_(const void *a, const void *b, int n) { const u8 *x = a, *y = b; for (int i = 0; i < n; i++) if (x[i] != y[i]) return 1; return 0; }
static int beaten, broken_;      /* a file is missing: see broken() */
#define REVIVE 70      /* ChargeFrameKind.Revive, SettingInitializer */
#include "players.c"
#include "helping.c"
#include "ride.c"
#include "sound.c"
static u64 light_manager(void) { u64 d = the_boss ? AT(AT(the_boss, 0, u64), 288, u64) : 0; if (!d) return 0; u64 im = AT(d, 352, u8) && AT(d, 344, u64) ? AT(d, 344, u64) : d + 16; return AT(im, 104, u64); }
#include "light.c"
static int story_want; extern int friend_want;
#include "fx.c"
static int held_[4], lost_[4];
#define held held_[who]
#define lost lost_[who]
static int hitter(void) { for (int i = 0; i < nhero; i++) { u64 h = player_(i), q = h ? peek(h + 496) : 0; int n = q ? (int)peek(q) : 0; if (n >= 1 && n <= 30) return i; } return 0; }      /* who has just hit him: the one who pauses */
//       /* what the game took from Kirby in this frame */
static int spat_at[4];
#include "pain.c"
#ifdef REACTIONS
#include "hold.c"
#endif
/* what his script asks of sound, music and camera */
/* Deluxe's own music. The room of its Whispy Woods asks for BGM_LP_ORCH1 by itself (dx d70068 when it is loaded, 10253bc when it opens), through the requestor of the room (BGMController + 1696) and by no script: so that
   requestor is stopped when the fight begins, and again should the room ask later. When Kirby is beaten for good, Deluxe's state asks for silence before its own piece, as Star Allies' does (Hero.Damage.AnimScriptDead:
   SoundBGM.start(NO_SOUND)): his music ends there and then */
static u64 room_music; static ImportFn orig_bgm; static int bgm_mine;
static void room_quiet(Ctx *c) { if (!room_music) return; plain(c, F_BGM_STOP, room_music, 0, 0); api->log("star: %d Deluxe's own music is stopped\n", frames_); }
static void t_bgm(Ctx *c, void *u) {
    (void)u; u64 rq = c->x[0]; int prio = (int)c->x[3]; const char *s = (const char *)c->x[2]; int silence = s && s_eq(s, "_NO_SOUND"), on = bgm_mine && (here_() || (room_over && idle < 240)) && !beaten;
    static int n; if (n++ < 60) api->log("star: %d Deluxe asks for music %.40s, %d\n", frames_, s ? s : "-", prio); orig_bgm(c); if (!prio) room_music = rq;
    if (on && !prio && idle < 5 && !room_over) room_quiet(c); if (on && silence && prio) { want_music = -1; mus_cut = 1; bgm_mine = 0; } }
/* the long entrance of the story, StateAppear.onStart and onEnd, call for call:
   Hero.DemoUtil.DemoStart (DemoManager.startDemoMode) with DemoCtrl.setInterestPos(his place) = Hero.BossDemoCtrl.startBossDemoModeNormal(x, y) here: the players stand, turned to him; DemoEnd = endBossDemoMode;
   Info.CinemaScope.start / end / endNoAnim = CinemaScope.startShow(0) / startHide / hide; Info.GameStatus.startAnimOut / startAnimIn = InfoGameStatus.disappear / appear. The arena's StateAppearShort has none of it */
static void facing(u64 h, Obj *g); static int staged; static u64 demo_ctrl(void) { u64 h = hero_(), m = h ? peek(peek(h) + 384) : 0; return m ? m + 648 : 0; }
static u64 bits(f32 v) { union { f32 f; u32 u; } q = {.f = v}; return q.u; }
static void stage_(Ctx *c, int on, int cut) {
    u64 comp = AT(the_boss, 0, u64), bars = AT(comp, 488, u64), im = AT(comp, 232, u64), hud = im ? AT(im, 208, u64) : 0, demo = demo_ctrl(); if (!bars || !hud) return;
    if (on && cut && staged) return;      /* the bars of the scene before are still there */
    if (on) { staged = 1; if (demo) call(c, F_DEMO, 3, (u64[]){demo, bits(whispy->pos.x - OX), bits(whispy->pos.y - OY)}); call(c, F_BARS, 2, (u64[]){bars, 0}); call(c, F_HUD_OUT, 1, (u64[]){hud}); }
    else call(c, cut ? F_BARS_CUT : F_BARS_OFF, 1, (u64[]){bars});
    api->log("star: %d the bars %s, players in demo %d\n", frames_, on ? "come" : "go", demo ? AT(demo, 0, u8) : -1); }
/* the players' panels as the script wants them; while a scene runs they are away already */
extern int sa_panels_off, sa_status_off, sa_status_now; static int panels_out; static void panels_step(Ctx *c) { if (staged || !the_boss) return; int want = (sa_panels_off || sa_status_off) && !beaten && !fight_lost; if (want == panels_out) return; u64 im = AT(AT(the_boss, 0, u64), 232, u64), hud = im ? AT(im, 208, u64) : 0; if (!hud) return;
    panels_out = want; call(c, sa_status_now ? (want ? F_HUD_CUT : F_HUD_SET) : want ? F_HUD_OUT : F_HUD_IN, 1, (u64[]){hud}); api->log("star: %d the players' panels %s%s\n", frames_, want ? "go" : "come back", sa_status_now ? " at once" : ""); }
static void staging(Ctx *c) { if (!staged || mid_scene || has(whispy->state, "StateAppear")) return;
    staged = 0; demo_off(); u64 demo = demo_ctrl(), im = AT(AT(the_boss, 0, u64), 232, u64); if (demo) call(c, F_DEMO_END, 1, (u64[]){demo}); panels_out = sa_panels_off || sa_status_off; if (!panels_out) call(c, F_HUD_IN, 1, (u64[]){AT(im, 208, u64)}); api->log("star: %d Kirby may move\n", frames_); }
/* Info.BossPanel.startAnimOut and startAnimIn: his bar goes for a scene in the middle of the fight and comes back after it (Info.BossPanel.disappear and appear here) */
static int panel_want, panel_up, panel_gone, panel_kind; static void bar_away(Ctx *c) { u64 a = peek(peek(the_boss) + 232); if (a) a = peek(a + 208); u64 bar = a ? peek(a + 10800) : 0; if (!bar || !panel_up || panel_gone) return; call(c, F_BAR_AWAY, 1, (u64[]){bar}); /* the bar itself: call() makes the block of arguments */ panel_gone = 1; api->log("star: %d his bar goes for a scene\n", frames_); }
static void hear(Ctx *c) {
    static u32 state; last_tick = GetTickCount();
    for (int i = 0; i < 24; i++) if (voices[i].on && voices[i].owner > 0) { f32 g = 1; for (int k = 0; k < 96; k++) if (pool_o[k].live && pool_o[k].id == voices[i].owner) g = 1 - pool_o[k].se_less; voices[i].g = g; }
    for (int i = 0; i < W.nev; i++) { int id = W.ev[i].o ? W.ev[i].o->id : 0; switch (W.ev[i].what) {
        case EV_SE: sound_play(W.ev[i].a, id, W.ev[i].o ? 1 - W.ev[i].o->se_less : 1); break;
        case EV_SE_STOP: sound_stop(id, 0); break;
        case EV_BGM_PITCH: want_pitch = W.ev[i].s;
#ifdef PTEST
            api->log("pitch: %d now %d thousandths, piece %d at sample %d\n", frames_, m_(want_pitch), now_music, mus_pos);
#endif
            break;
        case EV_BGM: want_pos = (int)W.ev[i].x; want_in = (int)W.ev[i].y; want_out = (int)W.ev[i].z; want_wait = (int)W.ev[i].s; want_music = W.ev[i].a == 2147483647 ? -1 : W.ev[i].a & 0xffffff; break;
        case EV_DEAD: sound_stop(id, 1); break;
        case EV_STOP: call(c, F_STOP, 2, (u64[]){AT(AT(the_boss, 0, u64), 160, u64), (u64)W.ev[i].a}); stop_end = drawn_ + W.ev[i].a; api->log("star: %d everything stands still for %d\n", frames_, W.ev[i].a); break;
        case EV_PANEL: if (W.ev[i].a >= 0) { panel_want = 1; panel_kind = W.ev[i].a; if (sa_by_rate) panel_up = panel_gone = 0; } else if (W.ev[i].a == -2) bar_away(c); else if (W.ev[i].a == -3 && panel_gone) panel_gone = panel_up = 0, panel_want = 1; break;
        case EV_CINEMA: { int on = W.ev[i].a; for (int k = i + 1; k < W.nev && !on; k++) on = W.ev[k].what == EV_CINEMA && W.ev[k].a; if (on == W.ev[i].a) stage_(c, on, W.ev[i].b); break; }      /* one scene hands over to the next in the same frame: the bars stay */
        case EV_LIGHT: light_signal(W.ev[i].name); break;
        } }
    { u32 h = 0; for (const char *q = whispy->state; *q; q++) h = h * 31 + (u8)*q; if (h != state) { if (state) sound_stop(whispy->id, 1); state = h; } }
#ifdef SECOND_BOSS
    for (int i = 0; i < 96; i++) { static u32 st[96]; static int no[96]; Obj *o = &pool_o[i]; if (!o->live || o == whispy || !IS_BODY(o)) { no[i] = 0; continue; } u32 h = 0; for (const char *q = o->state; *q; q++) h = h * 31 + (u8)*q; if (h != st[i] && no[i] == o->id) sound_stop(o->id, 1); st[i] = h; no[i] = o->id; }
#endif
}
static void say(const char *s) { static int n; if (has(s, "no variable") || has(s, "no answer")) return; if (has(s, "answered by guess") || has(s, "NOBODY ANSWERS") || has(s, "space:") || has(s, "STOP") || n++ < 300) api->log("star: [%d] %s\n", W.frame, s); }      /* what nobody has written is always told, once each */
#ifndef TEST_PAD
#define TEST_PAD "C:\\Games\\StarAllies\\fight\\test_pad"
#endif
#ifndef TEST_HITS
#define TEST_HITS "C:\\Games\\StarAllies\\fight\\test_hits.txt"
#endif
static int ready, plan[16][2], nplan;
#include "extras.c"
#ifdef REAL_LAND
#include "land.c"
#endif
static int folk_a(Obj *o) { return folk_(o) != 0; }
#ifndef SA_BOSS
#define space_step()
static int space_room(void) { return 0; }      /* only the last boss has a fight in space */
#endif
#ifdef SA_BOSS
#include "boss_pic.c"
#include "space.c"
#include "measure.c"
static int gpic_group(int i) { GModel *g = &gmodels[roompic[i].g]; if (fade_kind == FD_SHOT && has(g->path, "winklestar")) return 15; return g->seen ? g->group : 8; }
static const char *gpic_path(int i) { return gmodels[roompic[i].g].path; }
static int gpic_model(int i, u64 *m) { if (i >= roompic_top) return 0; *m = roompic[i].p.model; return roompic[i].p.id && roompic[i].on && !roompic[i].p.bad && *m ? 2 : 1; }
#endif
static void pad_seen(u64 st, int id); static void tempt_pad(u64 st, int id);
static void test_p1(u64 st, int id); static void test_gift(u64 st, int id);
/* he runs out of the picture after the dark heart (Hero.Common.StateDemoWait, signal 18): twice to the right on the stick, the game's own way to run */
static int run_at[4]; static void run_pad(u64 st, int id) { int p = id == 32 ? 0 : id; if (p < 0 || p > 3 || !run_at[p]) return; int t = frames_ - run_at[p]; AT(st, 8, u64) = 0; AT(st, 16, int) = t < 4 || t >= 8 ? 32767 : 0; AT(st, 20, int) = 0; }
#ifdef PAD2
static void bot(u64 st);
#endif
#ifdef PAD2      /* test only: a second controller out of a file: fight frame, buttons, stick (0 none, 1 left, 2 right, 3 towards player 1), ... from that frame on */
static int pad2[64][3], npad2; static ImportFn orig_npad;
static int pad1[64][3], npad1; static int steps(const char *f, int (*to)[3]) { int n = 0, v = 0, in = 0, k = 0; u8 *b = slurp(f, &n); if (b) for (int i = 0; i <= n; i++) { if (i < n && b[i] >= '0' && b[i] <= '9') v = v * 10 + b[i] - '0', in = 1; else if (in) { if (k < 192) to[k / 3][k % 3] = v; k++; v = in = 0; } } return k / 3; }
static void npad(Ctx *c, void *u) { (void)u; u64 st = c->x[0], id = c->x[1]; int who_ = AT(id, 0, int); orig_npad(c); static int n; if (who_ != 1 && !(who_ == 0 && running && npad1)) pad_seen(st, who_); if (n++ < 3) api->log("star: pad %d is read\n", who_); if (who_ == 0 && running && npad1) { int b1 = 0, x1 = 0; for (int i = 0; i < npad1; i++) if (frames_ >= pad1[i][0]) b1 = pad1[i][1], x1 = pad1[i][2]; AT(st, 8, u64) = (u64)b1; AT(st, 16, int) = x1 == 1 ? -32767 : x1 == 2 ? 32767 : 0; AT(st, 20, int) = x1 == 4 ? -32767 : 0; pad_seen(st, 0); static int lx; if (x1 != lx || frames_ % 60 == 0) api->log("walk: %d player 1 at %d %d, stick %d, picture %d to %d, he %d\n", frames_, m_(heroes[0].pos.x), m_(heroes[0].pos.y), lx = x1, m_(W.left), m_(W.right), whispy ? m_(whispy->pos.x) : 0); } test_p1(st, who_); if (who_ == 0) { bot(st); } test_gift(st, who_); if (who_ == 0) pad_seen(st, 0); if (who_ != 1) { run_pad(st, who_); return; } int b = 0, x = 0; if (running) for (int i = 0; i < npad2; i++) if (frames_ >= pad2[i][0]) b = pad2[i][1], x = pad2[i][2];
    static int was; if (b != was) api->log("star: %d pad 2 holds %d\n", frames_, was = b); AT(st, 8, u64) = (u64)b; if (x == 3) { f32 d = heroes[0].pos.x - heroes[1].pos.x; x = d > 1 ? 2 : d < -1 ? 1 : 0; } AT(st, 16, int) = x == 1 ? -32767 : x == 2 ? 32767 : 0; AT(st, 20, int) = x == 5 ? 32767 : x == 6 ? -32767 : 0; pad_seen(st, 1); tempt_pad(st, 1); run_pad(st, 1); }
static void pad2_load(void) { npad1 = steps(TEST_PAD "1.txt", pad1); int n = 0, v = 0, in = 0, k = 0; u8 *b = slurp(TEST_PAD "2.txt", &n); if (b) for (int i = 0; i <= n; i++) { if (i < n && b[i] >= '0' && b[i] <= '9') v = v * 10 + b[i] - '0', in = 1; else if (in) { if (k < 192) pad2[k / 3][k % 3] = v; k++; v = in = 0; } } npad2 = k / 3; api->log("star: pad 2 has %d steps\n", npad2); }
#endif
static int load(void) {
    { extern f32 cam_box[4]; extern int cam_box_on; int n = 0; u8 *b = mod_read("data\\box.bin", &n); cam_box_on = b && n == 16; if (cam_box_on) m_cpy(cam_box, b, 16); }
    static const char *L[] = {"data\\App.bin", "data\\Default.bin", "data\\Step.bin", "data\\names.txt", "data\\anims.txt" /* lengths and loops of the animations */}; vm_log = say;
    for (int i = 0; i < 5; i++) { int n = 0; u8 *b = mod_read(L[i], &n); if (!b) return 0; if (i < 3) api->log("star: %s, %d scripts\n", L[i], vm_load(b, n)); else if (i == 3) vm_names((char *)b, n); else { sa_register(); sa_anims((char *)b, n); } }
#ifndef SHIP      /* tests only: hits out of a file; the version to play never looks for it (-DSHIP) */
    { int n = 0; u8 *b = slurp(TEST_HITS, &n); int v = 0, in = 0; if (b) for (int i = 0; i <= n; i++) { if (i < n && b[i] >= '0' && b[i] <= '9') v = v * 10 + b[i] - '0', in = 1; else if (in) { plan[nplan >> 1 & 15][nplan & 1] = v; nplan++; v = in = 0; } } nplan >>= 1; }
#endif
#ifdef TEST_VEH
    veh_on();
#endif
    extras_start(); sa_ghosts = 1; for (int i = 0; i < 4; i++) sa_thrown[i] = 0;
#ifdef SA_BOSS
    { int n = 0; u8 *b = mod_read("data\\bones.bin", &n); if (!b) return 0; sa_bones(b, n); b = mod_read("data\\first.bin", &n); for (int i = 0; b && i + 172 <= n; i += 172) sa_first((char *)b + i, (char *)b + i + 96, (char *)b + i + 128, AT(b, i + 160, f32), AT(b, i + 164, f32), AT(b, i + 168, f32)); api->log("star: %d first values\n", n / 172); b = mod_read("data\\cams.txt", &n); if (b) sa_cams((char *)b, n); }
#endif
    return 1;
}

/* ---- light */
#ifdef LIGHT_DUMP
__declspec(dllimport) int WriteFile(void *, const void *, u32, u32 *, void *);
/* the light manager and everything it points to, three steps deep: records of address + 4096 bytes, "from" = where the pointer was */
static void light_dump(void) {
    enum { MAX = 12000 }; u64 m = light_manager(); if (!m) return; u64 *q = mem_take(MAX * 24); u8 *pg = mem_take(4096); int n = 0, h = 0; u32 w;
    void *f = CreateFileA("C:\\Games\\StarAllies\\notes\\lightset.bin", 0x40000000u, 0, 0, 2, 0, 0); if (f == (void *)-1) return;
    for (int k = 0; k < 15; k++) { q[n * 3] = m + 4096 * k; q[n * 3 + 1] = 0; q[n * 3 + 2] = 0; n++; }
    for (int k = 0; k < 24; k++) { q[n * 3] = AT(m, 520, u64) + 4096 * k; q[n * 3 + 1] = 0; q[n * 3 + 2] = 3; n++; }
    for (; h < n; h++) {
        u64 a = q[h * 3], got = 0; if (!ReadProcessMemory((void *)-1, (void *)a, pg, 4096, &got)) continue;
        WriteFile(f, &q[h * 3], 24, &w, 0); WriteFile(f, pg, 4096, &w, 0); if (q[h * 3 + 2] >= 3) continue;
        for (int i = 0; i < 512 && n < MAX; i++) { u64 p = ((u64 *)pg)[i]; if (p < 0x10000 || p >> 47 || p & 7 || (p >= G && p < G + 0x2000000) || (p >= m && p < m + 118488)) continue; int k = 0; for (; k < n; k++) if (p >= q[k * 3] && p < q[k * 3] + 2048) break; if (k < n) continue; q[n * 3] = p; q[n * 3 + 1] = a + 8 * i; q[n * 3 + 2] = q[h * 3 + 2] + 1; n++; }
    }
    CloseHandle(f); api->log("star: light objects written %d\n", n);
}
#endif

/* ---- the fight */
static void hero_in(void) {
    u64 h = hero_(); ME->live = h != 0; if (!h) return; if (own_(who)) { lost = 0; return; } f32 *l = &AT(AT(h, 264, u64), 32, f32); Obj *o = ME;
    if (mid_scene && o->placed && !o->state[0] && !o->captor && !hxg[who].on && !down[who].on) { o->placed = 0; l[0] = o->pos.x - OX; l[1] = o->pos.y - OY; u64 v = peek(h + 280); if (v) { AT(v, 8, u64) = 0; AT(v, 16, f32) = 0; } u64 a = peek(peek(h + 304) + 24); if (a) facing(h, o); api->log("star: %d the scene puts player %d at %d %d, facing %s\n", frames_, who + 1, m_(o->pos.x), m_(o->pos.y), o->right ? "right" : "left"); }      /* Dedede's change: the players stand 5 and more away from him, turned to him */
    V3 was = o->pos; o->hero = 1; o->id = who + 1; o->pos = (V3){l[0] + OX, l[1] + OY, o->state[0] ? l[2] : 0}; o->prev = o->age ? was : o->pos; /* Hero.Location.prevPos: what follows a player asks for it */ o->vel = (V3){o->pos.x - was.x, o->pos.y - was.y, 0}; o->center = (V3){0, .5f, 0}; o->radius = .5f; { int now = AT(AT(h, 592, u64), 0, int); static int n; lost = frames_ > 5 && now < o->hp ? o->hp - now : 0; if (lost && n++ < 40) api->log("star: %d Kirby hurt for %d, %d left, at %d %d\n", frames_, o->hp - now, now, m_(o->pos.x), m_(o->pos.y)); o->hp = now; } o->hp_max = AT(AT(h, 592, u64), 4, int); { u64 a = peek(peek(h + 304) + 24), q = a ? peek(a + 5784) : 0; if (q && !hxg[who].on) o->right = AT(q, 0, u8) != 0; }      /* which way he faces: see facing() */ o->air = o->pos.y > ground_of(o->pos.y) + .1f; o->age++;
    { extern int hero_foot[4]; u64 g = AT(h, 248, u64), q = AT(h, 576, u64), v = AT(h, 896, u64); hero_foot[who] = (g && !AT(g, 0, u8)) | (q && AT(q, 57, u8)) << 1 | (v && AT(v, 8, u8)) << 2; }      /* Hero.footState, stateChecker, waterCtrl: for the camera */
}
/* where a lost player flies back to (Deluxe's StateSpaceJump). The host's first state chooses a fixed place (ab6320: 2 in the list of the players at +2068; with 0 or 1 whoever is outside dies, e72440) and names none, so it was 0/0,
   under the floors. Star Allies brings a lost hero to the leader (Scn.Step.Hero.Common.StateSpaceJump: InitiativeManager.takerNoHighest), and no boss of it asks for another place: so the place is where player one is; if he is
   dead, gone or outside himself, where the next one is, and if there is nobody, where the last one was */
static void way_back(u64 list) { f32 *to = list ? &AT(list, 2072, f32) : 0; if (!to) return;
    for (int i = 0; i < nhero; i++) { u64 h = player_(i); if (!h || AT(AT(h, 592, u64), 0, int) <= 0) continue; f32 *l = &AT(AT(h, 264, u64), 32, f32), x = l[0] + OX, y = l[1] + OY;
        if ((to[0] || to[1]) && (x < W.cage.lo.x || x > W.cage.hi.x || y < W.cage.lo.y || y > W.cage.hi.y)) continue; to[0] = l[0]; to[1] = l[1]; to[2] = 0; return; } }
static void heroes_in(void) { u64 hm = AT(AT(the_boss, 0, u64), 384, u64); nhero = hm ? AT(hm, 312, int) : 0; if (nhero > 4) nhero = 4; way_back(hm); for (who = 0; who < 4; who++) { if (who < nhero) hero_in(); else heroes[who].live = 0; } who = 0; }
static u64 camera_(void) { return home_ && !room_gone ? AT(AT(home_, 144, u64), 16, u64) : 0; }
static void hold(void) {
    u64 cam = camera_(), lock = AT(AT(AT(the_boss, 0, u64), 144, u64), 24, u64); f32 x = W.cam_target.x + W.quake.x - OX, y = W.cam_target.y + W.quake.y - OY, h = W.cam_height / 2, w = h * AT(cam, 200, f32);
    /* inside these Deluxe holds its players: the edge of the fight's own view, not of the picture, or a scene that goes near pulls them along */
    AT(cam, 120, f32) = W.cage.lo.x - OX; AT(cam, 128, f32) = W.cage.hi.x - OX; AT(cam, 124, f32) = W.cage.lo.y - OY; AT(cam, 132, f32) = W.cage.hi.y - OY;
    AT(lock, 32, f32) = AT(lock, 36, f32) = W.cam_height;
    for (int o = 1816; o <= 1832; o += 16) { AT(lock, o, f32) = x - w; AT(lock, o + 4, f32) = y - h; AT(lock, o + 8, f32) = x + w; AT(lock, o + 12, f32) = y + h; }
    /* these are only the bounds: the view itself (+16) would slowly glide into them, and Deluxe's first zoom onto Kirby lies on top. Star Allies begins every room without either (Camera.Setup.Exec: NoInterpOneShotFilter for 2 frames; MainFilterFirstZoom only in the first map of a stage), and after that the blending of his camera filters is done by the scripts (sa_host.c: camera) */
    AT(cam, 16, f32) = x - w; AT(cam, 20, f32) = y - h; AT(cam, 24, f32) = x + w; AT(cam, 28, f32) = y + h; AT(lock, 2462, u8) = 1; AT(lock, 1800, u32) = AT(lock, 1804, u32) = AT(lock, 1808, u32) = 0;      /* CameraController.cancelIntp, cancelFirstZoom */
#ifdef CULL_LOG      /* test: every step in which Deluxe shakes the camera, and every tenth in which the boss's own scripts do */
    { static int at; u32 *b = AT(the_boss, 1032, u32 *); if (frames_ != at) { at = frames_; if (AT(lock, 1556, int)) api->log("quake: %d Deluxe's %d, boss %d of %d\n", frames_, AT(lock, 1556, int), b ? (int)b[0] : -1, b ? (int)b[1] : -1); if ((W.quake.x != 0 || W.quake.y != 0) && frames_ % 10 == 0) api->log("quake: %d his own %d %d, boss %d of %d\n", frames_, m_(W.quake.x), m_(W.quake.y), b ? (int)b[0] : -1, b ? (int)b[1] : -1); } }
#endif
    /* the entrance of Deluxe's Whispy, unseen behind him, shakes the camera by two or three points for two seconds (ReqQuake): not his. Later on such a shake is Kirby's (his abilities) and stays */
#ifdef SA_BOSS
    if (frames_ < 240) {
#else
    if (has(whispy->state, "StateSleep") || has(whispy->state, "StateAppear")) {
#endif
        static int n; if (AT(lock, 1556, int) && n++ < 5) api->log("star: %d Deluxe's own shake %d left out\n", frames_, AT(lock, 1556, int)); AT(lock, 1556, u64) = 0; }
}
/* which way the camera looks (Camera.Filter.setCamFront, setCamUp). Everything that is drawn in a room asks adcd74(out, the room's camera) for the view, four columns of three: here it gets the view from the
   same distance to the same point, seen from the other side */
/* The view is Star Allies' own, in every fight: the eye stands half the height of the view by the tangent of half the opening away from the point it looks at (184f90: cam_far), 20 degrees where no filter opens it
   further (180ff0). Nothing of it comes from Deluxe's camera, which keeps its eye about 40 away, narrows its opening instead, and has limits to both: with it the ship's fight against Void Termina stood several times too near.
   Whoever draws asks add538(the room's camera) for the opening in degrees and adcd74(out, the room's camera) for the view, four columns of three */
static f32 own_fov = 20; static int ours(u64 k) { return running && here_() && the_boss && W.cam_open > 1 && W.cam_height > .1f && AT(k, 16, u64) == camera_(); }
static ImportFn orig_fov; static void fov_(Ctx *c, void *u) { (void)u; u64 k = c->x[0]; orig_fov(c); if (ours(k)) own_fov = S0(c), S0(c) = W.cam_open; }
static ImportFn orig_view; static void view_(Ctx *c, void *u) {
    (void)u; f32 *m = (f32 *)c->x[0]; u64 k = c->x[1]; orig_view(c); if (!ours(k)) return;
    if (ab(m[0] - 1) > .001f || ab(m[4] - 1) > .001f || ab(m[8] - 1) > .001f) return;      /* a camera that looks another way already */
    V3 f = W.cam_front, up = W.cam_up, was = {-m[9], -m[10], -m[11]}; f32 n = sq(SQ3(f)); if (n < .01f) f = (V3){0, 0, -1}, n = 1; if (none3(up)) up = (V3){0, 1, 0};
    V3 to = {W.cam_target.x + W.quake.x - OX, W.cam_target.y + W.quake.y - OY, W.cam_target.z}; u64 lock = AT(AT(home_, 144, u64), 24, u64);
    if (AT(lock, 1556, int)) { f32 qx = was.x - to.x, qy = was.y - to.y; if (ab(qx) < 2 && ab(qy) < 2) to.x += qx, to.y += qy; }      /* a shake Kirby's abilities ask Deluxe for */
    f32 far = cam_far(); V3 z = {-f.x / n, -f.y / n, -f.z / n}, x = {up.y * z.z - up.z * z.y, up.z * z.x - up.x * z.z, up.x * z.y - up.y * z.x}; f32 l = sq(SQ3(x)); if (l < .0001f) return; x = (V3){x.x / l, x.y / l, x.z / l};
    V3 y = {z.y * x.z - z.z * x.y, z.z * x.x - z.x * x.z, z.x * x.y - z.y * x.x}, e = {to.x + z.x * far, to.y + z.y * far, to.z + z.z * far}, *ax[3] = {&x, &y, &z};
    static int told, step; if (frames_ != step && (frames_ < step || frames_ - step >= 60) && told++ < 2000) { step = frames_; V3 s = eye_(); api->log("cam: %d high %d opens %d eye %d %d %d far %d; the script's eye %d %d %d; Deluxe's %d %d %d opens %d; shake %d %d, Deluxe's %d\n", frames_, m_(W.cam_height), m_(W.cam_open), m_(e.x), m_(e.y), m_(e.z), m_(far), m_(s.x - OX), m_(s.y - OY), m_(s.z), m_(was.x), m_(was.y), m_(was.z), m_(own_fov), m_(W.quake.x), m_(W.quake.y), AT(lock, 1556, int)); }
    for (int i = 0; i < 3; i++) { V3 a = *ax[i]; m[i] = a.x; m[i + 3] = a.y; m[i + 6] = a.z; m[i + 9] = -(a.x * e.x + a.y * e.y + a.z * e.z); } }
#include "graded.c"
/* Deluxe's Whispy locks the camera to his own room a second into the fight: not here */
static ImportFn orig_lock; static int beaten; static void no_lock(Ctx *c, void *u) { (void)u; if (here_() && !beaten && home_ && !room_gone && c->x[0] == AT(AT(home_, 144, u64), 24, u64)) { static int n; if (n++ < 3) api->log("star: %d Deluxe's own camera bounds left out\n", frames_); return; } orig_lock(c); }
#ifdef START_LOG     /* test only: what the camera and the clock do around the start of the fight */
static void start_log(const char *w) { { static u32 was; u64 h = hero_(), p = h ? peek(h + 400) : 0; if (p && w[0] == 'b' && frames_ < 900) { u32 now_ = AT(p, 268, u32) ^ (u32)m_(AT(p, 320, f32)) << 8 ^ (u32)AT(p, 284, u8) << 28 ^ (u32)(AT(AT(h, 264, u64), 32, f32) * 20) << 16; if (now_ != was) api->log("ctl: %d buttons %x flag %d off %d stick %d %d | %d %d x %d demo %d speed %d\n", frames_, AT(p, 268, u32), AT(p, 284, u8), AT(p, 356, u8), m_(AT(p, 320, f32)), m_(AT(p, 324, f32)), m_(AT(p, 328, f32)), m_(AT(p, 332, f32)), m_(AT(AT(h, 264, u64), 32, f32)), demo_ctrl() ? AT(demo_ctrl(), 0, u8) : -1, m_(AT(AT(h, 280, u64), 8, f32))); was = now_; } }
     static u64 rate, last; u64 now; static int (*clock)(u64 *), n; if (!rate) { void *k = LoadLibraryA("kernel32.dll"); clock = (int (*)(u64 *))GetProcAddress(k, "QueryPerformanceCounter"); ((int (*)(u64 *))GetProcAddress(k, "QueryPerformanceFrequency"))(&rate); } clock(&now); if (n++ > 400 && (now - last) * 1000 < rate * 25) { last = now; return; }
    u64 cam = camera_(), lock = AT(AT(AT(the_boss, 0, u64), 144, u64), 24, u64); u64 cm = AT(AT(the_boss, 888, u64), 16, u64); api->log("cam: %s %d pic %d dt %d x %d %d y %d %d high %d %d view %d %d %d %d shake %d %d kirby %d %d boss drawn %d\n", w, frames_, drawn_, (int)((now - last) * 1000000 / rate), m_(AT(cam, 120, f32)), m_(AT(cam, 128, f32)), m_(AT(cam, 124, f32)), m_(AT(cam, 132, f32)), m_(AT(lock, 32, f32)), m_(AT(lock, 36, f32)), m_(AT(cam, 16, f32)), m_(AT(cam, 20, f32)), m_(AT(cam, 24, f32)), m_(AT(cam, 28, f32)), m_(W.quake.x), m_(W.quake.y), hero_() ? m_(AT(AT(hero_(), 264, u64), 32, f32)) : 0, hero_() ? m_(AT(AT(hero_(), 264, u64), 36, f32)) : 0, AT(cm, 261, u8)); last = now; }
#else
#define start_log(w)
#endif
#ifndef BLOW_FULL
#define BLOW_FULL whispy->hp_full
#endif
static int last_hp; static f32 unit = 1;
static void pass_on(Ctx *c, void *u) { (*(ImportFn *)u)(c); }
#include "friend.c"
#include "tempt.c"
#include "vib.c"
#include "gear.c"
#include "under.c"
#include "gift.c"
#include "eye.c"
#include "sky.c"
#include "mirror.c"
#include "depth.c"
#include "bg_place.h"
#ifdef PAD2
#include "bot.c"
#endif
#include "ui.c"
#include "halfpic.c"
#ifndef SA_BOSS      /* Whispy and Yggy: no files of the later bosses, no battle in space */
static int sa_file(const char *p) { (void)p; return 0; }
#define env_ahead(c)
#define env_reset()
#define env_hooks()
#endif
#include "wipe.c"
/* what his scripts ask of the scene besides the bars: the skip button, the black picture, and where Deluxe's players look and go while they only watch (demo.c) */
static void scene(Ctx *c) {
    u64 comp = AT(the_boss, 0, u64), dark = AT(comp, 464, u64), demo = demo_ctrl(); static int watching;
    u64 sys = peek(comp + 232), sk = peek(sys + 0x27b50); if (SC.asked) { static int n; if (n++ < 4) api->log("star: %d the skip part is at %d %d, state %d\n", frames_, sys != 0, sk != 0, (int)peek(sk + 3624)); }
    if (SC.keys_set && sk) { SC.keys_set = 0; AT(sk, 3640, u32) = SC.keys; api->log("star: %d the buttons that skip: %x\n", frames_, SC.keys); }      /* what Cmn.Info.Skip.SetKeyReceiveMask does (75ce6c); the numbers of the buttons are the same in both games */
    if (SC.asked) { SC.asked = 0; if (sk) call(c, F_SKIP_ON, 2, (u64[]){comp, (u64)SC.able}); api->log("star: %d the entrance %s be skipped\n", frames_, SC.able ? "may" : "can no longer"); }
#ifdef PAD2      /* what Deluxe's skip part sees */
    if (SC.able && sk) { u64 pad = peek(peek(peek(peek(peek(G + 0x16324c8)) + 8) + 8) + 2760); u32 b = (u32)peek(pad + 0x3458c); static u32 wb = 1; static int ws = -1; int s = (int)peek(sk + 3624); if (b != wb || s != ws) { wb = b; ws = s; api->log("star: %d skip part: kind %d, on %d, state %d, keys %x of %x\n", frames_, (int)peek(sk), (int)(peek(sk + 3628) & 255), s, b, (u32)peek(sk + 3640)); } }
#endif
    if (SC.able && sk && !SC.press && !(peek(sk + 3628) & 255)) call(c, F_SKIP_ON, 2, (u64[]){comp, 1});
    if (SC.able && sk && !SC.press && (int)peek(sk + 3624) == 4 /* what Boss.Utility.IsSkipped looks at (7983dc) */) { SC.press = 1; api->log("star: %d the entrance is skipped\n", frames_); }
    if (SC.fade && dark) { int k = SC.fade; if (k & 2) call(c, F_FADE_OFF, 1, (u64[]){dark}); if (k & 1) call(c, F_FADE_COL, 2, (u64[]){dark, P(SC.col)}); if (k & 12) call(c, k & 4 ? F_FADE_IN : F_FADE_OUT, 4, (u64[]){dark, (u64)SC.fade_at, (u64)SC.fade_len, 0}); api->log("star: %d black picture %d: after %d in %d frames\n", frames_, k, SC.fade_at, SC.fade_len); }
    SC.fade = 0; if (frames_ < 5) watching = 0; { static int since; if (!beaten || !SC.black) since = 0; else if (++since == 300 && dark) { /* Deluxe has not left this room: it must not stay black */ call(c, F_FADE_IN, 4, (u64[]){dark, 0, 30, 0}); SC.black = 0; api->log("star: %d the picture comes back\n", frames_); } } if (!DM.on || !DM.watch || beaten) return;
    if (!watching) { watching = 1; for (int i = 0; i < nhero; i++) if (dn[i].k) watching = 2; api->log("star: %d the players watch the dark heart\n", frames_); }      /* 2: they have danced and hold its last picture, and look_step (gift.c) lets them look up; 1: nobody has, Deluxe's own scene for it */
    for (int i = 0; i < nhero; i++) { u64 h = player_(i); if (!h || own_(i)) continue; int v = demo_next(i); if (v == 18 && !run_at[i]) { if (watching == 1 && demo) call(c, F_DEMO_END, 1, (u64[]){demo}); if (watching == 1) watching = 3; dance_stop(c, i); run_at[i] = frames_; heroes[i].uncaged = 1; controls(h, 1); api->log("star: %d player %d runs after it, from %d\n", frames_, i + 1, m_(heroes[i].pos.x)); } }
    if (watching == 1) { if (demo) call(c, F_DEMO, 3, (u64[]){demo, bits(DM.p[0].at.x - OX), bits(DM.p[0].at.y - OY)}); } else if (watching == 3) for (int i = 0; i < nhero; i++) { u64 h = player_(i); if (h && !own_(i) && !run_at[i]) controls(h, 0); } }
/* the room's walls. Deluxe keeps them as {width, height, cell[height][288]}, 10 bytes a cell (the room file's number, then what it means), twice; Kirby's own check (0xf006ac) reaches the first through
   [[[[his mapColl]] + 280] + 16]. Star Allies' room is flat and open and only the edge of the screen stops a hero, so while the fight runs the tower's walls and ledges are out of the way, and edges() keeps
   the players in the picture. They are put back before the next fight, because Deluxe finds the boss's and Kirby's places by them */
static u64 room_[2]; static u8 room_was[2][64 * 34 * 10]; static int room_w[2], room_h[2], opened;
#define CELL(g, x, y) ((u8 *)(g) + 8 + ((y) * 288 + (x)) * 10)
static void walls(int open) {
    if (opened == open) return; if (!open) { for (int k = 0; k < 2; k++) if (room_[k]) for (int y = 0; y < room_h[k]; y++) for (int x = 0; x < room_w[k]; x++) for (int i = 0; i < 10; i++) CELL(room_[k], x, y)[i] = room_was[k][(y * 34 + x) * 10 + i]; opened = 0; room_[0] = room_[1] = 0; api->log("star: the room's walls are back\n"); return; }
    u64 h = hero_(), m = h ? peek(h + 368) : 0, a = m ? peek(peek(peek(m)) + 280) : 0; if (!a) return; int n = 0;
    for (int k = 0; k < 2; k++) { u64 g = peek(a + 16 + 8 * k); int w = g < 0x10000 ? 0 : AT(g, 0, int), hh = g < 0x10000 ? 0 : AT(g, 4, int); if (w < 20 || w > 34 || hh < 8 || hh > 64) { api->log("star: room list %d is %d by %d\n", k, g > 0x10000 ? AT(g, 0, int) : -1, g > 0x10000 ? AT(g, 4, int) : -1); room_[k] = 0; continue; }
        u8 air[10], floor[10]; for (int i = 0; i < 10; i++) air[i] = CELL(g, 14, 6)[i], floor[i] = CELL(g, 14, 3)[i]; if (!k && (*(u32 *)air || !*(u32 *)floor)) { api->log("star: the room is not as expected, %x %x\n", *(u32 *)air, *(u32 *)floor); opened = 1; return; }
        room_[k] = g; room_w[k] = w; room_h[k] = hh;
        for (int y = 0; y < hh; y++) for (int x = 0; x < w; x++) { u8 *q = CELL(g, x, y); for (int i = 0; i < 10; i++) room_was[k][(y * 34 + x) * 10 + i] = q[i]; 
#ifdef FLOORS
            if (x >= 4 && x < w - 4) continue; u8 *t = CELL(g, x < 4 ? 14 : w - 5, y);      /* halls above one another: the ground of each stays; only the walls that the room has got at its sides go (port_room_sa.py) */
#else
            if (y < 3 || y > 18) continue; u8 *t = y == 3 ? floor : air;
#endif
             if (*(u32 *)q != *(u32 *)t) n++; for (int i = 0; i < 10; i++) q[i] = t[i]; } }
    opened = 1; api->log("star: %d the room's walls are out of the way, %d cells\n", frames_, n);
}
static ImportFn orig_wait_begin, orig_wait, orig_each, orig_brain;
/* what is needed later is read now, while Deluxe's own curtain is still closed. Redream runs the game four times as fast until half a second after the last reading ("fast_load", display.c: ff_update);
   Star Allies' scripts count from the first frame of a loaded room, so that half second passes here, before his first frame: from then on nothing is read and everything runs at its own speed */
__declspec(dllimport) void Sleep(u32);
/* a file of this fight that is not there: its name goes to the log, and three seconds later the fight is over as if he were beaten (over()), so that nobody loses anything by it */
static void broken(const char *what) { broken_ = 1; api->log("star: MISSING in this fight: %s. STAR_BROKEN: it ends by itself\n", what); }
static void half_ahead(Ctx *c), ride_ahead(Ctx *c), wipe_ahead(Ctx *c);
static void ahead(Ctx *c) {
    broken_ = 0; half_ahead(c); wipe_ahead(c); env_ahead(c);
#ifdef SA_BOSS
    for (int i = 0; SA_FILES[i]; i++) if (!sa_open(c, SA_FILES[i])) broken(SA_FILES[i]);
#endif
    static const char *const f[] = {"Step/Effect/EffectPrimitives/Leaf", "Step/Effect/EffectPrimitives/Common_StonePiece01", "Step/Weapon/StarGlow/Model", "Step/Weapon/Zankibble/Cutter", "Step/Weapon/Whispy/Breath/Model", "Step/Weapon/Whispy/Breath/Motion",
        "Step/Chara/StarGordo/Model", "Step/Chara/StarGordo/Motion", "Step/Chara/StarParasol/Model", "Step/Chara/StarParasol/Motion", "Step/Chara/StarItems/Model"};
    for (int i = 0; i < 11; i++) if ((i < 8 || (i < 10 ? friend_want : story_want))) { if (!file_of(c, the_boss, f[i])) api->log("star: not read ahead: %s\n", f[i]); }
#ifndef SA_BOSS
#ifdef YGGY
    static const char *const folk[] = {"StarBurningleo", "StarWaterEnemy"};
#else
    static const char *const folk[] = {"StarBurningleo", "StarBladeknight", "StarChilly", "StarSword"};
#endif
    for (int i = 0; i < 2 * (int)(sizeof folk / sizeof *folk); i++) { char p[64]; cat(p, "Step/Chara/", folk[i / 2], 64); cat(p, p, i % 2 ? "/Motion" : "/Model", 64); if (!file_of(c, the_boss, p)) broken(p); }
#endif
#ifdef SHIP
    ride_ahead(c);
#endif
    Sleep(540); }
/* and one model a frame, put aside for whoever needs it first */
static Pic warm_pic, warm_of[12]; static int nwarm; static void warm(Ctx *c) {
    static const char *const it[] = {"Heart", "Heart", "Piece", "StarYellow", "StarRed", "Banana", "FruitCherry", "WaterMelon", "Orange", "Melon", "Pumpkin"}; static Obj o; static int at; if (frames_ < 2) at = 0; if (frames_ < 3 || !story_want || at >= 11) return;
    m_set(&o, 0, sizeof o); o.live = 1; cp(o.type, "Scn.Step.Item.Obj", 96); cp(o.model_path, it[at++], 96); m_set(&warm_pic, 0, sizeof warm_pic); if (make(c, &warm_pic, &o)) warm_of[nwarm++] = warm_pic; if (at < 10) return; while (nwarm) drop(&warm_of[--nwarm]); }
static void begin(Ctx *c) {
    fight_lost = 0;
    api->log("star: Waddle Dee files %d %d\n", file_of(c, the_boss, "Step/Chara/StarWaddledee/Model") != 0, file_of(c, the_boss, "Step/Chara/StarWaddledee/Motion") != 0);
    sound_start(); light_start(); fx_begin(c); dof_make(c); ui_begin(c);
    f32 hx = AT(the_boss, 52, f32), hy = AT(the_boss, 56, f32); 
#ifdef FLOORS
    { static const f32 fl[] = FLOORS; sa_floors = (int)(sizeof fl / sizeof *fl); for (int i = 0; i < sa_floors; i++) sa_floor[i] = fl[i]; }
#endif
    W.ground = hy + OY; W.left = 95; W.right = 117; W.mode_arena = !story_want; W.cam_target = (V3){hx + OX - 8, hy + OY + 3.5f, 0}; W.cam_height = 12; W.cage = view_box(W.cam_target, 12);
#ifdef SA_BOSS
    stage_w = STAGE_W; stage_h = STAGE_H; W.cam_target = (V3){CAM_X, CAM_Y, 0}; W.cam_height = CAM_H; W.left = CAM_X - CAM_H * 8 / 9; W.right = CAM_X + CAM_H * 8 / 9; W.view = W.cage = view_box(W.cam_target, CAM_H);
#endif
    m_set(heroes, 0, sizeof heroes); for (int i = 0; i < 4; i++) { rot_new(&heroes[i]); } heroes_in();
#ifdef SA_BOSS
    cam_setup(); if (CAM_H == 9.0f) { cam_first(&W.cam_target, &W.cam_height); W.view = W.cage = view_box(W.cam_target, W.cam_height); }      /* nothing of a camera in the file of his room */
#endif
#ifdef SA_BOSS
    sp_set(BOSS_CAT, BOSS_KIND, (V3){hx + OX, hy + OY, 0}); whispy = sa_spawn(BOSS_CLASS, MODEL_INIT, VARIATION, MODEL, (V3){hx + OX, hy + OY, 0}, 0);
#ifdef SECOND_BOSS
    { static const struct { const char *mi; int v, m; f32 x, y; } two = SECOND_BOSS; V3 at = {two.x, two.y, 0}; sp_set(BOSS_CAT, BOSS_KIND, at); Obj *o2 = sa_spawn(BOSS_CLASS, two.mi, two.v, two.m, at, 0); if (o2) o2->nocull = 1; else api->log("star: no second boss\n"); }
#endif
#ifdef ROOM_THING
    sa_thing(ROOM_THING);
#endif
    if (0)
#endif
    sp_set(105, 10, (V3){hx + OX, hy + OY, 0});
#ifndef SA_BOSS
    whispy = sa_spawn("Scn.Step.Chara.Whispywoods.Whispywoods", "Normal", VARIATION, MODEL, (V3){hx + OX, hy + OY, 0}, 0);
#endif
    if (whispy) ((Obj *)whispy)->nocull = 1;     /* whom the room itself places (second list of its file, 24b238) never ends outside the picture: 19e99c */
    running = whispy != 0;
    { u32 *h = AT(the_boss, 1032, u32 *); last_hp = h ? (int)h[0] : 0; unit = h && h[1] ? (f32)BLOW_FULL / (f32)h[1] : 1; /* what a blow of Deluxe's is worth: by his whole health, else the handicap would weaken the blows as well */ api->log("star: Deluxe gives him %d of %d health\n", last_hp, h ? (int)h[1] : 0); }
#ifdef SA_BOSS
    room_effects(); space_reset(); grades_reset();
#endif
    if (running) hold();      /* from this very step: Deluxe keeps its players inside its camera's bounds, and those of the room's file end below the ring of King Dedede. Set one step later, whoever is already standing there is put into the hall below */
    ahead(c); bgm_mine = 1; room_quiet(c);
    api->log("star: fight on, home %d %d, hero hp %d of %d, his hp %d\n", m_(hx), m_(hy), heroes[0].hp, heroes[0].hp_max, whispy ? whispy->hp : -1);
}
/* the edge of the fight's own view (W.cage) stops the players, whoever's they are: Scn.Step.Hero.WorldCage (sa 1b37d8) puts a hero's place back inside the picture less 0.8 on the sides and 1.2 at the top, and leaves his speed */
static void edges(Ctx *c) { (void)c; u64 h = hero_(); Obj *o = ME; if (!h || o->captor || held || o->uncaged || own_(who)) return; f32 *l = &AT(AT(h, 264, u64), 32, f32), lo, hi, top; { Box2 b = player_box((V3){l[0] + OX, l[1] + OY, 0}); lo = b.lo.x - OX, hi = b.hi.x - OX, top = b.hi.y - OY; }
    if (l[0] < lo) l[0] = lo; if (l[0] > hi) l[0] = hi; if (l[1] > top) l[1] = top; }
static void wind(Ctx *c) {
    (void)c;
    u64 h = hero_(); Obj *o = ME; if (!h || o->captor || (o->state[0] && !own_(who))) return; f32 x = o->pos.x, y = o->pos.y + .5f, *l = &AT(AT(h, 264, u64), 32, f32);
    if (!own_(who)) l[0] += W.hero_push[who].x, l[1] += W.hero_push[who].y;      /* sa_host.c: hero_push */
    for (int i = 0; i < 8; i++) if (winds[i].used && x >= winds[i].box.lo.x && x <= winds[i].box.hi.x && y >= winds[i].box.lo.y && y <= winds[i].box.hi.y) { if (own_(who)) o->pos.x += winds[i].v.x; else l[0] += winds[i].v.x; static int n; if (n++ % 60 == 0 && n < 400) api->log("star: wind %d on Kirby at %d\n", m_(winds[i].v.x), m_(x)); }
}
/* sucked in, chewed, spat out, bouncing and dazed: the original's own hero states (Captured.StateWhispywoodsVacuum, Damage.StateReleasedWhispywoods, ...Bound, Common.StateFaint, StateWakeUp) run in ghosts[],
   and Kirby takes over their place, pose, turning, pause, sight and what they cost him. The game has him back when the last one is over */
static void turned(u64 h, f32 rad) { u64 q = peek(peek(h + 304) + 24) + 5784; f32 v = rad * 57.29578f; if (!AT(AT(q, 0, u64), 0, u8)) v = -v; AT(q, 44, f32) = v; AT(q, 48, f32) = rad * 57.29578f; }
/* which way he faces, and his turning about the two other axes (Chara.ModelRotCtrl: facing at 0, then for each axis now, target, rate and rest from 12, 28, 44) */
static void facing(u64 h, Obj *g) { u64 q = peek(peek(h + 304) + 24) + 5784; AT(AT(q, 0, u64), 0, u8) = g->right != 0; AT(q, 12, f32) = g->rh.cur * 57.29578f; AT(q, 16, f32) = g->rh.target * 57.29578f; AT(q, 28, f32) = AT(q, 32, f32) = g->rv.cur * 57.29578f; }
static int hero_safe(int i) { if (own_(i)) return safe_now(&heroes[i]) >= 1; u64 h = player_(i), iv = h ? peek(h + 560) : 0; return iv && peek(iv + 24) & 255; }      /* dx 76cea0 isInvincible */
static void mouth(Ctx *c) {
    u64 h = hero_(); Obj *o = ME, *g = &ghosts[who]; HX *x = &hxg[who]; static char was[4][128]; if (!h || own_(who)) return;
#ifdef TEST_SUCK      /* test: he starts to breathe in at that frame */
    if (frames_ == TEST_SUCK && who == 0 && whispy) { Reg r = {.p = whispy}; vm_call(vm_fn("Scn.Step.Chara.Whispywoods.Whispywoods.StateVacuum", "ChangeState(Scn.Step.Chara.Obj)"), 1, &r); }
#endif
#ifdef TEST_LOW      /* test: almost no health left when he is sucked in */
    if (o->captor && !x->on) AT(AT(h, 592, u64), 0, int) = o->hp = TEST_LOW;
#endif
    f32 *l = &AT(AT(h, 264, u64), 32, f32); u64 an = peek(peek(h + 304) + 24);
    int back = o->has_next && has(o->next, "Common.StateSlidingHit"); if (back && (fallen_(h) || down[who].on || x->on)) o->has_next = back = 0;
    Fn *thrown = sa_thrown[who], *pain = ache_due(h, an); sa_thrown[who] = 0; if (pain && !thrown && !x->on) thrown = pain; else pain = 0; if (thrown && (fallen_(h) || down[who].on)) thrown = 0; if (thrown && x->on) { Reg r = {.p = g}; o->captor = 0; vm_call(thrown, 1, &r); thrown = 0; }
    int turned_ = tempt_state(who, 0); if (turned_ == RECOVER && x->on && !o->captor) { tempt_state(who, 1); rec_state(g, who); turned_ = 0; } if ((o->captor || back || thrown || turned_) && !x->on) { hero_on(4 + who, "Scn.Step.Hero.Kirby", 0); g->pos = (V3){l[0] + OX, l[1] + OY, 0}; g->right = o->right; if (an) g->rh.cur = AT(an, 5796, f32) / 57.29578f; g->hp = g->hp_max = 1000; g->signal = o->cap_sig ? o->cap_sig : 0xffffffffu; was[who][0] = 0; if (back) { o->has_next = 0; g->safe[12] = o->safe[12]; o->safe[12] = 0; g->hitstop = o->hitstop; o->hitstop = 0; Reg r = {.p = g}; vm_call(vm_fn("Scn.Step.Hero.Common.StateSlidingHit", "ChangeState(Scn.Step.Hero.Obj)"), 1, &r); } else if (thrown) { Reg r[3] = {{.p = g}, {.p = &ache_cost[who]}, {.i = 30}}; vm_call(thrown, pain ? 3 : 1, r); } else if (turned_) tempt_start(g, tempt_state(who, 1)); safe_(c, h, 1); call(c, F_FALL, 1, (u64[]){h}); api->log(pain ? "star: %d player %d has a stomach ache, at %d %d\n" : thrown ? "star: %d player %d is thrown out of the hall, from %d %d\n" : back ? "star: %d player %d is thrown back by the swords, from %d %d\n" : turned_ == RECOVER ? "star: %d player %d is himself again, at %d %d\n" : turned_ ? "star: %d player %d turns round and round, at %d %d\n" : "star: %d player %d is sucked in, from %d %d\n", frames_, who + 1, m_(g->pos.x), m_(g->pos.y)); }
    if (!x->on) return; held = 1;
    g->captor = o->captor; g->cap_off = o->cap_off; g->cap_set = o->cap_set; g->cap_res = o->cap_res; g->cap_kind = o->cap_kind; g->cap_next = o->cap_next; g->cap_nset = o->cap_nset; g->cap_nd = o->cap_nd; g->cap_ndon = o->cap_ndon; g->cap_mon = o->cap_mon; m_cpy(g->cap_mx, o->cap_mx, 48); if (W.stop <= 0 || rec_on(who)) { int nev = W.nev; buttons(x, friend_buttons(who)); hx_step(x); for (; nev < W.nev; nev++) { int me = 0x6000 + who; if (W.ev[nev].what == EV_SE) sound_play(W.ev[nev].a, W.ev[nev].o ? me : 0, 1); else if (W.ev[nev].what == EV_SE_STOP) sound_stop(me, 0); }      /* the others have been heard already */ if (o->captor) o->resist = g->resist; }
    if (!s_eq(was[who], g->state)) { cp(was[who], g->state, 128); api->log("star: %d player %d: %s at %d %d\n", frames_, who + 1, g->state + 14, m_(g->pos.x), m_(g->pos.y)); }
    if (g->hp < 1000) { int d = 1000 - g->hp, *hp = &AT(AT(h, 592, u64), 0, int), n = share_of(spared(o, *hp, d), o->hp_max); g->hp = 1000; if (ghost_drop[who] && *hp > n) { call(c, F_HURT, 3, (u64[]){h, (u64)n, 1}); o->hp = *hp; api->log("star: %d player %d loses %d and his ability, %d left\n", frames_, who + 1, n, *hp); } else take(c, d); ghost_drop[who] = 0; }
    call(c, F_MAPCOLL, 2, (u64[]){peek(h + 368), 0});      /* Hero.MapColl.setIsValid(false), as those states have it: else the ground holds him. Where he bounces and lands is told by theirs */
    controls(h, 0); l[0] = g->pos.x + g->shk.x - OX; l[1] = g->pos.y + g->shk.y - OY; l[2] = g->pos.z; u64 v = peek(h + 280); if (v) { AT(v, 8, u64) = 0; AT(v, 16, f32) = 0; }
    int kind = has(g->anim_name, "BackJump") ? 23 /* SlidingHit */ : has(g->anim_name, "Yeah") ? 168 : has(g->state, "StateRecover") ? 56 /* Copy */ : has(g->anim_name, "WakeUp") ? 118 : has(g->anim_name, "Faint") ? 116 : 37; pose(c, h, kind); if (an) { call(c, F_SETFRAME, 2, (u64[]){an + 4824, fl(g->frame)}); facing(h, g); turned(h, g->rd.cur); }
    call(c, F_KSHOW, 2, (u64[]){h, (u64)(g->visible != 0)}); { u64 q = peek(h + 496); if (q && g->hitstop > 0) AT(q, 0, int) = g->hitstop, AT(q, 4, int) = 0; }
#ifdef SUCK_LOG      /* test: where his picture is and what it does */
    if (frames_ % 4 == 0) { u64 q = peek(peek(h + 304) + 24) + 5784; f32 *mt = 0; api->log("suck: %d %s %s frame %d of %d kind %d, at %d %d %d, shake %d %d, seen %d, turn %d %d %d, place now %d %d %d\n", frames_, g->state + 20, g->anim_name, m_(g->frame), (int)g->anim_len, (int)call(c, F_ANIMNOW, 1, (u64[]){an + 4824}), m_(g->pos.x), m_(g->pos.y), m_(g->pos.z), m_(g->shk.x), m_(g->shk.y), g->visible, m_(g->rd.cur), m_(g->rh.cur), m_(g->rv.cur), m_(l[0]), m_(l[1]), m_(l[2])); (void)q; (void)mt; }
#endif
    int mine = o->captor || has(g->state, "HeroStateBlowUp") || (g->has_next && has(g->next, "HeroStateBlowUp")) || (g->has_next && has(g->next, "StateSlidingHit")) || has(g->state, "Common.StateSlidingHit") || has(g->state, "Captured.") || has(g->state, "StateReleased") || has(g->state, "Common.StateFaint") || has(g->state, "StateWakeUp") || has(g->state, "StateStomachache") || (g->has_next && has(g->next, "StateStomachache")) || has(g->state, "StateTemptedStart") || has(g->state, "StateRecoverTemptation") || (g->has_next && has(g->next, "StateRecoverTemptation")) || (g->has_next && has(g->next, "StateTemptedStart")); if (mine && (AT(AT(h, 592, u64), 0, int) > 0 || cannot_die(who)) && !down[who].on) return;      /* see Hero.Dead.suspend in rest.c */
    call(c, F_MAPCOLL, 2, (u64[]){peek(h + 368), 1}); x->on = 0; held = 0; sound_stop(0x6000 + who, 1); spat_at[who] = frames_; l[2] = 0; if (an) { u64 q = an + 5784; AT(q, 28, f32) = AT(q, 32, f32) = 0; turned(h, 0); } call(c, F_KSHOW, 2, (u64[]){h, 1}); controls(h, 1); safe_(c, h, 0); int rest = g->safe[1] > g->safe[12] ? g->safe[1] : g->safe[12]; /* after a scene, after a blow */ if (rest > 0) call(c, F_SHIELD, 2, (u64[]){peek(h + 560), (u64)rest}); api->log("star: %d player %d is himself again (%s), unhurtable for %d\n", frames_, who + 1, g->state + 14, rest);
}
/* his health. The game takes every hit off its own counter {now, max, least, ...}, and Star Allies' script decides what follows; what the counter and the bar show is his script's health.
   The counter never stops a hit short (its least value is far below nothing), and right after each hit, when the game tells the bar (0xf9873c), the hit is read off and the counter put right again */
static ImportFn orig_gauge; static int struck_; static u64 the_gauge; static f32 gauge_was;
#define HP_ boss_hp(whispy)      /* of all who share the bar */
static f32 share_(void) { return !whispy || HP_ <= 0 ? 0 : (f32)HP_ / boss_hp_max(whispy); }
static void read_off(void) { u32 *h = AT(the_boss, 1032, u32 *); int now = (int)h[0]; if (now != last_hp) { if (now < last_hp && HP_ > 0) struck_ += last_hp - now; h[0] = last_hp; } }
static void gauge(Ctx *c, void *u) { if (running && whispy && !beaten && the_boss && !boss_gone && !room_gone && c->x[0] == peek(peek(peek(home_ + 232) + 208) + 10800)) { the_gauge = c->x[0]; read_off(); f32 v = share_() - (whispy->invincible > 0 ? 0 : struck_ * unit / boss_hp_max(whispy)); if (bar_cure && v > gauge_was) v = gauge_was; S0(c) = gauge_was = v > 0 ? v : 0; } orig_gauge(c); }
static void counter(Ctx *c) {      /* counter and bar as his script has it */
    u32 *h = AT(the_boss, 1032, u32 *); if (!h || !whispy || beaten) return; int on = HP_ > 0; h[2] = (u32)(on ? -1000000 : 1); h[6] = on; f32 n = HP_ / unit; int k = (int)n; if (k < n) k++; h[0] = k < 1 ? 1 : k; last_hp = (int)h[0];
    if (!the_gauge && !beaten && frames_ > 2) { u64 a = peek(peek(the_boss) + 232); if (a) a = peek(a + 208); if (a) the_gauge = peek(a + 10800); }      /* the bar he has got, also when no blow has made the game touch it yet (a refill in the middle of the fight) */
    f32 v = share_(); if (bar_cure) { if (gauge_was < 0 || gauge_was >= v) bar_cure = 0; else { if (bar_cure == 1) { bar_cure = 2; sound_play(1268, 0, 1); api->log("star: %d his bar fills from %d to %d in 1000\n", frames_, m_(gauge_was), m_(v)); } if (gauge_was + .0125f < v) v = gauge_was + .0125f; } }
    if (orig_gauge && the_gauge && v != gauge_was) { gauge_was = v; u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = the_gauge; S0(c) = v; orig_gauge(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; } }
/* bar and name come when his script says so: Info.BossPanel.appear(BossNameKind, bool) here, InfoBossGauge's 0xf97ffc in Deluxe, which the script of Deluxe's Whispy calls at the end of an entrance that nobody sees here.
   That call of his is left out: it came at the right moment only by chance, and with a boss who has no short entrance (Kracko) it never came */
/* water a script made: Deluxe's MColl.LandManager.isWaterGrid(place, layer), which everybody asks */
static ImportFn orig_wet; static void wet_(Ctx *c, void *u) { (void)u; f32 *p = (f32 *)c->x[1]; f32 x = p ? p[0] : 0, y = p ? p[1] : 0; orig_wet(c); if (running && p && in_water(x + OX, y + OY)) c->x[0] = 1; }
static ImportFn orig_name; static int panel_mine;
static void name_(Ctx *c, void *u) { (void)u; if (running && whispy && !beaten && !panel_mine) { static int n; if (n++ < 20) api->log("star: %d Deluxe's own call for bar and name (%d) left out, his script's %s\n", frames_, (int)c->x[1], panel_up ? "came before" : "is still to come"); return; } orig_name(c); }
static void panel(Ctx *c) {
    if (!panel_want || panel_up || !orig_name || beaten) return; u64 a = peek(peek(the_boss) + 232); if (a) a = peek(a + 208); u64 d = a ? peek(a + 10800) : 0; if (!d) return;
    u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = d; c->x[1] = panel_kind == 22 ? 3 : 2;      /* Deluxe's list of names 1601c08: 2 his own, 3 the one of his other form, which carries the second name (port_name.py) */ panel_mine = 1; orig_name(c); panel_mine = 0; for (int i = 0; i < 31; i++) c->x[i] = keep[i];
    panel_up = 1; the_gauge = d; gauge_was = -1; api->log("star: %d his bar and name are up\n", frames_); }
#ifdef SA_BOSS
#include "body_blow.c"
#endif
#if defined(PTEST) && defined(SA_BOSS)      /* test builds only: the hub's blows are taken off the count and touch nobody, so they go to one who could be struck in this step, or are lost: never to one who hides or has fallen */
static Obj *could_be(void) { if (own_first && body_made > 0 && own_first->hp > 0) return own_first; for (int i = 0; i < 96; i++) if (own_b[i].cl && own_b[i].shapes > 0 && own_b[i].id == pool_o[i].id && pool_o[i].live && pool_o[i].hp > 0) return &pool_o[i]; return 0; }
static int lost_blows;
#endif
static void health(Ctx *c) {
    u32 *h = AT(the_boss, 1032, u32 *); if (!h || !whispy) return; read_off(); int cut = struck_; struck_ = 0;
    /* the boss of Deluxe that stands behind the fight is kept in his waiting state, and there Deluxe lets no blow hurt him (its Invincible.setPerm, ab632c; it ends only with that state, aaa9b0). Who can be hurt, and when, is for the scripts of Star Allies to say: sa_hit asks them */
    { u64 safe = AT(the_boss, 984, u64); if (safe && HP_ > 0) AT(safe, 20, u8) = AT(safe, 28, u8) = 0; }
#if defined(PTEST) && defined(SA_BOSS)
    if (cut > 0 && !could_be()) { cut = 0; if (lost_blows++ < 40) api->log("star: %d a test blow is lost, nobody can be struck now\n", frames_); }
#endif
    if (cut > 0 && tempt_on(hitter())) { api->log("star: %d a turned player's blow does him nothing\n", frames_); cut = 0; }      /* Hero.TemptedSetup: team 2 only */
    if (cut > 0 && HP_ > 0) { int d = (int)(cut * unit + .5f); api->log("star: hit for %d, %d left\n", d, HP_ - d); who = sa_hitter = hitter(); sa_break = 0; { int kind = (int)(peek(peek(hero_() + 544) + 48) & 0xffffffff); sa_element = kind == 5 || kind == 29 ? 4 : 1; }
#ifdef FIRE1
    sa_element = 4;
#endif
    sa_pause = pause_of(d); api->log("star: %d pause %d, Kirby %d\n", frames_, sa_pause, (int)(peek(peek(hero_() + 496)) & 0xffff)); V3 from = {ME->pos.x, ME->pos.y + .5f, 0}; 
#ifdef SA_BOSS
#ifdef PTEST
    Obj *body = could_be();
#else
    Obj *body = own_first;
#endif
    V3 at = body ? body_at(body, from) : from;
#ifdef OWNTEST      /* test builds only: is the number the game takes off the one in the note of the blow */
    { int p = 0; u64 cl = peek(the_boss + 1080); int on = own_told(c, cl, &p); api->log("ownt: %d Deluxe took %d off, its note says %d %d\n", frames_, cut, on, p); own_who(cl); }
#endif
#ifdef TENTEST
#endif
    who = 0; if (body) sa_hit(body, d, at, from, 0, 0); else api->log("star: %d a blow, but none of his bodies can be struck\n", frames_); }
#else
    who = 0; sa_damage(whispy, d, from); }
#endif
#ifdef SA_BOSS
    own_blows(c);
#endif
    counter(c);
#ifdef PAD2
    { static int n, was; if (HP_ != was && n++ < 400) api->log("bar: %d his health %d of %d, shown %d in 1000, right would be %d, Deluxe counts %d of its own\n", frames_, was = HP_, boss_hp_max(whispy), m_(gauge_was), m_(share_()), (int)h[0]); }
#endif
}
                                                               /* test only: hits at given frames, from a file that is not there in normal play */
static void planned(void) {
#ifndef TEST_ALIVE_FROM
#define TEST_ALIVE_FROM 1      /* from which fight on */
#endif
#ifdef TEST_ALIVE      /* test only: player 1 is kept healthy up to that frame, so that a long fight can be watched */
    { static int fights; if (frames_ == 1) fights++; u64 h = player_(0); if (h && frames_ < TEST_ALIVE && fights >= TEST_ALIVE_FROM) { int *hp = &AT(AT(h, 592, u64), 0, int); if (hp[0] > 0 && hp[0] < hp[1] / 2) { hp[0] = hp[1]; heroes[0].hp = hp[1]; } } }
#endif
#ifdef FACE_LOG      /* test only: has every character whose animation changes a picture got that picture (motion_of) */
    if (frames_ % 15 == 0) for (int i = 0; i < 98; i++) { Pic *g = i < 96 ? &pic[i] : &fpic[i - 96]; const char *ty = i < 96 ? pool_o[i].type : i == 96 ? "player two" : "player two's thing"; if ((i < 96 && !pool_o[i].live) || !g->id || !g->anim) continue; u64 in = AT(g->anim, 0, u64), l = in ? AT(in, 2120, u64) : 0;
        static struct { const char *t; u32 h; } told[200]; static int nt; for (int s = 0; l && s < 4 && s < AT(l, 104, int); s++) { u64 q = AT(l, 112 + 8 * s, u64), f = q ? AT(q, 688, u64) : 0; for (int z = 0; f && z < 24; z++) { u64 r = peek(f + 8 * z); if (!r || (peek(r) & 0xffffffff) != 0x41414d46) continue; int n = (int)(peek(r + 0x68) >> 32 & 0xffff), miss_ = 0;
            for (int k = 0; k < n && k < 16; k++) miss_ += !peek(peek(r + 0x30) + 8 * k); u32 h = vm_hash(g->shown) * 2 + (miss_ > 0); int k = 0; while (k < nt && (told[k].h != h || told[k].t != ty)) k++; if (k == nt && nt < 200 && n) { told[nt].t = ty; told[nt++].h = h; api->log("faces: %d %s in %s: %d pictures, %d missing\n", frames_, ty, g->shown, n, miss_); } break; } } }
#endif
#ifdef FACE_LOG      /* test only: do the enemies' faces run (parts bound per slot: 1 body, 4 face), and where they stand in the picture (1920 by 1080) */
    { static u32 was[96]; for (int i = 1; i < 96; i++) { Obj *e = &pool_o[i]; if (!e->live || !has(e->type, "Waddledee.Waddledee") || !pic[i].anim) continue; u64 in = AT(pic[i].anim, 0, u64), l = in ? AT(in, 2120, u64) : 0; if (!l) continue; u32 now = 0;
        for (int s = 0; s < 3 && s < AT(l, 104, int); s++) { u64 q = AT(l, 112 + 8 * s, u64); if (!q) continue; u64 f = AT(q, 688, u64); now |= (u32)((AT(q, 264, u64) != 0) | (f && AT(f, 16, u64) ? 2 : 0) | (f && AT(f, 296, u64) ? 4 : 0)) << (4 * s); }
        if (now != was[i]) { u64 q = AT(l, 112, u64), f = q ? AT(q, 688, u64) : 0; for (int z = 0; f && z < 40; z++) { u64 r = peek(f + 8 * z); if (r && (peek(r) & 0xffffffff) == 0x41414d46) { u64 v = peek(r + 0x30), sl = peek(r + 0x40), nm = peek(peek(r + 0x38)); char t[24] = {0}; u64 got = 0; if (nm) ReadProcessMemory((void *)-1, (void *)(nm + 2), t, 20, &got); api->log("etex: %d no %d %s: at +%d, view %x slot %x picture %s\n", frames_, i, e->anim_name, 8 * z, (unsigned)peek(v), (unsigned)peek(sl), t); } } }
        if (now != was[i] || frames_ % 10 == 0) { was[i] = now; f32 k = 1080 / W.cam_height; api->log("eface: %d no %d %s parts %x at %d %d right %d\n", frames_, i, e->anim_name, now, (int)(960 + (e->pos.x - W.cam_target.x) * k), (int)(540 - (e->pos.y - W.cam_target.y) * k), e->right); } } }
#endif
#if defined(TEST_FOOD) || defined(TEST_LOOK)      /* test only: what becomes of the enemies he drops; TEST_FOOD: each is defeated soon after, to see what they leave behind */
    { static char st[96][96]; for (int i = 1; i < 96; i++) { Obj *e = &pool_o[i]; static int n; if (e->live && e->sflag[0].on && n++ < 400) api->log("star: %d fly: %s %d at %d %d speed %d %d, %s frame %d, attacks %d, stand-in %d, hp %d, corpse %d\n", frames_, e->type + 15, i, m_(e->pos.x), m_(e->pos.y), m_(e->vel.x), m_(e->vel.y), e->anim_name, m_(e->frame), e->body_attacks, car[i].made, e->hp, e->corpse.hp); } for (int i = 1; i < 96; i++) { Obj *e = &pool_o[i]; if (!has(e->type, "Waddledee.Waddledee")) continue; const char *n = e->live ? e->state : "gone"; if (!s_eq(st[i], n)) { cp(st[i], n, 96); api->log("star: %d test: no %d %s hp %d item %d at %d %d\n", frames_, i, n, e->hp, e->pop_item, m_(e->pos.x), m_(e->pos.y)); } } }
#ifdef TEST_DEES      /* and he drops one every so many frames whatever he is doing */
#ifndef TEST_DEE_X
#define TEST_DEE_X 99.f + frames_ / TEST_DEES % 4 * 2.5f
#endif
    if (running && whispy && whispy->hp > 0 && frames_ > 600 && frames_ % TEST_DEES == 10) for (int i = 0; i < 300; i++) { const char *n = vm_enum("Scn.Step.Chara.Category", i); if (n && s_eq(n, "Waddledee")) { sa_create(i, 1, 12, 0, 1, (V3){TEST_DEE_X, W.ground + 8, 0}, (V3){0, 0, 0}); break; } }
#endif
#endif
#ifdef TEST_FOOD
    if (frames_ % 90 == 0) for (int i = 1; i < 96; i++) { Obj *e = &pool_o[i]; if (e->live && !e->dying && has(e->type, "Waddledee.Waddledee")) { api->log("star: %d test: %s is defeated\n", frames_, e->type + 15); sa_hit(e, TEST_FOOD > 1 ? TEST_FOOD : 9999, mid(e), (V3){heroes[0].pos.x, heroes[0].pos.y + .5f, 0}, 0, 0); } }
#endif
    for (int i = 0; i < nplan; i++) if (plan[i][0] == frames_) { u32 *h = AT(the_boss, 1032, u32 *); int d = (int)(plan[i][1] / unit); h[0] = h[0] - d; if (plan[i][1] >= 1000) sa_damage(whispy, 9999, whispy->pos); } }
/* the arena's own controller, a part of the boss manager */
static u64 arena(void) { return peek(peek(the_boss) + 408) + 616; }
static void over(Ctx *c) { static int done, fell; for (int i = 0; i < W.nev || (broken_ && !i && frames_ >= 180); i++) if ((broken_ && frames_ >= 180) || (W.ev[i].what == EV_CLEAR)) if (!done) { done = 1; beaten = 1; dance_end(c); light_back(); want_in = want_wait = 0; want_out = 30; want_music = -1; u32 *h = AT(the_boss, 1032, u32 *); h[2] = 0; h[6] = 0; h[0] = 0; api->log("star: %d he is beaten, over to the game\n", frames_); call(c, F_OVER, 2, (u64[]){arena(), 1}); }      /* what every boss of the game does when it is done dying: ArenaCtrl.setNextScene */
    extern int sa_timed; if (frames_ < 5) done = beaten = fell = sa_timed = 0; if (!fell && HP_ <= 0 && (sa_timed || boss_hp_max(0) > 1 || has(whispy->state, "StateDead"))) { fell = 1; won_fight(); call(c, F_WON, 1, (u64[]){the_boss}); call(c, F_TIME, 1, (u64[]){arena()}); api->log("star: %d he falls, the clock stops\n", frames_); } }
#ifdef CULL_LOG
static void low_step(void);
#endif
static void each_frame(Ctx *c, void *u) {
    u64 boss = AT(c->x[0], 8, u64); (void)u; orig_each(c); if (boss != the_boss || !ready) return;
#ifdef CULL_LOG
    low_step();
#endif
    u64 cm = AT(AT(boss, 888, u64), 16, u64); AT(cm, 261, u8) = 1;
#ifdef PAD2
    bot_c = c;
#endif
#ifdef LIGHT_DUMP
    if (running && frames_ == 260) light_dump();
#endif
#ifdef ATK_DUMP
    if (running && frames_ < 5000) for (int i = 1; i < 96; i++) if (pool_o[i].live && (frames_ % 20 == 0 || (frames_ < 1000 && frames_ > 280) || has(pool_o[i].type, "Waddledee"))) api->log("pos: %d %s %d %s at %d %d r %d c %d hits %d attacks %d vis %d\n", frames_, pool_o[i].type + 27, pool_o[i].id, pool_o[i].state + 15, m_(pool_o[i].pos.x), m_(pool_o[i].pos.y), m_(pool_o[i].radius), m_(pool_o[i].center.y), pool_o[i].body_hits, pool_o[i].body_attacks, pool_o[i].visible);
    if (running && frames_ < 1000) for (int i = 1; i < 96; i++) { Obj *o = &pool_o[i]; if (o->live && o->inst && frames_ % 8 == 0) api->log("mtx: %d %s %d %s %d %d %d / %d %d %d / %d %d %d\n", frames_, o->type + 27, o->id, o->state + 15, m_(o->mtx[0][0]), m_(o->mtx[0][1]), m_(o->mtx[0][2]), m_(o->mtx[1][0]), m_(o->mtx[1][1]), m_(o->mtx[1][2]), m_(o->mtx[2][0]), m_(o->mtx[2][1]), m_(o->mtx[2][2])); }
    if (running && frames_ % 20 == 0) api->log("pos: %d Kirby at %d %d hp %d\n", frames_, m_(heroes[0].pos.x), m_(heroes[0].pos.y), heroes[0].hp);
    if (running && frames_ % 20 == 0) for (int i = 1; i < nhero; i++) { u64 h = player_(i); api->log("pos: %d player %d at %d %d hp %d fallen %d down %d left %d charge %d\n", frames_, i + 1, m_(heroes[i].pos.x), m_(heroes[i].pos.y), heroes[i].hp, h ? fallen_(h) : -1, down[i].on, down[i].left, down[i].charge); }
    if (running && frames_ % 20 == 0 && down[0].on) api->log("pos: %d player 1 down, left %d charge %d fallen %d\n", frames_, down[0].left, down[0].charge, fallen_(player_(0)));
#ifdef LOSE1
    static int lost1; if (running && !lost1 && frames_ == 650) { lost1 = 1; AT(AT(player_(0), 592, u64), 0, int) = 0; api->log("star: %d test: Kirby has no health\n", frames_); }
#endif
#ifdef FIRE1
    if (running && frames_ % 20 == 0) { f32 v; const char *n; for (int k = 0; (n = sa_material(whispy, k, &v)); k++) if (v != 0) api->log("burn: %d %s %d state %s hp %d\n", frames_, n, m_(v), whispy->state + 15, whispy->hp); }
#endif
#ifndef TEST_FALL1
#define TEST_FALL1 900
#endif
#ifdef PAD2
    static int hs; if (running && nhero != hs) api->log("star: %d players: %d\n", frames_, hs = nhero);
    if (TEST_FALL && running && nhero > 1 && frames_ == TEST_FALL1) { AT(AT(player_(0), 592, u64), 0, int) = 0; api->log("star: %d test: player 1 has no health\n", frames_); }
#endif
#endif
    if (!running) return; idle = 0; for (int i = 0; i < 4; i++) known[i] = player_(i); { extern int sa_ability[4], sa_out[4]; for (int i = 0; i < 4; i++) { u64 b = known[i] ? peek(known[i] + 544) : 0; sa_ability[i] = b ? (int)peek(b + 48) : 0; sa_out[i] = down[i].over; } } frames_++; boss_home = home_ = AT(the_boss, 0, u64); { u64 h = hero_(); his_ability = h ? peek(h + 544) : 0; }
    /* Deluxe's Helper Magolor throws Kirby ability stars when he is hurt: not part of this fight. The game's own switch for it (Boss.Manager.setIsActiveOtasukeMahoroa) */
    { u64 bm = peek(boss_home + 408); if (bm && (int)peek(bm + 424) == 1 && AT(bm, 1893, u8) == 1) { AT(bm, 1893, u8) = 0; api->log("star: %d Helper Magolor stays out of this fight\n", frames_); } } if (rec_who) stop_end = drawn_ + REC_MOST; if (W.stop > 0) { W.stop = stop_end - drawn_; if (W.stop < 0) W.stop = 0; } heroes_in(); each(pain, c); planned();
#ifdef TEST_STAR
    if (frames_ >= 200 && frames_ % 100 == 0) { f32 *l = &AT(AT(hero_(), 264, u64), 32, f32); l[0] = 108.5f - OX; }
    if (frames_ >= 200 && frames_ % 50 == 0) { V3 at = {heroes[0].pos.x + 2.5f, W.ground + 1, 0}; Obj *o = sa_create(53, 1, 1, 0, 0, at, at); static int n; if (n++ < 5) api->log("test: star made %d\n", o != 0); }
#endif
    health(c); friend_in(c); for (who = 0; who < nhero; who++) swings(); who = 0;
    sa_frame();
#ifdef REAL_LAND
    land_step(c);
#endif
    tempt_step(); tempt_sign(c); tempt_colour(); friend_strikes(); counter(c); friend_mouth(); friend_out(c); gift_step(c); vib_run(c); screen_start(c); over(c); hear(c); panel(c); staging(c); numbers_(0); panels_step(c); scene(c); light_step(); space_step(); sky_step(); start_log("before"); hold(); { f32 *l = &AT(AT(boss, 864, u64), 32, f32); l[0] = whispy->pos.x - OX; l[1] = whispy->pos.y - OY; } { walls(1); f32 half = W.cam_height * 8 / 9; W.left = W.cam_target.x - half; W.right = W.cam_target.x + half; } each(wind, c); each(edges, c); extras_step(c); each(mouth, c); rec_game(c); carriers(c); each(strikes, c); each(throw_, c); each(ride_, c); each(fallen, c); hold_back();
#ifdef SA_BOSS
    bodies(c);
#endif
    warm(c); pictures(c);
#ifdef SA_BOSS
    gpics(c);
#endif
    friend_draw(c); gear_draw(c); gift_draw(c); half_pics(c); wipe_step(); wipe_pose(c); under_make(c); fx_step(c); ui_step(c); ui_faces(c);
    static char last[128]; if (!s_eq(last, whispy->state)) { cp(last, whispy->state, 128); api->log("star: %d %s at %d %d, camera %d %d high %d\n", frames_, last + 27, m_(whispy->pos.x), m_(whispy->pos.y), m_(W.cam_target.x), m_(W.cam_target.y), m_(W.cam_height)); }
}
/* every place where we keep a picture's model: after made_end() they are gone */
static void pics_gone(void) { nspare = 0;
#ifdef SA_BOSS
    gpics_reset();
#endif
    hp_reset(); wipe_free(); glow_reset(); friend_reset(); gear_reset(); gift_reset(); for (int i = 0; i < 96; i++) { pic[i].id = 0; pic[i].model = pic[i].loc = pic[i].anim = 0; pic[i].bad = 0; } }
static void wait_begin(Ctx *c, void *u) {
    made_begin(c);
#ifdef REAL_LAND
    land_gone();
#endif
    walls(0); panels_out = 0; for (int i = 0; i < 4; i++) number_out[i] = 0; struck_ = 0; the_gauge = 0; gauge_was = 1; panel_up = panel_want = panel_gone = bar_cure = 0; for (int i = 0; i < 4; i++) spat_at[i] = -99, held_[i] = 0, hxg[i].on = 0; the_boss = c->x[1]; his_ability = boss_home = 0; (void)u; orig_wait_begin(c); home_ = AT(the_boss, 0, u64); boss_gone = room_gone = room_over = 0; running = 0; frames_ = 0; idle = 0; nwarm = 0; staged = 0; for (int i = 0; i < 4; i++) known[i] = 0;
    sa_reset(); whispy = 0; beaten = 0; screen_reset(); want_music = -1; want_pitch = 1; mus_cut = 1; sound_stop(-1, 0);
#ifdef SA_BOSS
    body_made = -1;
#endif
    cull_off = 0; under_free(c); under_reset(); swing_reset(); env_reset(); pics_gone(); demo_reset(); for (int i = 0; i < 4; i++) run_at[i] = 0; for (int i = 0; i < 96; i++) car[i] = (Carrier){0};
    u64 par = AT(the_boss, 768, u64); if (par) AT(AT(par, 8, u64), 68, f32) = -1000.0f; }
static ImportFn orig_model; static void t_model(Ctx *c, void *u) { orig_model(c); }
u64 model_of(Ctx *c, u64 cm) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; argb[1] = 0; argb[2] = cm; fakef.args = argb + 2; c->x[0] = (u64)&fakep; orig_model(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; return argb[1]; }
static int begun_;      /* the fight of this room has begun: see players_first() */
static void wait_step(Ctx *c, void *u) {
    (void)u; start_log("wait"); if (!running && ready) { u64 gm = model_of(c, AT(AT(the_boss, 888, u64), 16, u64)); dx_model = gm; callback = 0; api->log("star: his Deluxe picture %d, shown through %d\n", gm != 0, callback != 0); begin(c); begun_ = 1; }
    orig_wait(c);
}
static const u32 dx_move[] = {0x7992d0, 0x79934c, 0x7993c8, 0x799444, 0x7994b4, 0x799524, 0x799594, 0x7995e8, 0x798eb8}; static ImportFn dx_orig[9];
/* Deluxe's Whispy stands unseen behind the fight and still plays his entrance (Boss.Whispy.AnimScript.Appear): three sounds through his own requestors (boss + 952, one for each of normal, state and loop, 144 apart: 797634, 79764c, 797668)
   and two seconds of ReqQuake. None of it is the fight's. With King Dedede it comes only after his change, long after the first seconds */
static ImportFn orig_se, orig_quake; static int hidden_(void) { return running && the_boss && !room_gone; }
static void hush_se(Ctx *c, void *u) { (void)u; if (hidden_()) { u64 q = peek(G + 0x16a1000 + 3496), r = peek(the_boss + 952); if (r && q >= r && q < r + 432) return; } orig_se(c); }
static int his_script(u64 frame) { static const char w[] = "Scn.Step.Boss.Whispy."; u64 n = peek(peek(peek(frame + 96)) + 8), got = 0; char t[24]; if (n < 0x10000 || !ReadProcessMemory((void *)-1, (void *)n, t, sizeof w - 1, &got)) return 0; for (int i = 0; i < (int)sizeof w - 1; i++) if (t[i] != w[i]) return 0; return 1; }
static void no_quake(Ctx *c, void *u) { (void)u; if (hidden_() && his_script(AT(c->x[0], 0, u64))) return; orig_quake(c); }
/* he would also grow when his health falls under a share (engine ab2c20): 210 frames of shaking camera, his sounds and dust, though nobody sees him */
#ifdef CULL_LOG      /* test: after 60 % of the health, how often this function was asked and how often the fight's own step, on the same address, ran; and every shake Deluxe's scripts ask for, with the script */
static int low_steps, low_grow, low_each, low_at, low_last = -1; static int low_(void) { u32 *b = the_boss ? AT(the_boss, 1032, u32 *) : 0; return b && b[1] && (u64)b[0] * 100 <= (u64)b[1] * 60; }
static void low_step(void) { if (!low_()) return; if (!low_steps) low_at = frames_; low_each++; if (frames_ != low_last) low_steps++, low_last = frames_; }
static void low_tell(void) { u32 *b = the_boss ? AT(the_boss, 1032, u32 *) : 0; api->log("low: %d steps after 60 %%, from step %d to %d: grow asked %d times, the fight's own step ran %d times; boss %d of %d\n", low_steps, low_at, frames_, low_grow, low_each, b ? (int)b[0] : -1, b ? (int)b[1] : -1); low_steps = low_grow = low_each = 0; low_last = -1; }
static void who_asks(u64 frame) { u64 at[3]; at[0] = peek(frame + 96); at[1] = peek(at[0]); at[2] = peek(at[1]); for (int k = 1; k < 3; k++) for (int o = 0; o < 80; o += 8) { char t[72]; u64 p = peek(at[k] + o), got = 0; if (p < 0x10000 || !ReadProcessMemory((void *)-1, (void *)p, t, 64, &got)) continue; int n = 0; while (n < 63 && t[n] >= 32 && t[n] < 127) n++; t[n] = 0; if (n > 4) api->log(" [%d+%d] %s", k, o, t); } }
static ImportFn orig_q1, orig_q2; static void quake_dx(Ctx *c, int kind) { static int n; if (!here_() || room_gone || n++ >= 400) return; u32 *b = the_boss ? AT(the_boss, 1032, u32 *) : 0; api->log("quake: %d asked for by Deluxe, kind %d, boss %d of %d, script:", frames_, kind, b ? (int)b[0] : -1, b ? (int)b[1] : -1); who_asks(AT(c->x[0], 0, u64)); api->log("\n"); }
static void q1(Ctx *c, void *u) { (void)u; quake_dx(c, AT(AT(AT(c->x[0], 0, u64), 136, u64), 0, int)); orig_q1(c); } static void q2(Ctx *c, void *u) { (void)u; quake_dx(c, AT(AT(AT(c->x[0], 0, u64), 136, u64), 8, int)); orig_q2(c); }
#endif
static ImportFn orig_grow; static void no_grow(Ctx *c, void *u) { (void)u; u64 b = c->x[0], q = b && running && the_boss && peek(b + 8) == the_boss && !room_gone ? peek(the_boss + 1320) : 0; if (!q) { orig_grow(c); return; }
#ifdef CULL_LOG
    if (low_()) low_grow++; { static int n; if (n++ < 3) api->log("star: %d the hidden Whispy is asked whether he grows\n", frames_); }
#endif
    u8 was = AT(q, 8, u8); AT(q, 8, u8) = 1; orig_grow(c); AT(q, 8, u8) = was; }      /* for this one question he has grown already, and the function returns at once; it still runs, because others wait at the same place (the hub, each_frame) */
static void no_move(Ctx *c, void *u) { static int n; if (n++ < 3) api->log("star: a Deluxe attack left out\n"); }
/* the end of the boss and of his room. While the room is being taken down the answers that only compare (no_crash, no_spin, no_trail, no_sweep) stay as they are; afterwards nothing of the fight is left */
/* A room's step (10255ac): first Deluxe's players step (b39b78) and are held inside the bounds of its camera (b05efc, the player's part at +784), then its boss, and only there does the fight begin and set its own bounds (hold).
   So whoever had arrived a step earlier was still held inside those of the room's file: in King Dedede's room they end at 38, the players stand on 47 and fell down two halls; at Pon & Con they end at 18, the players stand at 21.
   Deluxe has a switch for it (+16 of that part, used by many of its players' moves): it is off for the players' step until the fight has begun; walls and ground stay.
   For the same reason nobody is lost before that: early in a step (edddf8) whoever but player one stands outside the bounds kept at the end of the step before (ec70e0), or outside what was seen then, has to fly back, and so did
   player two at Dedede and Pon & Con before the first blow. That question is left out until the players have kept the fight's own bounds once */
static int settled_; static ImportFn orig_lost; static void astray(Ctx *c, void *u) { (void)u; if (!settled_ && (int)peek(peek(peek(c->x[0])) + 1684) == 401) { c->x[0] = 0; return; } orig_lost(c); }
static ImportFn orig_players; static void players_first(Ctx *c, void *u) { (void)u; u64 part[4] = {0}, comp = begun_ ? 0 : peek(c->x[0]), list = comp && (int)peek(peek(comp) + 1684) == 401 ? peek(comp + 384) : 0;      /* the room of every fight; the rest rooms have others */
    for (int i = 0, n = list ? (int)peek(list + 312) : 0; i < n && i < 4; i++) { u64 h = peek(list + 320 + 8 * i), q = h ? peek(h + 784) : 0; if (q && (peek(q + 16) & 255) == 1) part[i] = q, AT(q, 16, u8) = 0; }
    orig_players(c);
    for (int i = 0; i < 4; i++) if (part[i]) AT(part[i], 16, u8) = 1;
    settled_ = begun_; }
static ImportFn orig_boss_end, orig_room_end;
static void boss_end(Ctx *c, void *u) { (void)u; if (the_boss && c->x[0] == the_boss) { boss_gone = 1; if (room_gone) { made_end(c); pics_gone(); } api->log("star: %d Deluxe takes the boss away, his room is %s\n", frames_, room_gone ? "going too" : "still there"); } orig_boss_end(c); }
static void room_end(Ctx *c, void *u) {
    (void)u; u64 r = c->x[0]; if (!the_boss || !home_ || r != home_) { orig_room_end(c); return; }
    if (opened) { u64 a = peek(r + 280); for (int k = 0; k < 2; k++) if (room_[k] && (!a || peek(a + 16 + 8 * k) != room_[k])) { room_[k] = 0; api->log("star: room list %d is not there any more\n", k); } walls(0); }      /* put back while it is still the room's: the next fight's start would write into memory that is somebody else's */
#ifdef SA_BOSS
    own_end(c);
#endif
#ifdef CULL_LOG
    low_tell();
#endif
    numbers_(1); under_free(c); if (boss_gone) { made_end(c); pics_gone(); } room_gone = 1; begun_ = settled_ = 0; orig_room_end(c);
    running = 0; room_over = 1; the_boss = home_ = boss_home = the_gauge = dx_model = room_music = his_ability = 0; for (int i = 0; i < 4; i++) known[i] = 0, run_at[i] = 0, striker_[i] = (Carrier){0}; for (int i = 0; i < 96; i++) car[i] = (Carrier){0};
#ifdef REAL_LAND
    for (int i = 0; i < 16; i++) ld_[i].g = 0; ld_man = 0;
#endif
    api->log("star: %d the room of the fight is gone, nothing of it is used any more\n", frames_); }
/* a boss file is loaded only while its fight goes on (the boss hub). At the start the hub loads it for a moment and asks with mod_hooks which places of the game it needs: nothing is read and nothing begun there.
   mod_stop: no fight of this file goes on any more; 1 = nothing of it runs or is taken any longer, so it may be freed. mod_block: what it has taken, for the hub's test whether somebody still points there */
static int hooks_bad, hooks_main[6];
__declspec(dllexport) void mod_hooks(const KirbyModApi *a) {
    api = a; int bad = 0; for (int i = 0; i < NF; i++) if (!a->hook(G + fn_at[i], through, (void *)(u64)i, &fn[i])) { bad++; a->log("star: function %d not found\n", i); }
#ifdef REAL_LAND
    land_hooks();
#endif
    for (int i = 0; i < 9; i++) if (!a->hook(G + dx_move[i], no_move, 0, &dx_orig[i])) a->log("star: Deluxe attack %d not found\n", i);
#ifdef CULL_LOG
    if (!a->hook(G + 0x7955fc, q1, 0, &orig_q1) || !a->hook(G + 0x795d40, q2, 0, &orig_q2)) a->log("star: Deluxe's requests for a shake were not found\n");
#endif
    if (!a->hook(G + 0x764edc, hush_se, 0, &orig_se) || !a->hook(G + 0x7955fc, no_quake, 0, &orig_quake)) a->log("star: the sounds or shakes of Deluxe's hidden Whispy were not found\n");
    if (!a->hook(G + 0xab2c20, no_grow, 0, &orig_grow)) a->log("star: the growing of Deluxe's Whispy was not found\n");
    if (!a->hook(G + 0x872f24, fill_light, 0, &orig_fill)) a->log("star: light fill not found\n");
    if (!a->hook(G + 0xafecf4, no_trail, 0, &orig_trail) || !a->hook(G + 0x10fcd98, no_spin, 0, &orig_spin) || !a->hook(G + 0xd06b10, no_crash, 0, &orig_crash)) a->log("star: the cutter's trail or sounds not found\n");
    if (!a->hook(G + 0x8a7da0, keep_skip, 0, &orig_skip)) a->log("star: the skip button not found\n");
    if (!a->hook(G + 0xc17d8c, no_sweep, 0, &orig_end)) a->log("star: the clearing of enemies not found\n");
#ifdef DRAW_LOG
    a->hook(G + 0x878208, add_w, 0, &orig_add);
#endif
#ifndef NO_HIDE
    if (!a->hook(G + 0xadcd74, view_, 0, &orig_view)) a->log("star: the camera's view was not found\n");
    grades_hook();
    if (!a->hook(G + 0xadd538, fov_, 0, &orig_fov)) a->log("star: the camera's opening was not found\n");
    if (!a->hook(G + 0xada9b4, no_lock, 0, &orig_lock)) a->log("star: the camera's lock was not found\n");
    if (!a->hook(G + 0xc7dc8c, show_enemies, 0, &orig_show)) a->log("star: drawing of enemies not found\n");
#endif
    if (!a->hook(G + 0x99330c, boss_end, 0, &orig_boss_end) || !a->hook(G + 0xb0cc14, room_end, 0, &orig_room_end)) a->log("star: the end of the room was not found\n");
    if (!a->hook(G + 0xb39b78, players_first, 0, &orig_players)) a->log("star: the players' step was not found\n");
    if (!a->hook(G + 0xedddf8, astray, 0, &orig_lost)) a->log("star: the way back of a lost player was not found\n");
    if (!a->hook(G + 0xe721e0, dead_check, 0, &orig_dead)) a->log("star: how a player falls was not found\n"); fx_hooks();
#ifdef SA_BOSS
    body_hooks(); own_hooks(); guard_hook(); guard_check(); vib_hooks();
#endif
    if (!a->hook(G + 0x10255ac, beat_, 0, &orig_beat)) a->log("star: the game's step was not found\n"); place_hook(); sky_hooks(); sky_logs(); mirror_hooks(); depth_hooks(); half_hooks(); wipe_hooks(); env_hooks(); under_hooks(); if (!a->hook(G + 0x878a14, cull_, 0, &orig_cull)) a->log("star: the step that leaves models out was not found\n"); if (!bg_place_hook()) a->log("star: the background's place not found\n"); ui_hooks(); if (!a->hook(G + 0x8c238c, wet_, 0, &orig_wet)) a->log("star: the question for water was not found\n"); if (!a->hook(G + 0xf9873c, gauge, 0, &orig_gauge)) a->log("star: his health bar was not found\n"); if (!a->hook(G + 0xf97ffc, name_, 0, &orig_name)) a->log("star: his name was not found\n");
#ifdef PAD2
    if (!a->hook(G + 0x110a6a0, npad, 0, &orig_npad)) a->log("star: pads not found\n");
#else
    if (!a->hook(G + 0x110a6a0, pads_, 0, &orig_pads)) a->log("star: pads not found\n");
#endif
    extras_hooks(); hooks_bad = bad; hooks_main[0] = a->hook(G + 0xab6260, wait_begin, 0, &orig_wait_begin); hooks_main[1] = a->hook(G + 0xab649c, wait_step, 0, &orig_wait); hooks_main[2] = a->hook(G + 0xab2c20, each_frame, 0, &orig_each); hooks_main[3] = a->hook(G + 0x793a3c, t_model, 0, &orig_model); hooks_main[4] = a->hook(G + 0x878208, listed, 0, &orig_list); hooks_main[5] = a->hook(G + 0x10f9a90, t_bgm, 0, &orig_bgm);
}
__declspec(dllexport) void kirby_mod_main(const KirbyModApi *a) {
    mod_hooks(a); options(); a->log("star: story mode %d, Star Allies partner %d\n", story_want, friend_want);
#ifdef PAD2
    pad2_load();
#endif
    ready = load(); a->log("star: scripts %d, functions missing %d, hooks %d %d %d %d %d %d\n", ready, hooks_bad, hooks_main[0], hooks_main[1], hooks_main[2], hooks_main[3], hooks_main[4], hooks_main[5]);
}
__declspec(dllexport) int mod_busy(void) { return the_boss && home_ && !room_over; }      /* 1 = the room of his fight still stands */
__declspec(dllexport) int mod_stop(void) { if (ready) api->log("star: the scripts used %d KB of their memory\n", used >> 10); running = ready = 0; if (!sound_end()) return 0; for (int i = 0; i < TOOK; i++) if (took[i].p) { VirtualFree(took[i].p, 0, 0x8000); took[i].p = 0; } return 1; }
__declspec(dllexport) int mod_block(int i, u64 *at, u64 *n) { if (i < 0 || i >= TOOK) return 0; *at = P(took[i].p); *n = took[i].n; return 1; }
