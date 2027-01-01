/* dx.h - what a code mod needs to talk to the game: types, the mod API, calls of the game's own functions. Own code; only addresses of the 1.0.0 program */
#ifndef DX_H
#define DX_H
#include <stdint.h>
#ifndef GB_CORE_INCLUDED
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
#endif
typedef float f32;
typedef struct { u64 x[32]; } Ctx; typedef void (*ImportFn)(Ctx *c);
typedef struct { int version; int (*hook)(u64, void (*)(Ctx *, void *), void *, ImportFn *); int (*hook_name)(const char *, void (*)(Ctx *, void *), void *, ImportFn *); int (*unhook)(int); int (*log)(const char *, ...); } KirbyModApi;
#define DXG 0x7100000000ull
#define DXAT(p, o, T) (*(T *)((u64)(p) + (o)))
#endif
