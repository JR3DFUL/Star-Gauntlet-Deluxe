/* dyna.h : swinging parts, what the scripts asked for and what became of it (dyna.c) */
#ifndef DYNA_H
#define DYNA_H
#define DY_TREE 3840      /* one chain: 256 bytes and up to 16 joints of 216 */
typedef struct { char root[32], file[64]; float grav; int np; float p[16][7]; } DyAsk;      /* one call of a script: all chains of the model, one from a named bone, or one with its own numbers */
typedef struct { unsigned char *(*take)(int); int nask, n, able, own, bad, told; float speed[3]; unsigned long long tree[32]; DyAsk ask[4]; } Dyna;
/* dyna.c is built by itself; the registers are the game's */
#ifndef RECOMP_RUNTIME_H
#define DY_CTX void
#else
#define DY_CTX Ctx
#endif
void dyna_make(DY_CTX *c, unsigned long long model, Dyna *d), dyna_set(DY_CTX *c, Dyna *d, int what), dyna_clear(unsigned long long model); int dyna_step(DY_CTX *c, Dyna *d), dyna_has(Dyna *d, int bone);
#endif
