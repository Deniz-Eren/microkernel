/* Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com> */
/* SPDX-License-Identifier: MIT */

/*
 * arm64 callee-saved context switch, thread bootstrap, and NEON/FP state
 * helpers. The frame layout matches kernel/include/kernel/sched.h:
 *   TCB_KRSP (32) : kernel_rsp   (asserted in sched.c via _Static_assert)
 *   TCB_FPU  (40) : fpu_area     (pointer to 16-byte aligned NEON/FP image)
 * switch_to saves x19-x30 (12 registers, 96 bytes) so the frame stays
 * 16-byte aligned at every call and exception boundary (AAPCS64).
 *
 * need:: COMP_PROC_0001 COMP_PROC_0012
 */

.set TCB_KRSP, 32
.set TCB_FPU,  40

/* The NEON/FP image helpers execute explicit SIMD instructions even though
 * the kernel C files compile with -mgeneral-regs-only. */
.arch armv8-a+fp+simd

.section .text
.balign 16

/*
 * void arm64_fpu_save(uint8_t *area) - store q0..q31 plus fpcr/fpsr.
 * The image is 528 bytes: 32 vector registers (512 bytes) followed by the
 * two control registers as one 64-bit pair. Kernel C never touches the
 * vector file (-mgeneral-regs-only), so this code owns the only accesses.
 */
.globl arm64_fpu_save
.type arm64_fpu_save, %function
arm64_fpu_save:
    stp     q0, q1, [x0, #0]
    stp     q2, q3, [x0, #32]
    stp     q4, q5, [x0, #64]
    stp     q6, q7, [x0, #96]
    stp     q8, q9, [x0, #128]
    stp     q10, q11, [x0, #160]
    stp     q12, q13, [x0, #192]
    stp     q14, q15, [x0, #224]
    stp     q16, q17, [x0, #256]
    stp     q18, q19, [x0, #288]
    stp     q20, q21, [x0, #320]
    stp     q22, q23, [x0, #352]
    stp     q24, q25, [x0, #384]
    stp     q26, q27, [x0, #416]
    stp     q28, q29, [x0, #448]
    stp     q30, q31, [x0, #480]
    mrs     x1, fpcr
    mrs     x2, fpsr
    add     x3, x0, #512
    stp     x1, x2, [x3]
    ret
.size arm64_fpu_save, . - arm64_fpu_save

/*
 * void arm64_fpu_restore(const uint8_t *area) - load q0..q31 plus fpcr/fpsr.
 */
.globl arm64_fpu_restore
.type arm64_fpu_restore, %function
arm64_fpu_restore:
    ldp     q0, q1, [x0, #0]
    ldp     q2, q3, [x0, #32]
    ldp     q4, q5, [x0, #64]
    ldp     q6, q7, [x0, #96]
    ldp     q8, q9, [x0, #128]
    ldp     q10, q11, [x0, #160]
    ldp     q12, q13, [x0, #192]
    ldp     q14, q15, [x0, #224]
    ldp     q16, q17, [x0, #256]
    ldp     q18, q19, [x0, #288]
    ldp     q20, q21, [x0, #320]
    ldp     q22, q23, [x0, #352]
    ldp     q24, q25, [x0, #384]
    ldp     q26, q27, [x0, #416]
    ldp     q28, q29, [x0, #448]
    ldp     q30, q31, [x0, #480]
    add     x3, x0, #512
    ldp     x1, x2, [x3]
    msr     fpcr, x1
    msr     fpsr, x2
    ret
.size arm64_fpu_restore, . - arm64_fpu_restore

/*
 * void switch_to(tcb_t *prev, tcb_t *next) - never returns on the caller's
 * stack; resumes next at its saved kernel_rsp. Called with g_sched_lock held
 * and IRQs masked; the caller (or thread_bootstrap) runs sched_post_switch()
 * after the switch. The NEON/FP image switch is eager and mirrors the x86-64
 * XSAVE/XRSTOR flow: the outgoing vector file lands in prev->fpu_area before
 * the incoming image loads.
 */
.globl switch_to
.type switch_to, %function
switch_to:
    /* Save the caller's callee-saved registers: 96 bytes, 16-byte aligned. */
    stp     x19, x20, [sp, #-96]!
    stp     x21, x22, [sp, #16]
    stp     x23, x24, [sp, #32]
    stp     x25, x26, [sp, #48]
    stp     x27, x28, [sp, #64]
    stp     x29, x30, [sp, #80]

    /* Record the outgoing kernel stack pointer. */
    mov     x2, sp
    str     x2, [x0, #TCB_KRSP]

    /* Switch the NEON/FP image. x19 is dead here (saved above), so it holds
     * next across the helper calls; the helpers only clobber x0-x2 and lr. */
    mov     x19, x1
    ldr     x0, [x0, #TCB_FPU]
    bl      arm64_fpu_save
    ldr     x0, [x19, #TCB_FPU]
    bl      arm64_fpu_restore

    /* Resume the incoming thread at its saved kernel stack pointer. */
    ldr     x2, [x19, #TCB_KRSP]
    mov     sp, x2
    ldp     x19, x20, [sp]
    ldp     x21, x22, [sp, #16]
    ldp     x23, x24, [sp, #32]
    ldp     x25, x26, [sp, #48]
    ldp     x27, x28, [sp, #64]
    ldp     x29, x30, [sp, #80]
    add     sp, sp, #96
    ret
.size switch_to, . - switch_to

/*
 * First resume of a thread armed by sched.c: the kernel stack holds
 * [12 callee-saved slots (x30 = thread_bootstrap)][trapframe]. Finalize the
 * outgoing switch state and unlock g_sched_lock, then fall into the shared
 * ERET path in vectors.S with sp at the trapframe.
 */
.globl thread_bootstrap
.type thread_bootstrap, %function
thread_bootstrap:
    stp     x29, x30, [sp, #-16]!
    bl      sched_post_switch
    ldp     x29, x30, [sp], #16
    b       arm64_eret_user
.size thread_bootstrap, . - thread_bootstrap

/*
 * void arch_first_switch(uint64_t kernel_rsp) - enter a freshly armed thread
 * without a prior switch_to: pop the callee frame and return through the
 * bootstrap address in the x30 slot.
 */
.globl arch_first_switch
.type arch_first_switch, %function
arch_first_switch:
    mov     sp, x0
    ldp     x19, x20, [sp]
    ldp     x21, x22, [sp, #16]
    ldp     x23, x24, [sp, #32]
    ldp     x25, x26, [sp, #48]
    ldp     x27, x28, [sp, #64]
    ldp     x29, x30, [sp, #80]
    add     sp, sp, #96
    ret
.size arch_first_switch, . - arch_first_switch

/*
 * EL1 kernel-thread trampoline: x19 = entry, x20 = arg. Finalizes the outgoing
 * switch state, enables IRQs, and invokes the EL1 thread entry.
 */
.globl arm64_kthread_trampoline
.type arm64_kthread_trampoline, %function
arm64_kthread_trampoline:
    stp     x29, x30, [sp, #-16]!
    bl      sched_post_switch
    msr     daifclr, #2
    ldp     x29, x30, [sp], #16
    mov     x0, x20
    blr     x19
1:  wfe
    b       1b
.size arm64_kthread_trampoline, . - arm64_kthread_trampoline
