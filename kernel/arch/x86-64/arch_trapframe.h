/**
 * @file     arch_trapframe.h
 * @brief    x86-64 saved CPU trapframe register layout and portable accessors
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_BOOT_0002 */

#include <stdint.h>
#include "gdt.h"

/* Register frame pushed by the IDT stubs (and synthesized for syscalls). Memory
 * layout, low -> high addresses, matches push order in isr.S. */
typedef struct trapframe {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rbp, rdi, rsi, rdx, rcx, rbx, rax;
    uint64_t vec, err;
    uint64_t rip, cs, rflags, rsp, ss;
} trapframe_t;

static inline int arch_tf_is_user(const trapframe_t *tf) {
    return (tf->cs & 3ULL) != 0ULL;
}

static inline uint64_t arch_tf_syscall_num(const trapframe_t *tf) {
    return tf->rax;
}

static inline uint64_t arch_tf_arg0(const trapframe_t *tf) {
    return tf->rdi;
}

static inline uint64_t arch_tf_arg1(const trapframe_t *tf) {
    return tf->rsi;
}

static inline uint64_t arch_tf_arg2(const trapframe_t *tf) {
    return tf->rdx;
}

static inline uint64_t arch_tf_arg3(const trapframe_t *tf) {
    return tf->r10;
}

static inline uint64_t arch_tf_arg4(const trapframe_t *tf) {
    return tf->r8;
}

static inline uint64_t arch_tf_arg5(const trapframe_t *tf) {
    return tf->r9;
}

static inline void arch_tf_set_ret(trapframe_t *tf, long ret) {
    tf->rax = (uint64_t)ret;
}

static inline uint64_t arch_tf_user_sp(const trapframe_t *tf) {
    return tf->rsp;
}

static inline uint64_t arch_tf_pc(const trapframe_t *tf) {
    return tf->rip;
}

static inline void arch_tf_init_user(trapframe_t *tf, uint64_t entry,
                                     uint64_t arg, uint64_t user_rsp,
                                     uint8_t iopl) {
    tf->rip = entry;
    tf->rdi = arg;
    tf->rsp = user_rsp;
    tf->cs = GDT_UCODE | 3ULL;
    tf->ss = GDT_UDATA | 3ULL;
    tf->rflags = 0x202ULL | (((uint64_t)iopl & 3ULL) << 12);
}

static inline void arch_tf_setup_fork_child(trapframe_t *dst,
                                            const trapframe_t *src,
                                            uint8_t iopl) {
    *dst = *src;
    dst->rax = 0;
    dst->cs = GDT_UCODE | 3ULL;
    dst->ss = GDT_UDATA | 3ULL;
    dst->rflags = (src->rflags & ~(uint64_t)(3ULL << 12)) | 0x202ULL |
                  (((uint64_t)iopl & 3ULL) << 12);
}

static inline void arch_tf_setup_signal_handler(trapframe_t *tf,
                                                uint64_t handler, unsigned sig,
                                                uint64_t frame_va,
                                                uint64_t restorer,
                                                uint8_t iopl) {
    (void)restorer;
    /* The handler returns through the return-address slot below the frame: ret
     * pops the trampoline address that signal.c pushed at frame_va - 8. */
    tf->rsp = frame_va - 8;
    tf->rip = handler;
    tf->rdi = sig;
    tf->rax = 0;
    tf->rflags = 0x202ULL | (((uint64_t)iopl & 3ULL) << 12);
}

/* Sanitize a sig_frame_t restored from Ring 3: force the user code and data
 * segments and rebuild the flags word from the arithmetic bits plus the
 * thread's stored IOPL, so a tampered frame cannot re-enter ring 0, mask
 * interrupts, or set a debug trap. */
static inline void arch_tf_sanitize_sigreturn(trapframe_t *tf, uint8_t iopl) {
    tf->cs = GDT_UCODE | 3ULL;
    tf->ss = GDT_UDATA | 3ULL;
    tf->rflags =
        (tf->rflags & 0x40CD5ULL) | 0x202ULL | (((uint64_t)iopl & 3ULL) << 12);
}

/* Kernel/user shared signal frame: the interrupted trapframe register image
 * plus the signal number and the saved blocked-signal mask. sys_sigreturn
 * copies the trapframe prefix back into the live frame. */
typedef struct sig_frame {
    uint64_t gpr[15]; /* rax rbx rcx rdx rsi rdi rbp r8..r15 (tf order) */
    uint64_t vec, err;
    uint64_t rip, cs, rflags, rsp, ss;
    uint64_t sig;
    uint64_t saved_mask; /* saved blocked_signals (keeps 16-byte alignment) */
} sig_frame_t;

/* switch_to pushes 6 callee-saved registers and the return address (7 slots, 56
 * bytes) below the new trapframe. */
#define ARCH_SWITCH_FRAME_SIZE 56

/* Reserve and initialize the switch_to callee frame at the top of a new
 * thread's kernel stack. Writes the bootstrap entry into the return-address
 * slot, stores the initial kernel_rsp through kernel_rsp, and returns the
 * trapframe location just below kstack_top. */
static inline trapframe_t *arch_thread_stack_init(uint64_t kstack_top,
                                                  uint64_t bootstrap,
                                                  uint64_t *kernel_rsp) {
    uint64_t *sp =
        (uint64_t *)(kstack_top - ARCH_SWITCH_FRAME_SIZE - sizeof(trapframe_t));
    *kernel_rsp = (uint64_t)sp;
    sp[6] = bootstrap; /* return-address slot: the resume returns through it */
    return (trapframe_t *)(sp + 7);
}
