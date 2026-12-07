/**
 * @file     vmm.c
 * @brief    arm64 VMSAv8-64 VMM HAL with 4 KiB granule page tables
 *
 * @details  The kernel runs in the TTBR1_EL1 higher half, the higher-half
 * direct map exposes all RAM, and user spaces live in TTBR0_EL1 below
 * 0x0000FFFFFFFFFFFF. Kernel pages are writable and non-executable or
 * read-only and executable (W^X through PXN, UXN, and AP). The shared device
 * window is Device-nGnRnE. Copy-on-write faults resolve through ESR_EL1 and
 * FAR_EL1 data-abort dispatch.
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_MEM_0006 COMP_MEM_0007 COMP_MEM_0008 */

#include "arm64.h"

#include <kernel/kheap.h>
#include <kernel/panic.h>
#include <kernel/pmm.h>
#include <kernel/printk.h>
#include <kernel/smp.h>
#include <kernel/spinlock.h>
#include <kernel/string.h>
#include <kernel/vmm.h>
#include <sys/errno.h>

#define PAGE_SIZE 4096UL

/* Stage 1 descriptor access bits (ARM_ARM D5.3.3). */
#define DESC_ADDR ARM64_DESC_ADDR_MASK
#define DESC_ATTR_SHIFT ARM64_DESC_ATTR_IDX_SHIFT
#define DESC_AP_SHIFT ARM64_DESC_AP_SHIFT
#define DESC_AP_MASK ARM64_DESC_AP_MASK
#define DESC_AF ARM64_DESC_AF
#define DESC_PXN ARM64_DESC_PXN
#define DESC_UXN ARM64_DESC_UXN
#define DESC_COW ARM64_DESC_SW_COW
#define DESC_SHARED ARM64_DESC_SW_SHARED
#define DESC_LOCKED ARM64_DESC_SW_LOCKED

#define ATTR_DEVICE ARM64_MAIR_ATTR_DEVICE
#define ATTR_NORMAL ARM64_MAIR_ATTR_NORMAL

/* L1_u0[3] of the boot root: shared device-window L2 (0xFE000000..1 GiB). */
#define DEVICE_L1_INDEX 3UL

static spinlock_t g_vmm_lock = SPINLOCK_INIT;
static uint64_t g_kernel_root;
static uint64_t g_user_root;
static uint64_t g_boot_user_root; /* boot TTBR0 root with the device window */
static uint64_t g_device_l2;      /* shared device-window L2 physical */

/* ------------------------------------------------------------------ */
/* Helpers                                                            */
/* ------------------------------------------------------------------ */

static uint64_t *table_at(uint64_t phys) {
    return (uint64_t *)phys_to_virt(phys);
}

static uint64_t alloc_table(void) {
    uint64_t frame = pmm_alloc_frame();
    if (frame == 0) {
        return 0;
    }
    memset(table_at(frame), 0, PAGE_SIZE);
    return frame;
}

static uint64_t root_mask(uint64_t root) {
    return root & ARM64_DESC_ADDR_MASK; /* table base, no ASID bits */
}

static int desc_is_block(uint64_t desc) {
    return (desc & ARM64_DESC_VALID) != 0 && (desc & ARM64_DESC_TABLE) == 0;
}

/*
 * Walk to the level 3 descriptor slot of va under root. Creates missing tables
 * when create is set. Returns NULL on allocation failure or when a mapping
 * would have to be created inside the shared device window. When the walk
 * crosses a block descriptor, the slot holding the block is returned.
 */
static uint64_t *walk_locked(uint64_t root, uint64_t va, int create) {
    uint64_t *table = table_at(root_mask(root));
    uint64_t index = (va >> 39) & 0x1FF; /* L0 */

    for (int level = 0; level < 3; level++) {
        uint64_t desc = table[index];
        if (desc_is_block(desc)) {
            return &table[index];
        }
        if ((desc & ARM64_DESC_VALID) == 0 || (desc & ARM64_DESC_TABLE) == 0) {
            if (!create) {
                return NULL;
            }
            uint64_t next = alloc_table();
            if (next == 0) {
                return NULL;
            }
            desc = next | ARM64_DESC_VALID | ARM64_DESC_TABLE;
            table[index] = desc;
        }
        if (create && level == 1 && (desc & DESC_ADDR) == g_device_l2) {
            return NULL; /* never modify the shared device window */
        }
        table = table_at(desc & DESC_ADDR);
        if (level == 0) {
            index = (va >> 30) & 0x1FF;
        } else if (level == 1) {
            index = (va >> 21) & 0x1FF;
        } else {
            index = (va >> 12) & 0x1FF;
        }
    }
    return &table[index];
}

