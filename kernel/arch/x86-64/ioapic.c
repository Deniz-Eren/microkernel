/**
 * @file     ioapic.c
 * @brief    x86-64 IOAPIC interrupt controller HAL and IOPL trapframe control
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include "ioapic.h"
#include "acpi.h"
#include <kernel/arch.h>
#include <kernel/printk.h>
#include <kernel/trapframe.h>
#include <kernel/vmm.h>

/* need:: COMP_IPC_0003 COMP_IPC_0015 COMP_PROC_0008 */

#define IOAPIC_PHYS_BASE 0xFEC00000ULL
#define IOAPIC_VA 0xFFFFFFFF90001000ULL
#define IOAPIC_REGSEL 0x00u
#define IOAPIC_IOWIN 0x10u
#define IOAPIC_REG_VER 0x01u
#define IOAPIC_REDTBL_BASE 0x10u
#define IOAPIC_POLARITY_LOW (1u << 13)
#define IOAPIC_TRIGGER_LEVEL (1u << 15)
#define IOAPIC_MASK_BIT (1u << 16)

#define IRQ_VECTOR_BASE 0x20u
#define IOAPIC_MAX_IRQS 24u

static volatile uint32_t *g_ioapic;
static uint32_t g_ioapic_max_irq;
static uint32_t g_bsp_lapic_id;

static uint32_t ioapic_read_locked(uint32_t reg) {
    g_ioapic[IOAPIC_REGSEL / 4u] = reg;
    return g_ioapic[IOAPIC_IOWIN / 4u];
}

static void ioapic_write_locked(uint32_t reg, uint32_t val) {
    g_ioapic[IOAPIC_REGSEL / 4u] = reg;
    g_ioapic[IOAPIC_IOWIN / 4u] = val;
}

static void ioapic_set_entry_locked(uint32_t irq, uint32_t vector, int masked) {
    if (!g_ioapic || irq >= g_ioapic_max_irq) {
        return;
    }
    uint32_t lo = vector & 0xFFu;
    uint16_t iso_flags = acpi_gsi_flags(irq);
    if ((iso_flags & 0x03u) == 0x03u || (iso_flags == 0u && irq >= 16u)) {
        lo |= IOAPIC_POLARITY_LOW;
    }
    if (((iso_flags >> 2) & 0x03u) == 0x03u ||
        (iso_flags == 0u && irq >= 16u)) {
        lo |= IOAPIC_TRIGGER_LEVEL;
    }
    if (masked) {
        lo |= IOAPIC_MASK_BIT;
    }
    uint32_t hi = (g_bsp_lapic_id & 0xFFu) << 24;
    ioapic_write_locked(IOAPIC_REDTBL_BASE + 2u * irq + 1u, hi);
    ioapic_write_locked(IOAPIC_REDTBL_BASE + 2u * irq, lo);
}

void ioapic_init(void) {
    uint64_t ioapic_phys = acpi_info()->ioapic_phys;
    if (ioapic_phys == 0ULL) {
        ioapic_phys = IOAPIC_PHYS_BASE;
    }
    vmm_map_page(IOAPIC_VA, ioapic_phys,
                 VMM_PRESENT | VMM_WRITE | VMM_PCD | VMM_NX);
    g_ioapic = (volatile uint32_t *)IOAPIC_VA;
    uint32_t ver = ioapic_read_locked(IOAPIC_REG_VER);
    uint32_t pins = ((ver >> 16) & 0xFFu) + 1u;
    if (pins > IOAPIC_MAX_IRQS) {
        pins = IOAPIC_MAX_IRQS;
    }
    g_ioapic_max_irq = pins;
    g_bsp_lapic_id = arch_bsp_cpu_id();

    /* Mask all IOAPIC lines until a privileged Ring 3 driver attaches them. */
    for (uint32_t i = 0; i < g_ioapic_max_irq; i++) {
        ioapic_set_entry_locked(i, IRQ_VECTOR_BASE + i, 1);
    }
    printk("[ioapic] mapped @ %llx, %u redirection entries (bsp id=%u)\n",
           (unsigned long long)ioapic_phys, g_ioapic_max_irq, g_bsp_lapic_id);
}

uint32_t arch_irq_max(void) {
    return g_ioapic_max_irq;
}

int arch_irq_vector_to_line(uint64_t vec, uint32_t *irq_out) {
    if (vec <= IRQ_VECTOR_BASE || vec >= IRQ_VECTOR_BASE + g_ioapic_max_irq) {
        return 0;
    }
    *irq_out = (uint32_t)(vec - IRQ_VECTOR_BASE);
    return 1;
}

void arch_irq_attach_line(uint32_t irq) {
    ioapic_set_entry_locked(irq, IRQ_VECTOR_BASE + irq, 0);
}

void arch_irq_mask_line(uint32_t irq) {
    if (!g_ioapic || irq >= g_ioapic_max_irq) {
        return;
    }
    uint32_t reg = IOAPIC_REDTBL_BASE + 2u * irq;
    ioapic_write_locked(reg, ioapic_read_locked(reg) | IOAPIC_MASK_BIT);
}

void arch_irq_unmask_line(uint32_t irq) {
    if (!g_ioapic || irq >= g_ioapic_max_irq) {
        return;
    }
    uint32_t reg = IOAPIC_REDTBL_BASE + 2u * irq;
    ioapic_write_locked(reg, ioapic_read_locked(reg) & ~IOAPIC_MASK_BIT);
}

void arch_trapframe_set_iopl(trapframe_t *tf, uint64_t level) {
    tf->rflags = (tf->rflags & ~(3ULL << 12)) | ((level & 3ULL) << 12);
}
