/* Runs Star Allies' own script files (Mint 2.1.5) unchanged. No Windows or C library calls. */
#pragma once
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64; typedef int i32; typedef float f32;
typedef union { u64 u; i32 i; u32 w; f32 f; void *p; } Reg;
typedef struct Module Module; typedef struct Cls Cls; typedef struct Var Var; typedef struct Fn Fn; typedef struct Native Native; typedef struct Fiber Fiber;
typedef void (*NativeFn)(Fiber *t, Reg *a);          /* a[0] is the marked register: the result slot, or the first argument when nothing is returned */
struct Cls { const char *name; u32 hash, flag; Module *m; int size, state, nvar; Var *var; Cls *next; int nfn; Fn **fns; /* its functions in the file's order: what an interface call counts by */ };
struct Var { const char *name, *type; u32 hash, flag; Cls *c; int off; u64 *store; };
struct Fn { const char *name; Cls *c; u32 hash; const u32 *code; };
struct Native { const char *name; u32 hash; NativeFn fn; int calls; };
struct Module { const u8 *b; const char *name; const u32 *xref; int nx; void **link; u8 *lk; const u8 *sdata; int nd; };
typedef struct { Fn *f; const u32 *pc; Reg *r; u8 *sp; } Frame;
#define NREG 1500
#define NSTK 24000
struct Fiber { Reg reg[NREG]; u8 stk[NSTK]; Frame fr[48]; int depth, wait, live; u8 *sp; void *owner; };

extern void (*vm_log)(const char *s);
void vm_logf(const char *fmt, ...);                 /* %s %d %x %f only */
void *vm_alloc(int n); void vm_free(void *p);
int  vm_load(const u8 *file, int size);              /* number of script objects */
void vm_names(const char *text, int size);           /* "hash name" lines for log messages */
void vm_native(const char *name, NativeFn fn);
void vm_field(const char *name, int offset);          /* a field of an engine type */
void vm_ready(void);                                 /* after loading: runs every wanted class's own start values on demand */
Fn  *vm_fn(const char *cls, const char *sig);        /* sig without the return type: "Exec(Scn.Step.Chara.Obj)" */
Cls *vm_cls(const char *name);
int  vm_size(const char *type); int vm_item(u32 type);
void vm_start(Fiber *t, Fn *f, int n, const Reg *args);
int  vm_run(Fiber *t);                               /* one frame's worth; 1 while still going */
Reg  vm_call(Fn *f, int n, const Reg *args);         /* run to the end; first register = result slot when the script returns something */
int  vm_missing(char *out, int cap);                 /* engine functions asked for but not provided, with counts */
extern const char **vm_skip;                         /* script classes (by first part of the name) to leave out */
extern NativeFn (*vm_guess)(const char *name);     /* what to do for an engine function that is not provided */
extern const char *vm_last, *vm_from; extern u64 vm_steps; extern int vm_errors;
int  s_eq(const char *a, const char *b); int s_len(const char *a); void m_cpy(void *d, const void *s, int n); void m_set(void *d, int v, int n);
u32  vm_hash(const char *s);