/* ------------------------------------------------------------------ */
/* TLB invalidation (TLBI)                                            */
/* ------------------------------------------------------------------ */

static void arm64_tlb_flush_all(void) {
    __asm__ volatile("dsb ish\n"
                     "tlbi vmalle1is\n"
                     "dsb ish\n"
                     "isb" ::
                         : "memory");
}

/* Invalidate one user-space translation (low VA) or the whole EL1 regime. */
static void arm64_tlb_inval_va(uint64_t va) {
    if ((va >> 48) != 0) {
        arm64_tlb_flush_all();
        return;
    }
    /* TLBI by-VA operands hold VA[47:12] in the low register bits. */
    uint64_t page = (va >> 12) & 0xFFFFFFFFFFFULL;
    __asm__ volatile("dsb ish\n"
                     "tlbi vae1is, %0\n"
                     "dsb ish\n"
                     "isb"
                     :
                     : "r"(page)
                     : "memory");
}

/* ------------------------------------------------------------------ */
/* Register access                                                    */
/* ------------------------------------------------------------------ */

static inline uint64_t read_ttbr0(void) {
    uint64_t v;
    __asm__ volatile("mrs %0, ttbr0_el1" : "=r"(v));
    return v;
}

static inline uint64_t read_ttbr1(void) {
    uint64_t v;
    __asm__ volatile("mrs %0, ttbr1_el1" : "=r"(v));
    return v;
}

/* ------------------------------------------------------------------ */
/* Descriptor translation (semantic flags -> VMSAv8-64 bits)          */
/* ------------------------------------------------------------------ */

/*
 * Build a level 3 page descriptor for flags. Enforces W^X: a mapping is never
 * writable and executable at the same time. Copy-on-write pages install as
 * read-only until the data abort resolves them.
 */
static int make_desc(uint64_t phys, uint64_t flags, uint64_t *out) {
    uint64_t desc = phys & DESC_ADDR;
    desc |= ((flags & VMM_DEVICE) != 0 ? ATTR_DEVICE : ATTR_NORMAL)
            << DESC_ATTR_SHIFT;

    if ((flags & VMM_WRITE) != 0 && (flags & VMM_NX) == 0) {
        return -1; /* W^X violation: writable and executable */
    }

    uint64_t ap = ARM64_DESC_AP_RW_EL1;
    if ((flags & VMM_WRITE) == 0) {
        ap = (flags & VMM_USER) != 0 ? ARM64_DESC_AP_RO_ALL
                                     : ARM64_DESC_AP_RO_EL1;
    } else if ((flags & VMM_USER) != 0) {
        ap = ARM64_DESC_AP_RW_ALL;
    }
    desc |= ap;

    /* W^X execution bits: NX data pages set both; VMM_USER code runs at EL0
     * (UXN clear, PXN set); kernel code runs at EL1 (PXN clear, UXN set). */
    if ((flags & VMM_NX) != 0) {
        desc |= DESC_PXN | DESC_UXN;
    } else if ((flags & VMM_USER) != 0) {
        desc |= DESC_PXN; /* EL0 user code: privileged execution stays denied */
    } else {
        desc |= DESC_UXN; /* EL1 kernel code: no user execution */
    }

    desc |= ARM64_DESC_SH_INNER; /* inner shareable */
    if ((flags & VMM_DEVICE) != 0) {
        desc &= ~(3ULL << ARM64_DESC_SH_SHIFT); /* device: outer shareable */
        desc |= 2ULL << ARM64_DESC_SH_SHIFT;
    }

    desc |= DESC_AF;
    if ((flags & VMM_COW) != 0) {
        desc |= DESC_COW;
        desc &= ~DESC_AP_MASK; /* COW pages install read-only */
        desc |= ARM64_DESC_AP_RO_ALL;
    }
    if ((flags & VMM_SHARED) != 0) {
        desc |= DESC_SHARED;
    }
    if ((flags & VMM_LOCKED) != 0) {
        desc |= DESC_LOCKED;
    }

    *out = desc | ARM64_DESC_VALID | ARM64_DESC_TABLE; /* L3 page */
    return 0;
}

/* ------------------------------------------------------------------ */
/* Mapping primitives                                                 */
/* ------------------------------------------------------------------ */

