/**
 * @file     vmm.h
 * @brief    x86-64 virtual memory manager and HHDM interface
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_MEM_0001 */
#include <stddef.h>
#include <stdint.h>

/* Semantic protection flags at the VMM HAL boundary. Each architecture's VMM
 * translates them into its native page-table encodings; portable code never
 * touches raw descriptor bits. */
#define VMM_PRESENT (1ULL << 0)
#define VMM_WRITE (1ULL << 1)
#define VMM_USER (1ULL << 2)
#define VMM_HUGE (1ULL << 7)    /* large-page mapping where the arch allows */
#define VMM_COW (1ULL << 9)     /* software-defined copy-on-write marker */
#define VMM_SHARED (1ULL << 10) /* software-defined MAP_SHARED marker */
#define VMM_LOCKED (1ULL << 11) /* software-defined mlock marker */
#define VMM_DEVICE (1ULL << 12) /* device (strongly-ordered) memory */
#define VMM_NX (1ULL << 63)

#if defined(__aarch64__)
/* arm64 higher-half layout: the kernel executes at KERNEL_VIRT_BASE through
 * TTBR1_EL1, the HHDM exposes all RAM, and user space lives in TTBR0_EL1 below
 * 0x0000FFFFFFFFFFFF (T0SZ = T1SZ = 16, 4 KiB granules). */
#define HHDM_OFFSET 0xFFFF800000000000ULL
#define KERNEL_VIRT_BASE 0xFFFFFFFF80000000ULL
#define KERNEL_PHYS_BASE 0x00080000ULL
#define KERNEL_HEAP_BASE 0xFFFFC00000000000ULL

static inline void *phys_to_virt(uint64_t p) {
    return (void *)(uintptr_t)(p + HHDM_OFFSET);
}

static inline uint64_t virt_to_phys(const void *v) {
    return (uint64_t)(uintptr_t)v - HHDM_OFFSET;
}

static inline uint64_t kern_virt_to_phys(uint64_t vaddr) {
    return vaddr - KERNEL_VIRT_BASE + KERNEL_PHYS_BASE;
}
#else
/* x86-64 higher-half layout. */

/* Higher-half direct map: virt = phys + HHDM_OFFSET (valid for all RAM). */
#define HHDM_OFFSET 0xFFFF800000000000ULL

/* Raw x86 cache-policy PTE bits used by the x86-64 MMIO mappings. */
#define VMM_PWT (1ULL << 3)
#define VMM_PCD (1ULL << 4)

static inline void *phys_to_virt(uint64_t p) {
    return (void *)(uintptr_t)(p + HHDM_OFFSET);
}

static inline uint64_t virt_to_phys(const void *v) {
    return (uint64_t)(uintptr_t)v - HHDM_OFFSET;
}

#define KERNEL_VIRT_BASE 0xFFFFFFFF80000000ULL
#define KERNEL_PHYS_BASE 0x00100000ULL
#define KERNEL_HEAP_BASE 0xFFFFC00000000000ULL

static inline uint64_t kern_virt_to_phys(uint64_t vaddr) {
    return vaddr - KERNEL_VIRT_BASE + KERNEL_PHYS_BASE;
}
#endif

void vmm_init(void);
int vmm_map_page(uint64_t vaddr, uint64_t paddr, uint64_t flags);

/* Allocate one physical frame and map it read-write and non-executable at vaddr
 * for the kernel heap. Returns 0 on success. */
int vmm_map_heap_page(uint64_t vaddr);
int vmm_map_page_to(uint64_t pml4_phys, uint64_t vaddr, uint64_t paddr,
                    uint64_t flags);
int vmm_unmap_page(uint64_t vaddr);
uint64_t vmm_unmap_page_to(uint64_t pml4_phys, uint64_t vaddr);
uint64_t vmm_get_phys(uint64_t vaddr); /* 0 if not mapped */
uint64_t vmm_get_phys_to(uint64_t pml4_phys, uint64_t vaddr);
uint64_t vmm_get_pte_to(uint64_t pml4_phys, uint64_t vaddr); /* raw PTE or 0 */

/* Read the semantic VMM_* protection bits of the page mapping va under root:
 * VMM_PRESENT, VMM_WRITE, VMM_USER, VMM_NX, VMM_COW, and the software markers.
 * Portable code must use this helper instead of decoding raw descriptor bits,
 * which differ per architecture. Returns 0 when unmapped. */
uint64_t vmm_get_flags_to(uint64_t pml4_phys, uint64_t vaddr);
uint64_t vmm_create_user_pml4(void);
void vmm_destroy_user_pml4(uint64_t pml4_phys);
int vmm_resolve_cow_to(uint64_t pml4_phys, uint64_t vaddr);
int vmm_clone_user_cow(uint64_t src_pml4, uint64_t dst_pml4);
int vmm_handle_page_fault(uint64_t fault_va, uint64_t err);
long sys_vm_map(uint64_t va_hint, uint64_t len, uint64_t prot, uint64_t flags);
long sys_vm_unmap(uint64_t va, uint64_t len);
long sys_vm_protect(uint64_t va, uint64_t len, uint64_t prot);
long sys_vm_clone_cow(uint64_t dst_pid, uint64_t va, uint64_t len);
long sys_vm_mlock(uint64_t op, uint64_t a1, uint64_t a2);
long sys_vm_map_mmio(uint64_t phys_addr, uint64_t len, uint64_t flags);
long sys_dma_alloc(uint64_t len, uint64_t phys_out_va);
long sys_shm_op(uint64_t op, uint64_t a1, uint64_t a2, uint64_t a3);
long sys_shm_map(uint64_t va_hint, uint64_t len, uint64_t prot, uint64_t flags,
                 uint64_t fd, uint64_t off);
void shm_acquire_id(uint32_t id);
void shm_release_id(uint32_t id);
uint32_t shm_active_count(void);
uint64_t vmm_alloc_mmap_va(uint64_t pml4_phys, uint64_t *next_va,
                           uint64_t npages);
uint64_t vmm_prot_to_pte_flags(uint64_t prot);
void vmm_set_cr3(uint64_t pml4_phys);
uint64_t vmm_get_cr3(void);
uint64_t vmm_kernel_pml4(void);
void vmm_invlpg(uint64_t vaddr);
void vmm_tlb_shootdown(uint64_t pml4_phys, uint64_t vaddr);
void vmm_tlb_shootdown_handler(void);
