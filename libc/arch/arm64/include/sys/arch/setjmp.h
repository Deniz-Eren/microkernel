/**
 * @file     setjmp.h
 * @brief    AArch64 (AAPCS64) jmp_buf sizing and sigjmp_buf layout constants
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_LIBC_0006 */

/* AAPCS64 callee-saved state that setjmp must preserve: x19..x28, x29 (FP), x30
 * (LR), SP, and d8..d15 fill 21 64-bit slots; one slot pads the buffer to
 * 16-byte multiple size (22 x 8 = 176 bytes). */
#define ARCH_JMP_BUF_LEN 22

/* sigjmp_buf fields after the jmp_buf: int savemask, unsigned int sigmask. */
#define ARCH_SIGJMP_SAVEMASK_OFF 176
#define ARCH_SIGJMP_SIGMASK_OFF 180
