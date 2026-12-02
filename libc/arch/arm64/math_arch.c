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
    __asm__ volatile("fmadd %d0, %d1, %d2, %d3"
                     : "=w"(r)
                     : "w"(x), "w"(y), "w"(z));
    return r;
}

float fmaf(float x, float y, float z) {
    float r;
    __asm__ volatile("fmadd %s0, %s1, %s2, %s3"
                     : "=w"(r)
                     : "w"(x), "w"(y), "w"(z));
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
    __asm__ volatile("fsqrt %d0, %d1" : "=w"(r) : "w"(x));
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
    __asm__ volatile("fsqrt %s0, %s1" : "=w"(r) : "w"(x));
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
    /* Normalize binary128 exponent into [1.0, 4.0) before seeding from double
     * sqrt so values outside double range (1e-4932..1e4932) never underflow or
     * overflow the initial estimate. */
    union {
        long double ld;
        struct {
            uint64_t lo;
            uint64_t hi;
        } parts;
    } vx = {.ld = x};
    int subnormal_scale = 0;
    uint32_t raw_exp = (uint32_t)((vx.parts.hi >> 48) & 0x7FFFu);
    if (raw_exp == 0u) {
        vx.ld *= 0x1.0p128L;
        raw_exp = (uint32_t)((vx.parts.hi >> 48) & 0x7FFFu);
        subnormal_scale = 1;
    }
    int unbiased = (int)raw_exp - 16383;
    int half = (unbiased >= 0) ? (unbiased / 2) : ((unbiased - 1) / 2);
    int rem = unbiased - 2 * half; /* 0 or 1 -> normalized mantissa in [1, 4) */

    union {
        long double ld;
        struct {
            uint64_t lo;
            uint64_t hi;
        } parts;
    } vm = {.ld = vx.ld};
    uint64_t norm_exp = (uint64_t)(16383 + rem);
    vm.parts.hi = (vm.parts.hi & 0x8000FFFFFFFFFFFFULL) | (norm_exp << 48);

    union {
        long double ld;
        struct {
            uint64_t lo;
            uint64_t hi;
        } parts;
    } vr = {.ld = (long double)sqrt((double)vm.ld)};
    int seed_exp = (int)((vr.parts.hi >> 48) & 0x7FFFu) + half;
    vr.parts.hi =
        (vr.parts.hi & 0x8000FFFFFFFFFFFFULL) | ((uint64_t)seed_exp << 48);

    long double r = vr.ld;
    long double target = vx.ld;
    for (int i = 0; i < 3; i++) {
        r = 0.5L * (r + target / r);
    }
    return subnormal_scale ? (r * 0x1.0p-64L) : r;
}

double floor(double x) {
    double r = 0.0;
    __asm__ volatile("frintm %d0, %d1" : "=w"(r) : "w"(x));
    return r;
}

float floorf(float x) {
    float r = 0.0f;
    __asm__ volatile("frintm %s0, %s1" : "=w"(r) : "w"(x));
    return r;
}

double ceil(double x) {
    double r = 0.0;
    __asm__ volatile("frintp %d0, %d1" : "=w"(r) : "w"(x));
    return r;
}

float ceilf(float x) {
    float r = 0.0f;
    __asm__ volatile("frintp %s0, %s1" : "=w"(r) : "w"(x));
    return r;
}

double trunc(double x) {
    double r = 0.0;
    __asm__ volatile("frintz %d0, %d1" : "=w"(r) : "w"(x));
    return r;
}

float truncf(float x) {
    float r = 0.0f;
    __asm__ volatile("frintz %s0, %s1" : "=w"(r) : "w"(x));
    return r;
}

double rint(double x) {
    double r = 0.0;
    __asm__ volatile("frintx %d0, %d1" : "=w"(r) : "w"(x));
    return r;
}

float rintf(float x) {
    float r = 0.0f;
    __asm__ volatile("frintx %s0, %s1" : "=w"(r) : "w"(x));
    return r;
}

double nearbyint(double x) {
    /* frinti rounds per FPCR.RMode and suppresses FE_INEXACT. */
    double r = 0.0;
    __asm__ volatile("frinti %d0, %d1" : "=w"(r) : "w"(x));
    return r;
}

float nearbyintf(float x) {
    float r = 0.0f;
    __asm__ volatile("frinti %s0, %s1" : "=w"(r) : "w"(x));
    return r;
}

long lrint(double x) {
    double t = x;
    __asm__ volatile("frintx %d0, %d0" : "+w"(t));
    long r = 0;
    __asm__ volatile("fcvtzs %0, %d1" : "=r"(r) : "w"(t));
    return r;
}

long lrintf(float x) {
    float t = x;
    __asm__ volatile("frintx %s0, %s0" : "+w"(t));
    long r = 0;
    __asm__ volatile("fcvtzs %0, %s1" : "=r"(r) : "w"(t));
    return r;
}
