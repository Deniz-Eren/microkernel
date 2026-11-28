/* Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com> */
/* SPDX-License-Identifier: MIT */

/*
 * Microkernel arm64 (BCM2711) kernel entry, QEMU raspi4b startup.
 *
 * need:: COMP_BOOT_0007
 */

.section .text.boot, "ax"
.global _start
.type _start, %function
_start:
    /* All raspi4b cores enter here. Save the DTB pointer (x0 at entry) and
     * park every core except core 0 until the SMP bring-up releases them. */
    mov     x19, x0                     /* DTB pointer from the boot loader */
    mrs     x20, mpidr_el1              /* affinity: Aff2=0 Aff1=0 Aff0=core */
    ubfx    x20, x20, #0, #12           /* keep Aff0:Aff1:Aff2 */
    cbz     x20, 1f                     /* core 0 continues, others park */

2:  wfe                                 /* secondary core park loop */
    b       2b

1:  ldr     x0, =__stack_top
    mov     sp, x0

    /* Zero the BSS before any C code runs. */
    ldr     x0, =__bss_start
    ldr     x1, =__bss_end
    cbz     x0, 4f
3:  cmp     x0, x1
    b.hs    4f
    str     xzr, [x0], #8
    b       3b

4:  mov     x0, x19                     /* first argument: DTB physical */
    bl      kmain_arm64
5:  wfi                                 /* kmain must not return */
    b       5b

.size _start, . - _start
