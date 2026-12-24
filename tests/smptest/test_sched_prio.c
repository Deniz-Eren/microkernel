/**
 * @file     test_sched_prio.c
 * @brief    Direct Ring 3 sched_yield alternation and priority preemption tests
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: VER_PROC_0001 VER_PROC_0007 VER_PROC_0012 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/microkernel.h>
#include <sys/thread.h>
#include <sys/vm.h>
#include <time.h>

#define YIELD_MAX_WORKERS 8u
#define YIELD_ROUNDS_PER_WORKER 30u
#define PREEMPT_MAX_CPUS 4u
#define PREEMPT_LOW_PRIO 100
#define PREEMPT_HIGH_PRIO 200
#define PREEMPT_LOW_ITERS 1000000u
#define PREEMPT_HIGH_ITERS 4000000u
#define PREEMPT_TIMEOUT_NS 15000000000ULL

typedef struct {
    uint32_t nworkers;
    uint32_t expected_done;
    volatile uint32_t abort_flag;
    volatile uint32_t turn;
    volatile uint32_t total_yields;
    volatile uint32_t rounds[YIELD_MAX_WORKERS];
    volatile uint32_t done;
    volatile uint32_t all_done;
    volatile uint32_t fail;
} yield_ctx_t;

typedef struct {
    yield_ctx_t *yc;
    uint32_t idx;
} yield_arg_t;

typedef struct {
    uint32_t ncpus;
    uint32_t expected_total;
    volatile uint32_t high_armed;
    volatile uint32_t all_high_armed;
    volatile uint32_t low_running;
    volatile uint32_t high_gate;
    volatile uint32_t low_go;
    volatile uint32_t high_entered;
    volatile uint32_t low_finished_early;
    volatile uint32_t timed_out;
    volatile uint32_t finish_seq;
    volatile uint32_t high_order[PREEMPT_MAX_CPUS];
    volatile uint32_t low_order[PREEMPT_MAX_CPUS];
    volatile uint32_t high_done;
    volatile uint32_t low_done;
    volatile uint32_t total_done;
    volatile uint32_t all_done;
    volatile uint32_t abort_flag;
} preempt_ctx_t;

typedef struct {
    preempt_ctx_t *pc;
    uint32_t idx;
} preempt_arg_t;

/* Static contexts guarantee worker threads never touch an unwound stack frame
 * during final exit. */
static yield_ctx_t g_yield_ctx;
static yield_arg_t g_yield_args[YIELD_MAX_WORKERS];
static preempt_ctx_t g_preempt_ctx;
static preempt_arg_t g_low_args[PREEMPT_MAX_CPUS];
static preempt_arg_t g_high_args[PREEMPT_MAX_CPUS];

static void sched_thread_exit(void) {
    (void)__sys1(SYS_THREAD_EXIT, 0);
    for (;;) {
    }
}

static uint64_t monotonic_ns(void) {
    struct timespec ts = {0, 0};
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0ULL;
    }
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

static void burn_cpu(uint32_t iters) {
    volatile uint32_t acc = 0u;
    for (uint32_t i = 0; i < iters; i++) {
        acc += i ^ 0x5Au;
    }
    (void)acc;
}

static void yield_worker(void *arg) {
    yield_arg_t *ya = (yield_arg_t *)arg;
    yield_ctx_t *yc = ya->yc;
    uint32_t idx = ya->idx;
    uint32_t total = yc->nworkers * YIELD_ROUNDS_PER_WORKER;
    uint32_t max_yields = total * yc->nworkers * 4u;

    while (!__atomic_load_n(&yc->abort_flag, __ATOMIC_ACQUIRE)) {
        uint32_t cur = __atomic_load_n(&yc->turn, __ATOMIC_ACQUIRE);
        if (cur >= total) {
            break;
        }
        if (cur % yc->nworkers == idx) {
            __atomic_fetch_add(&yc->rounds[idx], 1u, __ATOMIC_RELAXED);
            __atomic_store_n(&yc->turn, cur + 1u, __ATOMIC_RELEASE);
        }
        long yr = __sys0(SYS_SCHED_YIELD);
        if (yr != 0) {
            printf("[FAIL] smptest SYS_SCHED_YIELD returned %ld\n", yr);
            __atomic_store_n(&yc->fail, 1u, __ATOMIC_RELEASE);
            __atomic_store_n(&yc->abort_flag, 1u, __ATOMIC_RELEASE);
            break;
        }
        uint32_t ny =
            __atomic_fetch_add(&yc->total_yields, 1u, __ATOMIC_RELAXED) + 1u;
        if (ny > max_yields) {
            printf("[FAIL] smptest SYS_SCHED_YIELD did not switch "
                   "(yields=%u > max=%u)\n",
                   ny, max_yields);
            __atomic_store_n(&yc->fail, 1u, __ATOMIC_RELEASE);
            __atomic_store_n(&yc->abort_flag, 1u, __ATOMIC_RELEASE);
            break;
        }
    }
    uint32_t done = __atomic_fetch_add(&yc->done, 1u, __ATOMIC_ACQ_REL) + 1u;
    if (done == yc->expected_done) {
        __atomic_store_n(&yc->all_done, 1u, __ATOMIC_RELEASE);
        (void)__sys5(SYS_FUTEX, (long)(uintptr_t)&yc->all_done, FUTEX_WAKE, 1,
                     0, 0);
    }
    sched_thread_exit();
}

