/* math.h : only for dyna.c, which is built without the C library: what the translator's header asks for */
#ifndef DYNA_MATH_H
#define DYNA_MATH_H
#include <emmintrin.h>
static inline float sqrtf(float v) { return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(v))); }
static inline double sqrt(double v) { return _mm_cvtsd_f64(_mm_sqrt_sd(_mm_set_sd(0), _mm_set_sd(v))); }
static inline float fabsf(float v) { return __builtin_fabsf(v); }
static inline double fabs(double v) { return __builtin_fabs(v); }
static inline double trunc(double v) { return v > -9e18 && v < 9e18 && v == v ? (double)(long long)v : v; }
static inline double floor(double v) { double t = trunc(v); return t > v ? t - 1 : t; }
static inline double ceil(double v) { double t = trunc(v); return t < v ? t + 1 : t; }
static inline double round(double v) { return v < 0 ? -floor(0.5 - v) : floor(v + 0.5); }
static inline double rint(double v) { return v > -4e15 && v < 4e15 && v == v ? (double)_mm_cvtsd_si64(_mm_set_sd(v)) : v; }
/* the product of two floats is exact in a double, so only the last rounding is done twice */
static inline float fmaf(float a, float b, float c) { return (float)((double)a * b + c); }
static inline double fma(double a, double b, double c) { return a * b + c; }
#endif
