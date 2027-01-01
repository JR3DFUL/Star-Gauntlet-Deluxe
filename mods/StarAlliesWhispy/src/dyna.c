/* dyna.c : swinging parts (hair, capes, scarves, vines) of Star Allies' models: Dynamics.Dynamics of the original.
   The arithmetic itself is the original's own, translated on the player's PC out of the player's own program (tools/lift_dyna.py -> sa_dyna_gen.h). Here is what stands around it:
   the search for the chains of bones (sa cc88, ce84, d05c, d6b4), the numbers per bone out of the player's settings files, and the answers to what the arithmetic asks of a model.
   Deluxe's models carry their bones the way Star Allies' do: model +248 the bones (+24 against the parent, 96 bytes each; +32 in the world, 64 bytes each; +80 how many), names and parents in
   the model file. Two places differ: the list of bones in the file (+16, there +24) and the table for bones set by hand (model +448, there +496). A file of its own: it is built with the translator's header. */
#include "runtime.h"
#include "dyna.h"
#define IMP(n) static void imp_##n(Ctx *c)
static double d_sin(double x) { double k = rint(x / 3.14159265358979323846); x -= k * 3.14159265358979323846; double q = x * x, s = x * (1 - q / 6 * (1 - q / 20 * (1 - q / 42 * (1 - q / 72 * (1 - q / 110 * (1 - q / 156 * (1 - q / 210))))))); return (long long)k & 1 ? -s : s; }
static double d_atan(double x) { int n = 0; while (n < 3) { x = x / (1 + sqrt(1 + x * x)); n++; } double q = x * x, s = 0; for (int i = 21; i > 0; i -= 2) s = 1.0 / i - q * s; return 8 * x * s; }
static double d_acos(double x) { if (x != x) return x; if (x >= 1) return 0; if (x <= -1) return 3.14159265358979323846; return 2 * d_atan(sqrt((1 - x) / (1 + x))); }
static void ret_f(Ctx *c, double v) { vzero(&c->v[0]); c->v[0].f[0] = (float)v; }
IMP(sqrtf) { ret_f(c, sqrtf(c->v[0].f[0])); } IMP(sinf) { ret_f(c, d_sin(c->v[0].f[0])); } IMP(cosf) { ret_f(c, d_sin(c->v[0].f[0] + 1.57079632679489661923)); } IMP(acosf) { ret_f(c, d_acos(c->v[0].f[0])); }
IMP(memcpy) { memcpy((void *)c->x[0], (void *)c->x[1], c->x[2]); } IMP(memset) { memset((void *)c->x[0], (int)c->x[1], c->x[2]); }
void guest_trap(const char *w, uint64_t a) { (void)w; (void)a; } void stx_diag(Ctx *c, uint64_t a, uint64_t e, uint64_t s, uint64_t v, int b) { (void)c; (void)a; (void)e; (void)s; (void)v; (void)b; }
/* a bone: the model and its number */
static uint64_t skel(uint64_t m) { return rd64(m + 248); } static int bones(uint64_t m) { return m && skel(m) ? rd16(skel(m) + 80) : 0; } static uint64_t bone(uint64_t m, int i) { return rd64(rd64(skel(m)) + 16) + 96 * (uint64_t)i; }
static const char *name(uint64_t m, int i) { return (const char *)(rd64(bone(m, i)) + 2); } static int up(uint64_t m, int i) { int p = rd16(bone(m, i) + 42); return p == 0xffff ? -1 : p; }
static int same(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; } static int len(const char *a) { int n = 0; while (a[n]) n++; return n; }
static int ends(const char *a, const char *b) { int n = len(a), k = len(b); return n >= k && same(a + n - k, b); }
/* what the arithmetic asks of the engine */
static unsigned char *room; static int room_left;
static void h_none(Ctx *c) { (void)c; } static void h_edits(Ctx *c) { c->x[0] = rd64(c->x[0] + 448); }
static void h_find(Ctx *c) { uint64_t m = c->x[0]; const char *n = (const char *)c->x[1]; int k = bones(m); c->x[0] = c->x[1] = 0; for (int i = 0; i < k; i++) if (same(name(m, i), n)) { c->x[0] = m; c->x[1] = (uint64_t)i; return; } }
static void h_name(Ctx *c) { c->x[0] = (uint64_t)name(rd64(c->x[0]), (int)rd32(c->x[0] + 8)); } static void h_parent(Ctx *c) { uint64_t m = rd64(c->x[0]); int i = (int)rd32(c->x[0] + 8); c->x[0] = m; c->x[1] = rd16(bone(m, i) + 42); }
/* a bone that is held on to: the original strings all holders together so that they learn of the model's end; here the trees go when their model goes */
static void h_handle(Ctx *c) { uint64_t d = c->x[8], r = c->x[0]; memset((void *)d, 0, 24); wr64(d + 24, rd64(r)); wr64(d + 32, rd64(r)); wr32(d + 40, rd32(r + 8)); } static void h_handle_set(Ctx *c) { wr64(c->x[0] + 24, rd64(c->x[1] + 24)); }
static void h_alloc(Ctx *c) { int n = ((int)c->x[0] + 15) & ~15; if (n > room_left) { c->x[0] = 0; return; } c->x[0] = (uint64_t)room; room += n; room_left -= n; }
#include "sa_dyna_gen.h"

