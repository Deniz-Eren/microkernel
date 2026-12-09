/**
 * @file     vmm.c
 * @brief    Portable virtual memory syscalls, mmap VA allocator, and DMA maps
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <kernel/vmm.h>
#include <kernel/pmm.h>
#include <kernel/sched.h>
#include <kernel/spinlock.h>
#include <kernel/string.h>
#include <kernel/uaccess.h>
#include <stddef.h>
#include <sys/errno.h>
#include <sys/intr.h>
#include <sys/mman.h>
#include <sys/vm.h>

/* need:: COMP_MEM_0002 COMP_IPC_0015 COMP_PROC_0008 */

#define PAGE_SIZE 4096ULL
#define USER_VA_MIN 0x400000ULL
#define USER_MMAP_BASE 0x20000000ULL
#define USER_MMAP_LIMIT 0x50000000ULL
#define VM_MAX_PAGES 16384ULL /* 64 MiB cap per single VMMap */

static spinlock_t g_vm_alloc_lock = SPINLOCK_INIT;

static int range_is_unmapped(uint64_t pml4_phys, uint64_t base,
                             uint64_t npages) {
    for (uint64_t i = 0; i < npages; i++) {
        if (vmm_get_flags_to(pml4_phys, base + i * PAGE_SIZE) & VMM_PRESENT) {
            return 0;
        }
    }
    return 1;
}

static uint64_t alloc_mmap_va_locked(uint64_t pml4_phys, uint64_t *next_va,
                                     uint64_t npages) {
    uint64_t bytes = npages * PAGE_SIZE;
    if (*next_va < USER_MMAP_BASE || *next_va >= USER_MMAP_LIMIT) {
        *next_va = USER_MMAP_BASE;
    }
    uint64_t start = *next_va;
    for (int pass = 0; pass < 2; pass++) {
        uint64_t va = (pass == 0) ? start : USER_MMAP_BASE;
        uint64_t end = (pass == 0) ? USER_MMAP_LIMIT : start;
        while (va + bytes <= end) {
            if (range_is_unmapped(pml4_phys, va, npages)) {
                *next_va = va + bytes;
                return va;
            }
            va += PAGE_SIZE;
        }
    }
    return 0;
}

uint64_t vmm_alloc_mmap_va(uint64_t pml4_phys, uint64_t *next_va,
                           uint64_t npages) {
    uint64_t lf = spin_lock_irqsave(&g_vm_alloc_lock);
    uint64_t va = alloc_mmap_va_locked(pml4_phys, next_va, npages);
    spin_unlock_irqrestore(&g_vm_alloc_lock, lf);
    return va;
}

uint64_t vmm_prot_to_pte_flags(uint64_t prot) {
    uint64_t flags = VMM_PRESENT;
    if (prot != VM_PROT_NONE) {
        flags |= VMM_USER;
    }
    if (prot & VM_PROT_WRITE) {
        flags |= VMM_WRITE;
    }
    if (!(prot & VM_PROT_EXEC)) {
        flags |= VMM_NX;
    }
    return flags;
}

static void unmap_range_and_free(uint64_t pml4_phys, uint64_t va,
                                 uint64_t npages) {
    uint64_t batch[64];
    uint64_t i = 0;
    while (i < npages) {
        size_t nfreed = 0u;
        int unmapped = 0;
        uint64_t lf = spin_lock_irqsave(&g_vm_alloc_lock);
        while (i < npages && nfreed < 64u) {
            uint64_t page_va = va + i * PAGE_SIZE;
            uint64_t flags = vmm_get_flags_to(pml4_phys, page_va);
            uint64_t old = vmm_unmap_page_to(pml4_phys, page_va);
            if (old) {
                unmapped = 1;
                if ((flags & VMM_DEVICE) == 0ULL) {
                    batch[nfreed++] = old;
                }
            }
            i++;
        }
        spin_unlock_irqrestore(&g_vm_alloc_lock, lf);

        if (unmapped) {
            vmm_tlb_shootdown(pml4_phys, 0ULL);
        }
        for (size_t k = 0; k < nfreed; k++) {
            pmm_free_frame(batch[k]);
        }
    }
}