static int map_page_to_locked(uint64_t pml4_phys, uint64_t vaddr,
                              uint64_t paddr, uint64_t flags) {
    if ((vaddr & (PAGE_SIZE - 1)) != 0 || (paddr & (PAGE_SIZE - 1)) != 0) {
        return -1;
    }
    uint64_t top = vaddr >> 48;
    if (top != 0 && top != 0xFFFF) {
        return -1; /* non-canonical */
    }

    uint64_t desc;
    if (make_desc(paddr, flags, &desc) != 0) {
        return -1;
    }

    uint64_t *slot = walk_locked(pml4_phys, vaddr, 1);
    if (slot == NULL) {
        return -1;
    }
    if (desc_is_block(*slot)) {
        return -1; /* boot-owned 2 MiB block: never re-targeted */
    }
    *slot = desc;
    arm64_tlb_inval_va(vaddr);
    return 0;
}

int vmm_map_page_to(uint64_t pml4_phys, uint64_t vaddr, uint64_t paddr,
                    uint64_t flags) {
    uint64_t irq = spin_lock_irqsave(&g_vmm_lock);
    int rc = map_page_to_locked(pml4_phys, vaddr, paddr, flags);
    spin_unlock_irqrestore(&g_vmm_lock, irq);
    return rc;
}

int vmm_map_page(uint64_t vaddr, uint64_t paddr, uint64_t flags) {
    return vmm_map_page_to(g_kernel_root, vaddr, paddr, flags);
}

static uint64_t unmap_page_to_locked(uint64_t pml4_phys, uint64_t vaddr) {
    uint64_t *slot = walk_locked(pml4_phys, vaddr, 0);
    if (slot == NULL || desc_is_block(*slot)) {
        return 0;
    }
    uint64_t desc = *slot;
    if ((desc & ARM64_DESC_VALID) == 0) {
        return 0;
    }
    *slot = 0;
    arm64_tlb_inval_va(vaddr);
    return (desc & DESC_ADDR) + (vaddr & (PAGE_SIZE - 1));
}

uint64_t vmm_unmap_page_to(uint64_t pml4_phys, uint64_t vaddr) {
    uint64_t irq = spin_lock_irqsave(&g_vmm_lock);
    uint64_t old = unmap_page_to_locked(pml4_phys, vaddr);
    spin_unlock_irqrestore(&g_vmm_lock, irq);
    return old;
}

int vmm_unmap_page(uint64_t vaddr) {
    uint64_t irq = spin_lock_irqsave(&g_vmm_lock);
    uint64_t *slot = walk_locked(vmm_get_cr3(), vaddr, 0);
    int rc = -1;
    if (slot != NULL && !desc_is_block(*slot) &&
        (*slot & ARM64_DESC_VALID) != 0) {
        *slot = 0;
        arm64_tlb_inval_va(vaddr);
        rc = 0;
    }
    spin_unlock_irqrestore(&g_vmm_lock, irq);
    return rc;
}

uint64_t vmm_get_phys(uint64_t vaddr) {
    return vmm_get_phys_to(vmm_get_cr3(), vaddr);
}

uint64_t vmm_get_phys_to(uint64_t pml4_phys, uint64_t vaddr) {
    uint64_t irq = spin_lock_irqsave(&g_vmm_lock);
    uint64_t *slot = walk_locked(pml4_phys, vaddr, 0);
    uint64_t rc = 0;
    if (slot != NULL) {
        uint64_t desc = *slot;
        if ((desc & ARM64_DESC_VALID) != 0) {
            rc = (desc & DESC_ADDR) + (vaddr & (PAGE_SIZE - 1));
        }
    }
    spin_unlock_irqrestore(&g_vmm_lock, irq);
    return rc;
}

uint64_t vmm_get_pte_to(uint64_t pml4_phys, uint64_t vaddr) {
    uint64_t irq = spin_lock_irqsave(&g_vmm_lock);
    uint64_t *slot = walk_locked(pml4_phys, vaddr, 0);
    uint64_t desc = 0;
    if (slot != NULL) {
        desc = *slot;
    }
    spin_unlock_irqrestore(&g_vmm_lock, irq);
    return desc;
}