typedef struct { float v[7]; } Num; typedef struct { char root[24]; float grav; int n; Num p[16]; } Tree;      /* Dynamics.NodeParam (28 bytes) and Dynamics.TreeParam (sa 26f7c, 26fb8, 27000) */
#define DEG 0.01745329238474369f      /* sa 39a4c8 */
static void run(Ctx *c, void (*f)(Ctx *), uint64_t a, uint64_t b, uint64_t d, uint64_t e, uint64_t *out) { static int once; if (!once) once = 1, dy_init(); Ctx q = *c; q.x[31] = (c->x[31] - 256) & ~15ull; q.x[0] = a; q.x[1] = b; q.x[2] = d; q.x[3] = e; f(&q); if (out) *out = q.x[0]; }
/* one more chain (sa 23fc0): at most 32 on a model */
static void add(Ctx *c, uint64_t m, Dyna *d, const Tree *t) { if (d->n >= 32 || t->n < 1) return; unsigned char *r = d->take(DY_TREE); if (!r) return; memset(r, 0, DY_TREE); room = r + 256; room_left = DY_TREE - 256; uint64_t owner[5] = {0, 0, 0, m, 0}; run(c, dy_make, (uint64_t)r, 0, (uint64_t)owner, (uint64_t)t, 0); d->tree[d->n++] = (uint64_t)r; }
static void begin(Tree *t, const char *root, float g) { memset(t, 0, sizeof *t); for (int i = 0; i < 23 && root[i]; i++) t->root[i] = root[i]; t->grav = g; }
static const Num usual = {{1, 0.3f * DEG, 0.1f, 0.2f * DEG, 2 * DEG, 6 * DEG, 45 * DEG}};      /* sa cc88: written there as finished numbers, the same */
static void more(Tree *t, const Num *p) { if (t->n < 16) t->p[t->n++] = *p; }
static const DyFile *file_of(const char *path) { for (int i = 0; i < DY_FILES; i++) if (same(dy_file[i].path, path)) return &dy_file[i]; return 0; }
/* the numbers of a bone in the settings file, or the usual ones (sa d3c8) */
static Num of_file(const DyFile *f, const char *n) { Num r = usual; for (int i = 0; i < f->n; i++) if (same(f->p[i].name, n)) { const float *v = f->p[i].v; r.v[0] = v[0]; r.v[1] = v[1] * DEG; r.v[2] = v[2]; for (int k = 3; k < 7; k++) r.v[k] = v[k] * DEG; break; } return r; }
/* sa cc88 (usual numbers) and d05c (settings file): a chain begins at every ...DJ whose parent is ...BaseDJ and goes on to the first ...DJ below it, up to ...EndDJ */
static void chains(Ctx *c, uint64_t m, Dyna *d, const DyFile *f, float g) { int k = bones(m); for (int i = 0; i < k; i++) { if (!ends(name(m, i), "DJ")) continue; int p = up(m, i); if (p >= 0 && !ends(name(m, p), "BaseDJ")) continue;
        Tree t; begin(&t, name(m, i), g); int at = i, end = 0; while (!end) { int j = 0, was = at; for (; j < k; j++) { if (up(m, j) != at) continue; if (ends(name(m, j), "EndDJ")) { end = 1; break; } if (ends(name(m, j), "DJ")) { at = j; break; } } if (j == k) break; Num u = f ? of_file(f, name(m, was)) : usual; more(&t, &u); } add(c, m, d, &t); } }
