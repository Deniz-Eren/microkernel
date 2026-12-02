/**
 * @file     intr.c
 * @brief    Portable SMP-safe IRQ-to-IPC pulse dispatch, IOPL, and PCI config
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <kernel/arch.h>
#include <kernel/intr.h>
#include <kernel/ipc.h>
#include <kernel/sched.h>
#include <kernel/spinlock.h>
#include <kernel/uaccess.h>
#include <sys/errno.h>
#include <sys/intr.h>
#include "channel.h"

/* need:: COMP_IPC_0003 COMP_IPC_0015 COMP_PROC_0008 */

#define MAX_IRQS 256u

typedef struct {
    int attached;
    uint32_t owner_pid;
    int chanid;
    uint32_t pulse_code;
    uint32_t pulse_val;
    chan_msg_t pulse_node; /* pre-allocated: IRQ context never calls kmalloc */
} irq_slot_t;

static spinlock_t g_intr_lock = SPINLOCK_INIT;
static irq_slot_t g_irq_slots[MAX_IRQS];

static uint32_t irq_limit(void) {
    uint32_t max_irq = arch_irq_max();
    return max_irq > MAX_IRQS ? MAX_IRQS : max_irq;
}

int intr_dispatch_irq(uint64_t vec) {
    uint32_t irq = 0u;
    if (!arch_irq_vector_to_line(vec, &irq) || irq >= irq_limit()) {
        return 0;
    }
    uint64_t flags = spin_lock_irqsave(&g_intr_lock);
    irq_slot_t *slot = &g_irq_slots[irq];
    if (!slot->attached) {
        spin_unlock_irqrestore(&g_intr_lock, flags);
        return 0;
    }
    int chanid = slot->chanid;
    uint32_t code = slot->pulse_code;
    uint32_t val = slot->pulse_val;
    chan_msg_t *node = &slot->pulse_node;
    arch_irq_mask_line(irq);
    spin_unlock_irqrestore(&g_intr_lock, flags);

    arch_irq_eoi();
    ipc_deliver_irq_pulse(chanid, node, code, val);
    return 1;
}

long sys_intr_attach_event(uint64_t irq, uint64_t chanid, uint64_t code,
                           uint64_t value) {
    pcb_t *p = proc_current();
    if (!p) {
        return -EPERM;
    }
    if (!(p->caps & CAP_SYS_INTR)) {
        return -EPERM;
    }
    if (irq == 0 || irq >= irq_limit()) {
        return -EINVAL;
    }
    channel_t *ch = channel_get((int)chanid);
    if (!ch || ch->owner_pid != p->pid) {
        return -ESRCH;
    }

    uint64_t flags = spin_lock_irqsave(&g_intr_lock);
    irq_slot_t *slot = &g_irq_slots[irq];
    if (slot->attached && slot->owner_pid != p->pid) {
        spin_unlock_irqrestore(&g_intr_lock, flags);
        return -EBUSY;
    }
    slot->attached = 1;
    slot->owner_pid = p->pid;
    slot->chanid = (int)chanid;
    slot->pulse_code = (uint32_t)code;
    slot->pulse_val = (uint32_t)value;
    slot->pulse_node.is_static = 1;
    slot->pulse_node.in_use = 0;

    arch_irq_attach_line((uint32_t)irq);
    spin_unlock_irqrestore(&g_intr_lock, flags);
    return 0;
}

long sys_intr_unmask(uint64_t irq) {
    pcb_t *p = proc_current();
    if (!p || !(p->caps & CAP_SYS_INTR)) {
        return -EPERM;
    }
    if (irq == 0 || irq >= irq_limit()) {
        return -EINVAL;
    }
    uint64_t flags = spin_lock_irqsave(&g_intr_lock);
    irq_slot_t *slot = &g_irq_slots[irq];
    if (!slot->attached || slot->owner_pid != p->pid) {
        spin_unlock_irqrestore(&g_intr_lock, flags);
        return -EPERM;
    }
    arch_irq_unmask_line((uint32_t)irq);
    spin_unlock_irqrestore(&g_intr_lock, flags);
    return 0;
}

long sys_iopl_set(trapframe_t *tf, uint64_t level) {
    pcb_t *p = proc_current();
    tcb_t *t = sched_current();
    if (!p || !t) {
        return -EPERM;
    }
    if (level != 0 && level != 3) {
        return -EINVAL;
    }
    if (level == 3 && !(p->caps & CAP_SYS_INTR)) {
        return -EPERM;
    }
    t->iopl = (uint8_t)level;
    arch_trapframe_set_iopl(tf, level);
    return 0;
}

long sys_pci_cfg(uint64_t op, uint64_t bdf, uint64_t offset, uint64_t arg) {
    pcb_t *p = proc_current();
    if (!p || !(p->caps & CAP_SYS_INTR)) {
        return -EPERM;
    }
    if (bdf > 0xFFFFULL || offset >= 256ULL || (offset & 3ULL) != 0ULL) {
        return -EINVAL;
    }
    uint8_t bus = (uint8_t)((bdf >> 8) & 0xFFu);
    uint8_t slot = (uint8_t)((bdf >> 3) & 0x1Fu);
    uint8_t func = (uint8_t)(bdf & 0x7u);
    uint8_t off = (uint8_t)offset;

    if (op == PCI_CFG_OP_READ32) {
        if (arg == 0ULL) {
            return -EINVAL;
        }
        uint64_t flags = spin_lock_irqsave(&g_intr_lock);
        uint32_t v = arch_pci_cfg_read32(bus, slot, func, off);
        spin_unlock_irqrestore(&g_intr_lock, flags);
        if (copy_to_user(arg, &v, sizeof(v)) < 0) {
            return -EFAULT;
        }
        return 0;
    }
    if (op == PCI_CFG_OP_WRITE32) {
        uint64_t flags = spin_lock_irqsave(&g_intr_lock);
        arch_pci_cfg_write32(bus, slot, func, off, (uint32_t)arg);
        spin_unlock_irqrestore(&g_intr_lock, flags);
        return 0;
    }
    return -EINVAL;
}
