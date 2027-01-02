#include "mint_vm.h"
#include <stdarg.h>
int _fltused = 1;
void *memcpy(void *d, const void *s, unsigned long long n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int v, unsigned long long n) { u8 *a = d; while (n--) *a++ = (u8)v; return d; }
void m_cpy(void *d, const void *s, int n) { memcpy(d, s, n); }
void m_set(void *d, int v, int n) { memset(d, v, n); }
int s_len(const char *a) { int n = 0; while (a[n]) n++; return n; }
int s_eq(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
void (*vm_log)(const char *s); u64 vm_steps; int vm_errors; const char *vm_last = "", *vm_from = "";    /* last engine function and who asked, for crash reports */

static char *put_i(char *o, long long v) { char t[24]; int n = 0; if (v < 0) *o++ = '-', v = -v; do t[n++] = '0' + v % 10; while (v /= 10); while (n) *o++ = t[--n]; return o; }
void vm_logf(const char *f, ...) {
    if (!vm_log) return; char b[1200], *o = b; va_list a; va_start(a, f);
    for (; *f && o < b + 1000; f++) {
        if (*f != '%') { *o++ = *f; continue; }
        f++; if (*f == 'd') o = put_i(o, va_arg(a, int));
        else if (*f == 'x') { u32 v = va_arg(a, u32); for (int i = 28; i >= 0; i -= 4) *o++ = "0123456789abcdef"[v >> i & 15]; }
        else if (*f == 'f') { double v = va_arg(a, double); if (v != v) { *o++ = 'n'; *o++ = 'a'; *o++ = 'n'; continue; } if (v < 0) *o++ = '-', v = -v; if (v > 1e12) v = 1e12; long long n = (long long)(v * 1000 + .5); o = put_i(o, n / 1000); *o++ = '.'; n %= 1000; *o++ = '0' + n / 100; *o++ = '0' + n / 10 % 10; *o++ = '0' + n % 10; }
        else if (*f == 's') { const char *s = va_arg(a, const char *); if (!s) s = "(none)"; while (*s && o < b + 1000) *o++ = *s++; }
    }
    va_end(a); *o = 0; vm_log(b);
}

/* memory: one block, freed pieces kept by size */
enum { POOL = 48 << 20 };
#ifdef VM_STEPS      /* only the addresses are kept free, memory comes in steps of 1 MB as it is used: vm_more(up to where) */
static u8 *pool; static int pool_in; static int vm_more(int to);
#else
static u8 pool[POOL] __attribute__((aligned(16))); static int pool_in = POOL; static int vm_more(int to) { return to <= pool_in; }
#endif
static int used; static void *freed[64]; static struct { void *p; int k; } big[64];
void *vm_alloc(int n) {
    n = (n + 31) & ~15; int k = n / 16; u8 *p;
    if (k < 64 && freed[k]) { p = freed[k]; freed[k] = *(void **)(p + 16); }
    else { for (int i = 0; k >= 64 && i < 64; i++) if (big[i].p && big[i].k == k) { p = big[i].p; big[i].p = 0; memset(p, 0, n); *(int *)p = k; return p + 16; }
        if (used + n > POOL || (used + n > pool_in && !vm_more(used + n))) { vm_logf("out of memory"); vm_errors++; return 0; } p = pool + used; used += n; }
    memset(p, 0, n); *(int *)p = k; return p + 16;
}
static int in_pool(const void *p) { return (const u8 *)p >= pool + 16 && (const u8 *)p < pool + POOL - 64; }
void vm_free(void *q) { if (!q) return; u8 *p = (u8 *)q - 16; int k = *(int *)p; if (k > 0 && k < 64) { *(void **)(p + 16) = freed[k]; freed[k] = p; } else if (k >= 64) for (int i = 0; i < 64; i++) if (!big[i].p) { big[i].p = p; big[i].k = k; break; } }

static u32 T[256];
static void tab(void) { if (!T[1]) for (int i = 0; i < 256; i++) { u32 c = i; for (int k = 0; k < 8; k++) c = c >> 1 ^ (c & 1 ? 0x82f63b78u : 0); T[i] = c; } }
u32 vm_hash(const char *s) { tab(); u32 c = ~0u; while (*s) c = T[(c ^ (u8)*s++) & 255] ^ c >> 8; return c; }
static u32 hash2(const char *a, const char *b) { tab(); u32 c = ~0u; while (*a) c = T[(c ^ (u8)*a++) & 255] ^ c >> 8; c = T[(c ^ '.') & 255] ^ c >> 8; while (*b) c = T[(c ^ (u8)*b++) & 255] ^ c >> 8; return c; }

enum { K_CLS = 1, K_VAR, K_FN, K_NAT, K_NAME };
typedef struct { u32 h; u32 k; void *p; } Sym;
#define NS (1 << 19)
static Sym *sym;
static void put(u32 h, u32 k, void *p) { if (!sym) sym = vm_alloc(NS * sizeof(Sym)); u32 i = h * 2654435761u >> 13; while (sym[i].k && !(sym[i].h == h && sym[i].k == k)) i = (i + 1) & (NS - 1); sym[i] = (Sym){h, k, p}; }
static void *get(u32 h, u32 k) { if (!sym) return 0; u32 i = h * 2654435761u >> 13; while (sym[i].k) { if (sym[i].h == h && sym[i].k == k) return sym[i].p; i = (i + 1) & (NS - 1); } return 0; }

static u32 rd(const u8 *b, u32 o) { return *(const u32 *)(b + o); }
static const char *txt(const u8 *b, u32 o) { return (const char *)(b + o + 4); }
static const char *after(const char *s) {            /* "const ref X name(" -> "name(" */
    const char *r = s; for (const char *p = s; *p && *p != '('; p++) if (*p == ' ') r = p + 1; return r; }

int vm_load(const u8 *f, int size) {
    int n = 0;
    for (int i = 16; i + 40 < size; i += 4) {
        const u8 *b = f + i; if (rd(b, 0) != 0x4e494258 || b[4] != '4' || b[5] != 0x12) { continue; }
        Module *m = vm_alloc(sizeof *m); m->b = b; m->name = txt(b, rd(b, 16)); u32 sd = rd(b, 20), xr = rd(b, 24), cl = rd(b, 28);
        m->nd = rd(b, sd); m->sdata = b + sd + 4; m->nx = rd(b, xr); m->xref = (const u32 *)(b + xr + 4); m->link = vm_alloc(8 * (m->nx + 1)); m->lk = vm_alloc(m->nx + 1);
        for (u32 c = 0; c < rd(b, cl); c++) {
            u32 o = rd(b, cl + 4 + 4 * c); Cls *k = vm_alloc(sizeof *k); k->name = txt(b, rd(b, o)); k->hash = rd(b, o + 4); k->flag = rd(b, o + 24); k->m = m; k->size = -1;
            u32 v = rd(b, o + 8), g = rd(b, o + 12); k->nvar = rd(b, v); k->var = vm_alloc(sizeof(Var) * (k->nvar + 1));
            for (int q = 0; q < k->nvar; q++) { u32 z = rd(b, v + 4 + 4 * q); Var *w = &k->var[q]; w->name = txt(b, rd(b, z)); w->hash = rd(b, z + 4); w->type = txt(b, rd(b, z + 8)); w->flag = rd(b, z + 12); w->c = k; w->off = -1; put(w->hash, K_VAR, w); }
            k->nfn = rd(b, g); k->fns = vm_alloc(8 * (k->nfn + 1)); for (u32 q = 0; q < rd(b, g); q++) { u32 z = rd(b, g + 4 + 4 * q); Fn *w = vm_alloc(sizeof *w); k->fns[q] = w; w->name = txt(b, rd(b, z)); w->hash = rd(b, z + 4); w->code = (const u32 *)(b + rd(b, z + 8)); w->c = k; put(w->hash, K_FN, w); put(hash2(k->name, after(w->name)), K_FN, w); }
            put(k->hash, K_CLS, k);
        }
        n++; i += 32;
    }
    return n;
}
void vm_names(const char *s, int size) {
    const char *e = s + size;
    while (s < e) {
        u32 h = 0; for (int i = 0; i < 8 && s < e; i++, s++) h = h << 4 | (*s <= '9' ? *s - '0' : *s - 'a' + 10);
        const char *b = ++s; while (s < e && *s != '\n') s++; int n = (int)(s - b); if (n > 0 && b[n - 1] == '\r') n--;
        char *c = vm_alloc(n + 1); memcpy(c, b, n); put(h, K_NAME, c); s++;
    }
}
static const char *nm(u32 h) { static char b[4][16]; static int k; const char *s = get(h, K_NAME); if (s) return s; char *o = b[k++ & 3]; o[0] = '#'; for (int i = 0; i < 8; i++) o[1 + i] = "0123456789abcdef"[h >> (28 - 4 * i) & 15]; o[9] = 0; return o; }
static u32 hexhash(const char *s) { u32 h = 0; for (int i = 1; i < 9; i++) h = h << 4 | (s[i] <= '9' ? s[i] - '0' : s[i] - 'a' + 10); return h; }
static Native *natlist[4096]; static int nnat;
void vm_native(const char *name, NativeFn fn) { Native *n = vm_alloc(sizeof *n); n->name = name; n->hash = *name == '#' ? hexhash(name) : vm_hash(name); n->fn = fn; put(n->hash, K_NAT, n); if (nnat < 4096) natlist[nnat++] = n; }
void vm_field(const char *name, int off) { Var *v = vm_alloc(sizeof *v); v->name = name; v->type = "int"; v->off = off; v->hash = *name == '#' ? hexhash(name) : vm_hash(name); put(v->hash, K_VAR, v); }
NativeFn (*vm_guess)(const char *name); int vm_twin;      /* vm_guess has found it under its second name */
NativeFn vm_nat(const char *n) { Native *q = get(vm_hash(n), K_NAT); return q ? q->fn : 0; }
static Native *miss[2048]; static int nmiss;
int vm_missing(char *out, int cap) { int o = 0; for (int i = 0; i < nmiss; i++) { const char *s = miss[i]->name; char t[16]; char *e = put_i(t, miss[i]->calls); *e = 0; if (o + s_len(s) + 20 > cap) break; for (char *q = t; *q;) out[o++] = *q++; out[o++] = ' '; while (*s) out[o++] = *s++; out[o++] = '\n'; } out[o] = 0; return nmiss; }

static const struct { const char *t; int n; } SZ[] = {{"bool", 4}, {"int", 4}, {"uint", 4}, {"float", 4}, {"string", 8}, {"object", 8}, {"Hel.Vector2", 8}, {"Hel.Vector2i", 8}, {"Hel.Vector3", 12}, {"Hel.Vector4", 16}, {"Hel.Axis3", 36}, {"Hel.Matrix34", 48}, {"Resident.SceneSwitchSfxAnimRecipe", 40}, {"Hel.Matrix4x3", 48}, {"Hel.Geo.Aabb2", 16}, {"Hel.Geo.Aabb3", 24}, {"Hel.Util.Angle", 4}, {"Hel.Util.FrameCounter", 8}, {"Snd.FadeFrame", 12}, {"Scn.Step.CharaUtil.DamageEffectData.UnitData", 48}, {"Util.Decimal", 8}, {"Scn.Step.Chara.ObjPtr", 16}, {"Scn.Step.Hero.ObjPtr", 16}, {"Scn.Step.Item.ObjPtr", 16}, {"MColl.MoveGridGroupId", 8}, {"G3D.NodeRef", 16}, {"Lyt.PaneRef", 16}, {"Lyt.GroupRef", 16}, {"Hel.Geo.Sphere3", 28}, {"Hel.Geo.TimeIntersectionResult3", 20}, {"G3D.MaterialRef", 16}, {"G3D.MeshRef", 16}, {"G3D.ResFileRef", 8}, {"G3D.ShaderParamRef", 16}, {"GObj.MoveParamAccel", 16}, {"GObj.MoveParamDecel", 16}, {"GObj.MoveParamFall", 16}, {"Snd.SeReqArg", 32}, {"OColl.NodeRecipe", 48}, {"OColl.Polygon2", 80}, {"Mint.FixedString", 160}, {"Scn.Step.OStop.Requestor", 16} /* whose, and the handle (sa 24bec8): with the 8 bytes of a kind nobody knows its handle lay on top of what follows it */, {"OStop.ReqHandle", 8}, {0, 0}};
/* engine types the scripts hold by value; every other engine type is held as a pointer */
static const char *VAL[] = {"Scn.Step.Chara.Desc", "Scn.Step.CharaUtil.AttackInfo", "Scn.Step.CharaUtil.DamageInfo", "Scn.Step.CharaUtil.HelperAITargetPtr", "Scn.Step.CharaUtil.MapCollResult", "Scn.Step.CharaUtil.RayCheckResult", "Scn.Step.Hero.AIOrderData", "Scn.Step.Item.Desc", "Scn.Step.OColl.HitBranchProxy", "Scn.Step.OColl.OwnerIdList", "Scn.Step.OColl.OwnerPtr", "Scn.Step.OColl.AttackBranchProxy", "Scn.Step.Gimmick.BasicObjSetDesc", "Scn.Step.MaproPos", 0};
static int szof(Cls *c);
static int size_var(const char *t) {
    char b[200]; int n = 0, k = 1; while (t[n] && t[n] != '[' && n < 199) { b[n] = t[n]; n++; } b[n] = 0;
    if (t[n] == '[' && t[n + 1] >= '0' && t[n + 1] <= '9') for (const char *p = t + n; *p == '[' && p[1] >= '0' && p[1] <= '9'; p++) { int d = 0; for (p++; *p >= '0' && *p <= '9'; p++) d = d * 10 + *p - '0'; k *= d; }      /* all of its measures: [3][4] is twelve */ else if (t[n] == '[') return 8;
    int arr = t[n] == '['; for (int i = 0; SZ[i].t; i++) if (s_eq(SZ[i].t, b)) return (arr && i < 6 ? 8 : SZ[i].n) * k;   /* lists of plain values take 8 bytes each */
    for (int i = 0; VAL[i]; i++) if (s_eq(VAL[i], b)) return 128 * k;
    Cls *c = get(vm_hash(b), K_CLS); if (c && c->flag & 4) return szof(c) * k; if (c && c->flag == 2) return (arr ? 8 : 4) * k; return 8 * k;
}
static int by_address(const char *t) { for (const char *p = t; *p; p++) if (*p == '[') return p[1] != ']'; Cls *c = get(vm_hash(t), K_CLS); return (c && c->flag & 4) || size_var(t) > 8; }
static int szof(Cls *c) {
    if (c->size >= 0) return c->size; if (c->state == 1) return 8; c->state = 1;
    for (int i = 0; SZ[i].t; i++) if (s_eq(SZ[i].t, c->name)) return c->size = SZ[i].n;
    int o = 0; for (int i = 0; i < c->nvar; i++) { Var *v = &c->var[i]; int n = size_var(v->type); if (v->flag & 1) { v->store = vm_alloc(n < 8 ? 8 : n); continue; } int a = n >= 8 ? 8 : 4; o = (o + a - 1) & ~(a - 1); v->off = o; o += n; }
    c->state = 2; if (!o && c->flag & 4) o = 8;      /* a kind whose inside only the engine knows (Scn.Step.Component): one pointer. With no room of its own whatever follows it lay on top of it */ return c->size = (o + 7) & ~7;
}
/* how a list keeps things of this type (the word that names it): the size of a structure, which is copied in and out, or 0 for a number or a reference */
int vm_item(u32 h) { Cls *c = get(h, K_CLS); if (c && !(c->flag & 0x100 && !c->nvar)) return c->flag & 4 ? szof(c) : 0; const char *s = get(h, K_NAME); return s && size_var(s) > 8 ? size_var(s) : 0; }
int vm_size(const char *t) { Cls *c = get(vm_hash(t), K_CLS); return c ? szof(c) : size_var(t); }
Cls *vm_cls(const char *n) { return get(vm_hash(n), K_CLS); }
Cls *vm_cls_of(u32 h) { return get(h, K_CLS); }      /* by the word that names it (a type handed over by a script) */
Fn *vm_fn(const char *c, const char *s) { return get(hash2(c, s), K_FN); }
static void init_cls(Cls *c) { if (c->flag & 0x10000) return; c->flag |= 0x10000; szof(c); Fn *f = get(hash2(c->name, "__Init()"), K_FN); if (f) vm_call(f, 0, 0); f = get(hash2(c->name, "__this()"), K_FN); if (f) vm_call(f, 0, 0); /* the original runs both when it loads a file: first this one for every class (sa 142e7c), then the one that fills what is built of several numbers (sa 14301c): places, colours, lists */ }

static Var *var_of(Module *m, int x) { if (!m->lk[x]) { Var *v = get(m->xref[x], K_VAR); if (!v) { vm_logf("no variable %s in %s", nm(m->xref[x]), m->name); static Var none; /* a field of an engine structure nobody reads here (hints for the computer players) */ static u64 z[2]; none.store = z; none.off = 0; return &none; } if (v->c) { szof(v->c); if (v->flag & 1) init_cls(v->c); } m->link[x] = v; m->lk[x] = 1; } return m->link[x]; }
static int size_of(Module *m, int x) { if (!m->lk[x]) { Cls *c = get(m->xref[x], K_CLS); int n = c ? szof(c) : 0; if (!c) { const char *s = get(m->xref[x], K_NAME); n = s ? size_var(s) : 128; } m->link[x] = (void *)(u64)n; m->lk[x] = 1; } return (int)(u64)m->link[x]; }
/* the size a list steps by, a copy moves and a clearing wipes: a structure of the engine that only SZ knows is named nowhere in the scripts, and the room size_of() leaves for it on the stack (128) would be too much here */
static int size_step(Module *m, int x) { u32 h = m->xref[x]; if (get(h, K_CLS) || get(h, K_NAME)) return size_of(m, x); static u32 H[sizeof SZ / sizeof *SZ]; if (!H[0]) for (int i = 0; SZ[i].t; i++) H[i] = vm_hash(SZ[i].t); for (int i = 0; SZ[i].t; i++) if (H[i] == h) return SZ[i].n; static int n; if (n++ < 40) vm_logf("size not known: %s in %s", nm(h), m->name); return size_of(m, x); }
/* whole classes that are no part of a fight between one hero and the boss: their calls do nothing and answer 0 */
const char **vm_skip; static void skip0(Fiber *t, Reg *a) { a[0].u = 0; } static void skipv(Fiber *t, Reg *a) { }
static Native n_skip0 = {"skipped", 0, skip0}, n_skipv = {"skipped", 0, skipv};
static Native *skipped(Fn *g) { if (vm_skip) for (int i = 0; vm_skip[i]; i++) { const char *a = vm_skip[i], *b = g->c->name; while (*a && *a == *b) a++, b++; if (!*a) { const char *n = g->name; return (n[0] == 'b' && n[1] == 'o') || (n[0] == 'i' && n[1] == 'n') || (n[0] == 'f' && n[1] == 'l') ? &n_skip0 : &n_skipv; } } return 0; }
static Native *nat_of(Module *m, int x) {
    if (!m->lk[x]) { Native *n = get(m->xref[x], K_NAT); if (!n) { n = vm_alloc(sizeof *n); n->hash = m->xref[x]; const char *s = nm(n->hash); char *c = vm_alloc(s_len(s) + 1); memcpy(c, s, s_len(s)); n->name = c; vm_twin = 0; if (vm_guess) n->fn = vm_guess(c); put(n->hash, K_NAT, n); if (nmiss < 2048) miss[nmiss++] = n; static int told; if (told++ < 2000) vm_logf(vm_twin ? "its other name: %s, first in %s" : n->fn ? "answered by guess: %s, first in %s" : "NOBODY ANSWERS %s, first in %s", c, m->name); } m->link[x] = n; m->lk[x] = 1; }
    return m->link[x]; }

void vm_start(Fiber *t, Fn *f, int n, const Reg *a) {
    t->depth = 0; t->wait = 0; t->sp = t->stk; t->live = 1; for (int i = 0; i < n; i++) t->reg[i] = a[i];
    init_cls(f->c); t->fr[0] = (Frame){f, f->code, t->reg, t->sp}; t->depth = 1;
}
static void fault(Fiber *t, const char *w, u32 q) { Frame *f = &t->fr[t->depth - 1]; vm_errors++; vm_logf("STOP %s, word %x, in %s :: %s at %d", w, q, f->f->c->name, f->f->name, (int)(f->pc - f->f->code) - 1); t->live = 0; t->depth = 0; }
#define KX(n) ((n) < 128 ? r[n] : (Reg){.u = *(const u32 *)(m->sdata + ((n) - 128) * 4)})
#define BAD(p) ((u64)(p) < 0x10000)
/* a call that answers with a structure: the script has made room for it and left the address in z, as the last thing it did with z. Its size, or 0 if the answer is no structure. Only for a call nobody answers: the original's caller
   would find its own room there, so it must not find address 0 */
static int room_for(Module *m, const u32 *code, const u32 *at, u32 z) { while (--at >= code) { u32 q = *at, op = q & 255, k = q >> 8 & 255; if (op >= 0x44 && op <= 0x46) continue; if (k == z) return op == 0x53 || op == 0x54 ? size_of(m, q >> 16) : 0; if (op == 6 && k + 1 == z) return 0; } return 0; }
int vm_run(Fiber *t) {
    if (!t->live) return 0; if (t->wait > 0 && --t->wait > 0) return 1;
    Frame *f = &t->fr[t->depth - 1]; const u32 *pc = f->pc; Reg *r = f->r; Module *m = f->f->c->m; int budget = 2000000;
    for (;;) {
        u32 q = *pc++; u32 op = q & 255, z = q >> 8 & 255, x = q >> 16 & 255, y = q >> 24, v = q >> 16; vm_steps++;
        if (!--budget) { f->pc = pc; fault(t, "runs without end", q); return 0; }
        switch (op) {
        case 0x00: break;
        case 0x01: r[z].u = 0; break;
        case 0x02: r[z].u = 1; break;
        case 0x03: r[z].u = *(const u32 *)(m->sdata + v); break;
        case 0x04: r[z].p = (void *)(m->sdata + v); break;
        case 0x05: r[z] = r[x]; break;
        case 0x06: r[z] = KX(x); r[z + 1] = KX(y); break;   /* one after the other: the second may read the first */
        case 0x08: { Var *w = var_of(m, v); if (by_address(w->type)) { r[z].p = w->store; break; } r[z].u = size_var(w->type) >= 8 ? *w->store : (u32)*w->store; break; }
#define NEED(p) if (BAD(p)) { f->pc = pc; fault(t, "empty object", q); return 0; }
        case 0x09: NEED(r[x].p) r[z].u = *(u32 *)r[x].p; break;
        case 0x0a: NEED(r[x].p) r[z].u = *(u32 *)((u8 *)r[x].p + var_of(m, y)->off); break;
        case 0x0b: NEED(r[x].p) r[z].u = *(u64 *)r[x].p; break;
        case 0x0c: NEED(r[x].p) r[z].u = *(u64 *)((u8 *)r[x].p + var_of(m, y)->off); break;
        case 0x0d: r[z].u = size_step(m, v); break;
        case 0x0e: r[z].p = var_of(m, v)->store; break;
        case 0x0f: r[z].u = (u64)m->xref[v] | 0x100000000ull * size_of(m, v); break;
        case 0x11: NEED(r[z].p) *(u32 *)r[z].p = r[x].w; break;
        case 0x12: NEED(r[z].p) *(u32 *)((u8 *)r[z].p + var_of(m, y)->off) = r[x].w; break;
        case 0x13: NEED(r[z].p) *(u64 *)r[z].p = r[x].u; break;
        case 0x14: NEED(r[z].p) *(u64 *)((u8 *)r[z].p + var_of(m, y)->off) = r[x].u; break;
        case 0x15: { Var *w = var_of(m, v); *w->store = r[z].u; break; }
#define I2(e) { Reg a = KX(x), b = KX(y); r[z].u = (u32)(e); break; }
#define F2(e) { Reg a = KX(x), b = KX(y); Reg c = {0}; c.f = (e); r[z] = c; break; }
        case 0x16: I2(a.i + b.i) case 0x17: I2(a.i - b.i) case 0x18: I2(a.i * b.i) case 0x19: I2(b.i ? a.i / b.i : 0) case 0x1a: I2(b.i ? a.i % b.i : 0)
        case 0x1b: I2(a.w * b.w) case 0x1c: I2(b.w ? a.w / b.w : 0) case 0x1d: I2(b.w ? a.w % b.w : 0)
        case 0x1e: r[z].u = (u32)(r[z].i + 1); break;
        case 0x1f: r[z].u = (u32)(r[z].i - 1); break;
        case 0x20: r[z].u = (u32)-r[x].i; break;
        case 0x21: F2(a.f + b.f) case 0x22: F2(a.f - b.f) case 0x23: F2(a.f * b.f) case 0x24: F2(a.f / b.f)
        case 0x25: { Reg c = {0}; c.f = r[z].f + 1; r[z] = c; break; }
        case 0x26: { Reg c = {0}; c.f = r[z].f - 1; r[z] = c; break; }
        case 0x27: { Reg c = {0}; c.f = -r[x].f; r[z] = c; break; }
        case 0x28: I2(a.i < b.i) case 0x29: I2(a.i <= b.i) case 0x2a: I2(a.w < b.w) case 0x2b: I2(a.w <= b.w) case 0x2c: I2(a.i == b.i) case 0x2d: I2(a.i != b.i)
        case 0x2e: I2(a.f < b.f) case 0x2f: I2(a.f <= b.f) case 0x30: I2(a.f == b.f) case 0x31: I2(a.f != b.f)
        case 0x32: { Reg c = {0}; c.w = r[x].i < 0; r[z] = c; break; } case 0x33: { Reg c = {0}; c.w = r[x].i <= 0; r[z] = c; break; }      /* what opCmp answered: smaller, smaller or equal */
        case 0x34: I2(!a.w == !b.w) case 0x35: I2(!a.w != !b.w) case 0x36: I2(a.u == b.u) case 0x37: I2(a.u != b.u)
        case 0x38: I2(s_eq(x < 128 ? a.p : (void *)(m->sdata + (x - 128) * 4), y < 128 ? b.p : (void *)(m->sdata + (y - 128) * 4)))
        case 0x39: I2(!s_eq(x < 128 ? a.p : (void *)(m->sdata + (x - 128) * 4), y < 128 ? b.p : (void *)(m->sdata + (y - 128) * 4)))
        case 0x3c: if (r[z].w >= r[x].w) { f->pc = pc; fault(t, "place outside the list", q); return 0; } break;
        case 0x3d: I2(a.w & b.w) case 0x3e: I2(a.w | b.w) case 0x3f: I2(a.w ^ b.w)
        case 0x40: r[z].u = ~r[x].w; break;
        case 0x41: r[z].u = !r[x].w; break;
        case 0x42: I2(a.w << (b.w & 31)) case 0x43: I2(a.w >> (b.w & 31))
        case 0x44: pc += (short)v - 1; break;
        case 0x45: if (r[z].w) pc += (short)v - 1; break;
        case 0x46: if (!r[z].w) pc += (short)v - 1; break;
        case 0x47: if (r + z + 40 > t->reg + NREG) { f->pc = pc; fault(t, "too deep", q); return 0; } break;
        case 0x48: {
            r[0] = r[y]; t->sp = f->sp; if (!--t->depth) { t->live = 0; return 0; }
            f = &t->fr[t->depth - 1]; pc = f->pc; r = f->r; m = f->f->c->m; break; }
        case 0x49: {
            if (m->lk[v] == 2) { f->pc = pc; ((Native *)m->link[v])->fn(t, &r[z]); if (!t->live) return 0; break; }
            if (!m->lk[v]) { Native *o = get(m->xref[v], K_NAT); if (o && o->fn) { m->link[v] = o; m->lk[v] = 2; pc--; break; } }   /* a script function the game side carries out itself */
            Fn *g; if (!m->lk[v]) { g = get(m->xref[v], K_FN); if (!g) { f->pc = pc; vm_logf("wanted %s", nm(m->xref[v])); fault(t, "script function not loaded", q); return 0; } { Native *o = skipped(g), *q2 = o ? get(m->xref[v], K_NAT) : 0; if (q2 && q2->fn) o = q2; /* one of them that is answered here after all */ if (o) { m->link[v] = o; m->lk[v] = 2; pc--; break; } } init_cls(g->c); m->link[v] = g; m->lk[v] = 1; } g = m->link[v];
            f->pc = pc; if (t->depth >= 47) { fault(t, "calls too deep", q); return 0; }
            r = &r[z]; f = &t->fr[t->depth++]; *f = (Frame){g, g->code, r, t->sp}; pc = g->code; m = g->c->m; break; }
        case 0x10: r[z] = r[x]; break;      /* from the holder of an engine object to the object: here both are the same pointer (Mint.ManagedRawptr.Generic) */
        case 0x4d: {      /* a call through an interface: x holds which one, y = 2 * the place of the function in it + 1 when it returns something */
            f->pc = pc; Cls *ic = get(r[x].w, K_CLS); void *o = r[z + (y & 1)].p; NEED(o) if (!ic || (int)(y >> 1) >= ic->nfn) { fault(t, "unknown interface", q); return 0; }
            Cls *oc = *(Cls **)((u8 *)o - 16); Fn *g = in_pool(oc) ? get(hash2(oc->name, after(ic->fns[y >> 1]->name)), K_FN) : 0; if (!g) { vm_logf("wanted %s", ic->fns[y >> 1]->name); fault(t, "interface function not there", q); return 0; } init_cls(g->c);
            if (t->depth >= 47) { fault(t, "calls too deep", q); return 0; } r = &r[z]; f = &t->fr[t->depth++]; *f = (Frame){g, g->code, r, t->sp}; pc = g->code; m = g->c->m; break; }
        case 0x4a: case 0x4b: case 0x4c: {
            Native *g = nat_of(m, v); g->calls++; f->pc = pc;
            if (op != 0x4a) { void *o = r[op == 0x4c ? z + 1 : z].p; if (BAD(o)) { vm_logf("nothing given to %s", g->name); fault(t, "empty object", q); return 0; } }
            vm_last = g->name; vm_from = m->name; if (g->fn) { u64 was = r[z].u; g->fn(t, &r[z]); if (op == 0x4c && r[z].u == was && !((u8 *)was >= t->stk && (u8 *)was < t->stk + NSTK) && was > 0x10000 && g->calls < 4 && r[z + 1].u != was) vm_logf("no answer from %s in %s", g->name, m->name); } else if (op == 0x4c || op == 0x4a) { int n = room_for(m, f->f->code, pc - 1, z); if (n && (u8 *)r[z].p >= t->stk && (u8 *)r[z].p + n <= t->stk + NSTK) { m_set(r[z].p, 0, n); if (g->calls < 4) vm_logf("an emptied answer of %d bytes instead of %s in %s", n, g->name, m->name); } else r[z].u = 0; }
            if (!t->live) return 0; break; }
        case 0x4f: { int n = r[z].i; f->pc = pc; if (n <= 0) break; t->wait = n; return 1; }
        case 0x50: m_cpy(r[z].p, r[x].p, r[y].i); break;
        case 0x51: NEED(r[z].p) NEED(r[x].p) { int n = size_step(m, y); u8 *d = r[z].p, *s = r[x].p; if (d != s) m_cpy(d, s, n); break; }
        case 0x52: NEED(r[z].p) m_set(r[z].p, 0, size_step(m, v)); break;
        case 0x53: case 0x54: { int n = (size_of(m, v) + 15) & ~15; if (t->sp + n > t->stk + NSTK) { f->pc = pc; fault(t, "stack full", q); return 0; } r[z].p = t->sp; m_set(t->sp, 0, n); t->sp += n; break; }
        case 0x55: t->sp -= (size_of(m, v) + 15) & ~15; break;
        case 0x56: r[z].p = (u8 *)r[z].p + var_of(m, v)->off; break;
        case 0x57: r[z].p = (u8 *)r[x].p + var_of(m, y)->off; break;
        /* lists on the stack: 58/5c take the count in the register and leave the address */
        case 0x58: { int n = (r[z].i * 8 + 15) & ~15; r[z].p = t->sp; m_set(t->sp, 0, n); t->sp += n; break; }
        case 0x59: r[z].p = (u8 *)r[z].p + r[x].i * 8; break;
        case 0x5a: t->sp -= (r[x].i * 8 + 15) & ~15; break;
        case 0x5c: { int n = (r[z].i * size_of(m, v) + 15) & ~15; r[z].p = t->sp; m_set(t->sp, 0, n); t->sp += n; break; }
        case 0x5d: r[z].p = (u8 *)r[z].p + (long long)r[x].i * r[y].i; break;
        case 0x5e: t->sp -= (r[z].i * size_of(m, v) + 15) & ~15; break;
        case 0x5f: r[z].u = (u32)(i32)r[x].f; break;     /* fraction to whole number */
        case 0x60: case 0x61: r[z] = r[x]; break;        /* between the two kinds of whole number: as it is (the game's own table, sa 39dda4: both lead to 13be24) */
        case 0x62: r[z].u = (u32)r[x].f; break;          /* fraction to positive whole number (sa 13ccbc) */
        case 0x63: { Reg c = {0}; c.f = (f32)r[x].i; r[z] = c; break; }     /* whole number to fraction */
        case 0x64: { Reg c = {0}; c.f = (f32)r[x].w; r[z] = c; break; }
        case 0x65: case 0x66: break;
        case 0x67: { Cls *c = get(m->xref[v], K_CLS); if (c) init_cls(c); u8 *o = vm_alloc(size_of(m, v) + 16); *(Cls **)o = c; r[z].p = o + 16; break; }
        case 0x68: break;
        case 0x69: if (!BAD(r[z].p)) vm_free((u8 *)r[z].p - 16); break;
        case 0x6a: { const char *s = ""; if (!BAD(r[x].p)) { Cls *c = *(Cls **)((u8 *)r[x].p - 16); if (in_pool(c) && get(c->hash, K_CLS) == c) s = c->name; } r[z].p = (void *)s; break; }     /* the class name of an object */
        case 0x6b: { const char *vm_enum(const char *, int); Cls *c = get(m->xref[v], K_CLS); const char *e = c ? vm_enum(c->name, r[z].i) : 0; r[z].p = (void *)(e ? e : ""); break; }
        default: f->pc = pc; fault(t, "unknown instruction", q); return 0;
        }
    }
}
Reg vm_call(Fn *f, int n, const Reg *a) {
    Reg out = {0}; if (!f) return out; Fiber *t = vm_alloc(sizeof *t); vm_start(t, f, n, a); int g = 0; while (vm_run(t)) if (++g > 100000) { fault(t, "never ends", 0); break; }
    out = t->reg[0]; vm_free(t); return out;
}
void vm_ready(void) {}
/* names of an enumeration's values, from the script file */
const char *vm_enum(const char *cls, int v) {
    Cls *c = vm_cls(cls); if (!c) return 0; const u8 *b = c->m->b; u32 cl = rd(b, 28);
    for (u32 i = 0; i < rd(b, cl); i++) { u32 o = rd(b, cl + 4 + 4 * i); if (rd(b, o + 4) != c->hash) continue; u32 k = rd(b, o + 16); for (u32 q = 0; q < rd(b, k); q++) { u32 z = rd(b, k + 4 + 4 * q); if ((int)rd(b, z + 4) == v) return txt(b, rd(b, z)); } }
    return 0;
}
/* the other way round: the number of a name (Mint.Enum.Parse, MintManager.enumValue); -1 if there is none */
int vm_enum_no(u32 h, const char *n) { Cls *c = get(h, K_CLS); if (!c || !n) return -1; const u8 *b = c->m->b; u32 cl = rd(b, 28);
    for (u32 i = 0; i < rd(b, cl); i++) { u32 o = rd(b, cl + 4 + 4 * i); if (rd(b, o + 4) != c->hash) continue; u32 k = rd(b, o + 16); for (u32 q = 0; q < rd(b, k); q++) { u32 z = rd(b, k + 4 + 4 * q); if (s_eq(txt(b, rd(b, z)), n)) return (int)rd(b, z + 4); } }
    return -1; }
