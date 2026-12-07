/* Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com> */
/* SPDX-License-Identifier: MIT */

/*
 * need:: COMP_BOOT_0008
 *
 * arm64 boot trampoline for the Raspberry Pi 4 Model B (BCM2711).
 *
 * CPU 0 only: secondary cores park with WFE. The trampoline drops from EL3 or
 * EL2 to EL1, zeroes the kernel BSS through the physical alias, builds the
 * boot page tables, and enables the MMU with an identity map of the boot
 * region plus a higher-half kernel window at KERNEL_VMA. Execution then
 * continues at kmain_arm64 in the higher half with x0 = DTB physical address.
 *
 * Secondary Cortex-A72 cores released through the DTB spin-table
 * cpu-release-addr hold addresses enter at arm64_ap_entry with the MMU off.
 * That path repeats the privilege drop, switches to a per-core boot stack in
 * .boot.bss, enables the MMU on the already-built boot tables, and jumps to
 * arm64_ap_main in the higher half with x0 = MPIDR Aff0.
 */

.set KERNEL_LMA, 0x80000
.set KERNEL_VMA, 0xFFFFFFFF80000000
.set KERNEL_OFFSET, KERNEL_VMA - KERNEL_LMA

/* TCR_EL1: T0SZ = T1SZ = 16 (256 TiB spaces), TG0 = TG1 = 4 KiB granules,
 * inner-writeback cache attributes, inner shareable, IPS = 44-bit. */
.set TCR_EL1_BOOT, (16 | (1 << 8) | (1 << 10) | (3 << 12) | (16 << 16) | \
                    (1 << 24) | (1 << 26) | (3 << 28) | (2 << 30) | (2 << 32))

/* MAIR_EL1: Attr0 = Device-nGnRnE (0x00), Attr1 = Normal WB-RWA (0xFF). */
.set MAIR_EL1_BOOT, (0xFF << 8)

/* VMSAv8-64 stage 1 descriptor bits (ARM_ARM D5.3.3) with the valid and
 * type bits [1:0] included: table/page = 0b11, block = 0b01. */
.set D_TABLE, 0x3                       /* table at L0-L2, page at L3 */
.set D_IMG_PAGE, 0x707                  /* Attr1, AP=00 RW, SH=3, AF: RW+X */
.set D_HHDM_BLOCK, 0x0060000000000705   /* D_IMG_PAGE + PXN + UXN, block */
.set D_DEV_BLOCK, 0x0060000000000601    /* Attr0, AP=00, SH=2, AF+PXN+UXN */
.set D_IDENT_BLOCK, 0x705               /* D_IMG_PAGE as an L2 block */

.set PAGE_4K, 0x1000
.set BLOCK_2M, 0x200000

/* BCM2711 PM hardware watchdog (BCM2711_PERIPH Sec 1.2): the bus window
 * 0x7E100000 maps to 0xFE100000. PM_WDOG counts at 65536 ticks/s with a
 * 20-bit terminal count; PM_RSTC selects a full SoC reset on zero. */
.set PM_WDOG, 0xFE100024
.set PM_RSTC, 0xFE10001C
.set PM_PASSWORD, 0x5A000000  /* upper-byte write key for PM registers */
.set PM_WDOG_FULL_TIME, 0xFFFFF
.set PM_RSTC_WRCFG_FULL_RESET, (1 << 5)

.section .text.boot, "ax"
.balign 8

.global _start
.type _start, %function
_start:
    /* Keep the DTB pointer from the firmware across the privilege drops. */
    mov x19, x0
    /* Arm the PM hardware watchdog in the first instructions, before any
     * privilege drop, MMU setup, or peripheral initialization. Every core
     * repeats the idempotent write pair; a hang in the boot path then
     * triggers a full SoC reset. The MMU is off, so the physical PM window
     * answers the stores directly. Both PM registers sit at 4-mod-8
     * offsets, so the writes must stay 32-bit: the MMU-off default memory
     * type treats a misaligned store as an alignment fault. */
    ldr w1, =PM_PASSWORD | PM_WDOG_FULL_TIME
    ldr x2, =PM_WDOG
    str w1, [x2]
    ldr w1, =PM_PASSWORD | PM_RSTC_WRCFG_FULL_RESET
    ldr x2, =PM_RSTC
    str w1, [x2]
    dsb sy
    /* Park every core except CPU 0 (MPIDR Aff0 == 0). */
    mrs x20, mpidr_el1
    ldr x21, =0xFF00FFFFFF
    and x20, x20, x21
    cbz x20, 1f