long sys_vm_map(uint64_t va_hint, uint64_t len, uint64_t prot, uint64_t flags) {
    pcb_t *p = proc_current();
    if (!p) {
        return -EPERM;
    }
    if (len == 0 ||
        (prot & ~(uint64_t)(VM_PROT_READ | VM_PROT_WRITE | VM_PROT_EXEC))) {
        return -EINVAL;
    }
    if ((prot & VM_PROT_WRITE) && (prot & VM_PROT_EXEC)) {
        return -EACCES; /* W^X policy */
    }
    if (flags & ~(uint64_t)(VM_MAP_SHARED | VM_MAP_PRIVATE | VM_MAP_ANON |
                            VM_MAP_FIXED)) {
        return -EINVAL;
    }
    uint64_t npages = (len + PAGE_SIZE - 1) / PAGE_SIZE;
    if (npages == 0 || npages > VM_MAX_PAGES) {
        return -ENOMEM;
    }
    uint64_t bytes = npages * PAGE_SIZE;

    if (va_hint != 0 &&
        ((va_hint & 0xFFFULL) != 0 || va_hint < USER_VA_MIN ||
         va_hint > USER_MMAP_LIMIT || bytes > USER_MMAP_LIMIT - va_hint)) {
        return -EINVAL;
    }

    uint64_t pte_flags = vmm_prot_to_pte_flags(prot);
    if (flags & VM_MAP_SHARED) {
        pte_flags |= VMM_SHARED;
    }
    if (p->mlock_flags & MCL_FUTURE) {
        pte_flags |= VMM_LOCKED;
    }

    if (va_hint != 0 && (flags & VM_MAP_FIXED)) {
        unmap_range_and_free(p->pml4_phys, va_hint, npages);
    }

    uint64_t lf = spin_lock_irqsave(&g_vm_alloc_lock);
    uint64_t base = 0;
    if (va_hint != 0) {
        if ((flags & VM_MAP_FIXED) ||
            range_is_unmapped(p->pml4_phys, va_hint, npages)) {
            base = va_hint;
        }
    }
    if (!base) {
        if (flags & VM_MAP_FIXED) {
            spin_unlock_irqrestore(&g_vm_alloc_lock, lf);
            return -EINVAL;
        }
        base = alloc_mmap_va_locked(p->pml4_phys, &p->next_mmap_va, npages);
        if (!base) {
            spin_unlock_irqrestore(&g_vm_alloc_lock, lf);
            return -ENOMEM;
        }
    }

    for (uint64_t i = 0; i < npages; i++) {
        uint64_t frame = pmm_alloc_frame();
        if (!frame) {
            for (uint64_t j = 0; j < i; j++) {
                uint64_t old =
                    vmm_unmap_page_to(p->pml4_phys, base + j * PAGE_SIZE);
                if (old) {
                    pmm_free_frame(old);
                }
            }
            spin_unlock_irqrestore(&g_vm_alloc_lock, lf);
            return -ENOMEM;
        }
        memset(phys_to_virt(frame), 0, PAGE_SIZE);
        if (vmm_map_page_to(p->pml4_phys, base + i * PAGE_SIZE, frame,
                            pte_flags) != 0) {
            pmm_free_frame(frame);
            for (uint64_t j = 0; j < i; j++) {
                uint64_t old =
                    vmm_unmap_page_to(p->pml4_phys, base + j * PAGE_SIZE);
                if (old) {
                    pmm_free_frame(old);
                }
            }
            spin_unlock_irqrestore(&g_vm_alloc_lock, lf);
            return -ENOMEM;
        }
    }
    spin_unlock_irqrestore(&g_vm_alloc_lock, lf);
    return (long)base;
}

long sys_vm_unmap(uint64_t va, uint64_t len) {
    pcb_t *p = proc_current();
    if (!p) {
        return -EPERM;
    }
    if (len == 0 || (va & 0xFFFULL) != 0 || va < USER_VA_MIN ||
        va > USER_VA_MAX) {
        return -EINVAL;
    }
    uint64_t npages = (len + PAGE_SIZE - 1) / PAGE_SIZE;
    if (npages == 0 || npages > (USER_VA_MAX - va) / PAGE_SIZE) {
        return -EINVAL;
    }
    unmap_range_and_free(p->pml4_phys, va, npages);
    return 0;
}

