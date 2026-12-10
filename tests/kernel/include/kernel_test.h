/**
 * @file     kernel_test.h
 * @brief    Shared prototypes for Ring 0 kernel-test.elf verification suites
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: VER_MEM_0001 VER_MEM_0005 */

/* Ring 0 verification suites linked strictly into kernel-test.elf (never into
 * production kernel.elf). */
void arch_wx_self_test(void);