9:  wfe
    b 9b

1:  /* EL3: select AArch64 for lower ELs, enable EL1 timers, drop to EL1. */
    mrs x0, CurrentEL
    cmp x0, #0xc
    b.ne 2f
    mov x0, #(1 << 10)              /* SCR_EL3.RW: lower ELs AArch64 */
    orr x0, x0, #(1 << 0)           /* SCR_EL3.NS: non-secure EL1 */
    msr scr_el3, x0
    mov x0, #(1 << 31)              /* HCR_EL2.RW: EL1 is AArch64 */
    msr hcr_el2, x0
    mrs x0, cnthctl_el2
    orr x0, x0, #0x3                /* EL1PCTEN | EL1PCEN */
    msr cnthctl_el2, x0
    msr cntvoff_el2, xzr
    msr cnthp_ctl_el2, xzr          /* disable the EL2 hyp timer */
    mov x0, #0x3c5                  /* SPSR: EL1h, DAIF masked */
    msr spsr_el3, x0
    isb
    ldr x0, =3f
    msr elr_el3, x0
    eret

2:  /* EL2: select AArch64 for EL1 and route the physical timer to EL1. */
    cmp x0, #0x8
    b.ne 3f                         /* already at EL1 */
    mov x0, #(1 << 31)              /* HCR_EL2.RW: EL1 is AArch64 */
    msr hcr_el2, x0
    mrs x0, cnthctl_el2
    orr x0, x0, #0x3                /* EL1PCTEN | EL1PCEN */
    msr cnthctl_el2, x0
    msr cntvoff_el2, xzr
    msr cnthp_ctl_el2, xzr          /* disable the EL2 hyp timer */
    mov x0, #0x3c5                  /* SPSR: EL1h, DAIF masked */
    msr spsr_el2, x0
    isb
    ldr x0, =3f
    msr elr_el2, x0
    eret

3:  /* EL1: reset the control registers and caches before the MMU setup. */
    msr sctlr_el1, xzr
    ic iallu
    dsb ish
    isb
    /* Pre-MMU boot stack: physical alias of the higher-half boot stack. */
    ldr x0, =__kboot_stack_top
    ldr x1, =KERNEL_OFFSET
    sub x0, x0, x1
    mov sp, x0
    /* Zero the higher-half BSS through its physical alias. */
    ldr x0, =__bss_phys_start
    ldr x1, =__bss_phys_end
    cbz x0, 4f
    cmp x0, x1
    b.hs 4f
6:  str xzr, [x0], #8
    cmp x0, x1
    b.lo 6b

4:  /* Build the boot page tables. Returns ttbr0 in x0 and ttbr1 in x1. */
    bl arm64_build_boot_tables
    mov x22, x0
    mov x23, x1
    ldr x2, =TCR_EL1_BOOT
    ldr x3, =MAIR_EL1_BOOT
    /* Turn the MMU on; execution continues in identity-mapped boot code. */
    dsb ish
    tlbi vmalle1
    dsb ish
    isb
    msr ttbr0_el1, x22
    msr ttbr1_el1, x23
    msr tcr_el1, x2
    msr mair_el1, x3
    isb
    ldr x4, =0x1005
    msr sctlr_el1, x4
    isb
    /* Enter the kernel in the higher half with the DTB pointer restored. */
    ldr x0, =__kboot_stack_top
    mov sp, x0
    mov x0, x19
    ldr x16, =kmain_arm64
    blr x16
5:  wfi
    b 5b
.size _start, . - _start

