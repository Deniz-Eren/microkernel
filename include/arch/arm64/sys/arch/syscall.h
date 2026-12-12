/**
 * @file     syscall.h
 * @brief    arm64 AArch64 inline SVC instruction wrappers
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_BOOT_0002 */

#ifndef __ASSEMBLER__

static inline long __sys0(long n) {
    register long _n __asm__("x8") = n;
    register long _a0 __asm__("x0");
    __asm__ volatile("svc #0" : "=r"(_a0) : "r"(_n) : "memory");
    return _a0;
}

static inline long __sys1(long n, long a1) {
    register long _n __asm__("x8") = n;
    register long _a0 __asm__("x0") = a1;
    __asm__ volatile("svc #0" : "+r"(_a0) : "r"(_n) : "memory");
    return _a0;
}

static inline long __sys2(long n, long a1, long a2) {
    register long _n __asm__("x8") = n;
    register long _a0 __asm__("x0") = a1;
    register long _a1 __asm__("x1") = a2;
    __asm__ volatile("svc #0" : "+r"(_a0) : "r"(_n), "r"(_a1) : "memory");
    return _a0;
}

static inline long __sys3(long n, long a1, long a2, long a3) {
    register long _n __asm__("x8") = n;
    register long _a0 __asm__("x0") = a1;
    register long _a1 __asm__("x1") = a2;
    register long _a2 __asm__("x2") = a3;
    __asm__ volatile("svc #0"
                     : "+r"(_a0)
                     : "r"(_n), "r"(_a1), "r"(_a2)
                     : "memory");
    return _a0;
}

static inline long __sys4(long n, long a1, long a2, long a3, long a4) {
    register long _n __asm__("x8") = n;
    register long _a0 __asm__("x0") = a1;
    register long _a1 __asm__("x1") = a2;
    register long _a2 __asm__("x2") = a3;
    register long _a3 __asm__("x3") = a4;
    __asm__ volatile("svc #0"
                     : "+r"(_a0)
                     : "r"(_n), "r"(_a1), "r"(_a2), "r"(_a3)
                     : "memory");
    return _a0;
}

static inline long __sys5(long n, long a1, long a2, long a3, long a4, long a5) {
    register long _n __asm__("x8") = n;
    register long _a0 __asm__("x0") = a1;
    register long _a1 __asm__("x1") = a2;
    register long _a2 __asm__("x2") = a3;
    register long _a3 __asm__("x3") = a4;
    register long _a4 __asm__("x4") = a5;
    __asm__ volatile("svc #0"
                     : "+r"(_a0)
                     : "r"(_n), "r"(_a1), "r"(_a2), "r"(_a3), "r"(_a4)
                     : "memory");
    return _a0;
}

static inline long __sys6(long n, long a1, long a2, long a3, long a4, long a5,
                          long a6) {
    register long _n __asm__("x8") = n;
    register long _a0 __asm__("x0") = a1;
    register long _a1 __asm__("x1") = a2;
    register long _a2 __asm__("x2") = a3;
    register long _a3 __asm__("x3") = a4;
    register long _a4 __asm__("x4") = a5;
    register long _a5 __asm__("x5") = a6;
    __asm__ volatile("svc #0"
                     : "+r"(_a0)
                     : "r"(_n), "r"(_a1), "r"(_a2), "r"(_a3), "r"(_a4), "r"(_a5)
                     : "memory");
    return _a0;
}

#endif /* !__ASSEMBLER__ */