/* Decode a level 3 descriptor into the semantic VMM flag HAL bits. */
static uint64_t desc_to_flags(uint64_t desc) {
    if ((desc & ARM64_DESC_VALID) == 0) {
        return 0;
    }
    uint64_t flags = VMM_PRESENT;
    uint64_t ap = (desc & DESC_AP_MASK) >> DESC_AP_SHIFT;
    if ((ap & 1u) != 0u) {
        flags |= VMM_USER; /* AP[0] set: EL0 may access */
        if ((desc & DESC_UXN) != 0) {
            flags |= VMM_NX; /* user pages: EL0 execution denied */
        }
    } else if ((desc & DESC_PXN) != 0) {
        flags |= VMM_NX; /* kernel pages: EL1 execution denied */
    }
    if ((ap & 2u) == 0u) {
        flags |= VMM_WRITE; /* AP[1] clear: writable */
    }
    if ((desc & DESC_COW) != 0) {
        flags |= VMM_COW;
    }
    if ((desc & DESC_SHARED) != 0) {
        flags |= VMM_SHARED;
    }
    if ((desc & DESC_LOCKED) != 0) {
        flags |= VMM_LOCKED;
    }
    if (((desc >> DESC_ATTR_SHIFT) & 0x7u) == ATTR_DEVICE) {
        flags |= VMM_DEVICE;
    }
    return flags;
}

uint64_t vmm_get_flags_to(uint64_t pml4_phys, uint64_t vaddr) {
    uint64_t irq = spin_lock_irqsave(&g_vmm_lock);
    uint64_t *slot = walk_locked(pml4_phys, vaddr, 0);
    uint64_t desc = (slot != NULL) ? *slot : 0;
    spin_unlock_irqrestore(&g_vmm_lock, irq);
    return desc_to_flags(desc);
}

/* ------------------------------------------------------------------ */
/* Kernel image remap and device window                               */
/* ------------------------------------------------------------------ */

static int remap_range(uint64_t vstart, uint64_t vend, uint64_t flags) {
    vstart &= ~(uint64_t)(PAGE_SIZE - 1);
    for (uint64_t va = vstart; va < vend; va += PAGE_SIZE) {
        uint64_t pa = kern_virt_to_phys(va);
        if (vmm_map_page(va, pa, flags) != 0) {
            return -1;
        }
    }
    return 0;
}

void vmm_init(void) {
    g_kernel_root = root_mask(read_ttbr1());
    g_user_root = root_mask(read_ttbr0());
    g_boot_user_root = g_user_root;

    /* Locate the shared device-window L2 from the boot TTBR0 root: the root is
     * L0, so walk L0[0] to the boot L1 first. */
    uint64_t *l0 = table_at(g_user_root);
    uint64_t *l1 = table_at(l0[0] & DESC_ADDR);
    g_device_l2 = l1[DEVICE_L1_INDEX] & DESC_ADDR;

    /* W^X kernel image remap: text RX, rodata R+NX, data and BSS RW+NX. */
    extern char __text_start[];
    extern char __text_end[];
    extern char __rodata_start[];
    extern char __rodata_end[];
    extern char __data_start[];
    extern char __data_end[];
    extern char __bss_start[];
    extern char __kboot_stack_top[];

    if (remap_range((uint64_t)__text_start, (uint64_t)__text_end,
                    VMM_PRESENT) != 0) {
        panic("vmm: arm64 text remap failed");
    }
    if (remap_range((uint64_t)__rodata_start, (uint64_t)__rodata_end,
                    VMM_PRESENT | VMM_NX) != 0) {
        panic("vmm: arm64 rodata remap failed");
    }
    if (remap_range((uint64_t)__data_start, (uint64_t)__data_end,
                    VMM_PRESENT | VMM_WRITE | VMM_NX) != 0) {
        panic("vmm: arm64 data remap failed");
    }
    if (remap_range((uint64_t)__bss_start, (uint64_t)__kboot_stack_top,
                    VMM_PRESENT | VMM_WRITE | VMM_NX) != 0) {
        panic("vmm: arm64 bss remap failed");
    }

    printk("[vmm] arm64 kernel image remapped W^X at 0x%llx\n",
           (unsigned long long)KERNEL_VIRT_BASE);
}

/* ------------------------------------------------------------------ */
/* Address-space lifecycle (TTBR0_EL1)                                */
/* ------------------------------------------------------------------ */

uint64_t vmm_create_user_pml4(void) {
    uint64_t irq = spin_lock_irqsave(&g_vmm_lock);
    uint64_t l0 = alloc_table();
    uint64_t l1 = alloc_table();
    if (l0 == 0 || l1 == 0) {
        if (l0 != 0) {
            pmm_free_frame(l0);
        }
        if (l1 != 0) {
            pmm_free_frame(l1);
        }
        spin_unlock_irqrestore(&g_vmm_lock, irq);
        return 0;
    }
    table_at(l0)[0] = l1 | ARM64_DESC_VALID | ARM64_DESC_TABLE;
    /* Share the boot device window with every new user space. */
    table_at(l1)[DEVICE_L1_INDEX] =
        g_device_l2 | ARM64_DESC_VALID | ARM64_DESC_TABLE;
    spin_unlock_irqrestore(&g_vmm_lock, irq);
    return l0;
}

