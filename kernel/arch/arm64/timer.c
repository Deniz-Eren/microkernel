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
#include "arm64.h"

#define ARM64_TIMER_HZ 10ULL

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
    g_timer_ticks++;
    /* Re-arm the down-counter before the EOI drops the level-triggered line.
     */
    __asm__ volatile("msr cntp_cval_el0, %0"
                     :
                     : "r"(arm64_counter() + g_timer_interval)
                     : "memory");
}

uint64_t arm64_timer_ticks(void) {
    return g_timer_ticks;
}
