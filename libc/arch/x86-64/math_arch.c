/**
 * @file     math_arch.c
 * @brief    x86-64-v3 hardware rounding, FMA, sqrt, and 80-bit long double math
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include "../../src/math_internal.h"

/* need:: COMP_LIBC_0007 */

int __fpclassifyl(long double x) {
    union {
        long double ld;
        struct {
            uint64_t mant;
            uint16_t se;
        } parts;
    } v = {.ld = x};
    uint16_t exp = (uint16_t)(v.parts.se & 0x7FFFu);
    uint64_t frac = v.parts.mant & 0x7FFFFFFFFFFFFFFFULL;
    if (exp == 0u) {
        return v.parts.mant == 0ULL ? FP_ZERO : FP_SUBNORMAL;
    }
    if (exp == 0x7FFFu) {
        return frac == 0ULL ? FP_INFINITE : FP_NAN;
    }
    return FP_NORMAL;
}

int __signbitl(long double x) {
    union {
        long double ld;
        struct {
            uint64_t mant;
            uint16_t se;
        } parts;
    } v = {.ld = x};
    return (int)(v.parts.se >> 15);
}

long double fabsl(long double x) {
    union {
        long double ld;
        struct {
            uint64_t mant;
            uint16_t se;
        } parts;
    } v = {.ld = x};
    v.parts.se &= 0x7FFFu;
    return v.ld;
}

long double copysignl(long double x, long double y) {
    union {
        long double ld;
        struct {
            uint64_t mant;
            uint16_t se;
        } parts;
    } vx = {.ld = x}, vy = {.ld = y};
    vx.parts.se = (uint16_t)((vx.parts.se & 0x7FFFu) | (vy.parts.se & 0x8000u));
    return vx.ld;
}

double fma(double x, double y, double z) {
    __asm__("vfmadd213sd %2, %1, %0" : "+x"(x) : "x"(y), "xm"(z));
    return x;
}

float fmaf(float x, float y, float z) {
    __asm__("vfmadd213ss %2, %1, %0" : "+x"(x) : "x"(y), "xm"(z));
    return x;
}

double sqrt(double x) {
    if (isnan(x)) {
        return x;
    }
    if (x < 0.0) {
        return math_domain_err();
    }
    double r = 0.0;
    __asm__("vsqrtsd %1, %1, %0" : "=x"(r) : "x"(x));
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
    __asm__("vsqrtss %1, %1, %0" : "=x"(r) : "x"(x));
    return r;
}

long double sqrtl(long double x) {
    if (isnan(x)) {
        return x;
    }
    if (x < 0.0L) {
        return (long double)math_domain_err();
    }
    __asm__("fsqrt" : "+t"(x));
    return x;
}

double floor(double x) {
    double r = 0.0;
    __asm__("vroundsd $1, %1, %1, %0" : "=x"(r) : "x"(x));
    return r;
}

float floorf(float x) {
    float r = 0.0f;
    __asm__("vroundss $1, %1, %1, %0" : "=x"(r) : "x"(x));
    return r;
}

double ceil(double x) {
    double r = 0.0;
    __asm__("vroundsd $2, %1, %1, %0" : "=x"(r) : "x"(x));
    return r;
}

float ceilf(float x) {
    float r = 0.0f;
    __asm__("vroundss $2, %1, %1, %0" : "=x"(r) : "x"(x));
    return r;
}

double trunc(double x) {
    double r = 0.0;
    __asm__("vroundsd $3, %1, %1, %0" : "=x"(r) : "x"(x));
    return r;
}

float truncf(float x) {
    float r = 0.0f;
    __asm__("vroundss $3, %1, %1, %0" : "=x"(r) : "x"(x));
    return r;
}

double rint(double x) {
    double r = 0.0;
    __asm__("vroundsd $4, %1, %1, %0" : "=x"(r) : "x"(x));
    return r;
}

float rintf(float x) {
    float r = 0.0f;
    __asm__("vroundss $4, %1, %1, %0" : "=x"(r) : "x"(x));
    return r;
}

double nearbyint(double x) {
    /* Imm8 0x0C = current MXCSR rounding (0x04) | suppress FE_INEXACT (0x08).
     */
    double r = 0.0;
    __asm__("vroundsd $12, %1, %1, %0" : "=x"(r) : "x"(x));
    return r;
}

float nearbyintf(float x) {
    float r = 0.0f;
    __asm__("vroundss $12, %1, %1, %0" : "=x"(r) : "x"(x));
    return r;
}

long lrint(double x) {
    long r = 0;
    __asm__("vcvtsd2si %1, %0" : "=r"(r) : "x"(x));
    return r;
}

long lrintf(float x) {
    long r = 0;
    __asm__("vcvtss2si %1, %0" : "=r"(r) : "x"(x));
    return r;
}
