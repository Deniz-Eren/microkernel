/**
 * @file     sig_arch.h
 * @brief    Architecture-specific signal register and XSAVE probe hooks
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

#include <signal.h>
#include <stdint.h>

#define SIG_ARCH_WANT_GPR1 0x1122334455667788ULL
#define SIG_ARCH_WANT_GPR2 0xAABBCCDDEEFF0011ULL
#define SIG_ARCH_WANT_SIMD 0xCAFEBABE12345678ULL
#define SIG_ARCH_WANT_RZ_HI 0x13579BDF2468ACE0ULL
#define SIG_ARCH_WANT_RZ_LO 0xFEDCBA9876543210ULL

typedef struct {
    uint64_t gpr1;
    uint64_t gpr2;
    uint64_t simd;
    uint64_t rz_hi;
    uint64_t rz_lo;
} sig_arch_probe_t;

void sig_arch_clobber_regs(void);
void sig_arch_spin_probe(volatile sig_atomic_t *flag, volatile uint32_t *armed,
                         sig_arch_probe_t *out);
int sig_arch_test_xsave_sanitize(void);
