/* string.h : only for dyna.c (see math.h) */
#ifndef DYNA_STRING_H
#define DYNA_STRING_H
#include <stddef.h>
void *memcpy(void *d, const void *s, size_t n);
void *memset(void *d, int v, size_t n);
void *memmove(void *d, const void *s, size_t n);
/* the translated code reads and writes everything through these: as plain loads and stores, not as calls */
#define memcpy(d, s, n) __builtin_memcpy(d, s, n)
#define memset(d, v, n) __builtin_memset(d, v, n)
#endif
