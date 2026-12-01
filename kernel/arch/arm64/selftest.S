/* Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com> */
/* SPDX-License-Identifier: MIT */

/*
 * arm64 scheduler self-test support: the EL1 kernel-thread trampoline and
 * the NEON/FP register helpers behind the QEMU raspi4b context-switch and
 * NEON/FP isolation checks. The trampoline mirrors thread_bootstrap for
 * threads that stay in EL1: it finalizes the outgoing switch state, enables
 * IRQs, and calls the test entry with its argument. Test entries never
 * return; they park on WFE when they finish.
 *
 * need:: COMP_PROC_0001
 */

/* Explicit SIMD instructions in this file run by design; the kernel C
 * files stay -mgeneral-regs-only. */
.arch armv8-a+fp+simd

.section .text
.balign 16

/*
 * EL1 kernel-thread trampoline: x19 = entry, x20 = arg. The self test
 * writes both values into the switch_to callee frame slots below the
 * thread's trapframe, so they arrive through the switch_to restore.
 */
.globl arm64_kthread_trampoline
.type arm64_kthread_trampoline, %function
arm64_kthread_trampoline:
    stp     x29, x30, [sp, #-16]!
    bl      sched_post_switch
    msr     daifclr, #2             /* kernel test threads run IRQ-enabled */
    ldp     x29, x30, [sp], #16
    mov     x0, x20
    blr     x19
1:  wfe
    b       1b
.size arm64_kthread_trampoline, . - arm64_kthread_trampoline

/*
 * void arm64_qfill(uint64_t pattern) - broadcast the low pattern byte into
 * all 32 vector registers. Runs at EL1 under CPACR_EL1.FPEN = 0b11.
 */
.globl arm64_qfill
.type arm64_qfill, %function
arm64_qfill:
    .irp i, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    dup     v\i\().16b, w0
    .endr
    ret
.size arm64_qfill, . - arm64_qfill

/*
 * uint64_t arm64_qcheck(uint64_t pattern) - returns 0 when every checked
 * vector register still holds the low pattern byte in all 16 lanes, and
 * 1 + <register number> after the first mismatch otherwise. v16 and v17
 * serve as scratch, so the check covers q0..q15 and q18..q31; switch_to
 * still saves and restores all 32 registers.
 */
.globl arm64_qcheck
.type arm64_qcheck, %function
arm64_qcheck:
    dup     v16.16b, w0
    mov     x9, xzr
    .irp i, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    cmeq    v17.16b, v\i\().16b, v16.16b
    uminv   b17, v17.16b
    umov    w10, v17.b[0]
    cmp     w10, #0xFF
    b.eq    1f
    mov     x9, #\i\()+1
1:
    .endr
    mov     x0, x9
    ret
.size arm64_qcheck, . - arm64_qcheck

/*
 * uint64_t arm64_fpcr_read(void) - current FPCR value.
 */
.globl arm64_fpcr_read
.type arm64_fpcr_read, %function
arm64_fpcr_read:
    mrs     x0, fpcr
    ret
.size arm64_fpcr_read, . - arm64_fpcr_read

/*
 * void arm64_fpcr_write(uint64_t value) - replace the FPCR value.
 */
.globl arm64_fpcr_write
.type arm64_fpcr_write, %function
arm64_fpcr_write:
    msr     fpcr, x0
    ret
.size arm64_fpcr_write, . - arm64_fpcr_write
