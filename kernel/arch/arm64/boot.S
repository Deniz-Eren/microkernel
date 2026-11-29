/* Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com> */
/* SPDX-License-Identifier: MIT */

/*
 * Microkernel arm64 (BCM2711) kernel entry, QEMU raspi4b startup.
 *
 * QEMU -M raspi4b resets the cores to EL3 and enters the kernel there. The
 * entry drops from EL3 or EL2 to EL1, parks every core except core 0, clears
 * the BSS, and calls the arm64 kernel entry point. EL1 stays AArch64 through
 * SCR_EL3.RW and HCR_EL2.RW because EL2 controls the EL1 register width.
 *
 * need:: COMP_BOOT_0007 COMP_BOOT_0008
 */

.section .text.boot, "ax"
.global _start
.type _start, %function
_start:
    /* All raspi4b cores enter here. Save the DTB pointer (x0 at entry) and
     * park every core except core 0 until the SMP bring-up releases them. */
    mov     x19, x0                     /* DTB pointer from the boot loader */
    mrs     x20, mpidr_el1              /* affinity: Aff3:Aff2:Aff1:Aff0 */
    ldr     x21, =0xFF00FFFFFF
    and     x20, x20, x21
    cbz     x20, 1f                     /* core 0 continues, others park */

9:  wfe                                 /* secondary core park loop */
    b       9b

1:  /* EL3: select AArch64 for lower ELs, enable EL1 timers, drop to EL1. */
    mrs     x0, CurrentEL
    cmp     x0, #0xc
    b.ne    2f
    mov     x0, #(1 << 10)              /* SCR_EL3.RW: lower ELs AArch64 */
    orr     x0, x0, #(1 << 0)           /* SCR_EL3.NS: non-secure EL1 */
    msr     scr_el3, x0
    mov     x0, #(1 << 31)              /* HCR_EL2.RW: EL1 is AArch64 */
    msr     hcr_el2, x0
    mrs     x0, cnthctl_el2
    orr     x0, x0, #0x3                /* EL1PCTEN | EL1PCEN */
    msr     cnthctl_el2, x0
    msr     cntvoff_el2, xzr
    msr     cnthp_ctl_el2, xzr          /* disable the EL2 hyp timer */
    mov     x0, #0x3c5                  /* SPSR: EL1h, DAIF masked */
    msr     spsr_el3, x0
    isb
    ldr     x0, =3f
    msr     elr_el3, x0
    eret

2:  /* EL2: select AArch64 for EL1 and route the physical timer to EL1. */
    cmp     x0, #0x8
    b.ne    3f                          /* already at EL1 */
    mov     x0, #(1 << 31)              /* HCR_EL2.RW: EL1 is AArch64 */
    msr     hcr_el2, x0
    mrs     x0, cnthctl_el2
    orr     x0, x0, #0x3                /* EL1PCTEN | EL1PCEN */
    msr     cnthctl_el2, x0
    msr     cntvoff_el2, xzr
    msr     cnthp_ctl_el2, xzr          /* disable the EL2 hyp timer */
    mov     x0, #0x3c5                  /* SPSR: EL1h, DAIF masked */
    msr     spsr_el2, x0
    isb
    ldr     x0, =3f
    msr     elr_el2, x0
    eret

3:  /* EL1 from here on. Start with MMU and caches off. */
    msr     sctlr_el1, xzr
    ic      iallu
    dsb     ish
    isb
    ldr     x0, =__stack_top
    mov     sp, x0

    /* Zero the BSS before any C code runs. */
    ldr     x0, =__bss_start
    ldr     x1, =__bss_end
    cbz     x0, 4f
6:  cmp     x0, x1
    b.hs    4f
    str     xzr, [x0], #8
    b       6b

4:  mov     x0, x19                     /* first argument: DTB physical */
    bl      kmain_arm64
5:  wfi                                 /* kmain must not return */
    b       5b

.size _start, . - _start
