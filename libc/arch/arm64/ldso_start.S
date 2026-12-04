/* Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com> */
/* SPDX-License-Identifier: MIT */

/* Microkernel Ring 3 dynamic linker entry (AArch64, AAPCS64). The kernel
 * builds the initial stack: [argc][argv...][NULL][envp...][NULL][auxv
 * pairs...][AT_NULL]. SP points at argc on entry and stays 16-byte aligned;
 * ld.so passes it unchanged to AT_ENTRY. */

.section .text
.globl _start
.type _start, @function
_start:
    mov x29, xzr                    /* mark outermost frame */
    mov x0, sp                      /* arg: pointer to argc block */
    bl ldso_main
.Lhang:
    wfi
    b .Lhang
.size _start, . - _start

/* Jump to the main executable entry with the original kernel-built stack.
 * AAPCS64 args: x0 = entry address, x1 = argc block pointer. */
.globl ldso_jump
.type ldso_jump, @function
ldso_jump:
    mov sp, x1                      /* restore initial stack (SP -> argc) */
    br x0                           /* tail-jump to AT_ENTRY */
.size ldso_jump, . - ldso_jump
