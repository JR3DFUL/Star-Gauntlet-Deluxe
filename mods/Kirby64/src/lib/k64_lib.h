/* k64_lib.h - the few things that the machine and the drawing need of a C library, for a module that has none. string.h, stdlib.h and math.h beside this file only lead here (clang -nostdlibinc -isystem src/lib).
   Copyright (C) 2026 Star Gauntlet Deluxe contributors. SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef K64_LIB_H
#define K64_LIB_H
#include <stddef.h>
void *memcpy(void *, const void *, size_t); void *memset(void *, int, size_t);      /* the module's own, or those of the program that tests it */
void *k64_room(size_t bytes); void k64_give_back(void *);      /* cleared memory straight from Windows: large pieces only (host/k64_show.c) */
#define calloc(n, each) k64_room((size_t)(n) * (size_t)(each))
#define malloc(bytes) k64_room(bytes)
#define free(p) k64_give_back(p)
static inline double k_trunc(double x) { if (!(x > -4503599627370496. && x < 4503599627370496.)) return x; double r = (double)(long long)x; return r == 0 ? __builtin_copysign(0., x) : r; }
static inline double k_floor(double x) { double r = k_trunc(x); return r > x ? r - 1 : r; }
static inline double k_ceil(double x) { double r = k_trunc(x); if (r < x) r += 1; return r == 0 ? __builtin_copysign(0., x) : r; }
static inline double k_sqrt(double x) { __asm__("sqrtsd %0, %0" : "+x"(x)); return x; }
static inline float k_sqrtf(float x) { __asm__("sqrtss %0, %0" : "+x"(x)); return x; }
static inline double k_fmod(double x, double y) { unsigned short s; __asm__ __volatile__("fldl %2\n\tfldl %1\n1:\tfprem\n\tfnstsw %%ax\n\ttestb $4, %%ah\n\tjnz 1b\n\tfstp %%st(1)\n\tfstpl %1" : "=&a"(s), "+m"(x) : "m"(y) : "st", "st(1)", "cc"); return x; }
static inline float k_acosf(float v) { double x = v, y = k_sqrt((1 - x) * (1 + x)); __asm__ __volatile__("fldl %1\n\tfldl %0\n\tfpatan\n\tfstpl %0" : "+m"(x) : "m"(y) : "st", "st(1)"); return (float)x; }
#define trunc k_trunc
#define floor k_floor
#define ceil k_ceil
#define sqrt k_sqrt
#define fmod k_fmod
#define sqrtf k_sqrtf
#define acosf k_acosf
#define floorf(x) ((float)k_floor(x))
#define ceilf(x) ((float)k_ceil(x))
#define truncf(x) ((float)k_trunc(x))
#define fabsf __builtin_fabsf
#define fabs __builtin_fabs
#endif
