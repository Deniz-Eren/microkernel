/**
 * @file     test_simd.c
 * @brief    Ring 3 arm64 NEON/FP and FPCR/q-register isolation test
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: VER_BOOT_0009 */

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/bootinfo.h>

/* FPCR RMode field bits [23:22] (ARM_ARM D19.2.27). */
#define FPCR_RMODE_MASK 0x00C00000ULL
#define FPCR_RM_RN 0x00000000ULL
#define FPCR_RM_RP 0x00400000ULL /* round toward +inf */
#define FPCR_RM_RM 0x00800000ULL /* round toward -inf */

#define YIELD_ROUNDS 200

typedef struct {
    int id;
    uint64_t target_rmode;
    int ok;
} fpcr_worker_arg_t;

static pthread_barrier_t g_bar;

static uint64_t read_fpcr(void) {
    uint64_t v;
    __asm__ volatile("mrs %0, fpcr" : "=r"(v));
    return v;
}

static void write_fpcr(uint64_t v) {
    __asm__ volatile("msr fpcr, %0" : : "r"(v) : "memory");
}

static const boot_info_t *bootinfo(void) {
    return (const boot_info_t *)(uintptr_t)BOOTINFO_VA;
}

static int verify_bootinfo_and_neon_ops(void) {
    /* The kernel auxv reports the bootinfo window to every Ring 3 image. */
    if (bootinfo()->magic != BOOTINFO_MAGIC) {
        printf("[FAIL] simdtest: bootinfo magic missing\n");
        return -1;
    }

    /* Exact FMA test: (1 + 2^-52)*(1 - 2^-52) - 1 == -2^-104 only with FMA. */
    volatile double a = 1.0 + 0x1.0p-52;
    volatile double b = 1.0 - 0x1.0p-52;
    volatile double c = -1.0;
    double fused;
    __asm__ volatile("fmadd %d0, %d1, %d2, %d3"
                     : "=w"(fused)
                     : "w"((double)a), "w"((double)b), "w"((double)c));
    if (fused != -0x1.0p-104) {
        printf("[FAIL] simdtest: hardware FMA mismatch\n");
        return -1;
    }

    /* 128-bit NEON integer vector add across 4x32-bit lanes. */
    typedef uint32_t v4u32_t __attribute__((vector_size(16)));
    v4u32_t va = {1u, 2u, 3u, 4u};
    v4u32_t vb = {10u, 20u, 30u, 40u};
    v4u32_t vc = va + vb;
    for (int i = 0; i < 4; i++) {
        if (vc[i] != (uint32_t)((i + 1) * 11)) {
            printf("[FAIL] simdtest: NEON vector lane %d mismatch\n", i);
            return -1;
        }
    }

    /* Directed rounding: frintp (toward +inf) and frintm (toward -inf). */
    double up = 0.0;
    double down = 0.0;
    volatile double x = 2.1;
    volatile double y = -2.1;
    __asm__ volatile("frintp %d0, %d1" : "=w"(up) : "w"((double)x));
    __asm__ volatile("frintm %d0, %d1" : "=w"(down) : "w"((double)y));
    if (up != 3.0 || down != -3.0) {
        printf("[FAIL] simdtest: frintp/frintm directed rounding mismatch\n");
        return -1;
    }

    /* NEON libc memcpy/memmove/memset/memcmp across alignments and sizes. */
    static uint8_t src[512];
    static uint8_t dst[512];
    for (size_t i = 0; i < sizeof(src); i++) {
        src[i] = (uint8_t)((i * 37u + 13u) & 0xFFu);
    }
    for (size_t off = 0; off < 32u; off += 7u) {
        for (size_t len = 1u; len <= 257u; len += 31u) {
            memset(dst, 0xA5, sizeof(dst));
            memcpy(dst + off, src + off, len);
            if (memcmp(dst + off, src + off, len) != 0 ||
                dst[off + len] != 0xA5u) {
                printf("[FAIL] simdtest: NEON memcpy/memset mismatch\n");
                return -1;
            }
            memmove(dst + off + 5u, dst + off, len);
            if (memcmp(dst + off + 5u, src + off, len) != 0) {
                printf("[FAIL] simdtest: NEON memmove overlap mismatch\n");
                return -1;
            }
        }
    }

    printf("[OK] arm64 NEON vectors, FMA, and FP rounding verified\n");
    return 0;
}