static void free_subtree_locked(uint64_t table_phys, int depth) {
    uint64_t *table = table_at(table_phys);
    if (depth < 3) {
        for (int i = 0; i < 512; i++) {
            uint64_t desc = table[i];
            if ((desc & ARM64_DESC_VALID) == 0 ||
                (desc & ARM64_DESC_TABLE) == 0) {
                continue; /* invalid or block: nothing to free */
            }
            if (depth == 1 && i == (int)DEVICE_L1_INDEX &&
                (desc & DESC_ADDR) == g_device_l2) {
                continue; /* shared device window */
            }
            free_subtree_locked(desc & DESC_ADDR, depth + 1);
        }
    } else {
        /* L3 page descriptors: every valid non-device entry owns one data
         * frame. The PMM reference count keeps COW-shared frames alive until
         * the last mapping drops. Skip device MMIO mappings so reserved
         * peripheral frames are never returned to the PMM. */
        for (int i = 0; i < 512; i++) {
            uint64_t desc = table[i];
            if ((desc & ARM64_DESC_VALID) == 0) {
                continue;
            }
            if (((desc >> DESC_ATTR_SHIFT) & 7ULL) == ATTR_DEVICE) {
                continue;
            }
            pmm_free_frame(desc & DESC_ADDR);
        }
    }
    pmm_free_frame(table_phys);
}

void vmm_destroy_user_pml4(uint64_t pml4_phys) {
    if (pml4_phys == 0 || pml4_phys == g_kernel_root ||
        pml4_phys == g_user_root) {
        return;
    }
    uint64_t irq = spin_lock_irqsave(&g_vmm_lock);
    free_subtree_locked(pml4_phys, 0);
    spin_unlock_irqrestore(&g_vmm_lock, irq);
}

void vmm_set_cr3(uint64_t root) {
    root = root_mask(root);
    if (root == g_kernel_root) {
        /* The portable scheduler loads the kernel root for idle threads. The
         * kernel image lives in TTBR1_EL1, so TTBR0_EL1 keeps the boot root
         * whose shared device window serves the GIC-400 and PL011 MMIO accesses
         * of EL1 code. */
        root = g_boot_user_root;
    }
    uint64_t irq = spin_lock_irqsave(&g_vmm_lock);
    g_user_root = root;
    spin_unlock_irqrestore(&g_vmm_lock, irq);
    __asm__ volatile("dsb ish\n"
                     "msr ttbr0_el1, %0\n"
                     "tlbi vmalle1is\n"
                     "dsb ish\n"
                     "isb"
                     :
                     : "r"(root)
                     : "memory");
}

uint64_t vmm_get_cr3(void) {
    return root_mask(read_ttbr0());
}

/* ------------------------------------------------------------------ */
/* Kernel heap backing                                                */
/* ------------------------------------------------------------------ */

int vmm_map_heap_page(uint64_t vaddr) {
    if ((vaddr & (PAGE_SIZE - 1)) != 0) {
        return -1;
    }
    if (vaddr < KERNEL_HEAP_BASE ||
        vaddr >= KERNEL_HEAP_BASE + KERNEL_HEAP_MAX_SIZE) {
        return -1;
    }
    uint64_t frame = pmm_alloc_frame();
    if (frame == 0) {
        return -1;
    }
    if (vmm_map_page(vaddr, frame, VMM_PRESENT | VMM_WRITE | VMM_NX) != 0) {
        pmm_free_frame(frame);
        return -1;
    }
    return 0;
}

uint64_t vmm_kernel_pml4(void) {
    return g_kernel_root;
}

uint64_t vmm_device_l2(void) {
    return g_device_l2;
}

/* ------------------------------------------------------------------ */
/* Copy-on-write resolution                                           */
/* ------------------------------------------------------------------ */