static void preempt_finish_common(preempt_ctx_t *pc) {
    uint32_t done =
        __atomic_fetch_add(&pc->total_done, 1u, __ATOMIC_ACQ_REL) + 1u;
    if (done == pc->expected_total) {
        __atomic_store_n(&pc->all_done, 1u, __ATOMIC_RELEASE);
        (void)__sys5(SYS_FUTEX, (long)(uintptr_t)&pc->all_done, FUTEX_WAKE, 1,
                     0, 0);
    }
}

static void preempt_low_worker(void *arg) {
    preempt_arg_t *pa = (preempt_arg_t *)arg;
    preempt_ctx_t *pc = pa->pc;
    uint32_t idx = pa->idx;
    uint32_t ncpus = pc->ncpus;

    uint32_t running =
        __atomic_fetch_add(&pc->low_running, 1u, __ATOMIC_ACQ_REL) + 1u;
    if (running == ncpus) {
        /* Every online CPU now runs a priority-100 worker; wake all
         * priority-200 workers together so they must preempt every core. */
        __atomic_store_n(&pc->high_gate, 1u, __ATOMIC_RELEASE);
        (void)__sys5(SYS_FUTEX, (long)(uintptr_t)&pc->high_gate, FUTEX_WAKE,
                     (long)ncpus, 0, 0);
    }
    /* Spin non-cooperatively on every CPU until all ncpus high-priority workers
     * have simultaneously preempted these threads and set low_go. */
    uint64_t t0 = monotonic_ns();
    uint32_t spins = 0u;
    while (__atomic_load_n(&pc->low_go, __ATOMIC_ACQUIRE) == 0u &&
           !__atomic_load_n(&pc->abort_flag, __ATOMIC_ACQUIRE)) {
        if ((++spins & 4095u) == 0u &&
            monotonic_ns() - t0 > PREEMPT_TIMEOUT_NS) {
            __atomic_store_n(&pc->timed_out, 1u, __ATOMIC_RELEASE);
            __atomic_store_n(&pc->abort_flag, 1u, __ATOMIC_RELEASE);
            break;
        }
    }

    if (!__atomic_load_n(&pc->abort_flag, __ATOMIC_ACQUIRE)) {
        /* Non-cooperative CPU-bound work (1/4 of the high-priority workload).
         * With priority preemption intact, priority-200 threads starve these
         * workers across multiple ticks and finish first; under broken or
         * round-robin scheduling, these shorter workers finish first. */
        burn_cpu(PREEMPT_LOW_ITERS);
        uint32_t seq =
            __atomic_fetch_add(&pc->finish_seq, 1u, __ATOMIC_ACQ_REL);
        __atomic_store_n(&pc->low_order[idx], seq, __ATOMIC_RELEASE);
        __atomic_fetch_add(&pc->low_done, 1u, __ATOMIC_ACQ_REL);
    }

    preempt_finish_common(pc);
    sched_thread_exit();
}

