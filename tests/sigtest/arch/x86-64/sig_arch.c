/**
 * @file     sig_arch.c
 * @brief    x86-64 signal GPR, SIMD, Red Zone, and XSAVE sanitization probes
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "sig_arch.h"

/* Must match sizeof(sig_frame_t) in kernel/arch/x86-64/arch_trapframe.h. */
#define X86_SIG_FRAME_BYTES 208u
#define X86_SIG_FRAME_FPU_SIZE_OFF 192u

void sig_arch_clobber_regs(void) {
    uint64_t poison = 0xDEADBEEFCAFEBABEULL;
    __asm__ volatile("movq %0, %%xmm0\n\t"
                     "movq %0, %%rcx\n\t"
                     "movq %0, %%r11\n\t"
                     :
                     : "r"(poison)
                     : "xmm0", "rcx", "r11", "memory");
}

void sig_arch_spin_probe(volatile sig_atomic_t *flag, volatile uint32_t *armed,
                         sig_arch_probe_t *out) {
    const uint64_t w_gpr1 = SIG_ARCH_WANT_GPR1;
    const uint64_t w_gpr2 = SIG_ARCH_WANT_GPR2;
    const uint64_t w_simd = SIG_ARCH_WANT_SIMD;
    const uint64_t w_rz_hi = SIG_ARCH_WANT_RZ_HI;
    const uint64_t w_rz_lo = SIG_ARCH_WANT_RZ_LO;
    uint64_t g_gpr1 = 0;
    uint64_t g_gpr2 = 0;
    uint64_t g_simd = 0;
    uint64_t g_rz_hi = 0;
    uint64_t g_rz_lo = 0;

    /* Populate the 128-byte Red Zone, RCX, R11, and XMM0 before arming the
     * sender process so SIGUSR1 always interrupts live register/Red-Zone state.
     */
    __asm__ volatile(
        "movq %[w_rz_hi], %%rax\n\t"
        "movq %%rax, -8(%%rsp)\n\t"
        "movq %[w_rz_lo], %%rax\n\t"
        "movq %%rax, -128(%%rsp)\n\t"
        "movq %[w_simd], %%xmm0\n\t"
        "movq %[w_rcx], %%rcx\n\t"
        "movq %[w_r11], %%r11\n\t"
        "movl $1, (%[armed])\n\t"
        "movl $500000000, %%edx\n\t"
        "1:\n\t"
        "movl (%[flag]), %%eax\n\t"
        "testl %%eax, %%eax\n\t"
        "jnz 2f\n\t"
        "pause\n\t"
        "decl %%edx\n\t"
        "jnz 1b\n\t"
        "2:\n\t"
        "movq %%rcx, %[g_rcx]\n\t"
        "movq %%r11, %[g_r11]\n\t"
        "movq %%xmm0, %[g_simd]\n\t"
        "movq -8(%%rsp), %%rax\n\t"
        "movq %%rax, %[g_rz_hi]\n\t"
        "movq -128(%%rsp), %%rax\n\t"
        "movq %%rax, %[g_rz_lo]\n\t"
        : [g_rcx] "=m"(g_gpr1), [g_r11] "=m"(g_gpr2), [g_simd] "=m"(g_simd),
          [g_rz_hi] "=m"(g_rz_hi), [g_rz_lo] "=m"(g_rz_lo)
        : [w_rcx] "m"(w_gpr1), [w_r11] "m"(w_gpr2), [w_simd] "m"(w_simd),
          [w_rz_hi] "m"(w_rz_hi), [w_rz_lo] "m"(w_rz_lo), [flag] "r"(flag),
          [armed] "r"(armed)
        : "rax", "rdx", "rcx", "r11", "xmm0", "cc", "memory");

    out->gpr1 = g_gpr1;
    out->gpr2 = g_gpr2;
    out->simd = g_simd;
    out->rz_hi = g_rz_hi;
    out->rz_lo = g_rz_lo;
}

static volatile sig_atomic_t g_xsave_poisoned;

/* Called by xsave_poison_entry with frame_va = handler entry RSP + 8. */
__attribute__((used)) static void xsave_poison_body(uint8_t *frame) {
    uint64_t fpu_size = 0;
    memcpy(&fpu_size, frame + X86_SIG_FRAME_FPU_SIZE_OFF, sizeof(fpu_size));
    if (fpu_size < 576u) {
        return;
    }
    uint8_t *xsave = frame + X86_SIG_FRAME_BYTES;
    uint32_t bad_mxcsr = 0xFFFF1F80u;
    uint64_t bad_xstate_bv = ~0ULL;
    uint64_t bad_xcomp_bv = (1ULL << 63);
    memcpy(xsave + 24u, &bad_mxcsr, sizeof(bad_mxcsr));
    memcpy(xsave + 512u, &bad_xstate_bv, sizeof(bad_xstate_bv));
    memcpy(xsave + 520u, &bad_xcomp_bv, sizeof(bad_xcomp_bv));
    memset(xsave + 528u, 0xA5, 48u);
    g_xsave_poisoned = 1;
}

__attribute__((naked)) static void xsave_poison_entry(int sig
                                                      __attribute__((unused))) {
    __asm__ volatile("leaq 8(%%rsp), %%rdi\n\t"
                     "subq $8, %%rsp\n\t"
                     "callq %P0\n\t"
                     "addq $8, %%rsp\n\t"
                     "ret\n\t"
                     :
                     : "i"(xsave_poison_body));
}

int sig_arch_test_xsave_sanitize(void) {
    pid_t cp = fork();
    if (cp < 0) {
        printf("[FAIL] sigtest xsave sanitize fork failed\n");
        return -1;
    }
    if (cp == 0) {
        g_xsave_poisoned = 0;
        struct sigaction sa = {0};
        sa.sa_handler = xsave_poison_entry;
        sigemptyset(&sa.sa_mask);
        if (sigaction(SIGUSR1, &sa, NULL) != 0) {
            _exit(2);
        }
        if (raise(SIGUSR1) != 0 || g_xsave_poisoned != 1) {
            _exit(3);
        }
        _exit(0);
    }
    int st = 0;
    if (waitpid(cp, &st, 0) != cp || !WIFEXITED(st) || WEXITSTATUS(st) != 0) {
        printf("[FAIL] sigtest xsave sanitize child st=0x%x\n", st);
        return -1;
    }
    return 0;
}