int vmm_resolve_cow_to(uint64_t pml4_phys, uint64_t vaddr) {
    uint64_t irq = spin_lock_irqsave(&g_vmm_lock);

    uint64_t *slot = walk_locked(pml4_phys, vaddr, 0);
    if (slot == NULL) {
        spin_unlock_irqrestore(&g_vmm_lock, irq);
        return -1;
    }
    uint64_t desc = *slot;
    if ((desc & ARM64_DESC_VALID) == 0 || (desc & ARM64_DESC_TABLE) == 0) {
        spin_unlock_irqrestore(&g_vmm_lock, irq);
        return -1; /* unmapped or block: never COW */
    }
    if ((desc & DESC_COW) == 0) {
        /* Writable without the COW marker: resolved concurrently. */
        int resolved = (desc & DESC_AP_MASK) == ARM64_DESC_AP_RW_ALL;
        spin_unlock_irqrestore(&g_vmm_lock, irq);
        return resolved ? 0 : -1;
    }

    uint64_t old_phys = desc & DESC_ADDR;
    uint64_t flags = VMM_PRESENT | VMM_WRITE | VMM_USER | VMM_NX;
    if ((desc & DESC_SHARED) != 0) {
        flags |= VMM_SHARED;
    }
    if ((desc & DESC_LOCKED) != 0) {
        flags |= VMM_LOCKED;
    }

    if (pmm_frame_refcount(old_phys) <= 1) {
        /* Sole owner: write-enable in place. */
        uint64_t new_desc;
        if (make_desc(old_phys, flags, &new_desc) != 0) {
            spin_unlock_irqrestore(&g_vmm_lock, irq);
            return -1;
        }
        *slot = new_desc;
        arm64_tlb_inval_va(vaddr);
        spin_unlock_irqrestore(&g_vmm_lock, irq);
        return 0;
    }

    uint64_t new_phys = pmm_alloc_frame();
    if (new_phys == 0) {
        spin_unlock_irqrestore(&g_vmm_lock, irq);
        return -1;
    }
    memcpy(phys_to_virt(new_phys), phys_to_virt(old_phys), PAGE_SIZE);
    pmm_free_frame(old_phys); /* refcount above 1: decrement only */

    uint64_t new_desc;
    if (make_desc(new_phys, flags, &new_desc) != 0) {
        pmm_free_frame(new_phys);
        pmm_frame_inc(old_phys);
        spin_unlock_irqrestore(&g_vmm_lock, irq);
        return -1;
    }
    *slot = new_desc;
    arm64_tlb_inval_va(vaddr);
    spin_unlock_irqrestore(&g_vmm_lock, irq);
    return 0;
}

/* ------------------------------------------------------------------ */
/* Cross-CPU TLB shootdown and portable VMMap HAL                     */
/* ------------------------------------------------------------------ */

/* Synchronous cross-CPU TLB shootdown over the GIC-400 TLB SGI. Must be called
 * with no irqsave spinlocks held and interrupts enabled so peer CPUs can
 * service concurrent shootdowns. The mapping primitives already use the
 * broadcast tlbi ...is variants, so the SGI only guarantees that every peer
 * passed the flush point before the initiator proceeds. */
static spinlock_t g_tlb_lock = SPINLOCK_INIT;
static uint64_t g_tlb_pml4;
static uint64_t g_tlb_va;
static volatile uint32_t g_tlb_ack;

void vmm_tlb_shootdown(uint64_t pml4_phys, uint64_t vaddr) {
    if (smp_online_cpus() <= 1u) {
        return;
    }
    uint64_t daif;
    __asm__ volatile("mrs %0, daif" : "=r"(daif) : : "memory");
    if ((daif & (1u << 7)) != 0u) {
        /* IRQs masked: peers cannot service the SGI. The local broadcast tlbi
         * ...is already invalidated the peer TLB entries. */
        return;
    }
    spin_lock(&g_tlb_lock);
    uint32_t expected = smp_online_cpus() - 1u;
    if (expected > 0u) {
        __atomic_store_n(&g_tlb_pml4, pml4_phys, __ATOMIC_RELAXED);
        __atomic_store_n(&g_tlb_va, vaddr, __ATOMIC_RELAXED);
        __atomic_store_n(&g_tlb_ack, 0u, __ATOMIC_RELEASE);
        arch_smp_send_tlb_shootdown_ipi();
        while (__atomic_load_n(&g_tlb_ack, __ATOMIC_ACQUIRE) < expected) {
            arch_cpu_relax();
        }
    }
    spin_unlock(&g_tlb_lock);
}

void vmm_tlb_shootdown_handler(void) {
    /* The initiator's IS-variant TLBI already invalidated this PE's TLB
     * entries; the SGI handler only acknowledges completion. */
    __atomic_fetch_add(&g_tlb_ack, 1u, __ATOMIC_ACQ_REL);
}

