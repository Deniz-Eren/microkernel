/**
 * @file     fenv.h
 * @brief    AArch64 FPCR/FPSR floating-point environment types and flags
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_LIBC_0007 */

typedef uint32_t fexcept_t;

typedef struct {
    uint32_t __fpcr;
    uint32_t __fpsr;
} fenv_t;

/* Exception status flag bitmasks (aligned with FPSR cumulative flag bits
 * IOC[0], DZC[1], OFC[2], UFC[3], IXC[4]; ARM_ARM D19.2.28). */
#define FE_INVALID 0x0001
#define FE_DIVBYZERO 0x0002
#define FE_OVERFLOW 0x0004
#define FE_UNDERFLOW 0x0008
#define FE_INEXACT 0x0010
#define FE_ALL_EXCEPT                                                          \
    (FE_INVALID | FE_DIVBYZERO | FE_OVERFLOW | FE_UNDERFLOW | FE_INEXACT)

/* Rounding direction modes (aligned with FPCR RMode bits [23:22]: 00=RN, 01=RP,
 * 10=RM, 11=RZ; ARM_ARM D19.2.27). */
#define FE_TONEAREST 0x000000u
#define FE_UPWARD 0x400000u
#define FE_DOWNWARD 0x800000u
#define FE_TOWARDZERO 0xC00000u
