/**
 * @file     test_el0.c
 * @brief    Freestanding arm64 EL0 svc #0 syscall entry test binary
 *
 * @details  The arm64 boot packs this static AArch64 executable into the
 * ustar boot.tar initrd. The kernel loads it with kernel/core/elf.c
 * (EM_AARCH64), enters it at EL0 through the lower-EL vector slots, and the
 * binary exercises svc #0 syscalls: SYS_DEBUG_LOG, SYS_PROC_GETPID, and
 * SYS_PROC_EXIT. The QEMU boot test asserts the [OK] verdict lines on the
 * PL011 serial log.
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: VER_PROC_0013 */

#include <stdint.h>

/* Syscall numbers shared with libc/include/sys/microkernel.h; the arm64
 * freestanding build cannot include that header until the libc port lands, so
 * the used numbers repeat here. */
#define SYS_DEBUG_LOG 0
#define SYS_PROC_EXIT 14
#define SYS_PROC_GETPID 44

/* AAPCS64 syscall ABI: number in x8, arguments in x0..x5, result in x0. */
static long svc_call2(long nr, long a0, long a1) {
    register long x8 __asm__("x8") = nr;
    register long x0 __asm__("x0") = a0;
    register long x1 __asm__("x1") = a1;
    __asm__ volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1) : "memory", "cc");
    return x0;
}

static long sys_debug_log(const char *buf, uint64_t len) {
    return svc_call2(SYS_DEBUG_LOG, (long)buf, (long)len);
}

static long sys_getpid(void) {
    return svc_call2(SYS_PROC_GETPID, 0, 0);
}

static void sys_exit(int code) {
    svc_call2(SYS_PROC_EXIT, code, 0);
    for (;;) {
        __asm__ volatile("wfi");
    }
}

static uint64_t kstrlen(const char *s) {
    uint64_t n = 0;
    while (s[n] != '\0') {
        n++;
    }
    return n;
}

static void puts(const char *s) {
    sys_debug_log(s, kstrlen(s));
}

/* Render one unsigned value in decimal after a prefix, for diagnostics. */
static void puts_u64(const char *prefix, uint64_t v, const char *suffix) {
    char buf[64];
    uint64_t n = 0;
    while (prefix[n] != '\0' && n < sizeof(buf) - 24u) {
        buf[n] = prefix[n];
        n++;
    }
    char digits[20];
    int d = 0;
    do {
        digits[d++] = (char)('0' + (v % 10u));
        v /= 10u;
    } while (v != 0u && d < 20);
    while (d > 0) {
        buf[n++] = digits[--d];
    }
    for (uint64_t i = 0; suffix[i] != '\0' && n < sizeof(buf) - 1u; i++) {
        buf[n++] = suffix[i];
    }
    buf[n] = '\0';
    sys_debug_log(buf, n);
}

/* Failures print a !!! line and exit nonzero so the QEMU test fails on the
 * fatal pattern or the missing [OK] verdicts. */
static void fail(const char *what, long got, long want) {
    puts("!!! el0test ");
    puts(what);
    puts_u64(" got=", (uint64_t)got, "");
    puts_u64(" want=", (uint64_t)want, "\n");
    sys_exit(1);
}

void _start(void) {
    static const char hello[] = "[el0] hello from Ring 3 (aarch64)\n";
    long r = sys_debug_log(hello, sizeof(hello) - 1u);
    if (r != (long)(sizeof(hello) - 1u)) {
        fail("debug_log", r, (long)(sizeof(hello) - 1u));
    }
    puts("[OK] arm64 EL0 svc #0 debug log verified\n");

    r = sys_getpid();
    if (r <= 0) {
        fail("getpid", r, 1);
    }
    puts_u64("[OK] arm64 EL0 getpid verified (pid=", (uint64_t)r, ")\n");

    puts("[OK] arm64 EL0 test completed\n");
    sys_exit(0);
}
