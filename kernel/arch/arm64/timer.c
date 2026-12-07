/**
 * @file     timer.c
 * @brief    arm64 generic timer (CNTP) periodic tick for the scheduler
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_BOOT_0009 */

#include <stdint.h>
#include <kernel/arch.h>
#include "arm64.h"

/* 1 kHz matches the 1 ms TICK_NS accounting period in kernel/core/time.c and
 * the x86-64 LAPIC periodic tick, so sched.c slice accounting and the POSIX
 * clocks advance at the same rate on both architectures. */
#define ARM64_TIMER_HZ 1000ULL

static uint64_t g_timer_interval;
static volatile uint64_t g_timer_ticks;

void arm64_timer_init(void) {
    uint64_t freq;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(freq));
    g_timer_interval = freq / ARM64_TIMER_HZ;
    if (g_timer_interval == 0) {
        g_timer_interval = 1;
    }
    /* CNTP_CTL_EL0 = 0 disables the timer while CVAL is programmed. */
    __asm__ volatile("msr cntp_ctl_el0, xzr");
    __asm__ volatile("msr cntp_cval_el0, %0"
                     :
                     : "r"(arm64_counter() + g_timer_interval)
                     : "memory");
    __asm__ volatile("msr cntp_ctl_el0, %0" : : "r"(1ULL) : "memory");
    arm64_gic_enable_irq(ARM64_GIC_PPI_CNTP);
}

void arm64_timer_tick(void) {
    /* Re-arm the down-counter before the EOI drops the level-triggered line.
     * CNTP and CVAL are banked, so every core re-arms its own timer. */
    __asm__ volatile("msr cntp_cval_el0, %0"
                     :
                     : "r"(arm64_counter() + g_timer_interval)
                     : "memory");
    /* Only the BSP advances the global 1 ms tick count and refreshes the PM
     * watchdog, matching the x86-64 LAPIC tick dispatch. */
    if (arch_cpu_index() != 0u) {
        return;
    }
    g_timer_ticks++;
    /* Refresh the PM watchdog once per second; the 15 s window catches total
     * hangs while the periodic kick keeps live boots safe. */
    if ((g_timer_ticks % 1000ULL) == 0) {
        arm64_watchdog_kick(15);
    }
}

uint64_t arm64_timer_ticks(void) {
    return g_timer_ticks;
}
