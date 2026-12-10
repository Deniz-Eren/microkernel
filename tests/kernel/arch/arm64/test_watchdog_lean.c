/**
 * @file     test_watchdog_lean.c
 * @brief    Ring 0 QEMU replay of Lean 4 WatchdogModel MemEvent traces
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

static int arm64_replay_mem_events(const arm64_mem_event_t *events,
                                   uint32_t count) {
    for (uint32_t i = 0; i < count; i++) {
        const arm64_mem_event_t *ev = &events[i];
        switch (ev->kind) {
        case ARM64_MEM_EVENT_READ: {
            uint32_t actual = arm64_mmio_r32(ev->addr);
            if (actual != ev->val) {
                printk("!!! kernel exception Lean MemEvent read mismatch "
                       "addr=0x%llx got=0x%x want=0x%x\n",
                       (unsigned long long)ev->addr, actual, ev->val);
                return -1;
            }
            break;
        }
        case ARM64_MEM_EVENT_WRITE:
            arm64_mmio_w32(ev->addr, ev->val);
            break;
        case ARM64_MEM_EVENT_DSB_SY:
            __asm__ volatile("dsb sy" ::: "memory");
            break;
        case ARM64_MEM_EVENT_DSB_ISHST:
            __asm__ volatile("dsb ishst" ::: "memory");
            break;
        case ARM64_MEM_EVENT_ISB:
            __asm__ volatile("isb" ::: "memory");
            break;
        default:
            printk("!!! kernel exception unknown Lean MemEvent kind=%u\n",
                   (unsigned)ev->kind);
            return -1;
        }
    }
    return 0;
}

/* Replay concrete List Common.MemEvent traces exported by WatchdogModel.kick
 * directly on BCM2711 PM MMIO hardware in QEMU -M raspi4b and check identical
 * register readbacks. */
void arm64_watchdog_lean_replay_test(void) {
    const uint64_t pm_rstc = 0xFE10001CUL;
    const uint64_t pm_wdog = 0xFE100024UL;

    for (uint32_t i = 0; i < ARM64_WATCHDOG_VECTOR_COUNT; i++) {
        const arm64_watchdog_vector_t *v = &g_arm64_watchdog_vectors[i];
        if (v->trace_len == 0u ||
            v->trace_offset > ARM64_WATCHDOG_LEAN_TRACE_COUNT ||
            v->trace_len > ARM64_WATCHDOG_LEAN_TRACE_COUNT - v->trace_offset) {
            printk("!!! kernel exception Lean trace bounds vector %u\n", i);
            arch_cpu_halt();
        }
        uint32_t rstc_before = arm64_mmio_r32(pm_rstc);
        if (rstc_before != ARM64_WATCHDOG_LEAN_INIT_RSTC) {
            printk("!!! kernel exception Lean trace init rstc=0x%x want=0x%x\n",
                   rstc_before, ARM64_WATCHDOG_LEAN_INIT_RSTC);
            arch_cpu_halt();
        }
        if (arm64_replay_mem_events(
                &g_arm64_watchdog_lean_trace[v->trace_offset], v->trace_len) !=
            0) {
            arch_cpu_halt();
        }
        uint32_t wdog_after = arm64_mmio_r32(pm_wdog);
        uint32_t rstc_after = arm64_mmio_r32(pm_rstc);
        if ((rstc_after & 0x30u) != v->expected_rstc_wrcfg ||
            (rstc_after & 0x00FFFFCFu) != (rstc_before & 0x00FFFFCFu) ||
            wdog_after == 0u || wdog_after > v->expected_wdog_max ||
            wdog_after + 0x1000u < v->expected_wdog_max) {
            printk("!!! kernel exception Lean watchdog replay %u failed "
                   "(sec=%u wdog=0x%x exp=0x%x rstc=0x%x)\n",
                   i, v->seconds, wdog_after, v->expected_wdog_max, rstc_after);
            arch_cpu_halt();
        }
    }
    printk("[OK] arm64 PM watchdog Lean MemEvent trace replay verified "
           "(%u cases)\n",
           ARM64_WATCHDOG_VECTOR_COUNT);
}
