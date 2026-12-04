/* Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com> */
/* SPDX-License-Identifier: MIT */

/* Microkernel dynamic test executable entry (freestanding ET_DYN with
 * PT_INTERP, AArch64 AAPCS64). The kernel-built stack layout matches crt0.S:
 * SP points at argc on entry and stays 16-byte aligned; ld.so jumps here with
 * the same stack. */

.section .text
.globl _start
.type _start, @function
_start:
    mov x29, xzr                    /* mark outermost frame */
    mov x0, sp                      /* arg: pointer to argc block */
    bl dyn_main
.Lhang:
    wfi
    b .Lhang
.size _start, . - _start
