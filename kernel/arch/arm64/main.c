/**
 * @file     main.c
 * @brief    arm64 (BCM2711) kernel entry point, QEMU raspi4b boot path
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_BOOT_0007 */

#include <stdint.h>
#include <kernel/arch.h>
#include <kernel/printk.h>

void kmain_arm64(uint64_t dtb_phys) {
    arch_early_init();
    printk("\n[microkernel] Microkernel (%s, ARM64) booting\n",
           MICROKERNEL_ARCH);
    printk("[microkernel] DTB at phys %p\n", (void *)(uintptr_t)dtb_phys);
    printk("[OK] arm64 raspi4b PL011 console verified\n");
    arch_cpu_halt();
}