/* ------------------------------------------------------------------ */
/* mprotect and mlock HAL (kernel/core/vmm.c portable VMMap)           */
/* ------------------------------------------------------------------ */

int arch_vmm_protect_range(uint64_t pml4_phys, uint64_t va, uint64_t npages,
                           uint64_t want_flags, int want_write) {
    uint64_t irq = spin_lock_irqsave(&g_vmm_lock);
    for (uint64_t i = 0; i < npages; i++) {
        uint64_t *slot = walk_locked(pml4_phys, va + i * PAGE_SIZE, 0);
        if (slot == NULL || desc_is_block(*slot) ||
            (*slot & ARM64_DESC_VALID) == 0) {
            spin_unlock_irqrestore(&g_vmm_lock, irq);
            return -ENOMEM;
        }
    }
    for (uint64_t i = 0; i < npages; i++) {
        uint64_t page = va + i * PAGE_SIZE;
        uint64_t *slot = walk_locked(pml4_phys, page, 0);
        uint64_t desc = *slot;
        uint64_t old_flags = desc_to_flags(desc);
        uint64_t nflags = want_flags | (old_flags & (VMM_SHARED | VMM_LOCKED));
        if ((old_flags & VMM_COW) != 0 && want_write) {
            nflags = (nflags & ~VMM_WRITE) | VMM_COW;
        }
        uint64_t new_desc;
        if (make_desc(desc & DESC_ADDR, nflags, &new_desc) != 0) {
            spin_unlock_irqrestore(&g_vmm_lock, irq);
            return -EACCES;
        }
        *slot = new_desc;
        arm64_tlb_inval_va(page);
    }
    spin_unlock_irqrestore(&g_vmm_lock, irq);
    return 0;
}

void arch_vmm_set_all_user_lock(uint64_t pml4_phys, int lock) {
    uint64_t irq = spin_lock_irqsave(&g_vmm_lock);
    uint64_t *l0 = table_at(root_mask(pml4_phys));
    for (int i0 = 0; i0 < 512; i0++) {
        uint64_t d0 = l0[i0];
        if ((d0 & ARM64_DESC_VALID) == 0 || (d0 & ARM64_DESC_TABLE) == 0 ||
            desc_is_block(d0)) {
            continue;
        }
        uint64_t *l1 = table_at(d0 & DESC_ADDR);
        for (int i1 = 0; i1 < 512; i1++) {
            uint64_t d1 = l1[i1];
            if ((d1 & ARM64_DESC_VALID) == 0 || (d1 & ARM64_DESC_TABLE) == 0 ||
                desc_is_block(d1)) {
                continue;
            }
            if (i1 == (int)DEVICE_L1_INDEX && (d1 & DESC_ADDR) == g_device_l2) {
                continue; /* shared device window: never locked */
            }
            uint64_t *l2 = table_at(d1 & DESC_ADDR);
            for (int i2 = 0; i2 < 512; i2++) {
                uint64_t d2 = l2[i2];
                if ((d2 & ARM64_DESC_VALID) == 0 ||
                    (d2 & ARM64_DESC_TABLE) == 0 || desc_is_block(d2)) {
                    continue;
                }
                uint64_t *l3 = table_at(d2 & DESC_ADDR);
                for (int i3 = 0; i3 < 512; i3++) {
                    uint64_t d3 = l3[i3];
                    if ((d3 & ARM64_DESC_VALID) == 0) {
                        continue;
                    }
                    if (lock) {
                        l3[i3] = d3 | DESC_LOCKED;
                    } else {
                        l3[i3] = d3 & ~DESC_LOCKED;
                    }
                }
            }
        }
    }
    spin_unlock_irqrestore(&g_vmm_lock, irq);
}

int arch_vmm_set_range_lock(uint64_t pml4_phys, uint64_t start, uint64_t end,
                            int lock) {
    uint64_t irq = spin_lock_irqsave(&g_vmm_lock);
    for (uint64_t pg = start; pg < end; pg += PAGE_SIZE) {
        uint64_t *slot = walk_locked(pml4_phys, pg, 0);
        if (slot == NULL || desc_is_block(*slot) ||
            (*slot & ARM64_DESC_VALID) == 0) {
            spin_unlock_irqrestore(&g_vmm_lock, irq);
            return -ENOMEM;
        }
    }
    for (uint64_t pg = start; pg < end; pg += PAGE_SIZE) {
        uint64_t *slot = walk_locked(pml4_phys, pg, 0);
        if (lock) {
            *slot |= DESC_LOCKED;
        } else {
            *slot &= ~DESC_LOCKED;
        }
    }
    spin_unlock_irqrestore(&g_vmm_lock, irq);
    return 0;
}

