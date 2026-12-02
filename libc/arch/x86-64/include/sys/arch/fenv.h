/**
 * @file     fenv.h
 * @brief    x86-64 MXCSR and x87 floating-point environment types and flags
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
    uint32_t __mxcsr;
    uint16_t __x87_cw;
    uint16_t __x87_sw;
} fenv_t;

/* Exception status flag bitmasks (aligned with x86-64 MXCSR/x87 status). */
#define FE_INVALID 0x0001
#define FE_DIVBYZERO 0x0004
#define FE_OVERFLOW 0x0008
#define FE_UNDERFLOW 0x0010
#define FE_INEXACT 0x0020
#define FE_ALL_EXCEPT                                                          \
    (FE_INVALID | FE_DIVBYZERO | FE_OVERFLOW | FE_UNDERFLOW | FE_INEXACT)

/* Rounding direction modes (aligned with x86-64 MXCSR bits 14:13). */
#define FE_TONEAREST 0x0000
#define FE_DOWNWARD 0x2000
#define FE_UPWARD 0x4000
#define FE_TOWARDZERO 0x6000