long sys_vm_protect(uint64_t va, uint64_t len, uint64_t prot) {
    pcb_t *p = proc_current();
    if (!p) {
        return -EPERM;
    }
    if (len == 0 || (va & 0xFFFULL) != 0 || va < USER_VA_MIN ||
        va > USER_VA_MAX) {
        return -EINVAL;
    }
    if (prot & ~(uint64_t)(VM_PROT_READ | VM_PROT_WRITE | VM_PROT_EXEC)) {
        return -EINVAL;
    }
    if ((prot & VM_PROT_WRITE) && (prot & VM_PROT_EXEC)) {
        return -EACCES; /* W^X policy */
    }
    uint64_t npages = (len + PAGE_SIZE - 1) / PAGE_SIZE;
    if (npages == 0 || npages > (USER_VA_MAX - va) / PAGE_SIZE) {
        return -EINVAL;
    }
    uint64_t want_flags = vmm_prot_to_pte_flags(prot);
    int rc = arch_vmm_protect_range(p->pml4_phys, va, npages, want_flags,
                                    (prot & VM_PROT_WRITE) != 0);
    if (rc != 0) {
        return rc;
    }
    vmm_tlb_shootdown(p->pml4_phys, 0ULL);
    return 0;
}

long sys_vm_mlock(uint64_t op, uint64_t a1, uint64_t a2) {
    pcb_t *p = proc_current();
    if (!p) {
        return -EPERM;
    }
    if (op == VM_MLOCK_ALL) {
        if (a1 == 0ULL ||
            (a1 & ~(uint64_t)(MCL_CURRENT | MCL_FUTURE)) != 0ULL) {
            return -EINVAL;
        }
        uint64_t lf = spin_lock_irqsave(&g_vm_alloc_lock);
        p->mlock_flags = (uint32_t)a1;
        if (a1 & MCL_CURRENT) {
            arch_vmm_set_all_user_lock(p->pml4_phys, 1);
        }
        spin_unlock_irqrestore(&g_vm_alloc_lock, lf);
        return 0;
    }
    if (op == VM_MUNLOCK_ALL) {
        uint64_t lf = spin_lock_irqsave(&g_vm_alloc_lock);
        p->mlock_flags = 0u;
        arch_vmm_set_all_user_lock(p->pml4_phys, 0);
        spin_unlock_irqrestore(&g_vm_alloc_lock, lf);
        return 0;
    }
    if (op != VM_MLOCK_RANGE && op != VM_MUNLOCK_RANGE) {
        return -EINVAL;
    }
    if (a2 == 0ULL) {
        return 0;
    }
    if (a1 > USER_VA_MAX || a2 > USER_VA_MAX - a1) {
        return -ENOMEM;
    }
    uint64_t start = a1 & ~0xFFFULL;
    uint64_t end = (a1 + a2 + PAGE_SIZE - 1ULL) & ~0xFFFULL;
    if (start < USER_VA_MIN || end > USER_VA_MAX) {
        return -ENOMEM;
    }
    return arch_vmm_set_range_lock(p->pml4_phys, start, end,
                                   op == VM_MLOCK_RANGE);
}

long sys_vm_map_mmio(uint64_t phys_addr, uint64_t len, uint64_t flags) {
    pcb_t *p = proc_current();
    if (!p || !(p->caps & CAP_SYS_INTR)) {
        return -EPERM;
    }
    if (flags != 0ULL || len == 0ULL || (phys_addr & 0xFFFULL) != 0ULL) {
        return -EINVAL;
    }
    uint64_t npages = (len + PAGE_SIZE - 1ULL) / PAGE_SIZE;
    if (npages == 0ULL || npages > 256ULL) {
        return -EINVAL;
    }
    uint64_t ram_top = pmm_total_bytes();
    if (phys_addr < ram_top) {
        return -EACCES;
    }
    uint64_t pte_flags =
        VMM_PRESENT | VMM_USER | VMM_WRITE | VMM_DEVICE | VMM_NX | VMM_SHARED;
    uint64_t lf = spin_lock_irqsave(&g_vm_alloc_lock);
    uint64_t base =
        alloc_mmap_va_locked(p->pml4_phys, &p->next_mmap_va, npages);
    if (!base) {
        spin_unlock_irqrestore(&g_vm_alloc_lock, lf);
        return -ENOMEM;
    }
    for (uint64_t i = 0; i < npages; i++) {
        if (vmm_map_page_to(p->pml4_phys, base + i * PAGE_SIZE,
                            phys_addr + i * PAGE_SIZE, pte_flags) != 0) {
            for (uint64_t j = 0; j < i; j++) {
                (void)vmm_unmap_page_to(p->pml4_phys, base + j * PAGE_SIZE);
            }
            spin_unlock_irqrestore(&g_vm_alloc_lock, lf);
            return -ENOMEM;
        }
    }
    spin_unlock_irqrestore(&g_vm_alloc_lock, lf);
    return (long)base;
}