/* ------------------------------------------------------------------ */
/* Copy-on-write fork HAL                                             */
/* ------------------------------------------------------------------ */

static int clone_cow_page_locked(uint64_t src_pml4, uint64_t dst_pml4,
                                 uint64_t page) {
    uint64_t *src_slot = walk_locked(src_pml4, page, 0);
    if (src_slot == NULL) {
        return 0;
    }
    uint64_t desc = *src_slot;
    if (desc_is_block(desc)) {
        return 0; /* boot-owned blocks never participate in COW */
    }
    uint64_t flags = desc_to_flags(desc);
    if ((flags & VMM_PRESENT) == 0) {
        return 0;
    }
    uint64_t phys = desc & DESC_ADDR;
    if ((flags & VMM_WRITE) != 0 && (flags & VMM_SHARED) == 0) {
        flags = (flags & ~VMM_WRITE) | VMM_COW;
        uint64_t ro_desc;
        if (make_desc(phys, flags, &ro_desc) != 0) {
            return -EACCES;
        }
        *src_slot = ro_desc;
        arm64_tlb_inval_va(page);
    }
    /* POSIX: memory locks are not inherited across fork(). */
    uint64_t dst_flags = flags & ~VMM_LOCKED;
    pmm_frame_inc(phys);
    uint64_t old = unmap_page_to_locked(dst_pml4, page);
    if (old != 0) {
        pmm_free_frame(old);
    }
    if (map_page_to_locked(dst_pml4, page, phys, dst_flags) != 0) {
        pmm_free_frame(phys);
        return -ENOMEM;
    }
    return 0;
}

int arch_vmm_clone_cow_range(uint64_t src_pml4, uint64_t dst_pml4, uint64_t va,
                             uint64_t npages) {
    uint64_t irq = spin_lock_irqsave(&g_vmm_lock);
    int rc = 0;
    for (uint64_t i = 0; i < npages && rc == 0; i++) {
        rc = clone_cow_page_locked(src_pml4, dst_pml4, va + i * PAGE_SIZE);
    }
    spin_unlock_irqrestore(&g_vmm_lock, irq);
    return rc;
}

int vmm_clone_user_cow(uint64_t src_pml4, uint64_t dst_pml4) {
    uint64_t irq = spin_lock_irqsave(&g_vmm_lock);
    uint64_t *l0 = table_at(root_mask(src_pml4));
    int rc = 0;
    for (int i0 = 0; i0 < 512 && rc == 0; i0++) {
        uint64_t d0 = l0[i0];
        if ((d0 & ARM64_DESC_VALID) == 0 || (d0 & ARM64_DESC_TABLE) == 0 ||
            desc_is_block(d0)) {
            continue;
        }
        uint64_t *l1 = table_at(d0 & DESC_ADDR);
        for (int i1 = 0; i1 < 512 && rc == 0; i1++) {
            uint64_t d1 = l1[i1];
            if ((d1 & ARM64_DESC_VALID) == 0 || (d1 & ARM64_DESC_TABLE) == 0 ||
                desc_is_block(d1)) {
                continue;
            }
            if (i1 == (int)DEVICE_L1_INDEX && (d1 & DESC_ADDR) == g_device_l2) {
                continue; /* shared device window: never cloned */
            }
            uint64_t *l2 = table_at(d1 & DESC_ADDR);
            for (int i2 = 0; i2 < 512 && rc == 0; i2++) {
                uint64_t d2 = l2[i2];
                if ((d2 & ARM64_DESC_VALID) == 0 ||
                    (d2 & ARM64_DESC_TABLE) == 0 || desc_is_block(d2)) {
                    continue;
                }
                for (int i3 = 0; i3 < 512; i3++) {
                    uint64_t page = ((uint64_t)i0 << 39) |
                                    ((uint64_t)i1 << 30) |
                                    ((uint64_t)i2 << 21) | ((uint64_t)i3 << 12);
                    rc = clone_cow_page_locked(src_pml4, dst_pml4, page);
                    if (rc != 0) {
                        break;
                    }
                }
            }
        }
    }
    spin_unlock_irqrestore(&g_vmm_lock, irq);
    vmm_tlb_shootdown(src_pml4, 0ULL);
    return rc;
}
