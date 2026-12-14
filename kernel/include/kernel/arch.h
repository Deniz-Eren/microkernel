/**
 * @file     arch.h
 * @brief    Portable kernel Hardware Abstraction Layer (HAL) interface
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_BOOT_0002 */

#include <stddef.h>
#include <stdint.h>
#include <kernel/trapframe.h>
#include <sys/arch/cpu.h>
#include <sys/bootinfo.h>

#ifndef MICROKERNEL_ARCH
#error "MICROKERNEL_ARCH must be defined by cmake/arch/<arch>.cmake"
#endif

#ifndef ARCH_ELF_MACHINE
#error "ARCH_ELF_MACHINE must be defined by cmake/arch/<arch>.cmake"
#endif

struct cpu_local;

/* Boot loader physical memory map. ARCH_MEM_USABLE marks RAM the kernel may
 * allocate; every other type stays reserved. */
#define ARCH_MEM_USABLE 1

typedef struct {
    uint64_t base;
    uint64_t len;
    uint32_t type;
} arch_mem_range_t;

/* Return the boot loader physical memory map and store the entry count in
 * *count. The map stays valid for the kernel lifetime. */
const arch_mem_range_t *arch_boot_mem_map(size_t *count);

/* Reserve loader-owned physical ranges (boot info block, boot modules, DTB
 * blob, initrd) in the PMM. The PMM bitmap must be active when this runs. */
void arch_boot_mem_reserve(void);

/* Return the bootfs initrd window (the ustar boot.tar archive) loaded by the
 * boot loader. Stores the physical base and byte size in *phys and *size; both
 * stay 0 when no initrd is present. */
void arch_boot_initrd(uint64_t *phys, uint64_t *size);

/* Return the boot loader kernel command line, or "" when absent. The string
 * stays valid for the kernel lifetime. */
const char *arch_boot_cmdline(void);

/* Fill the architecture discovery fields of the boot info handoff page (RSDP,
 * interrupt controller, serial console, and RTC discovery). */
void arch_boot_info_fill(boot_info_t *bi);

void arch_early_init(void);
void arch_cpu_init(void);
void arch_timer_init(void);
void arch_user_entry_init(void);

void arch_set_cpu_local(struct cpu_local *cpu);
struct cpu_local *arch_get_cpu_local(void);
uint32_t arch_cpu_index(void);
uint32_t arch_cpu_hw_id(void);
uint64_t arch_irq_save_disable(void);
void arch_irq_restore(uint64_t flags);
void arch_ap_cpu_init(uint32_t cpu_index, struct cpu_local *cpu);
uint32_t arch_smp_boot_aps(void (*ap_entry)(uint32_t cpu_index));
void arch_smp_send_resched_ipi(uint32_t cpu_index);
void arch_smp_send_tlb_shootdown_ipi(void);

void arch_console_putc(char c);
void arch_console_write(const char *s, size_t n);
void arch_console_write_raw(const char *s, size_t n);

void arch_set_kernel_stack(uint64_t kstack_top);
void arch_set_tls_base(uint64_t base);
uint64_t arch_entropy_hw_sample(void);
uint32_t arch_cpu_features(void);
size_t arch_fpu_state_size(void);
size_t arch_fpu_state_align(void);
void arch_fpu_init_template(uint8_t *fpu_area);
void arch_fpu_save_current(uint8_t *fpu_area);
void arch_fpu_restore_current(const uint8_t *fpu_area);
void arch_fpu_sanitize_user(uint8_t *fpu_area);
void arch_irq_eoi(void);
uint32_t arch_irq_max(void);
int arch_irq_vector_to_line(uint64_t vec, uint32_t *irq_out);
void arch_irq_attach_line(uint32_t irq);
void arch_irq_mask_line(uint32_t irq);
void arch_irq_unmask_line(uint32_t irq);
void arch_trapframe_set_iopl(trapframe_t *tf, uint64_t level);
uint32_t arch_bsp_cpu_id(void);
uint32_t arch_pci_cfg_read32(uint8_t bus, uint8_t slot, uint8_t func,
                             uint8_t offset);
void arch_pci_cfg_write32(uint8_t bus, uint8_t slot, uint8_t func,
                          uint8_t offset, uint32_t val);
void arch_cpu_idle_wait(void);
void arch_first_switch(uint64_t kernel_rsp) __attribute__((noreturn));
void arch_cpu_halt(void) __attribute__((noreturn));
