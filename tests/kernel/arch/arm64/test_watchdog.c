/**
 * @file     test_watchdog.c
 * @brief    Ring 0 QEMU differential check of unmodified arm64 watchdog.c
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: VER_BOOT_0014 */

#include <stdint.h>
#include "arm64.h"
#include "arm64_test.h"
#include <kernel/arch.h>
#include <kernel/printk.h>
#include <kernel/arch/arm64/watchdog_vectors.h>

/* Verify unmodified arm64_watchdog_kick() from kernel_objs against
 * Lean-generated differential vectors directly on BCM2711 PM MMIO registers
 * (0xFE10001C / 0xFE100024). */
void arm64_watchdog_self_test(void) {
    const uint64_t pm_rstc = 0xFE10001CUL;
    const uint64_t pm_wdog = 0xFE100024UL;
    for (uint32_t i = 0; i < ARM64_WATCHDOG_VECTOR_COUNT; i++) {
        const arm64_watchdog_vector_t *v = &g_arm64_watchdog_vectors[i];
        uint32_t rstc_before = arm64_mmio_r32(pm_rstc);
        arm64_watchdog_kick(v->seconds);
        uint32_t wdog_after = arm64_mmio_r32(pm_wdog);
        uint32_t rstc_after = arm64_mmio_r32(pm_rstc);
        if ((rstc_after & 0x30u) != v->expected_rstc_wrcfg ||
            (rstc_after & 0x00FFFFCFu) != (rstc_before & 0x00FFFFCFu) ||
            wdog_after == 0u || wdog_after > v->expected_wdog_max ||
            wdog_after + 0x1000u < v->expected_wdog_max) {
            printk("!!! kernel exception watchdog vector %u failed "
                   "(sec=%u wdog=0x%x exp=0x%x rstc=0x%x)\n",
                   i, v->seconds, wdog_after, v->expected_wdog_max, rstc_after);
            arch_cpu_halt();
        }
    }
    printk("[OK] arm64 PM watchdog Lean differential vectors verified "
           "(%u cases)\n",
           ARM64_WATCHDOG_VECTOR_COUNT);
}
