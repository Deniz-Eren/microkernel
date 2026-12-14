/**
 * @file     arch_trapframe.h
 * @brief    arm64 saved CPU trapframe register layout and portable accessors
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_BOOT_0002 */

#include <stdint.h>

/* Register frame saved by the EL1 vector stubs in vectors.S (and synthesized
 * for thread start). Memory layout, low -> high addresses: x0..x30, then the
 * interrupted stack pointer and the EL1 exception system registers. The frame
 * size is a multiple of 16 so every exception and call boundary keeps the stack
 * pointer 16-byte aligned (AAPCS64). vectors.S mirrors these offsets; arch.c
 * asserts the size and alignment. */
typedef struct trapframe {
    uint64_t x0, x1, x2, x3, x4, x5, x6, x7;
    uint64_t x8, x9, x10, x11, x12, x13, x14, x15;
    uint64_t x16, x17, x18, x19, x20, x21, x22, x23;
    uint64_t x24, x25, x26, x27, x28, x29, x30;
    uint64_t sp;   /* interrupted SP: SP_EL0 from lower EL, SP_EL1 otherwise */
    uint64_t elr;  /* ELR_EL1: resumed PC */
    uint64_t spsr; /* SPSR_EL1: interrupted PSTATE */
    uint64_t esr;  /* ESR_EL1: exception syndrome */
    uint64_t far;  /* FAR_EL1: faulting virtual address */
} trapframe_t;

/* SPSR_EL1 M[3:0] fields for the exception levels this port uses (ARM_ARM
 * D1.8.2): EL0t with SP_EL0, and EL1h with SP_EL1. DAIF sits in bits [9:6]. */
#define ARM64_SPSR_M_EL0T 0x0ULL
#define ARM64_SPSR_M_EL1H 0x5ULL
#define ARM64_SPSR_DAIF_SHIFT 6
#define ARM64_SPSR_DAIF_MASK (0xFULL << ARM64_SPSR_DAIF_SHIFT)

/* FPCR flush-to-zero bit (ARM_ARM D19.2.27). The NEON/FP isolation self test
 * toggles it across context switches. */
#define ARM64_FPCR_FZ (1ULL << 24)

/* NEON/FP state image (switch.S arm64_fpu_save/arm64_fpu_restore): q0..q31
 * followed by fpcr and fpsr as one 64-bit pair. */
#define ARM64_FPU_STATE_SIZE 528u
#define ARM64_FPU_STATE_ALIGN 16u

static inline int arch_tf_is_user(const trapframe_t *tf) {
    return (tf->spsr & 0xFULL) == ARM64_SPSR_M_EL0T;
}

/* SVC #0 passes the syscall number in x8 and the arguments in x0..x5 (AAPCS64);
 * the EL0 port wires the syscall dispatch. */
static inline uint64_t arch_tf_syscall_num(const trapframe_t *tf) {
    return tf->x8;
}

static inline uint64_t arch_tf_arg0(const trapframe_t *tf) {
    return tf->x0;
}

static inline uint64_t arch_tf_arg1(const trapframe_t *tf) {
    return tf->x1;
}

static inline uint64_t arch_tf_arg2(const trapframe_t *tf) {
    return tf->x2;
}

static inline uint64_t arch_tf_arg3(const trapframe_t *tf) {
    return tf->x3;
}

static inline uint64_t arch_tf_arg4(const trapframe_t *tf) {
    return tf->x4;
}

static inline uint64_t arch_tf_arg5(const trapframe_t *tf) {
    return tf->x5;
}

static inline void arch_tf_set_ret(trapframe_t *tf, long ret) {
    tf->x0 = (uint64_t)ret;
}

static inline uint64_t arch_tf_user_sp(const trapframe_t *tf) {
    return tf->sp;
}

static inline uint64_t arch_tf_pc(const trapframe_t *tf) {
    return tf->elr;
}

static inline void arch_tf_init_user(trapframe_t *tf, uint64_t entry,
                                     uint64_t arg, uint64_t user_rsp,
                                     uint8_t iopl) {
    /* AArch64 has no x86 IOPL: privilege separation stays in the EL model. */
    (void)iopl;
    tf->x0 = arg;
    tf->sp = user_rsp;
    tf->elr = entry;
    /* EL0t with DAIF clear so the Generic Timer can preempt Ring 3. */
    tf->spsr = ARM64_SPSR_M_EL0T;
}

static inline void arch_tf_setup_fork_child(trapframe_t *dst,
                                            const trapframe_t *src,
                                            uint8_t iopl) {
    (void)iopl;
    *dst = *src;
    dst->x0 = 0; /* the child sees the 0 return value */
}

static inline void arch_tf_setup_signal_handler(trapframe_t *tf,
                                                uint64_t handler, unsigned sig,
                                                uint64_t frame_va,
                                                uint64_t restorer,
                                                uint8_t iopl) {
    (void)iopl;
    /* AAPCS64: SP stays 16-byte aligned and the frame sits at SP on handler
     * entry, so __sigreturn_trampoline reads the frame address from SP. The
     * handler returns through the x30 link register (AAELF64 C.1), so the
     * trampoline address rides in x30 instead of a stack slot. */
    tf->sp = frame_va;
    tf->elr = handler;
    tf->x30 = restorer;
    tf->x0 = sig;
    tf->spsr = ARM64_SPSR_M_EL0T;
}

/* AAPCS64 has no red zone below SP_EL0. */
#define ARCH_SIG_REDZONE_SIZE 0ULL

/* Sanitize a sig_frame_t restored from Ring 3: Ring 3 keeps only the NZCV
 * condition flags, and the return always resumes at EL0t with DAIF clear so the
 * Generic Timer can preempt the thread (ARM_ARM D1.8.2). */
static inline void arch_tf_sanitize_sigreturn(trapframe_t *tf, uint8_t iopl) {
    (void)iopl;
    tf->spsr = (tf->spsr & 0xF0000000ULL) | ARM64_SPSR_M_EL0T;
}

/* Kernel/user shared signal frame: the saved trapframe, the signal number, the
 * saved blocked-signal mask, and the saved NEON/FP image byte count (stored
 * immediately after this header). The size stays a multiple of 16 (AAPCS64). */
typedef struct sig_frame {
    trapframe_t tf;
    uint64_t sig;
    uint64_t saved_mask;
    uint64_t fpu_size;
    uint64_t fpu_reserved;
} sig_frame_t;

/* switch_to saves x19-x30 (12 registers, 96 bytes) below the new trapframe. The
 * 96-byte callee frame keeps the stack pointer 16-byte aligned. */
#define ARCH_SWITCH_FRAME_SIZE 96

/* Reserve and initialize the switch_to callee frame at the top of a new
 * thread's kernel stack. Writes the bootstrap entry into the x30 slot, stores
 * the initial kernel_rsp through kernel_rsp, and returns the trapframe location
 * just below kstack_top. */
static inline trapframe_t *arch_thread_stack_init(uint64_t kstack_top,
                                                  uint64_t bootstrap,
                                                  uint64_t *kernel_rsp) {
    uint64_t *sp =
        (uint64_t *)(kstack_top - ARCH_SWITCH_FRAME_SIZE - sizeof(trapframe_t));
    *kernel_rsp = (uint64_t)sp;
    sp[11] = bootstrap; /* x30 slot: the resume returns through it */
    return (trapframe_t *)(sp + 12);
}