static void preempt_high_worker(void *arg) {
    preempt_arg_t *pa = (preempt_arg_t *)arg;
    preempt_ctx_t *pc = pa->pc;
    uint32_t idx = pa->idx;
    uint32_t ncpus = pc->ncpus;

    uint32_t armed =
        __atomic_fetch_add(&pc->high_armed, 1u, __ATOMIC_ACQ_REL) + 1u;
    if (armed == ncpus) {
        __atomic_store_n(&pc->all_high_armed, 1u, __ATOMIC_RELEASE);
        (void)__sys5(SYS_FUTEX, (long)(uintptr_t)&pc->all_high_armed,
                     FUTEX_WAKE, 1, 0, 0);
    }

    while (__atomic_load_n(&pc->high_gate, __ATOMIC_ACQUIRE) == 0u &&
           !__atomic_load_n(&pc->abort_flag, __ATOMIC_ACQUIRE)) {
        (void)__sys5(SYS_FUTEX, (long)(uintptr_t)&pc->high_gate, FUTEX_WAIT, 0,
                     0, 0);
    }

    if (!__atomic_load_n(&pc->abort_flag, __ATOMIC_ACQUIRE)) {
        uint32_t entered =
            __atomic_fetch_add(&pc->high_entered, 1u, __ATOMIC_ACQ_REL) + 1u;
        if (entered == ncpus) {
            __atomic_store_n(&pc->low_go, 1u, __ATOMIC_RELEASE);
        }
        /* Require all ncpus high-priority workers on CPU simultaneously without
         * yielding; fails deterministically if any core fails to preempt. */
        uint64_t t0 = monotonic_ns();
        uint32_t spins = 0u;
        while (__atomic_load_n(&pc->high_entered, __ATOMIC_ACQUIRE) < ncpus &&
               !__atomic_load_n(&pc->abort_flag, __ATOMIC_ACQUIRE)) {
            if ((++spins & 4095u) == 0u &&
                monotonic_ns() - t0 > PREEMPT_TIMEOUT_NS) {
                __atomic_store_n(&pc->timed_out, 1u, __ATOMIC_RELEASE);
                __atomic_store_n(&pc->abort_flag, 1u, __ATOMIC_RELEASE);
                break;
            }
        }
        if (!__atomic_load_n(&pc->abort_flag, __ATOMIC_ACQUIRE)) {
            if (__atomic_load_n(&pc->low_done, __ATOMIC_ACQUIRE) != 0u) {
                __atomic_store_n(&pc->low_finished_early, 1u, __ATOMIC_RELEASE);
            }
            burn_cpu(PREEMPT_HIGH_ITERS);
            uint32_t seq =
                __atomic_fetch_add(&pc->finish_seq, 1u, __ATOMIC_ACQ_REL);
            __atomic_store_n(&pc->high_order[idx], seq, __ATOMIC_RELEASE);
            __atomic_fetch_add(&pc->high_done, 1u, __ATOMIC_ACQ_REL);
            /* Hold all ncpus cores at priority 200 until every high worker has
             * recorded its completion order so a faster core cannot free up for
             * a low worker before slower peers finish. */
            t0 = monotonic_ns();
            spins = 0u;
            while (__atomic_load_n(&pc->high_done, __ATOMIC_ACQUIRE) < ncpus &&
                   !__atomic_load_n(&pc->abort_flag, __ATOMIC_ACQUIRE)) {
                if ((++spins & 4095u) == 0u &&
                    monotonic_ns() - t0 > PREEMPT_TIMEOUT_NS) {
                    __atomic_store_n(&pc->timed_out, 1u, __ATOMIC_RELEASE);
                    __atomic_store_n(&pc->abort_flag, 1u, __ATOMIC_RELEASE);
                    break;
                }
            }
        }
    }

    preempt_finish_common(pc);
    sched_thread_exit();
}

static int test_yield_oversubscribed(uint32_t ncpus) {
    uint32_t nworkers = ncpus + 2u;
    if (nworkers > YIELD_MAX_WORKERS) {
        nworkers = YIELD_MAX_WORKERS;
    }
    memset(&g_yield_ctx, 0, sizeof(g_yield_ctx));
    g_yield_ctx.nworkers = nworkers;
    g_yield_ctx.expected_done = nworkers;
    uint32_t spawned = 0u;

    for (uint32_t i = 0; i < nworkers; i++) {
        g_yield_args[i].yc = &g_yield_ctx;
        g_yield_args[i].idx = i;
        if (ThreadSpawn(yield_worker, &g_yield_args[i], PREEMPT_LOW_PRIO) < 0) {
            printf("[FAIL] smptest yield ThreadSpawn %u failed\n", i);
            __atomic_store_n(&g_yield_ctx.abort_flag, 1u, __ATOMIC_RELEASE);
            while (__atomic_load_n(&g_yield_ctx.done, __ATOMIC_ACQUIRE) <
                   spawned) {
                (void)__sys0(SYS_SCHED_YIELD);
            }
            return -1;
        }
        spawned++;
    }
    while (__atomic_load_n(&g_yield_ctx.done, __ATOMIC_ACQUIRE) < spawned) {
        (void)__sys5(SYS_FUTEX, (long)(uintptr_t)&g_yield_ctx.all_done,
                     FUTEX_WAIT, 0, 0, 0);
    }
    uint32_t max_yields = nworkers * YIELD_ROUNDS_PER_WORKER * nworkers * 4u;
    if (g_yield_ctx.fail != 0u || g_yield_ctx.total_yields > max_yields) {
        if (g_yield_ctx.fail == 0u) {
            printf("[FAIL] smptest yield count %u exceeded bound %u\n",
                   g_yield_ctx.total_yields, max_yields);
        }
        return -1;
    }
    for (uint32_t i = 0; i < nworkers; i++) {
        if (g_yield_ctx.rounds[i] != YIELD_ROUNDS_PER_WORKER) {
            printf("[FAIL] smptest yield worker %u rounds=%u want=%u\n", i,
                   g_yield_ctx.rounds[i], YIELD_ROUNDS_PER_WORKER);
            return -1;
        }
    }
    return 0;
}

