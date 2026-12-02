/**
 * @file     math_arch.c
 * @brief    AArch64 hardware rounding, FMA, sqrt, and binary128 long double
 *
 * @details  Scalar FP/SIMD instructions (fmadd, fsqrt, frintm, frintp,
 * frintz, frintx, frinti, fcvtzs) serve the double and float symbols. The
 * long double symbols operate on IEEE-754 binary128 bit layouts; the fp128
 * arithmetic inside sqrtl uses the compiler-rt bare-metal builtins archive
 * (__divtf3, __multf3, __addtf3) linked with arm64 libc.a.
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include "../../src/math_internal.h"

/* need:: COMP_LIBC_0007 */

_Static_assert(sizeof(long double) == 16u, "AArch64 long double is binary128");

int __fpclassifyl(long double x) {
    union {
        long double ld;
        struct {
            uint64_t lo;
            uint64_t hi;
        } parts;
    } v = {.ld = x};
    uint16_t exp = (uint16_t)((v.parts.hi >> 48) & 0x7FFFu);
    /* Mantissa bits 0..111: low word plus the low 48 bits of the high word. */
    uint64_t mant = v.parts.lo | (v.parts.hi & 0x0000FFFFFFFFFFFFULL);
    if (exp == 0u) {
        return mant == 0ULL ? FP_ZERO : FP_SUBNORMAL;
    }
    if (exp == 0x7FFFu) {
        return mant == 0ULL ? FP_INFINITE : FP_NAN;
    }
    return FP_NORMAL;
}

int __signbitl(long double x) {
    union {
        long double ld;
        struct {
            uint64_t lo;
            uint64_t hi;
        } parts;
    } v = {.ld = x};
    return (int)(v.parts.hi >> 63);
}

long double fabsl(long double x) {
    union {
        long double ld;
        struct {
            uint64_t lo;
            uint64_t hi;
        } parts;
    } v = {.ld = x};
    v.parts.hi &= 0x7FFFFFFFFFFFFFFFULL;
    return v.ld;
}

long double copysignl(long double x, long double y) {
    union {
        long double ld;
        struct {
            uint64_t lo;
            uint64_t hi;
        } parts;
    } vx = {.ld = x}, vy = {.ld = y};
    vx.parts.hi = (vx.parts.hi & 0x7FFFFFFFFFFFFFFFULL) |
                  (vy.parts.hi & 0x8000000000000000ULL);
    return vx.ld;
}

double fma(double x, double y, double z) {
    double r;
    __asm__("fmadd %d0, %d1, %d2, %d3" : "=w"(r) : "w"(x), "w"(y), "w"(z));
    return r;
}

float fmaf(float x, float y, float z) {
    float r;
    __asm__("fmadd %s0, %s1, %s2, %s3" : "=w"(r) : "w"(x), "w"(y), "w"(z));
    return r;
}

double sqrt(double x) {
    if (isnan(x)) {
        return x;
    }
    if (x < 0.0) {
        return math_domain_err();
    }
    double r = 0.0;
    __asm__("fsqrt %d0, %d1" : "=w"(r) : "w"(x));
    return r;
}

float sqrtf(float x) {
    if (isnan(x)) {
        return x;
    }
    if (x < 0.0f) {
        return (float)math_domain_err();
    }
    float r = 0.0f;
    __asm__("fsqrt %s0, %s1" : "=w"(r) : "w"(x));
    return r;
}

long double sqrtl(long double x) {
    if (isnan(x)) {
        return x;
    }
    if (x < 0.0L) {
        return (long double)math_domain_err();
    }
    if (x == 0.0L || isinf(x)) {
        return x;
    }
    /* Seed from the double sqrt: sqrt() of any finite positive double stays
     * inside the normal double range, so the seed carries 53 bits. Two Newton
     * iterations in binary128 then exceed the 113-bit precision. */
    long double r = (long double)sqrt((double)x);
    for (int i = 0; i < 3; i++) {
        r = 0.5L * (r + x / r);
    }
    return r;
}

double floor(double x) {
    double r = 0.0;
    __asm__("frintm %d0, %d1" : "=w"(r) : "w"(x));
    return r;
}

float floorf(float x) {
    float r = 0.0f;
    __asm__("frintm %s0, %s1" : "=w"(r) : "w"(x));
    return r;
}

double ceil(double x) {
    double r = 0.0;
    __asm__("frintp %d0, %d1" : "=w"(r) : "w"(x));
    return r;
}

float ceilf(float x) {
    float r = 0.0f;
    __asm__("frintp %s0, %s1" : "=w"(r) : "w"(x));
    return r;
}

double trunc(double x) {
    double r = 0.0;
    __asm__("frintz %d0, %d1" : "=w"(r) : "w"(x));
    return r;
}

float truncf(float x) {
    float r = 0.0f;
    __asm__("frintz %s0, %s1" : "=w"(r) : "w"(x));
    return r;
}

double rint(double x) {
    double r = 0.0;
    __asm__("frintx %d0, %d1" : "=w"(r) : "w"(x));
    return r;
}

float rintf(float x) {
    float r = 0.0f;
    __asm__("frintx %s0, %s1" : "=w"(r) : "w"(x));
    return r;
}

double nearbyint(double x) {
    /* frinti rounds per FPCR.RMode and suppresses FE_INEXACT. */
    double r = 0.0;
    __asm__("frinti %d0, %d1" : "=w"(r) : "w"(x));
    return r;
}

float nearbyintf(float x) {
    float r = 0.0f;
    __asm__("frinti %s0, %s1" : "=w"(r) : "w"(x));
    return r;
}

long lrint(double x) {
    double t = x;
    __asm__ volatile("frintx %d0, %d0" : "+w"(t));
    long r = 0;
    __asm__("fcvtzs %0, %d1" : "=r"(r) : "w"(t));
    return r;
}

long lrintf(float x) {
    float t = x;
    __asm__ volatile("frintx %s0, %s0" : "+w"(t));
    long r = 0;
    __asm__("fcvtzs %0, %s1" : "=r"(r) : "w"(t));
    return r;
}
