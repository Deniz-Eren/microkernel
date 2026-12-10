/**
 * @file     arm64_test.h
 * @brief    arm64-only prototypes for Ring 0 kernel-test.elf verification
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: VER_BOOT_0014 */

/* BCM2711 PM MMIO watchdog verification suites linked strictly into
 * build/arm64/kernel-test.elf (never into production kernel.elf). */
void arm64_watchdog_self_test(void);
void arm64_watchdog_lean_replay_test(void);