static int test_priority_preemption(uint32_t ncpus) {
    if (ncpus > PREEMPT_MAX_CPUS) {
        ncpus = PREEMPT_MAX_CPUS;
    }
    memset(&g_preempt_ctx, 0, sizeof(g_preempt_ctx));
    g_preempt_ctx.ncpus = ncpus;
    g_preempt_ctx.expected_total = 2u * ncpus;
    uint32_t high_spawned = 0u;
    uint32_t low_spawned = 0u;

    for (uint32_t i = 0; i < ncpus; i++) {
        g_high_args[i].pc = &g_preempt_ctx;
        g_high_args[i].idx = i;
        if (ThreadSpawn(preempt_high_worker, &g_high_args[i],
                        PREEMPT_HIGH_PRIO) < 0) {
            printf("[FAIL] smptest preempt high ThreadSpawn %u failed\n", i);
            goto abort_drain;
        }
        high_spawned++;
    }
    while (__atomic_load_n(&g_preempt_ctx.high_armed, __ATOMIC_ACQUIRE) <
           high_spawned) {
        (void)__sys5(SYS_FUTEX, (long)(uintptr_t)&g_preempt_ctx.all_high_armed,
                     FUTEX_WAIT, 0, 0, 0);
    }

    for (uint32_t i = 0; i < ncpus; i++) {
        g_low_args[i].pc = &g_preempt_ctx;
        g_low_args[i].idx = i;
        if (ThreadSpawn(preempt_low_worker, &g_low_args[i], PREEMPT_LOW_PRIO) <
            0) {
            printf("[FAIL] smptest preempt low ThreadSpawn %u failed\n", i);
            goto abort_drain;
        }
        low_spawned++;
    }

    /* Sleep off-CPU so all ncpus cores are free for the priority-100 workers
     * and subsequently the priority-200 workers that preempt them. */
    while (__atomic_load_n(&g_preempt_ctx.total_done, __ATOMIC_ACQUIRE) <
           g_preempt_ctx.expected_total) {
        (void)__sys5(SYS_FUTEX, (long)(uintptr_t)&g_preempt_ctx.all_done,
                     FUTEX_WAIT, 0, 0, 0);
    }

    if (g_preempt_ctx.timed_out != 0u || g_preempt_ctx.high_entered != ncpus ||
        g_preempt_ctx.low_finished_early != 0u) {
        printf("[FAIL] smptest simultaneous preemption check failed "
               "(timeout=%u high_entered=%u/%u early_low=%u)\n",
               g_preempt_ctx.timed_out, g_preempt_ctx.high_entered, ncpus,
               g_preempt_ctx.low_finished_early);
        return -1;
    }

    uint32_t max_high = 0u;
    uint32_t min_low = UINT32_MAX;
    for (uint32_t i = 0; i < ncpus; i++) {
        if (g_preempt_ctx.high_order[i] > max_high) {
            max_high = g_preempt_ctx.high_order[i];
        }
        if (g_preempt_ctx.low_order[i] < min_low) {
            min_low = g_preempt_ctx.low_order[i];
        }
    }
    if (max_high >= min_low) {
        printf("[FAIL] smptest priority preemption violated "
               "(max_high=%u min_low=%u)\n",
               max_high, min_low);
        return -1;
    }
    return 0;

abort_drain:
    __atomic_store_n(&g_preempt_ctx.abort_flag, 1u, __ATOMIC_RELEASE);
    __atomic_store_n(&g_preempt_ctx.high_gate, 1u, __ATOMIC_RELEASE);
    __atomic_store_n(&g_preempt_ctx.low_go, 1u, __ATOMIC_RELEASE);
    (void)__sys5(SYS_FUTEX, (long)(uintptr_t)&g_preempt_ctx.high_gate,
                 FUTEX_WAKE, (long)PREEMPT_MAX_CPUS, 0, 0);
    while (__atomic_load_n(&g_preempt_ctx.total_done, __ATOMIC_ACQUIRE) <
           high_spawned + low_spawned) {
        (void)__sys0(SYS_SCHED_YIELD);
    }
    return -1;
}

int test_sched_yield_and_prio_preempt(void) {
    struct __k_sys_stats ks = {0};
    if (SysStats(&ks) != 0 || ks.online_cpus == 0u) {
        printf("[FAIL] smptest SysStats failed in sched/prio test\n");
        return -1;
    }
    if (test_yield_oversubscribed(ks.online_cpus) != 0) {
        return -1;
    }
    if (test_priority_preemption(ks.online_cpus) != 0) {
        return -1;
    }
    printf("[OK] sched_yield alternation and priority preemption verified\n");
    return 0;
}
