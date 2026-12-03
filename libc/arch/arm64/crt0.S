/* Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com> */
/* SPDX-License-Identifier: MIT */

/* Microkernel user-space C runtime entry (AArch64, AAPCS64).
 * The kernel builds the initial stack: [argc][argv...][NULL][envp...][NULL]
 * [auxv pairs...][AT_NULL]. SP points at argc on entry and stays 16-byte
 * aligned per AAPCS64. */

.section .text
.globl _start
.type _start, @function
_start:
    mov x29, xzr                    /* mark outermost frame */
    mov x0, sp                      /* arg: pointer to argc block */
    bl __libc_start_main
.Lhang:
    wfi
    b .Lhang
.size _start, . - _start

/* Signal return trampoline: the kernel installs this address in the handler's
 * LR (x30). On entry SP points at the kernel-built sig_frame_t and stays
 * 16-byte aligned (AAPCS64). */
.globl __sigreturn_trampoline
.type __sigreturn_trampoline, @function
__sigreturn_trampoline:
    mov x0, sp                      /* arg: sig_frame_t address */
    mov w8, #23                     /* SYS_SIGRETURN */
    svc #0
.Lsighang:
    wfi
    b .Lsighang
.size __sigreturn_trampoline, . - __sigreturn_trampoline
