/* recipes.c : a small dll for the setup only (tools/sa_recipes.py): runs Star Allies' own function that enters every effect number with its file and set (Scn.Step.Effect.Setup) and hands out what it says */
#include "mint_vm.c"
#define X __declspec(dllexport)
static void (*out_put)(const char *n, u64 *v); static const char *names[70]; static int nn;
#define G(k) static void g##k(Fiber *t, Reg *a) { u64 v[8]; for (int i = 0; i < 8; i++) v[i] = a[i].u; out_put(names[k], v); }
#define G8(k) G(k##0) G(k##1) G(k##2) G(k##3) G(k##4) G(k##5) G(k##6) G(k##7) G(k##8) G(k##9)
G8(1) G8(2) G8(3) G8(4) G8(5) G8(6)
#define N8(k) g##k##0, g##k##1, g##k##2, g##k##3, g##k##4, g##k##5, g##k##6, g##k##7, g##k##8, g##k##9
static NativeFn ntab[60] = {N8(1), N8(2), N8(3), N8(4), N8(5), N8(6)};
static NativeFn guess(const char *n) { if (nn >= 60) return 0; names[nn + 10] = n; return ntab[nn++]; }
X int t_load(const u8 *b, int n) { return vm_load(b, n); }
X void t_log(void (*f)(const char *)) { vm_log = f; }
X void t_put(void (*f)(const char *, u64 *)) { out_put = f; vm_guess = guess; vm_ready(); }
X int t_run(const char *c, const char *s, int ex) { Fn *f = vm_fn(c, s); if (!f) return 0; static u8 obj[4096]; Reg r[4]; r[0].p = obj; r[1].p = obj + 1024; r[2].p = obj + 2048; r[3].u = ex; vm_call(f, 4, r); return 1; }