/* sa ce84 and d6b4: one chain from the bone that is named. Here the walk goes on through bones of other names too, and the settings are those of the bone it comes to */
static void chain(Ctx *c, uint64_t m, Dyna *d, const char *root, const DyFile *f, float g) { int k = bones(m), at = -1; for (int i = 0; i < k; i++) if (same(name(m, i), root)) { at = i; break; } if (at < 0) return;
    Tree t; begin(&t, root, g); int end = 0; while (!end) { int j = 0; for (; j < k; j++) { if (up(m, j) != at) continue; if (ends(name(m, j), "EndDJ")) { end = 1; break; } at = j; if (ends(name(m, j), "DJ")) break; } if (j == k) break; Num u = f ? of_file(f, name(m, j)) : usual; more(&t, &u); } add(c, m, d, &t); }
void dyna_make(Ctx *c, uint64_t m, Dyna *d) { d->n = 0; if (!m || !skel(m) || !rd64(m + 448)) { d->bad = 1; return; } for (int i = 0; i < d->nask; i++) { DyAsk *a = &d->ask[i]; const DyFile *f = a->file[0] ? file_of(a->file) : 0; if (a->file[0] && !f) { d->bad = 2; continue; } float g = f ? f->grav : a->grav;
        if (a->np) { Tree t; begin(&t, a->root, g); for (int k = 0; k < a->np; k++) more(&t, (const Num *)a->p[k]); add(c, m, d, &t); } else if (a->root[0]) chain(c, m, d, a->root, f, g); else chains(c, m, d, f, g); }
    for (int i = 0; i < d->n; i++) { run(c, dy_able, d->tree[i], (uint64_t)d->able, 0, 0, 0); if (d->own) run(c, dy_use_speed, d->tree[i], 1, 0, 0, 0); run(c, dy_speed, d->tree[i], (uint64_t)d->speed, 0, 0, 0); } }
/* one frame (sa 24040): 1 = bones were set, the model has to be worked out once more */
int dyna_step(Ctx *c, Dyna *d) { int r = 0; for (int i = 0; i < d->n; i++) { uint64_t q = 0; run(c, dy_step, d->tree[i], 0, 0, 0, &q); r |= (int)q & 1; } return r; }
void dyna_set(Ctx *c, Dyna *d, int what) { for (int i = 0; i < d->n; i++) run(c, what == 0 ? dy_able : what == 1 ? dy_use_speed : dy_speed, d->tree[i], what == 0 ? (uint64_t)d->able : what == 1 ? (uint64_t)d->own : (uint64_t)d->speed, 0, 0, 0); }
/* a model that was used before: nothing set by hand is left (G3d.Model.ResetNodeLocalMtxEditor, dx 7394bc) */
void dyna_clear(uint64_t m) { uint64_t e = m ? rd64(m + 448) : 0; if (!e || !rd64(e + 24)) return; int n = (int)rd32(e + 44); static const float unit[15] = {1, 1, 1, 1, 0, 0, 0, 1, 0, 0, 0, 1}; for (int i = 0; i < n; i++) { uint64_t q = rd64(rd64(e + 48) + 16 * (uint64_t)i + 8); if (q) { memcpy((void *)q, unit, 60); wr64(q + 60, 0); } } wr32(e + 44, 0); }
/* is this bone one that swings (its place is this file's to set) */
int dyna_has(Dyna *d, int b) { for (int i = 0; i < d->n; i++) { int n = (int)rd32(d->tree[i] + 56); for (int k = 0; k < n && k < 16; k++) { uint64_t j = rd64(d->tree[i] + 64 + 8 * (uint64_t)k); if (j && (int)rd32(j + 40) == b) return 1; } } return 0; }
