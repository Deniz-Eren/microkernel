/**
 * @file     bringup.c
 * @brief    arm64 bring-up hooks for portable core modules not yet compiled
 *
 * @details  The arm64 EL0 task links kernel/core/ustar.c, elf.c, syscall.c,
 * and proc.c before the signal, SHM, IRQ event, VMMap, and coverage ports
 * join the build. The hooks here keep those modules linking and behave
 * safely on the single-CPU bring-up build. Later port tasks remove them one
 * for one:
 *   vmm_tlb_shootdown           : single-CPU no-op with the same contract as
 *                                 the portable kernel/core/vmm.c hook.
 *   vmm_clone_user_cow          : -ENOSYS; kernel/core/vmm.c joins with the
 *                                 VMMap port.
 *   signal_* and sys_sig*       : no-op or -ENOSYS; kernel/core/signal.c
 *                                 joins with the signal port.
 *   sys_intr_* and sys_iopl_set : -ENOSYS; kernel/core/intr.c joins with the
 *                                 IRQ event port.
 *   sys_vm_*                    : -ENOSYS; kernel/core/vmm.c joins with the
 *                                 VMMap port.
 *   sys_shm_* and shm_*         : -ENOSYS or no-op; kernel/core/shm.c joins
 *                                 with the SHM port.
 *   sys_cov_write               : -ENOSYS; the coverage build switch joins
 *                                 with the userland build switch.
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_MEM_0002 COMP_PROC_0002 */

#include <stddef.h>
#include <stdint.h>
#include <kernel/cov.h>
#include <kernel/intr.h>
#include <kernel/ipc.h>
#include <kernel/panic.h>
#include <kernel/sched.h>
#include <kernel/signal.h>
#include <kernel/vmm.h>
#include <sys/errno.h>
#include "arm64.h"

void vmm_tlb_shootdown(uint64_t pml4_phys, uint64_t vaddr) {
    /* Single-CPU contract of the portable hook: with one CPU online no peer
     * needs a shootdown, and every vmm_set_cr3 flushes the local TLB. */
    (void)pml4_phys;
    (void)vaddr;
}

int vmm_clone_user_cow(uint64_t src_pml4, uint64_t dst_pml4) {
    (void)src_pml4;
    (void)dst_pml4;
    return -ENOSYS; /* COW fork joins with the VMMap port */
}

void signal_post_to_proc(uint32_t pid, int sig) {
    (void)pid;
    (void)sig; /* signal delivery joins with the signal port */
}

void signal_notify_child_locked(struct pcb *parent, uint32_t child_pid,
                                uint32_t child_uid) {
    (void)parent;
    (void)child_pid;
    (void)child_uid; /* signal delivery joins with the signal port */
}

void signal_deliver_check(trapframe_t *tf) {
    (void)tf; /* signal delivery joins with the signal port */
}

void sys_sigreturn(trapframe_t *tf) {
    /* Unreachable while sys_sigaction stays -ENOSYS: no handler can be
     * installed, so no trampoline can dispatch here. */
    (void)tf;
    panic("arm64: sys_sigreturn without the signal port");
}

long sys_sigaction(uint64_t sig, uint64_t act_va, uint64_t oact_va,
                   uint64_t restorer) {
    (void)sig;
    (void)act_va;
    (void)oact_va;
    (void)restorer;
    return -ENOSYS;
}

long sys_sigprocmask(uint64_t how, uint64_t set_va, uint64_t oset_va) {
    (void)how;
    (void)set_va;
    (void)oset_va;
    return -ENOSYS;
}

long sys_sigpending(uint64_t set_va) {
    (void)set_va;
    return -ENOSYS;
}

long sys_inject_sig(uint64_t pid, uint64_t tid, uint64_t sig) {
    (void)pid;
    (void)tid;
    (void)sig;
    return -ENOSYS;
}

long sys_kill(int64_t pid, uint64_t sig) {
    (void)pid;
    (void)sig;
    return -ENOSYS;
}

long sys_sigqueue(int64_t pid, uint64_t value_va, uint64_t sig) {
    (void)pid;
    (void)value_va;
    (void)sig;
    return -ENOSYS;
}

long sys_sigtimedwait(uint64_t set_va, uint64_t info_va, uint64_t timeout_va,
                      uint64_t clock_id) {
    (void)set_va;
    (void)info_va;
    (void)timeout_va;
    (void)clock_id;
    return -ENOSYS;
}

long sys_sigsuspend(uint64_t mask_va) {
    (void)mask_va;
    return -ENOSYS;
}

long sys_intr_attach_event(uint64_t irq, uint64_t chanid, uint64_t code,
                           uint64_t value) {
    (void)irq;
    (void)chanid;
    (void)code;
    (void)value;
    return -ENOSYS;
}

long sys_intr_unmask(uint64_t irq) {
    (void)irq;
    return -ENOSYS;
}

long sys_iopl_set(trapframe_t *tf, uint64_t level) {
    (void)tf;
    (void)level;
    return -ENOSYS;
}

long sys_vm_map(uint64_t va_hint, uint64_t len, uint64_t prot, uint64_t flags) {
    (void)va_hint;
    (void)len;
    (void)prot;
    (void)flags;
    return -ENOSYS;
}

long sys_vm_unmap(uint64_t va, uint64_t len) {
    (void)va;
    (void)len;
    return -ENOSYS;
}

long sys_vm_clone_cow(uint64_t dst_pid, uint64_t va, uint64_t len) {
    (void)dst_pid;
    (void)va;
    (void)len;
    return -ENOSYS;
}

long sys_vm_protect(uint64_t va, uint64_t len, uint64_t prot) {
    (void)va;
    (void)len;
    (void)prot;
    return -ENOSYS;
}

long sys_vm_mlock(uint64_t op, uint64_t a1, uint64_t a2) {
    (void)op;
    (void)a1;
    (void)a2;
    return -ENOSYS;
}

long sys_vm_map_mmio(uint64_t phys_addr, uint64_t len, uint64_t flags) {
    (void)phys_addr;
    (void)len;
    (void)flags;
    return -ENOSYS;
}

long sys_dma_alloc(uint64_t len, uint64_t phys_out_va) {
    (void)len;
    (void)phys_out_va;
    return -ENOSYS;
}

long sys_pci_cfg(uint64_t op, uint64_t bdf, uint64_t offset, uint64_t arg) {
    (void)op;
    (void)bdf;
    (void)offset;
    (void)arg;
    return -ENOSYS;
}

long sys_shm_op(uint64_t op, uint64_t a1, uint64_t a2, uint64_t a3) {
    (void)op;
    (void)a1;
    (void)a2;
    (void)a3;
    return -ENOSYS;
}

long sys_shm_map(uint64_t va_hint, uint64_t len, uint64_t prot, uint64_t flags,
                 uint64_t fd, uint64_t off) {
    (void)va_hint;
    (void)len;
    (void)prot;
    (void)flags;
    (void)fd;
    (void)off;
    return -ENOSYS;
}

void shm_acquire_id(uint32_t id) {
    (void)id; /* SHM refcounts join with the SHM port */
}

void shm_release_id(uint32_t id) {
    (void)id; /* SHM refcounts join with the SHM port */
}

uint32_t shm_active_count(void) {
    return 0u; /* SHM objects join with the SHM port */
}

long sys_cov_write(uint64_t op, uint64_t arg) {
    (void)op;
    (void)arg;
    return -ENOSYS;
}

void cov_dump_proc(struct pcb *p) {
    (void)p; /* coverage dumps join with the userland build switch */
}
