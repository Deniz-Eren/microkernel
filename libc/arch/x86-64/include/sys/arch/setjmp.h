/**
 * @file     setjmp.h
 * @brief    x86-64 System V jmp_buf sizing and sigjmp_buf layout constants
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_LIBC_0006 */

/* jmp_buf slots (8 x 8 bytes = 64 bytes): rbx, rbp, r12, r13, r14, r15, rsp,
 * rip. */
#define ARCH_JMP_BUF_LEN 8

/* sigjmp_buf fields after the jmp_buf: int savemask, unsigned int sigmask. */
#define ARCH_SIGJMP_SAVEMASK_OFF 64
#define ARCH_SIGJMP_SIGMASK_OFF 68
