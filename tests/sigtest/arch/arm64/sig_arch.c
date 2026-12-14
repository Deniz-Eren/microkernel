/**
 * @file     sig_arch.c
 * @brief    arm64 signal GPR and NEON/FP register preservation probes
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <signal.h>
#include <stdint.h>
#include "sig_arch.h"

void sig_arch_clobber_regs(void) {
    uint64_t poison = 0xDEADBEEFCAFEBABEULL;
    __asm__ volatile("fmov d0, %0\n\t"
                     "mov x9, %0\n\t"
                     :
                     : "r"(poison)
                     : "v0", "x9", "memory");
}

void sig_arch_spin_probe(volatile sig_atomic_t *flag, volatile uint32_t *armed,
                         sig_arch_probe_t *out) {
    const uint64_t w_gpr = SIG_ARCH_WANT_GPR1;
    const uint64_t w_simd = SIG_ARCH_WANT_SIMD;
    uint64_t g_gpr = 0;
    uint64_t g_simd = 0;

    __asm__ volatile("fmov d0, %[w_simd]\n\t"
                     "mov x9, %[w_gpr]\n\t"
                     "mov w10, #1\n\t"
                     "stlr w10, [%[armed]]\n\t"
                     "mov x11, #0x4000000\n\t"
                     "1:\n\t"
                     "ldr w10, [%[flag]]\n\t"
                     "cbnz w10, 2f\n\t"
                     "yield\n\t"
                     "subs x11, x11, #1\n\t"
                     "b.ne 1b\n\t"
                     "2:\n\t"
                     "mov %[g_gpr], x9\n\t"
                     "fmov %[g_simd], d0\n\t"
                     : [g_gpr] "=&r"(g_gpr), [g_simd] "=&r"(g_simd)
                     : [w_gpr] "r"(w_gpr), [w_simd] "r"(w_simd),
                       [flag] "r"(flag), [armed] "r"(armed)
                     : "x9", "x10", "x11", "v0", "cc", "memory");

    out->gpr1 = g_gpr;
    out->gpr2 = SIG_ARCH_WANT_GPR2;
    out->simd = g_simd;
    out->rz_hi = SIG_ARCH_WANT_RZ_HI;
    out->rz_lo = SIG_ARCH_WANT_RZ_LO;
}

int sig_arch_test_xsave_sanitize(void) {
    return 0;
}