long sys_dma_alloc(uint64_t len, uint64_t phys_out_va) {
    pcb_t *p = proc_current();
    if (!p || !(p->caps & CAP_SYS_INTR)) {
        return -EPERM;
    }
    if (len == 0ULL || phys_out_va == 0ULL) {
        return -EINVAL;
    }
    uint64_t npages = (len + PAGE_SIZE - 1ULL) / PAGE_SIZE;
    if (npages == 0ULL || npages > 64ULL) {
        return -EINVAL;
    }
    uint64_t phys_base = 0ULL;
    if (pmm_alloc_contiguous((size_t)npages, &phys_base) != 0) {
        return -ENOMEM;
    }
    memset(phys_to_virt(phys_base), 0, (size_t)(npages * PAGE_SIZE));

    uint64_t pte_flags =
        VMM_PRESENT | VMM_USER | VMM_WRITE | VMM_NX | VMM_LOCKED | VMM_SHARED;
    uint64_t lf = spin_lock_irqsave(&g_vm_alloc_lock);
    uint64_t base =
        alloc_mmap_va_locked(p->pml4_phys, &p->next_mmap_va, npages);
    if (!base) {
        spin_unlock_irqrestore(&g_vm_alloc_lock, lf);
        for (uint64_t i = 0; i < npages; i++) {
            pmm_free_frame(phys_base + i * PAGE_SIZE);
        }
        return -ENOMEM;
    }
    for (uint64_t i = 0; i < npages; i++) {
        if (vmm_map_page_to(p->pml4_phys, base + i * PAGE_SIZE,
                            phys_base + i * PAGE_SIZE, pte_flags) != 0) {
            for (uint64_t j = 0; j < i; j++) {
                uint64_t old =
                    vmm_unmap_page_to(p->pml4_phys, base + j * PAGE_SIZE);
                if (old) {
                    pmm_free_frame(old);
                }
            }
            spin_unlock_irqrestore(&g_vm_alloc_lock, lf);
            for (uint64_t j = i; j < npages; j++) {
                pmm_free_frame(phys_base + j * PAGE_SIZE);
            }
            return -ENOMEM;
        }
    }
    spin_unlock_irqrestore(&g_vm_alloc_lock, lf);

    if (copy_to_user(phys_out_va, &phys_base, sizeof(phys_base)) < 0) {
        unmap_range_and_free(p->pml4_phys, base, npages);
        return -EFAULT;
    }
    return (long)base;
}

long sys_vm_clone_cow(uint64_t dst_pid, uint64_t va, uint64_t len) {
    pcb_t *src = proc_current();
    if (!src) {
        return -EPERM;
    }
    pcb_t *dst = proc_find((uint32_t)dst_pid);
    if (!dst || dst == src || dst->state != PROC_ALIVE) {
        return -ESRCH;
    }
    if (dst->parent_pid != src->pid && src->parent_pid != dst->pid) {
        return -EPERM;
    }

    if (va == 0 && len == 0) {
        return vmm_clone_user_cow(src->pml4_phys, dst->pml4_phys);
    }

    if (len == 0 || (va & 0xFFFULL) != 0 || va < USER_VA_MIN ||
        va > USER_VA_MAX) {
        return -EINVAL;
    }
    uint64_t npages = (len + PAGE_SIZE - 1) / PAGE_SIZE;
    if (npages == 0 || npages > (USER_VA_MAX - va) / PAGE_SIZE) {
        return -EINVAL;
    }
    int rc =
        arch_vmm_clone_cow_range(src->pml4_phys, dst->pml4_phys, va, npages);
    vmm_tlb_shootdown(src->pml4_phys, 0ULL);
    return rc;
}
