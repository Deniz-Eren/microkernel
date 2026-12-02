/**
 * @file     bringup.c
 * @brief    arm64 bring-up hooks for portable core modules not yet compiled
 *
 * @details  The arm64 scheduler task links kernel/core/sched.c, time.c, and
 * entropy.c before the IPC, signal, syscall, and VMM ports join the build.
 * The hooks here keep those modules linking and behave safely on the
 * single-CPU bring-up build. Later port tasks remove them one for one:
 *   copy_from_user/copy_to_user : page-walk copies through the HHDM; the
 *                                 portable kernel/core/syscall.c replaces
 *                                 them with the EL0 port.
 *   copy_from/to_user_pml4      : cross-address-space page-walk copies; the
 *                                 portable kernel/core/syscall.c replaces
 *                                 them with the EL0 port.
 *   vmm_tlb_shootdown           : single-CPU no-op with the same contract as
 *                                 the portable kernel/core/vmm.c hook.
 *   signal_notify_child_locked  : no-op; kernel/core/signal.c joins with
 *                                 the signal port.
 *   signal_post_to_proc         : no-op; kernel/core/signal.c joins with
 *                                 the signal port.
 *   proc_close_fds              : no-op; kernel/core/proc.c joins with the
 *                                 process port.
 *   proc_user_stack_alloc       : returns 0; kernel/core/proc.c joins with
 *                                 the process port.
 *   cov_dump_proc               : no-op; the non-coverage branch of
 *                                 kernel/core/cov.c joins with the userland
 *                                 build switch.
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
#include <kernel/ipc.h>
#include <kernel/sched.h>
#include <kernel/signal.h>
#include <kernel/string.h>
#include <kernel/uaccess.h>
#include <kernel/vmm.h>
#include <sys/errno.h>
#include "arm64.h"

/* Copy between an ARBITRARY user address space and the kernel through the
 * higher-half direct map. Each page is translated in the given TTBR0 root and
 * permission-checked; user VAs are never dereferenced directly. User ranges
 * must stay inside the lower half: an overflow or a kernel-range pointer
 * fails with -EFAULT before the walk starts. */
static long copy_user_page_walk(uint64_t root, void *kbuf, uint64_t uaddr,
                                size_t n, int to_user) {
    size_t done = 0;
    if (n != 0 &&
        (uaddr > UINT64_MAX - (uint64_t)n || ((uaddr + n - 1) >> 48) != 0)) {
        return -EFAULT;
    }
    while (done < n) {
        uint64_t page = (uaddr + done) & ~0xFFFULL;
        uint64_t desc = vmm_get_pte_to(root, page);
        if ((desc & ARM64_DESC_VALID) == 0) {
            return -EFAULT;
        }
        uint32_t ap =
            (uint32_t)((desc & ARM64_DESC_AP_MASK) >> ARM64_DESC_AP_SHIFT);
        /* EL0 reads AP_RW_ALL (0b01) and AP_RO_ALL (0b11); EL1-only ranges
         * (AP[0] clear) stay inaccessible to user pointers. */
        if ((ap & 1u) == 0u) {
            return -EFAULT;
        }
        if (to_user && ap != 1u) {
            /* Writes need AP_RW_ALL; copy-on-write resolves first. */
            if ((desc & ARM64_DESC_SW_COW) == 0 ||
                vmm_resolve_cow_to(root, page) != 0) {
                return -EFAULT; /* read-only target page */
            }
            desc = vmm_get_pte_to(root, page);
        }
        uint64_t phys = desc & ARM64_DESC_ADDR_MASK;
        size_t off = (uaddr + done) & 0xFFF;
        size_t chunk = 4096 - off;
        if (chunk > n - done) {
            chunk = n - done;
        }
        if (to_user) {
            memcpy((uint8_t *)phys_to_virt(phys) + off,
                   (const uint8_t *)kbuf + done, chunk);
        } else {
            memcpy((uint8_t *)kbuf + done,
                   (const uint8_t *)phys_to_virt(phys) + off, chunk);
        }
        done += chunk;
    }
    return (long)n;
}

long copy_from_user(void *kdst, uint64_t usrc, size_t n) {
    return copy_user_page_walk(vmm_get_cr3(), kdst, usrc, n, 0);
}

long copy_to_user(uint64_t udst, const void *ksrc, size_t n) {
    return copy_user_page_walk(vmm_get_cr3(), (void *)ksrc, udst, n, 1);
}

long copy_from_user_pml4(uint64_t root, void *kdst, uint64_t usrc, size_t n) {
    return copy_user_page_walk(root, kdst, usrc, n, 0);
}

long copy_to_user_pml4(uint64_t root, uint64_t udst, const void *ksrc,
                       size_t n) {
    return copy_user_page_walk(root, (void *)ksrc, udst, n, 1);
}

void vmm_tlb_shootdown(uint64_t pml4_phys, uint64_t vaddr) {
    /* Single-CPU contract of the portable hook: with one CPU online no peer
     * needs a shootdown, and every vmm_set_cr3 flushes the local TLB. */
    (void)pml4_phys;
    (void)vaddr;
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

void proc_close_fds(pcb_t *p, int cloexec_only) {
    (void)p;
    (void)cloexec_only; /* per-process FD tables join with the process port */
}

uint64_t proc_user_stack_alloc(pcb_t *p) {
    (void)p;
    return 0; /* user stacks join with the process port */
}

void cov_dump_proc(struct pcb *p) {
    (void)p; /* coverage dumps join with the userland build switch */
}
