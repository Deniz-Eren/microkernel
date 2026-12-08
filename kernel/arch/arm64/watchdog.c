/**
 * @file     watchdog.c
 * @brief    BCM2711 PM hardware watchdog helpers for the arm64 boot path
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_BOOT_0011 */

#include <stdint.h>
#include "arm64.h"

/* BCM2711 PM watchdog register block (bus address 0x7E100000 maps to
 * 0xFE100000). The boot page tables keep this window as Device-nGnRnE once the
 * MMU is active, so kicks never stall in write buffers or caches. */
#define PM_BASE 0xFE100000UL
#define PM_RSTC (PM_BASE + 0x01C) /* reset control */
#define PM_WDOG (PM_BASE + 0x024) /* watchdog counter */

#define PM_PASSWORD 0x5A000000UL       /* upper-byte write key */
#define PM_RSTC_WRCFG_CLR 0xFFFFFFCFUL /* clear the reset-config field */
#define PM_RSTC_WRCFG_FULL_RESET (1UL << 5)
#define PM_WDOG_TICKS_PER_SEC 65536UL
#define PM_WDOG_MAX_TICKS 0xFFFFFUL /* 20-bit terminal count (~15.99 s) */
#define PM_WDOG_MAX_SECONDS (PM_WDOG_MAX_TICKS / PM_WDOG_TICKS_PER_SEC)

void arm64_watchdog_kick(uint32_t seconds) {
    /* need:: SWR_BOOT_0012 */
    uint64_t ticks = (uint64_t)seconds * PM_WDOG_TICKS_PER_SEC;
    if (seconds == 0 || ticks > PM_WDOG_MAX_TICKS) {
        /* A zero or oversized request takes the maximum safe window. */
        ticks = PM_WDOG_MAX_TICKS;
    }
    /* need:: SWR_BOOT_0013 SWR_BOOT_0014 SWR_BOOT_0015 */
    arm64_mmio_w32(PM_WDOG, (uint32_t)(PM_PASSWORD | ticks));
    uint32_t rstc = arm64_mmio_r32(PM_RSTC);
    arm64_mmio_w32(PM_RSTC, (uint32_t)PM_PASSWORD | (rstc & PM_RSTC_WRCFG_CLR) |
                                PM_RSTC_WRCFG_FULL_RESET);
    __asm__ volatile("dsb sy" ::: "memory");
}

void arm64_watchdog_reboot_now(void) {
    /* need:: SWR_BOOT_0013 SWR_BOOT_0015 */
    /* A two-tick window resets the SoC almost immediately. */
    arm64_mmio_w32(PM_WDOG, (uint32_t)(PM_PASSWORD | 2));
    arm64_mmio_w32(PM_RSTC, (uint32_t)(PM_PASSWORD | PM_RSTC_WRCFG_FULL_RESET));
    __asm__ volatile("dsb sy" ::: "memory");
    for (;;) {
        __asm__ volatile("wfi");
    }
}
