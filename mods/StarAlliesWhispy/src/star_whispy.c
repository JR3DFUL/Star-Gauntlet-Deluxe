/* Star Allies' Whispy Woods in Kirby: Redream 1.0.0 (base game 1.0.0).
   His own scripts from Star Allies run here unchanged (mint_vm.c); sa_host.c answers what they ask of the engine. This file joins that to Deluxe:
   the pictures are Star Allies' models, drawn through the game's own model functions; Deluxe's Whispy is hidden and his attacks are switched off.
   Positions: Star Allies' arena minus (90, 2) = the ported room. */
#include "mint_vm.c"
#include "sa_host.c"
#define ME (&heroes[who])
typedef struct { u64 x[32]; } Ctx; typedef void (*ImportFn)(Ctx *c);
typedef struct { int version; int (*hook)(u64, void (*)(Ctx *, void *), void *, ImportFn *); int (*hook_name)(const char *, void (*)(Ctx *, void *), void *, ImportFn *); int (*unhook)(int); int (*log)(const char *, ...); } KirbyModApi;
#undef G
#undef P
#define G 0x7100000000ull
#define AT(p, o, T) (*(T *)((u64)(p) + (o)))
#define OX 90.0f
#define OY 2.0f
#ifdef YGGY      /* Yggy Woods: Star Allies' room Boss04 has the same boss as variation Ex with the other model */
#define VARIATION 3
#define MODEL 1
#else
#define VARIATION 1
#define MODEL 0
#endif
__declspec(dllimport) void *CreateFileA(const char *, u32, u32, void *, u32, u32, void *); __declspec(dllimport) int ReadFile(void *, void *, u32, u32 *, void *); __declspec(dllimport) u32 GetFileSize(void *, u32 *); __declspec(dllimport) int CloseHandle(void *); __declspec(dllimport) void *VirtualAlloc(void *, u64, u32, u32);
static const KirbyModApi *api;