/* One isolation round: hold the pattern live in q4..q7 across a direct
 * SYS_SCHED_YIELD svc and prove the kernel NEON/FP save/restore preserves every
 * 128-bit register across preemptive context switches. */
static int yield_isolation_round(const uint64_t *expected, uint64_t *observed) {
    register long x8 __asm__("x8") = 54; /* SYS_SCHED_YIELD */
    __asm__ volatile("ldr q4, [%[exp]]\n"
                     "ldr q5, [%[exp]]\n"
                     "ldr q6, [%[exp]]\n"
                     "ldr q7, [%[exp]]\n"
                     "svc #0\n"
                     "eor v5.16b, v5.16b, v4.16b\n"
                     "eor v7.16b, v7.16b, v6.16b\n"
                     "orr v5.16b, v5.16b, v7.16b\n"
                     "orr v4.16b, v4.16b, v5.16b\n"
                     "str q4, [%[obs]]\n"
                     : "+r"(x8)
                     : [exp] "r"(expected), [obs] "r"(observed)
                     : "x0", "memory", "v4", "v5", "v6", "v7");
    return 0;
}

static void *fpcr_worker(void *arg) {
    fpcr_worker_arg_t *w = (fpcr_worker_arg_t *)arg;
    uint64_t expected[2] __attribute__((aligned(16)));
    uint64_t observed[2] __attribute__((aligned(16)));
    uint64_t seed = w->id ? 0xCAFEBABE12340000ULL : 0xDEADBEEF56780000ULL;
    for (int i = 0; i < 2; i++) {
        expected[i] = seed + (uint64_t)i * 0x0101010101010101ULL;
        observed[i] = 0ULL;
    }

    pthread_barrier_wait(&g_bar);
    write_fpcr((read_fpcr() & ~FPCR_RMODE_MASK) | w->target_rmode);

    int mismatches = 0;
    for (int iter = 0; iter < YIELD_ROUNDS; iter++) {
        yield_isolation_round(expected, observed);
        for (int i = 0; i < 2; i++) {
            if (observed[i] != expected[i]) {
                mismatches++;
            }
        }
        if ((read_fpcr() & FPCR_RMODE_MASK) != w->target_rmode) {
            mismatches++;
        }
    }

    write_fpcr((read_fpcr() & ~FPCR_RMODE_MASK) | FPCR_RM_RN);
    w->ok = (mismatches == 0);
    return NULL;
}

int main(void) {
    if (verify_bootinfo_and_neon_ops() != 0) {
        return 1;
    }

    pthread_barrier_init(&g_bar, NULL, 2u);
    fpcr_worker_arg_t a0 = {.id = 0, .target_rmode = FPCR_RM_RP, .ok = 0};
    fpcr_worker_arg_t a1 = {.id = 1, .target_rmode = FPCR_RM_RM, .ok = 0};
    pthread_t t0 = 0;
    pthread_t t1 = 0;
    if (pthread_create(&t0, NULL, fpcr_worker, &a0) != 0 ||
        pthread_create(&t1, NULL, fpcr_worker, &a1) != 0) {
        printf("[FAIL] simdtest: pthread_create failed\n");
        return 1;
    }
    pthread_join(t0, NULL);
    pthread_join(t1, NULL);
    pthread_barrier_destroy(&g_bar);

    if (!a0.ok || !a1.ok) {
        printf("[FAIL] simdtest: FPCR and q-register isolation failed"
               " (%d, %d)\n",
               a0.ok, a1.ok);
        return 1;
    }

    printf("[OK] preemptive FPCR and NEON q-register thread isolation"
           " verified\n");
    return 0;
}