/*
 * arm64_build_boot_tables - build the boot stage 1 page tables.
 *
 * TTBR1 (EL1, higher half):
 *   L0[511] -> L1_k: [510] -> L2_k0: [0] -> L3 image page 0
 *                                   [1] -> L3 image page 1
 *   L0[256] -> L1_h: [0..3] -> L2 tables with 2 MiB RW+NX blocks covering
 *                            physical RAM 0..4 GiB (higher-half direct map)
 * TTBR0 (user, boot root):
 *   L0[0] -> L1_u0: [0] -> L2_u00: [0] = 2 MiB RW+X block at 0x0 (identity
 *                            transition window for the MMU switch)
 *                   [3] -> shared L2 device window: [496..511] = 2 MiB
 *                            Device-nGnRnE blocks covering 0xFE000000..1 GiB
 *
 * Returns the TTBR0 root in x0 and the TTBR1 root in x1. Clobbers x0-x10.
 */
.type arm64_build_boot_tables, %function
arm64_build_boot_tables:
    /* Zero every boot table page. */
    ldr x0, =boot_tables_start
    ldr x1, =boot_tables_end
7:  cmp x0, x1
    b.hs 8f
    str xzr, [x0], #8
    b 7b

8:  /* --- TTBR1 kernel root --- */
    ldr x2, =ttbr1_l0                   /* root */
    ldr x3, =ttbr1_l1
    ldr x4, =ttbr1_l1_h
    orr x3, x3, #D_TABLE
    orr x4, x4, #D_TABLE
    str x3, [x2, #511 * 8]              /* L0[511] -> L1_k */
    str x4, [x2, #256 * 8]              /* L0[256] -> HHDM L1 */
    ldr x2, =ttbr1_l1                   /* L1_k */
    ldr x4, =ttbr1_l2_k0
    orr x4, x4, #D_TABLE
    str x4, [x2, #510 * 8]              /* L1_k[510] -> image L2 */
    ldr x2, =ttbr1_l2_k0                /* image L2 */
    ldr x3, =ttbr1_l3_img0
    ldr x4, =ttbr1_l3_img1
    orr x3, x3, #D_TABLE
    orr x4, x4, #D_TABLE
    str x3, [x2, #0]                    /* L2_k0[0] -> image L3 #0 */
    str x4, [x2, #8]                    /* L2_k0[1] -> image L3 #1 */

    /* Fill the image L3 pages: VA KERNEL_VMA+off -> PA KERNEL_LMA+off. */
    ldr x4, =__kernel_phys_end          /* already physical */
    sub x4, x4, #KERNEL_LMA
    add x4, x4, #(PAGE_4K - 1)
    lsr x4, x4, #12                     /* 4 KiB page count */
    mov x5, #1024
    cmp x4, x5
    b.ls 12f
    mov x4, x5                          /* clamp to the two image L3s */
12: ldr x5, =ttbr1_l3_img0
    mov x6, #KERNEL_LMA                 /* physical cursor */
    mov x7, #0                          /* page index */
13: cmp x7, x4
    b.hs 14f
    ldr x8, =D_IMG_PAGE
    orr x8, x8, x6                      /* descriptor */
    lsr x9, x7, #9                      /* table selector 0/1 */
    lsl x9, x9, #12
    add x9, x9, x5                      /* table base */
    and x10, x7, #511
    str x8, [x9, x10, lsl #3]
    add x6, x6, #PAGE_4K
    add x7, x7, #1
    b 13b

14: /* HHDM: L1_h[0..3] -> L2 tables; 2 MiB RW+NX blocks over 0..4 GiB. */
    ldr x2, =ttbr1_l1_h
    ldr x3, =ttbr1_l2_h0
    mov x5, #0
15: lsl x9, x5, #12
    add x4, x3, x9                      /* ttbr1_l2_h0 + sel * 0x1000 */
    orr x4, x4, #D_TABLE
    str x4, [x2, x5, lsl #3]
    add x5, x5, #1
    cmp x5, #4
    b.lo 15b
    /* Fill each L2 table with 512 RW+NX 2 MiB block descriptors. */
    mov x5, #0                          /* GiB selector */
16: ldr x3, =ttbr1_l2_h0
    lsl x9, x5, #12
    add x3, x3, x9
    lsl x6, x5, #30
    mov x7, #0                          /* block index */
17: cmp x7, #512
    b.hs 18f
    ldr x8, =D_HHDM_BLOCK
    orr x8, x8, x6
    str x8, [x3, x7, lsl #3]
    add x6, x6, #BLOCK_2M
    add x7, x7, #1
    b 17b
18: add x5, x5, #1
    cmp x5, #4
    b.lo 16b

    /* --- TTBR0 boot/user root --- */
    ldr x2, =ttbr0_l0                   /* root */
    ldr x3, =ttbr0_l1
    orr x3, x3, #D_TABLE
    str x3, [x2]                        /* L0[0] -> L1_u0 */
    ldr x2, =ttbr0_l1                   /* L1_u0 */
    ldr x3, =ttbr0_l2_ident
    ldr x4, =ttbr0_l2_dev
    orr x3, x3, #D_TABLE
    orr x4, x4, #D_TABLE
    str x3, [x2]                        /* L1_u0[0] -> identity L2 */
    str x4, [x2, #3 * 8]                /* L1_u0[3] -> shared device L2 */
    /* L2_u00[0] = 2 MiB RW+X block at physical 0x0 (transition window). */
    ldr x2, =ttbr0_l2_ident
    ldr x3, =D_IDENT_BLOCK
    str x3, [x2]
    /* Device window blocks: 0xFE000000..1 GiB in L2_dev[496..511]. */
    ldr x2, =ttbr0_l2_dev
    ldr x6, =0xFE000000
    mov x5, #496
20: ldr x3, =D_DEV_BLOCK
    orr x3, x3, x6
    str x3, [x2, x5, lsl #3]
    add x6, x6, #BLOCK_2M
    add x5, x5, #1
    cmp x5, #512
    b.lo 20b

    /* Return the root tables. */
    ldr x0, =ttbr0_l0
    ldr x1, =ttbr1_l0
    ret
.size arm64_build_boot_tables, . - arm64_build_boot_tables

/*
 * arm64_ap_entry - secondary core spin-table entry (identity-linked).
 *
 * The BSP writes this physical address into the cpu-release-addr hold address
 * (0xd8 + 8 * Aff0 on the QEMU raspi4b spin-table stub) and issues SEV. The
 * core arrives with the MMU and caches off, x0..x3 zeroed by the spin stub,
 * and DAIF unchanged. The path mirrors _start: arm the PM watchdog
 * (idempotent), drop from EL3 or EL2 to EL1, reset SCTLR_EL1 and the I-cache,
 * and enable the MMU on the boot tables the BSP already built (they double as
 * the kernel root after the vmm_init W^X remap). The per-core boot stack comes
 * from the .boot.bss ap_boot_stacks array indexed by MPIDR Aff0.
 *
 * Clobbers x0-x6, x20, x21.
 */
.balign 8
.global arm64_ap_entry
.type arm64_ap_entry, %function
arm64_ap_entry:
    /* Arm the PM hardware watchdog; the write pair is idempotent. */
    ldr w1, =PM_PASSWORD | PM_WDOG_FULL_TIME
    ldr x2, =PM_WDOG
    str w1, [x2]
    ldr w1, =PM_PASSWORD | PM_RSTC_WRCFG_FULL_RESET
    ldr x2, =PM_RSTC
    str w1, [x2]
    dsb sy
    /* EL3: select AArch64 for lower ELs, enable EL1 timers, drop to EL1. */
    mrs x0, CurrentEL
    cmp x0, #0xc
    b.ne 21f
    mov x0, #(1 << 10)              /* SCR_EL3.RW: lower ELs AArch64 */
    orr x0, x0, #(1 << 0)           /* SCR_EL3.NS: non-secure EL1 */
    msr scr_el3, x0
    mov x0, #(1 << 31)              /* HCR_EL2.RW: EL1 is AArch64 */
    msr hcr_el2, x0
    mrs x0, cnthctl_el2
    orr x0, x0, #0x3                /* EL1PCTEN | EL1PCEN */
    msr cnthctl_el2, x0
    msr cntvoff_el2, xzr
    msr cnthp_ctl_el2, xzr          /* disable the EL2 hyp timer */
    mov x0, #0x3c5                  /* SPSR: EL1h, DAIF masked */
    msr spsr_el3, x0
    isb
    ldr x0, =23f
    msr elr_el3, x0
    eret
21: /* EL2: select AArch64 for EL1 and route the physical timer to EL1. */
    cmp x0, #0x8
    b.ne 23f                        /* already at EL1 */
    mov x0, #(1 << 31)              /* HCR_EL2.RW: EL1 is AArch64 */
    msr hcr_el2, x0
    mrs x0, cnthctl_el2
    orr x0, x0, #0x3                /* EL1PCTEN | EL1PCEN */
    msr cnthctl_el2, x0
    msr cntvoff_el2, xzr
    msr cnthp_ctl_el2, xzr          /* disable the EL2 hyp timer */
    mov x0, #0x3c5                  /* SPSR: EL1h, DAIF masked */
    msr spsr_el2, x0
    isb
    ldr x0, =23f
    msr elr_el2, x0
    eret

23: /* EL1: reset the control registers and the I-cache. */
    msr sctlr_el1, xzr
    ic iallu
    dsb ish
    isb
    /* Per-core boot stack: identity alias of the .boot.bss array. */
    mrs x20, mpidr_el1
    and x20, x20, #0xFF             /* Aff0 selects the stack slot */
    cmp x20, #4
    b.hs 24f                        /* park cores past the 4-slot array */
    ldr x0, =ap_boot_stacks
    lsl x21, x20, #14               /* 16 KiB per core */
    add sp, x0, x21
    add sp, sp, #0x4000
    /* Turn the MMU on with the BSP-built boot tables; the kernel root is the
     * same TTBR1 table the BSP already remapped W^X through vmm_init. */
    dsb ish
    tlbi vmalle1
    dsb ish
    isb
    ldr x0, =ttbr0_l0
    ldr x1, =ttbr1_l0
    ldr x2, =TCR_EL1_BOOT
    ldr x3, =MAIR_EL1_BOOT
    msr ttbr0_el1, x0
    msr ttbr1_el1, x1
    msr tcr_el1, x2
    msr mair_el1, x3
    isb
    ldr x4, =0x1005
    msr sctlr_el1, x4
    isb
    /* Move sp to the higher-half direct-map alias of the same boot stack.
     * The identity window lives in the boot TTBR0_EL1 root, which every user
     * address-space switch replaces; the HHDM alias lives in the shared
     * TTBR1_EL1 kernel root and survives every TTBR0_EL1 switch. */
    ldr x1, =0xFFFF800000000000
    add sp, sp, x1
    /* Enter the higher-half per-core C entry with x0 = MPIDR Aff0. */
    mrs x0, mpidr_el1
    and x0, x0, #0xFF
    ldr x16, =arm64_ap_main
    br x16
24: wfi
    b 24b
.size arm64_ap_entry, . - arm64_ap_entry

.section .boot.bss, "aw", @nobits
.balign 4096
.global boot_tables_start
boot_tables_start:
ttbr0_l0:       .space 4096
ttbr0_l1:       .space 4096
ttbr0_l2_ident: .space 4096
ttbr0_l2_dev:   .space 4096
ttbr1_l0:       .space 4096
ttbr1_l1:       .space 4096
ttbr1_l1_h:     .space 4096
ttbr1_l2_k0:    .space 4096
ttbr1_l2_h0:    .space 4096
ttbr1_l2_h1:    .space 4096
ttbr1_l2_h2:    .space 4096
ttbr1_l2_h3:    .space 4096
ttbr1_l3_img0:  .space 4096
ttbr1_l3_img1:  .space 4096
.global boot_tables_end
boot_tables_end:

/* Per-core secondary boot stacks (identity alias; one 16 KiB slot per core,
 * indexed by MPIDR Aff0). The region past the boot tables is never read
 * before use, so it needs no zero pass. */
.balign 16
.global ap_boot_stacks
ap_boot_stacks:
    .space 4 * 0x4000
