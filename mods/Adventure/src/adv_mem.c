/* adv_mem.c - what the compiler asks for in a DLL without C runtime (the portrait DLL; the fight has its own) */
void *memcpy(void *d, const void *s, unsigned long long n) { for (unsigned long long i = 0; i < n; i++) ((volatile char *)d)[i] = ((const char *)s)[i]; return d; }
void *memset(void *d, int c, unsigned long long n) { for (unsigned long long i = 0; i < n; i++) ((volatile char *)d)[i] = (char)c; return d; }