/* ---- functions of the game, called the way its own scripts call them: a block of 8-byte arguments, the answer goes in front of it */
enum { F_LOC, F_RECIPE, F_ENTRY, F_SLOTS, F_MODEL, F_ANIM, F_PLAY, F_SETFRAME, F_GETFILE, F_UPDATE, F_WORLD, F_VISIBLE, F_HURT, F_MAKE, F_KILL, F_HITONLY, F_KSHOW, F_OVER, F_QUAKE, F_SUB, F_SUBBIND, F_SUBCLEAR, F_SUBFRAME, F_STOP, F_BLUR, F_FINDCOL, F_SETCOL, F_INHALE, F_ANIMMEM, F_PLAYB, F_WON, F_TIME, F_ANIMNOW, F_ANIMPLAY, F_SAFE, F_UNSAFE, F_SHIELD, F_FALL, NF };
static const u32 fn_at[NF] = {0x779630, 0x779f08, 0x77a03c, 0x77a138, 0x779ae0, 0x777278, 0x777718, 0x778418, 0x73b600, 0x7784b0, 0x779ce8, 0x793a04, 0x76c4cc, 0x784360, 0x78411c, 0x794888, 0x76c280, 0x796d90, 0x7955fc, 0x777784, 0x7785c8, 0x778a78, 0x778a1c, 0x765bbc, 0x78fca4, 0x873848, 0x884de0, 0xf7de10, 0x77a158, 0x777730, 0x796ef8, 0x796d68, 0x7782ac, 0x777a40, 0x76cd38, 0x76cd48, 0x76cc3c, 0x772f78};
static ImportFn fn[NF]; static u64 argb[16]; static struct { u64 pad[17]; u64 *args; } fakef; static void *fakep = &fakef;
static void through(Ctx *c, void *u) { fn[(int)(u64)u](c); }
static u64 call(Ctx *c, int k, int n, const u64 *a) {
    u64 keep[31]; if (!fn[k]) return 0; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; for (int i = 0; i < n; i++) argb[2 + i] = a[i]; fakef.args = argb + 2; if (k != F_GETFILE && k != F_MAKE) argb[1] = 0;
    c->x[0] = (u64)&fakep; fn[k](c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; return argb[1];
}
#define P(x) ((u64)(x))
static void plain(Ctx *c, int k, u64 a, u64 b, u64 d) { u64 keep[31]; if (!fn[k]) return; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = a; c->x[1] = b; c->x[2] = d; fn[k](c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }      /* an inner function of the game: arguments in the registers */
static u64 fl(f32 v) { union { f32 f; u32 u; } q = {v}; return q.u; }
static u64 file_of(Ctx *c, u64 boss, const char *path) { static u64 res; u64 repos = AT(AT(boss, 0, u64), 80, u64); res = 0; argb[1] = P(&res); call(c, F_GETFILE, 3, (u64[]){repos, P(path), 0}); return res; }

static int m_(f32 f) { return (int)(f * 1000.0f); }
static u64 the_boss, his_ability, boss_home; static int who;      /* the player whose turn it is */
static u64 player_(int i) { u64 hm = AT(AT(the_boss, 0, u64), 384, u64); return hm && i < 4 && i < AT(hm, 312, int) ? AT(hm, 320 + 8 * i, u64) : 0; } static u64 hero_(void) { return player_(who); }
static struct Down { int on, over, left, charge, fresh; } down[4];
/* ---- pictures */
typedef struct { int id; u64 loc, model, anim, motion; char shown[96]; int bad; char pre[32]; int eye, tinted, nplay, started; } Pic; static Pic pic[96];
typedef struct { u64 loc, model, anim; char name[32]; int busy, ncol, naura; u64 col[16][3], aura[16][3]; int npar; struct { const char *name; u64 ref[3]; f32 def, now; } par[24]; } Spare; static Spare spare[256]; static int nspare;       /* models are kept and used again: the game's own lists stay as they are */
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
        int j = s->npar++; s->par[j].name = own_[w]; for (int k = 0; k < 3; k++) s->par[j].ref[k] = out[k]; u64 q = AT(AT(out[1], 0, u64), 80, u64) + 32 * (u64)(int)out[2]; s->par[j].def = s->par[j].now = AT(AT(out[1], 72, u64) + AT(q, 18, u16), 0, f32);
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
#include "aura_curve.h"
static f32 aura_now; static void aura(Pic *p, Obj *o, int fresh) {
    f32 v = fresh ? 0 : aura_now; if (!fresh && s_eq(o->anim_name, "Angry")) v = aura_on[o->frame < 0 ? 0 : o->frame > 100 ? 100 : (int)o->frame]; if (!fresh && o->eye.on && s_eq(o->eye.name, "DarkAuraDisappear")) { f32 e = o->eye.frame; v = aura_off[e < 0 ? 0 : e > 40 ? 40 : (int)e]; if (v > aura_now) v = aura_now; }
    if (v == aura_now && !fresh) return; aura_now = v; for (int i = 0; i < nspare; i++) if (spare[i].model == p->model) for (int k = 0; k < spare[i].naura; k++) set_number(spare[i].aura[k], v);
    static int told; if (!fresh && (v == 1 || v == 0) && told++ < 8) api->log("star: %d dark aura %s\n", frames_, v ? "full" : "gone");
}
/* what his scripts have set for this one goes to its materials; before they set anything, what the model has built in */
static void values(Pic *p, Obj *o, int fresh) {
    for (int i = 0; i < nspare; i++) if (spare[i].model == p->model) { Spare *s = &spare[i]; for (int j = 0; j < s->npar; j++) {
        f32 v = s->par[j].def, x; const char *n; if (!fresh) for (int k = 0; (n = sa_material(o, k, &x)); k++) if (s_eq(n, s->par[j].name)) v = x;
        if (v == s->par[j].now) continue; s->par[j].now = v; set_number(s->par[j].ref, v); static int told; if (told++ < 30) api->log("star: %d %s %s is %d\n", frames_, s->name, s->par[j].name, m_(v)); } }
}
static int make(Ctx *c, Pic *p, Obj *o) {
    char file[96], name[32]; int own = o == whispy; cp(p->pre, own ? "SA_" : tail(o->model_path), 32); if (!own) cat(p->pre, p->pre, "_", 32);
    int star_item = has(o->type, "Scn.Step.Item.") || has(o->type, "Kibidango"); int dee = has(o->type, "Parasol.Gear") ? 3 : has(o->type, "Waddledee") ? 1 : has(o->type, "Gordo") ? 2 : 0; static const char *const FOLK[] = {0, "Step/Chara/StarWaddledee/Model", "Step/Chara/StarGordo/Model", "Step/Chara/StarParasol/Model"}, *const FOLKM[] = {0, "Step/Chara/StarWaddledee/Motion", "Step/Chara/StarGordo/Motion", "Step/Chara/StarParasol/Motion"}, *const FOLKN[] = {0, "Dee", "GordoFolk", "ParasolFolk"}; if (dee) cp(p->pre, "SA_", 32); if (own || dee) { cp(file, dee ? FOLK[dee] : "Step/Chara/WhispyWoods/Model", 96); cp(name, "TopL", 32); } else { cp(file, star_item ? "Step/Chara/StarItems/Model" : "Step/Weapon/Whispy/Breath/Model", 96); cp(name, tail(o->model_path), 32); if (has(o->entry, "Vine")) cat(name, name, "Vine", 32); }
    for (int i = 0; i < nspare; i++) if (!spare[i].busy && s_eq(spare[i].name, dee ? FOLKN[dee] : name)) { spare[i].busy = 1; p->loc = spare[i].loc; p->model = spare[i].model; p->anim = spare[i].anim; goto got; }
    if (nspare >= 256) return 0; if (o->hero) o->anim_mem = 0; u64 f = file_of(c, the_boss, file); if (!f) { api->log("star: file not loaded: %s\n", file); return 0; }
    static const char *known[] = {"TopL", "AirBall", "Apple", "Cherry", "CherryGold", "BurstFruitBig", "BurstFruitBigVine", "BurstFruit", "BurstFruitVine", "DarkAirBall", "Tear", "DropStar", "DropStarMini", "DarkStar", "Blado", 0}; int ok = star_item; for (int i = 0; known[i]; i++) ok |= s_eq(known[i], name); if (!ok) { api->log("star: no picture yet for %s (%s %s)\n", o->type, o->model_path, o->entry); return 0; }
    static V3 zero; u64 r = call(c, F_RECIPE, 0, 0); call(c, F_ENTRY, 2, (u64[]){r, P(name)}); call(c, F_SLOTS, 2, (u64[]){r, 1 + (o->sub_slots > 0 ? o->sub_slots : own)});
    if (o->anim_mem > 0) call(c, F_ANIMMEM, 2, (u64[]){r, o->anim_mem});      /* his long animations need more room than usual: without it they are not played at all */
    api->log("star: %s asks for %d bytes per animation, %d on top\n", o->type + 15, o->anim_mem, o->sub_slots);
    static u64 ref; ref = f;       /* his eyes have an animation of their own */
    p->loc = call(c, F_LOC, 1, (u64[]){P(&zero)}); p->model = call(c, F_MODEL, 3, (u64[]){r, P(&ref), p->loc}); p->anim = call(c, F_ANIM, 1, (u64[]){p->model}); 
    { Spare *s = &spare[nspare++]; s->loc = p->loc; s->model = p->model; s->anim = p->anim; s->busy = 1; cp(s->name, dee ? FOLKN[dee] : name, 32); colours(c, s); }
    api->log("star: picture %s for %s\n", name, o->type + 15);
got: p->motion = file_of(c, the_boss, dee ? FOLKM[dee] : own ? "Step/Chara/WhispyWoods/Motion" : "Step/Weapon/Whispy/Breath/Motion"); p->shown[0] = 0; p->eye = 0; p->started = 0; p->nplay = 0; tint(c, p, 0, 0, 0, 0); values(p, o, 1); if (own) aura(p, o, 1); return 1;
}
static void drop(Pic *p) { for (int i = 0; i < nspare; i++) if (spare[i].model == p->model) spare[i].busy = 0; if (p->loc) AT(p->loc, 36, f32) = -500; p->id = 0; p->model = 0; p->bad = 0; }
static int has_anim(const char *n) { static const char *w[] = {"AirBall_Main", "Apple_Appear", "Apple_Shake", "Cherry_Appear", "Cherry_Shake", "CherryGold_Appear", "CherryGold_Shake", "BurstFruitBig_Appear", "BurstFruitBig_CoolWait", "BurstFruitBig_PreExplosion", "BurstFruitBig_Wait", "BurstFruit_Appear", "BurstFruit_CoolWait", "BurstFruit_PreExplosion", "BurstFruit_Wait", "DarkAirBall_Main", "Tear_TearAppear", "Tear_TearDisappear", "Tear_TearWait", 0}; if (n[0] == 'D' && n[4] == 'S' && n[8] == '_') return 1; if (n[0] == 'S' && n[1] == 'A') return 1; for (int i = 0; w[i]; i++) if (s_eq(w[i], n)) return 1; return 0; }
static int shown(Obj *o) { return o->visible || (o->inst && o->age - o->mtx_age <= 1); }       /* or drawn in a group, as his falling apples are */
#ifdef BONE_DUMP
__declspec(dllimport) int WriteFile(void *, const void *, u32, u32 *, void *);
static void bone_dump(Pic *p, Obj *o) { static void *f; if (!f) f = CreateFileA("C:\\Games\\StarAllies\\dev\\out\\bones.bin", 0x40000000u, 0, 0, 2, 0, 0); static struct { char name[32], eye[32]; f32 fr, efr; int at, n; f32 m[80][16]; } r; u64 mt = AT(AT(p->model, 48 + 248, u64), 32, u64); if (!mt || (o != whispy && frames_ % 3)) return;
    m_set(&r, 0, sizeof r); cp(r.name, o->anim_name, 32); if (o == whispy && o->eye.on) cp(r.eye, o->eye.name, 32); if (o != whispy) { cp(r.eye, o->type + (s_len(o->type) > 30 ? s_len(o->type) - 30 : 0), 31); r.eye[31] = 1; } r.fr = o->frame; r.efr = o->eye.frame; r.at = frames_; r.n = 60; u64 got; ReadProcessMemory((void *)-1, (void *)mt, r.m, 60 * 64, &got); u32 w; WriteFile(f, &r, sizeof r, &w, 0); }
#endif
static void draw(Ctx *c, Pic *p, Obj *o) {
    V3 at = o->pos; f32 *m = &AT(p->model, 4608, f32), sc = o->visible ? o->scale * o->scale_base * o->scale_model * o->scale_state : 0.0001f;
    if (o->inst && o->age - o->mtx_age <= 1) { for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) m[3 * i + j] = o->mtx[j][i]; at = (V3){o->mtx[0][3], o->mtx[1][3], o->mtx[2][3]}; sc = o->mtx_sc; }
    else {
        V3 e[3]; sa_turned(o, e); for (int i = 0; i < 3; i++) { m[3 * i] = e[i].x; m[3 * i + 1] = e[i].y; m[3 * i + 2] = e[i].z; }
        at.x += o->view_off.x; at.y += o->view_off.y; at.z += o->view_off.z;
    }
    m[9] = m[10] = m[11] = 0; f32 *s = &AT(p->model, 4656, f32); s[0] = s[1] = s[2] = sc; for (int i = 0; i < 2; i++) if (o->nscale[i].x != 0) { s[0] *= o->nscale[i].x; s[1] *= o->nscale[i].y; s[2] *= o->nscale[i].z; }
    at.x += o->shk.x; at.y += o->shk.y; at.z += o->shk.z;
    f32 *l = &AT(p->loc, 32, f32); l[3] = l[0]; l[4] = l[1]; l[5] = l[2]; l[0] = at.x - OX; l[1] = at.y - OY; l[2] = at.z;
    if (o->anim_name[0]) { char n[96]; cat(n, p->pre, o->anim_name, 96); if (has_anim(n)) { if (!s_eq(n, p->shown) || (o->blend > 0 && o->nplay != p->nplay)) { p->nplay = o->nplay; static u64 ref; ref = p->motion; cp(p->shown, n, 96); static char nn[96]; cp(nn, n, 96); if (o == whispy) { static int k; if (k++ < 400) api->log("star: %d plays %s, %d frames\n", frames_, nn, (int)o->anim_len); } if (o->blend > 0 && p->started) call(c, F_PLAYB, 4, (u64[]){p->anim, P(&ref), P(nn), fl(o->blend)}); else call(c, F_PLAY, 3, (u64[]){p->anim, P(&ref), P(nn)}); p->started = 1; } call(c, F_SETFRAME, 2, (u64[]){p->anim, fl(o->frame)}); } }
    if (o == whispy && o->eye.on != p->eye && (!o->eye.on || !s_eq(o->eye.name, "DarkAuraDisappear"))) {      /* that one is of his materials only: aura() */      /* another animation on some of his bones */
        static const char *bone[] = {"TopL", "ControlL_P", "RootJ", "C_BodyToLeg_P", "C_BodyRotJ", "C_Body1J", "C_Body2J", "C_MouthJ", "R_EyeRootJ", "R_EyeTopJ", "R_EyeBottomJ", "L_EyeRootJ", "L_EyeTopJ", "L_EyeBottomJ"};
        if (!o->eye.on) call(c, F_SUBCLEAR, 2, (u64[]){p->anim, 0});
        else { static u64 ref; ref = p->motion; static char nn[96]; cat(nn, p->pre, o->eye.name, 96); call(c, F_SUB, 5, (u64[]){p->anim, 1, P(&ref), P(nn), P(bone[o->eye.node[0] < 14 ? o->eye.node[0] : 0])}); for (int i = 1; i < o->eye.n; i++) if (o->eye.node[i] < 14) call(c, F_SUBBIND, 3, (u64[]){p->anim, 1, P(bone[o->eye.node[i]])}); static int told; if (told++ < 20) api->log("star: %d own animation %s on %d bones, %d frames\n", frames_, nn, o->eye.n, (int)o->eye.len); }
        p->eye = o->eye.on; }
    if (o == whispy && o->eye.on && !s_eq(o->eye.name, "DarkAuraDisappear")) call(c, F_SUBFRAME, 3, (u64[]){p->anim, 0, fl(o->eye.frame)});
    values(p, o, 0); if (o == whispy) aura(p, o, 0);
    if (o->flash.live) tint(c, p, o->flash.r, o->flash.g, o->flash.b, o->flash.a * o->flash.rate); else if (p->tinted) tint(c, p, 0, 0, 0, 0);
    call(c, F_UPDATE, 1, (u64[]){p->anim}); call(c, F_WORLD, 1, (u64[]){p->model});
#ifdef BONE_DUMP
    bone_dump(p, o);
#endif
}
#include "glow.c"
static void pictures(Ctx *c) {
    for (int i = 0; i < 96; i++) { Obj *o = &pool_o[i]; Pic *p = &pic[i]; glow_step(c, i, o, o->visible ? o->scale * o->scale_base * o->scale_model * o->scale_state : .0001f); if (p->id && (!o->live || p->id != o->id)) drop(p); if (!o->live) continue; if (!p->id) { p->id = o->id; p->bad = !make(c, p, o); } if (!p->bad) draw(c, p, o); }
}

__declspec(dllimport) int ReadProcessMemory(void *, const void *, void *, u64, u64 *);
static u64 peek(u64 a) { u64 v = 0, got = 0; return ReadProcessMemory((void *)-1, (void *)a, &v, 8, &got) && got == 8 ? v : 0; }       /* reading what may not be there */
static int own_(int i);
/* ---- carriers: what Kirby touches, hits and swallows. Each is an enemy of the game's engine with no picture of its own; Star Allies' script says where it is */
typedef struct { int id; u64 e; u32 oid; f32 x, y; int pull, off, made, shut, eaten; } Carrier; static Carrier car[96];
static u64 enemies(void) { return AT(AT(the_boss, 0, u64), 400, u64); }
static int alive(Carrier *k) { u64 m = enemies(); int n = AT(m, 424, int); for (int i = 0; i < n && i < 20; i++) if (AT(m, 432 + 8 * i, u64) == k->e) return AT(k->e, 24, u32) == k->oid && !AT(k->e, 72, u8); return 0; }
static void lose(Ctx *c, Carrier *k) { if (k->e && alive(k)) call(c, F_KILL, 1, (u64[]){k->e}); k->id = 0; k->e = 0; k->pull = k->off = k->made = k->shut = k->eaten = 0; }
static int carried(Obj *o) { return o != whispy && (has(o->type, "AirBall") || has(o->type, ".Apple") || (has(o->type, "BurstFruit") && !has(o->type, "Vine") && !has(o->type, "RestFire")) || has(o->type, "Waddledee") || has(o->type, "DropStar")); }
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
static void strikes(Ctx *c) {
    static int idle_[4], wait_[4]; int wait = wait_[who]; if (frames_ < 5) { striker = (Carrier){0}; idle_[who] = wait_[who] = 0; return; } u64 h = hero_(); Obj *k = ME, *by = 0; if (!h || own_(who)) return; if (down[who].on || k->state[0]) { if (striker.made) { lose(c, &striker); striker = (Carrier){0}; } return; } f32 x = k->pos.x, y = k->pos.y + .5f; int safe = (int)(peek(peek(h + 560) + 24) & 255);
    for (int i = 0; i < 96 && !by; i++) { Obj *o = &pool_o[i]; if (!o->live || o->dying || car[i].pull) continue;      /* what he is swallowing does not hurt him */
        for (int b = 0; b < 9 && !by; b++) { Branch *t = b < 8 ? &o->atk[b] : &o->root; if (t->is_hit || !t->active || t->power <= 0 || t->power >= 999) continue;
            for (int q = 0; q < t->n && q < 8; q++) { f32 cx = o->pos.x + o->center.x, cy = o->pos.y + o->center.y, dx = x < cx + t->box[q].lo.x ? cx + t->box[q].lo.x - x : x > cx + t->box[q].hi.x ? x - cx - t->box[q].hi.x : 0, dy = y < cy + t->box[q].lo.y ? cy + t->box[q].lo.y - y : y > cy + t->box[q].hi.y ? y - cy - t->box[q].hi.y : 0; if (dx * dx + dy * dy < .16f) { by = o; break; } } } }
    if (striker.made && !alive(&striker)) striker = (Carrier){0};
    if (by && !safe && !k->captor) {
        idle_[who] = 0; if (!striker.made && frames_ >= wait) { striker.id = 1; put_carrier(c, &striker, (V3){x - OX, k->pos.y - OY, 0}, 0); { u64 q = striker.made ? peek(striker.e + 544) : 0; if (q && peek(q + 40) == striker.e) { if (AT(q, 48, u8) & 1) plain(c, F_INHALE, q, 0, 0); } } wait_[who] = frames_ + 15; static int n; if (n++ < 40) api->log("star: %d %s reaches Kirby at %d %d\n", frames_, by->type + 27, m_(x), m_(k->pos.y)); sa_attacked(by); struck_by = by; struck_at = frames_; }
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
    if (yes ? k->shut && !on : on) { static int n; if (n++ < 60) api->log("star: %d %s %s be inhaled\n", frames_, o->type + 27, yes ? "can" : "cannot"); plain(c, F_INHALE, q, yes, 0); k->shut = !yes; } }
static void carriers(Ctx *c) {
    static int logs; if (frames_ < 5) logs = 0; for (int i = 0; i < 96; i++) {
        Obj *o = &pool_o[i]; Carrier *k = &car[i]; if (k->id && (!o->live || k->id != o->id)) lose(c, k); if (!o->live || !carried(o)) continue;
        V3 p = {o->pos.x + o->center.x - OX, o->pos.y + (o->center.y > 0 ? o->center.y - .5f : -.5f) - OY, 0};
        if (!k->id) {
            static int again[96]; if (frames_ < again[i] && again[i] - frames_ <= 15) continue;
            k->id = o->id; k->shut = 0; int ok = put_carrier(c, k, p, ability_of(o)); if (logs < 40 && logs++ < 40) api->log("star: carrier for %s: %d\n", o->type + 27, ok); if (!ok) { k->id = 0; again[i] = frames_ + 15; continue; }     /* the game has no room for one more: try again shortly */
        }
        if (!k->made) continue; if (!alive(k)) { int in = k->eaten || k->pull; k->made = 0; k->e = 0; if (logs < 400 && logs++ < 400) api->log("star: %d %s was %s\n", frames_, o->type + 27, in ? "swallowed" : "destroyed"); if (in) o->dying = 1; else sa_damage(o, 9999, (V3){heroes[0].pos.x, heroes[0].pos.y, 0}); continue; }
        inhaling(c, k, o);
        u64 cm = AT(AT(k->e, 224, u64), 16, u64), loc = AT(k->e, 200, u64), mv = AT(k->e, 216, u64); f32 *l = &AT(loc, 32, f32);
        /* once Kirby's inhale has caught it (the receiver then names Kirby's mouth, +80), it is the game's alone: it is only followed */
        { u64 q = peek(k->e + 544); int caught = q && peek(q + 40) == k->e && peek(q + 80); if (caught && !k->pull) { static int n; if (n++ < 200) api->log("star: %d Kirby's inhale has %s, %d %d from him\n", frames_, o->type + 27, m_(o->pos.x - heroes[0].pos.x), m_(o->pos.y - heroes[0].pos.y)); } k->pull = caught; }
        if (k->pull) { o->pos.x = l[0] + OX; o->pos.y = l[1] + (o->center.y > 0 ? .5f - o->center.y : .5f) + OY; o->vel = (V3){0, 0, 0}; k->x = l[0]; k->y = l[1]; continue; }
        AT(cm, 261, u8) = 0;
        l[0] = k->x = p.x; l[1] = k->y = p.y; AT(mv, 8, f32) = AT(mv, 12, f32) = 0;
#ifdef ATK_DUMP
        atk_table(); { static int n; static int last; if (last != k->id && n++ < 6) { last = k->id; show_attacks(o->type + 27, contact(k->e)); } }
#endif
#ifdef ATK_DUMP
        { f32 ox = heroes[0].pos.x - o->pos.x, oy = heroes[0].pos.y + .5f - (o->pos.y + o->center.y), rr = o->radius + .45f; static int n; if (ox * ox + oy * oy < rr * rr && n++ < 120) { u64 h = hero_(), iv = peek(h + 560); api->log("atk: %d touch %s %s, attacks %d, Kirby %d %d hp %d, invincible %d, carrier at %d %d, state %d %d\n", frames_, o->type + 27, o->state + 15, o->body_attacks, m_(heroes[0].pos.x), m_(heroes[0].pos.y), heroes[0].hp, (int)(peek(iv + 24) & 255), m_(l[0] + OX), m_(l[1] + OY), (int)(peek(contact(k->e) + 240) & 255), (int)(peek(contact(k->e) + 240) >> 8 & 255)); } }
#endif
        int harmless = has(o->type, "DropStar") || !o->body_attacks; if (harmless && !k->off) { u64 cl = contact(k->e); if (cl) call(c, F_HITONLY, 1, (u64[]){cl}); k->off = 1; }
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
static void no_spin(Ctx *c, void *u) { (void)u; if (here_() && c->x[30] == G + 0xd06adc) return; orig_spin(c); }
static void no_crash(Ctx *c, void *u) { (void)u; if (here_()) { static int n; if (n++ < 3) api->log("star: %d a stand-in ends without the cutter's crash\n", frames_); c->x[0] = 1; return; } orig_crash(c); }
#ifdef DRAW_LOG       /* test only: who draws models, from which frame on, and whether one of them is a stand-in's */
static ImportFn orig_add; static void add_w(Ctx *c, void *u) { (void)u; if (running) { static struct { u32 from; int n; } t[300]; static int tn; u32 f = (u32)(c->x[30] - G); int i = 0; while (i < tn && t[i].from != f) i++;
    if (i == tn && tn < 300) { t[tn++].from = f; api->log("draw: from frame %d on: caller %x\n", frames_, f); } if (i < tn) t[i].n++;
    for (int k = 0; k < 97; k++) { Carrier *q = k < 96 ? &car[k] : &striker; if (!q->made || !q->e) continue; u64 cm = peek(peek(q->e + 224) + 16); if (cm && peek(cm + 352) + 48 == c->x[0]) { static int z; if (z++ < 30) api->log("draw: %d A STAND-IN'S MODEL is drawn by %x\n", frames_, f); } } } orig_add(c); }
#endif
static void show_enemies(Ctx *c, void *u) { (void)u; nput = 0; if (running && the_boss && (!boss_home || peek(the_boss) == boss_home)) { for (int i = 0; i < 96; i++) if (car[i].id) unseen(&car[i]); unseen(&striker); } orig_show(c); while (nput) *put_out[--nput] = 1; }

static int friend_shown(int i); static Pic fpic[2];
/* ---- on screen: every frame the game puts its models on lists to draw. In the place of Deluxe's Whispy go Star Allies' models */
static u64 dx_model; static ImportFn orig_list;
#include "screen.c"
static void listed(Ctx *c, void *u) {
    static u64 seen[8]; static int ns, other; if (!dx_model || c->x[0] != dx_model + 48 || !running || (boss_home && peek(the_boss) != boss_home)) { orig_list(c); return; }
    u64 g = c->x[1], keep[31]; if (ns && g == seen[0]) screen_frame(); for (int i = 0; i < 31; i++) keep[i] = c->x[i]; int n = 0; for (int i = 0; i < 96; i++) if (pic[i].id && pic[i].model && !pic[i].bad && pool_o[i].live && shown(&pool_o[i])) { for (int j = 0; j < 31; j++) c->x[j] = keep[j]; c->x[0] = pic[i].model + 48; c->x[1] = g; orig_list(c); n++; if (glow[i].id && pool_o[i].visible) { for (int j = 0; j < 31; j++) c->x[j] = keep[j]; c->x[0] = glow[i].model + 48; c->x[1] = g; orig_list(c); } }
    for (int i = 0; i < 2; i++) if (friend_shown(i)) { for (int j = 0; j < 31; j++) c->x[j] = keep[j]; c->x[0] = fpic[i].model + 48; c->x[1] = g; orig_list(c); n++; }
    for (int j = 0; j < 31; j++) c->x[j] = keep[j]; int k = 0; while (k < ns && seen[k] != g) k++; if (k == ns && ns < 8) { seen[ns++] = g; api->log("star: %d of his models on draw list %d\n", n, ns); }
}

/* ---- files */
static u8 *slurp(const char *path, int *n) { void *f = CreateFileA(path, 0x80000000u, 1, 0, 3, 0, 0); if (f == (void *)-1) return 0; u32 got = 0, z = GetFileSize(f, 0); u8 *b = VirtualAlloc(0, z + 16, 0x3000, 4); int ok = b && ReadFile(f, b, z, &got, 0); CloseHandle(f); *n = (int)got; return ok ? b : 0; }
__declspec(dllimport) int VirtualFree(void *, u64, u32); static void unslurp(u8 *b) { VirtualFree(b, 0, 0x8000); } static int mcmp_(const void *a, const void *b, int n) { const u8 *x = a, *y = b; for (int i = 0; i < n; i++) if (x[i] != y[i]) return 1; return 0; }
static int beaten;
#define REVIVE 70      /* ChargeFrameKind.Revive, SettingInitializer */
#include "players.c"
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
#include "pain.c"
/* what his script asks of sound, music and camera */
static u64 bgm; static ImportFn orig_bgm;
static void t_bgm(Ctx *c, void *u) { bgm = c->x[0]; if (GetTickCount() - (u32)last_tick > 500) AT(bgm, 2059, u8) = 0;     /* the fight is over or was left: Deluxe's music again */
    static int n; if (n++ < 12) api->log("star: Deluxe asks for music %d\n", (int)c->x[2]); orig_bgm(c); }
static void hear(Ctx *c) {
    static u32 state; last_tick = GetTickCount();
    for (int i = 0; i < W.nev; i++) { int id = W.ev[i].o ? W.ev[i].o->id : 0; switch (W.ev[i].what) {
        case EV_SE: sound_play(W.ev[i].a, id, 1); break;
        case EV_SE_STOP: sound_stop(id, 0); break;
        case EV_BGM: want_music = W.ev[i].a == 2147483647 ? -1 : W.ev[i].a & 0xffffff; break;
        case EV_DEAD: sound_stop(id, 1); break;
        case EV_CHEW: who = W.ev[i].o ? (int)(W.ev[i].o - heroes) & 3 : 0; take(c, W.ev[i].a); who = 0; break;
        case EV_STOP: call(c, F_STOP, 2, (u64[]){AT(AT(the_boss, 0, u64), 160, u64), (u64)W.ev[i].a}); stop_end = drawn_ + W.ev[i].a; api->log("star: %d everything stands still for %d\n", frames_, W.ev[i].a); break;
        case EV_LIGHT: light_signal(W.ev[i].name); break;
        } }
    { u32 h = 0; for (const char *q = whispy->state; *q; q++) h = h * 31 + (u8)*q; if (h != state) { if (state) sound_stop(whispy->id, 1); state = h; } }
    if (bgm) AT(bgm, 2059, u8) = !beaten;
}
static void say(const char *s) { static int n; if (has(s, "no variable") || has(s, "no answer")) return; if (n++ < 300) api->log("star: [%d] %s\n", W.frame, s); }
#ifndef TEST_HITS
#define TEST_HITS "C:\\Games\\StarAllies\\fight\\test_hits.txt"
#endif
static int ready, plan[16][2], nplan;
#include "extras.c"
static void pad_seen(u64 st, int id);
static void test_p1(u64 st, int id); static void test_gift(u64 st, int id);
#ifdef PAD2      /* test only: a second controller out of a file: fight frame, buttons, stick (0 none, 1 left, 2 right, 3 towards player 1), ... from that frame on */
static int pad2[64][3], npad2; static ImportFn orig_npad;
static void npad(Ctx *c, void *u) { (void)u; u64 st = c->x[0], id = c->x[1]; int who_ = AT(id, 0, int); orig_npad(c); static int n; if (who_ != 1) pad_seen(st, who_); if (n++ < 3) api->log("star: pad %d is read\n", who_); test_p1(st, who_); test_gift(st, who_); if (who_ != 1) return; int b = 0, x = 0; if (running) for (int i = 0; i < npad2; i++) if (frames_ >= pad2[i][0]) b = pad2[i][1], x = pad2[i][2];
    static int was; if (b != was) api->log("star: %d pad 2 holds %d\n", frames_, was = b); AT(st, 8, u64) = (u64)b; if (x == 3) { f32 d = heroes[0].pos.x - heroes[1].pos.x; x = d > 1 ? 2 : d < -1 ? 1 : 0; } AT(st, 16, int) = x == 1 ? -32767 : x == 2 ? 32767 : 0; AT(st, 20, int) = 0; pad_seen(st, 1); }
static void pad2_load(void) { int n = 0, v = 0, in = 0, k = 0; u8 *b = slurp("C:\\Games\\StarAllies\\fight\\test_pad2.txt", &n); if (b) for (int i = 0; i <= n; i++) { if (i < n && b[i] >= '0' && b[i] <= '9') v = v * 10 + b[i] - '0', in = 1; else if (in) { if (k < 192) pad2[k / 3][k % 3] = v; k++; v = in = 0; } } npad2 = k / 3; if (!api->hook(G + 0x110a6a0, npad, 0, &orig_npad)) api->log("star: pads not found\n"); else api->log("star: pad 2 has %d steps\n", npad2); }
#endif
static int load(void) {
    static const char *L[] = {"dump\\romfs\\mint\\App.bin", "dump\\romfs\\mint\\Default.bin", "dump\\romfs\\mint\\Step.bin", "notes\\names.txt", "notes\\anims.txt"}; vm_log = say;
    for (int i = 0; i < 5; i++) { char p[128]; int n = 0; cat(p, "C:\\Games\\StarAllies\\", L[i], 128); u8 *b = slurp(p, &n); if (!b) { api->log("star: cannot read %s\n", p); return 0; } if (i < 3) api->log("star: %s, %d scripts\n", L[i], vm_load(b, n)); else if (i == 3) vm_names((char *)b, n); else { sa_register(); sa_anims((char *)b, n); } }
    { int n = 0; u8 *b = slurp(TEST_HITS, &n); int v = 0, in = 0; if (b) for (int i = 0; i <= n; i++) { if (i < n && b[i] >= '0' && b[i] <= '9') v = v * 10 + b[i] - '0', in = 1; else if (in) { plan[nplan >> 1 & 15][nplan & 1] = v; nplan++; v = in = 0; } } nplan >>= 1; }
    extras_start(); return 1;
}

/* ---- light */
#ifdef LIGHT_DUMP
__declspec(dllimport) int WriteFile(void *, const void *, u32, u32 *, void *);
/* the light manager and everything it points to, three steps deep: records of address + 4096 bytes, "from" = where the pointer was */
static void light_dump(void) {
    enum { MAX = 12000 }; u64 m = light_manager(); if (!m) return; u64 *q = VirtualAlloc(0, MAX * 24, 0x3000, 4); u8 *pg = VirtualAlloc(0, 4096, 0x3000, 4); int n = 0, h = 0; u32 w;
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
    u64 h = hero_(); ME->live = h != 0; if (!h) return; if (own_(who)) { lost = 0; return; } f32 *l = &AT(AT(h, 264, u64), 32, f32); Obj *o = ME; V3 was = o->pos; o->hero = 1; o->id = who + 1; o->pos = (V3){l[0] + OX, l[1] + OY, o->state[0] ? l[2] : 0}; o->vel = (V3){o->pos.x - was.x, o->pos.y - was.y, 0}; o->center = (V3){0, .5f, 0}; o->radius = .5f; { int now = AT(AT(h, 592, u64), 0, int); static int n; lost = frames_ > 5 && now < o->hp ? o->hp - now : 0; if (lost && n++ < 40) api->log("star: %d Kirby hurt for %d, %d left, at %d %d\n", frames_, o->hp - now, now, m_(o->pos.x), m_(o->pos.y)); o->hp = now; } o->hp_max = AT(AT(h, 592, u64), 4, int); if (o->vel.x > .01f) o->right = 1; if (o->vel.x < -.01f) o->right = 0; o->air = o->pos.y > W.ground + .1f; o->age++;
}
static void heroes_in(void) { u64 hm = AT(AT(the_boss, 0, u64), 384, u64); nhero = hm ? AT(hm, 312, int) : 0; if (nhero > 4) nhero = 4; for (who = 0; who < 4; who++) { if (who < nhero) hero_in(); else heroes[who].live = 0; } who = 0; }
static u64 camera_(void) { return AT(AT(AT(the_boss, 0, u64), 144, u64), 16, u64); }
static void hold(void) {
    u64 cam = camera_(), lock = AT(AT(AT(the_boss, 0, u64), 144, u64), 24, u64); f32 x = W.cam_target.x + W.quake.x - OX, y = W.cam_target.y + W.quake.y - OY, h = W.cam_height / 2, w = h * AT(cam, 200, f32);
    AT(cam, 120, f32) = x - w; AT(cam, 128, f32) = x + w; AT(cam, 124, f32) = y - h; AT(cam, 132, f32) = y + h; AT(lock, 32, f32) = AT(lock, 36, f32) = W.cam_height;
    for (int o = 1816; o <= 1832; o += 16) { AT(lock, o, f32) = x - w; AT(lock, o + 4, f32) = y - h; AT(lock, o + 8, f32) = x + w; AT(lock, o + 12, f32) = y + h; }
}
static int last_hp; static f32 unit = 1;
static void pass_on(Ctx *c, void *u) { (*(ImportFn *)u)(c); }
#include "friend.c"
#include "gift.c"
#include "depth.c"
static ImportFn orig_wait_begin, orig_wait, orig_each, orig_brain;
static void begin(Ctx *c) {
    api->log("star: Waddle Dee files %d %d\n", file_of(c, the_boss, "Step/Chara/StarWaddledee/Model") != 0, file_of(c, the_boss, "Step/Chara/StarWaddledee/Motion") != 0);
    sound_start(); light_start(); fx_begin(c); dof_make(c);
    f32 hx = AT(the_boss, 52, f32), hy = AT(the_boss, 56, f32); 
    W.ground = hy + OY; W.left = 95; W.right = 117; W.mode_arena = !story_want; W.cam_target = (V3){hx + OX - 8, hy + OY + 3.5f, 0}; W.cam_height = 12; m_set(heroes, 0, sizeof heroes); for (int i = 0; i < 4; i++) { heroes[i].rh.o = heroes[i].rv.o = heroes[i].rd.o = heroes[i].rha.o = &heroes[i]; } heroes_in();
    sp_set(105, 10, (V3){hx + OX, hy + OY, 0}); whispy = sa_spawn("Scn.Step.Chara.Whispywoods.Whispywoods", "Normal", VARIATION, MODEL, (V3){hx + OX, hy + OY, 0}, 0); running = whispy != 0;
    { u32 *h = AT(the_boss, 1032, u32 *); last_hp = h ? (int)h[0] : 0; unit = h && h[1] ? (f32)whispy->hp_max / (f32)h[1] : 1; api->log("star: Deluxe gives him %d of %d health\n", last_hp, h ? (int)h[1] : 0); }
    api->log("star: fight on, home %d %d, hero hp %d of %d, his hp %d\n", m_(hx), m_(hy), heroes[0].hp, heroes[0].hp_max, whispy ? whispy->hp : -1);
}
static void wind(Ctx *c) {
    (void)c;
    u64 h = hero_(); Obj *o = ME; if (!h || o->captor || (o->state[0] && !own_(who))) return; f32 x = o->pos.x, y = o->pos.y + .5f, *l = &AT(AT(h, 264, u64), 32, f32);
    for (int i = 0; i < 8; i++) if (winds[i].used && x >= winds[i].box.lo.x && x <= winds[i].box.hi.x && y >= winds[i].box.lo.y && y <= winds[i].box.hi.y) { if (own_(who)) o->pos.x += winds[i].v.x; else l[0] += winds[i].v.x; static int n; if (n++ % 60 == 0 && n < 400) api->log("star: wind %d on Kirby at %d\n", m_(winds[i].v.x), m_(x)); }
}
/* in his mouth: Kirby stays where the script holds him, unseen */
static void mouth(Ctx *c) {
    u64 h = hero_(); Obj *o = ME; if (!h || own_(who)) return;
    if (o->captor) { f32 *l = &AT(AT(h, 264, u64), 32, f32); l[0] = o->captor->pos.x + o->cap_off.x - OX; l[1] = o->captor->pos.y + o->cap_off.y - OY; if (!held) api->log("star: Kirby is in his mouth\n"); held = 1; call(c, F_KSHOW, 2, (u64[]){h, 0}); }
    else if (held) { held = 0; call(c, F_KSHOW, 2, (u64[]){h, 1}); call(c, F_HURT, 3, (u64[]){h, (u64)((3 * o->hp_max + 22) / 45), 0});      /* AttackPower.Vomit */ api->log("star: spat out\n"); }
}
/* his health: the game takes it off its own counter, Star Allies' script decides what follows */
static void health(void) {
    u32 *h = AT(the_boss, 1032, u32 *); if (!h || !whispy) return; int cur = (int)h[0];
    if (cur < last_hp && whispy->hp > 0) { int d = (int)((last_hp - cur) * unit + .5f); api->log("star: hit for %d, %d left\n", d, whispy->hp - d); who = sa_hitter = hitter(); { int kind = (int)(peek(peek(hero_() + 544) + 48) & 0xffffffff); sa_element = kind == 5 || kind == 29 ? 4 : 1; }
#ifdef FIRE1
    sa_element = 4;
#endif
    sa_pause = pause_of(d); api->log("star: %d pause %d, Kirby %d\n", frames_, sa_pause, (int)(peek(peek(hero_() + 496)) & 0xffff)); V3 from = {ME->pos.x, ME->pos.y + .5f, 0}; who = 0; sa_damage(whispy, d, from); }
    if (whispy->hp > 0) AT(h, 8, int) = 1;                       /* the game may not end him before his script does */
    last_hp = cur;
}
                                                               /* test only: hits at given frames, from a file that is not there in normal play */
static void planned(void) { for (int i = 0; i < nplan; i++) if (plan[i][0] == frames_) { u32 *h = AT(the_boss, 1032, u32 *); int d = (int)(plan[i][1] / unit); h[0] = (int)h[0] - d < 1 ? 1 : h[0] - d; if (plan[i][1] >= 1000) sa_damage(whispy, 9999, whispy->pos); } }
/* the arena's own controller, a part of the boss manager */
static u64 arena(void) { return peek(peek(the_boss) + 408) + 616; }
static void over(Ctx *c) { static int done, fell; for (int i = 0; i < W.nev; i++) if (W.ev[i].what == EV_CLEAR && !done) { done = 1; beaten = 1; light_back(); want_music = -1; u32 *h = AT(the_boss, 1032, u32 *); h[2] = 0; h[0] = 0; api->log("star: %d he is beaten, over to the game\n", frames_); call(c, F_OVER, 2, (u64[]){arena(), 1}); }      /* what every boss of the game does when it is done dying: ArenaCtrl.setNextScene */
    if (frames_ < 5) done = beaten = fell = 0; if (!fell && whispy->hp <= 0 && has(whispy->state, "StateDead")) { fell = 1; call(c, F_WON, 1, (u64[]){the_boss}); call(c, F_TIME, 1, (u64[]){arena()}); api->log("star: %d he falls, the clock stops\n", frames_); } }
static void each_frame(Ctx *c, void *u) {
    u64 boss = AT(c->x[0], 8, u64); (void)u; orig_each(c); if (boss != the_boss || !ready) return;
    u64 cm = AT(AT(boss, 888, u64), 16, u64); AT(cm, 261, u8) = 1;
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
#ifdef PAD2
    static int hs; if (running && nhero != hs) api->log("star: %d players: %d\n", frames_, hs = nhero);
    if (TEST_FALL && running && nhero > 1 && frames_ == 900) { AT(AT(player_(0), 592, u64), 0, int) = 0; api->log("star: %d test: player 1 has no health\n", frames_); }
#endif
#endif
    if (!running) return; idle = 0; for (int i = 0; i < 4; i++) known[i] = player_(i); frames_++; boss_home = AT(the_boss, 0, u64); { u64 h = hero_(); his_ability = h ? peek(h + 544) : 0; }
    /* Deluxe's Helper Magolor throws Kirby ability stars when he is hurt: not part of this fight. The game's own switch for it (Boss.Manager.setIsActiveOtasukeMahoroa) */
    { u64 bm = peek(boss_home + 408); if (bm && (int)peek(bm + 424) == 1 && AT(bm, 1893, u8) == 1) { AT(bm, 1893, u8) = 0; api->log("star: %d Helper Magolor stays out of this fight\n", frames_); } } if (W.stop > 0) { W.stop = stop_end - drawn_; if (W.stop < 0) W.stop = 0; } heroes_in(); each(pain, c); planned();
#ifdef TEST_STAR
    if (frames_ >= 200 && frames_ % 100 == 0) { f32 *l = &AT(AT(hero_(), 264, u64), 32, f32); l[0] = 108.5f - OX; }
    if (frames_ >= 200 && frames_ % 50 == 0) { V3 at = {heroes[0].pos.x + 2.5f, W.ground + 1, 0}; Obj *o = sa_create(53, 1, 1, 0, 0, at, at); static int n; if (n++ < 5) api->log("test: star made %d\n", o != 0); }
#endif
    health(); friend_in(c); sa_frame(); friend_strikes(); friend_mouth(); friend_out(c); gift_step(); screen_start(c); over(c); hear(c); light_step(); hold(); { f32 *l = &AT(AT(boss, 864, u64), 32, f32); l[0] = whispy->pos.x - OX; l[1] = whispy->pos.y - OY; } each(wind, c); extras_step(c); each(mouth, c); carriers(c); each(strikes, c); each(throw_, c); each(fallen, c);
    pictures(c); friend_draw(c); gift_draw(c); fx_step(c);
    static char last[128]; if (!s_eq(last, whispy->state)) { cp(last, whispy->state, 128); api->log("star: %d %s at %d %d, camera %d %d high %d\n", frames_, last + 27, m_(whispy->pos.x), m_(whispy->pos.y), m_(W.cam_target.x), m_(W.cam_target.y), m_(W.cam_height)); }
}
static void wait_begin(Ctx *c, void *u) { the_boss = c->x[1]; his_ability = boss_home = 0; (void)u; orig_wait_begin(c); running = 0; frames_ = 0; idle = 0; for (int i = 0; i < 4; i++) known[i] = 0;
    sa_reset(); whispy = 0; beaten = 0; screen_reset(); want_music = -1; sound_stop(-1, 0); nspare = 0; glow_reset(); friend_reset(); gift_reset(); for (int i = 0; i < 96; i++) { pic[i].id = 0; pic[i].model = pic[i].loc = 0; pic[i].bad = 0; car[i] = (Carrier){0}; }
    u64 par = AT(the_boss, 768, u64); if (par) AT(AT(par, 8, u64), 68, f32) = -1000.0f; }
static ImportFn orig_model; static void t_model(Ctx *c, void *u) { orig_model(c); }
u64 model_of(Ctx *c, u64 cm) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; argb[1] = 0; argb[2] = cm; fakef.args = argb + 2; c->x[0] = (u64)&fakep; orig_model(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; return argb[1]; }
static void wait_step(Ctx *c, void *u) {
    (void)u; if (!running && ready) { u64 gm = model_of(c, AT(AT(the_boss, 888, u64), 16, u64)); dx_model = gm; callback = 0; api->log("star: his Deluxe picture %d, shown through %d\n", gm != 0, callback != 0); begin(c); }
    orig_wait(c);
}
static const u32 dx_move[] = {0x7992d0, 0x79934c, 0x7993c8, 0x799444, 0x7994b4, 0x799524, 0x799594, 0x7995e8, 0x798eb8}; static ImportFn dx_orig[9];
static void no_move(Ctx *c, void *u) { static int n; if (n++ < 3) api->log("star: a Deluxe attack left out\n"); }
__declspec(dllexport) void kirby_mod_main(const KirbyModApi *a) {
    api = a; int bad = 0; for (int i = 0; i < NF; i++) if (!a->hook(G + fn_at[i], through, (void *)(u64)i, &fn[i])) { bad++; a->log("star: function %d not found\n", i); }
    for (int i = 0; i < 9; i++) if (!a->hook(G + dx_move[i], no_move, 0, &dx_orig[i])) a->log("star: Deluxe attack %d not found\n", i);
    if (!a->hook(G + 0x872f24, fill_light, 0, &orig_fill)) a->log("star: light fill not found\n");
    if (!a->hook(G + 0xafecf4, no_trail, 0, &orig_trail) || !a->hook(G + 0x10fcd98, no_spin, 0, &orig_spin) || !a->hook(G + 0xd06b10, no_crash, 0, &orig_crash)) a->log("star: the cutter's trail or sounds not found\n");
#ifdef DRAW_LOG
    a->hook(G + 0x878208, add_w, 0, &orig_add);
#endif
#ifndef NO_HIDE
    if (!a->hook(G + 0xc7dc8c, show_enemies, 0, &orig_show)) a->log("star: drawing of enemies not found\n");
#endif
    if (!a->hook(G + 0xe721e0, dead_check, 0, &orig_dead)) a->log("star: how a player falls was not found\n"); fx_hooks(); depth_hooks();
options(); a->log("star: story mode %d, Star Allies partner %d\n", story_want, friend_want);
#ifdef PAD2
    pad2_load();
#else
    if (friend_want && !a->hook(G + 0x110a6a0, pads_, 0, &orig_pads)) a->log("star: pads not found\n");
#endif
    ready = load(); a->log("star: scripts %d, functions missing %d, hooks %d %d %d %d %d %d\n", ready, bad, a->hook(G + 0xab6260, wait_begin, 0, &orig_wait_begin), a->hook(G + 0xab649c, wait_step, 0, &orig_wait), a->hook(G + 0xab2c20, each_frame, 0, &orig_each), a->hook(G + 0x793a3c, t_model, 0, &orig_model), a->hook(G + 0x878208, listed, 0, &orig_list), a->hook(G + 0xb102f4, t_bgm, 0, &orig_bgm));
}
