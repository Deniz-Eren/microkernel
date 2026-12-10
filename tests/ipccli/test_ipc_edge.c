/**
 * @file     test_ipc_edge.c
 * @brief    Direct Ring 3 IPC PI, EFAULT, pulse, and SYS_FUTEX edge-case tests
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: VER_IPC_0001 VER_IPC_0002 VER_IPC_0017 */

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/microkernel.h>
#include <sys/thread.h>
#include <sys/vm.h>
#include <unistd.h>

typedef struct {
    int chanid;
    int connid;
    void *ro_page;
    volatile uint32_t srv_ready;
    volatile uint32_t srv_done;
    volatile uint32_t cli_done;
    volatile uint32_t fail_count;
} ipc_edge_ctx_t;

static void edge_thread_exit(void) {
    (void)__sys1(SYS_THREAD_EXIT, 0);
    for (;;) {
    }
}

static void edge_fail(ipc_edge_ctx_t *ctx, const char *what, long got,
                      long want) {
    printf("[FAIL] ipccli edge %s got=%ld want=%ld\n", what, got, want);
    __atomic_fetch_add(&ctx->fail_count, 1u, __ATOMIC_ACQ_REL);
}

static void ipc_edge_server(void *arg) {
    ipc_edge_ctx_t *ctx = (ipc_edge_ctx_t *)arg;
    uint8_t recv_buf[512];
    uint8_t full_a[512];
    uint8_t full_b[512];
    uint8_t rpat[128];
    for (int i = 0; i < 128; i++) {
        rpat[i] = (uint8_t)(i * 5u + 11u);
    }

    __atomic_store_n(&ctx->srv_ready, 1u, __ATOMIC_RELEASE);

    /* Round 1: staged receive, PI boost to 200, ReadMsgV/WriteMsgV, restore. */
    ipc_recv_info_t info = {0};
    long msgid = ReceiveMsg(ctx->chanid, recv_buf, sizeof(recv_buf), &info);
    if (msgid <= 0) {
        edge_fail(ctx, "recv1", msgid, 1);
        goto done;
    }

    thread_info_t ti = {0};
    if (ThreadGetCtx(0, &ti) != 0 || ti.prio != 200u) {
        edge_fail(ctx, "PI boost", (long)ti.prio, 200);
    }
    for (int i = 0; i < 512; i++) {
        if (recv_buf[i] != (uint8_t)(i * 7u + 3u)) {
            edge_fail(ctx, "staged byte", recv_buf[i],
                      (long)((i * 7u + 3u) & 0xFF));
            break;
        }
    }

    ipc_iov_t riov[2] = {
        {.base = full_a, .len = sizeof(full_a)},
        {.base = full_b, .len = sizeof(full_b)},
    };
    long rv = ReadMsgV((int)msgid, 0, riov, 2);
    if (rv != 1024) {
        edge_fail(ctx, "ReadMsgV", rv, 1024);
    } else {
        for (int i = 0; i < 512; i++) {
            if (full_a[i] != (uint8_t)(i * 7u + 3u) ||
                full_b[i] != (uint8_t)((i + 512) * 7u + 3u)) {
                edge_fail(ctx, "ReadMsgV byte", i, 0);
                break;
            }
        }
    }

    ipc_iov_t wiov[2] = {
        {.base = rpat, .len = 64},
        {.base = rpat + 64, .len = 64},
    };
    rv = WriteMsgV((int)msgid, 0, wiov, 2);
    if (rv != 128) {
        edge_fail(ctx, "WriteMsgV", rv, 128);
    }
    /* Pass NULL/0 to ReplyMsg so the client's 128-byte reply length and data
     * depend strictly on WriteMsgV + reply_written tracking. */
    if (ReplyMsg((int)msgid, NULL, 0) != 0) {
        edge_fail(ctx, "ReplyMsg1", -1, 0);
    }

    memset(&ti, 0, sizeof(ti));
    if (ThreadGetCtx(0, &ti) != 0 || ti.prio != 100u) {
        edge_fail(ctx, "PI restore", (long)ti.prio, 100);
    }

    /* Round 2: reply into client read-only page must fail client with EFAULT.
     */
    msgid = ReceiveMsg(ctx->chanid, recv_buf, 64, &info);
    if (msgid <= 0) {
        edge_fail(ctx, "recv2", msgid, 1);
        goto done;
    }
    if (ReplyMsg((int)msgid, rpat, 64) != 0) {
        edge_fail(ctx, "ReplyMsg2", -1, 0);
    }

    /* Round 3: pulse arrives with msgid == 0 and exact payload (0x42, 7). */
    ipc_pulse_t pulse = {0};
    msgid = ReceiveMsg(ctx->chanid, &pulse, sizeof(pulse), &info);
    if (msgid != 0 || pulse.code != 0x42u || pulse.value != 7u) {
        edge_fail(ctx, "pulse recv", msgid != 0 ? msgid : (long)pulse.code,
                  0x42);
    }

done:
    __atomic_store_n(&ctx->srv_done, 1u, __ATOMIC_RELEASE);
    edge_thread_exit();
}

static void ipc_edge_client(void *arg) {
    ipc_edge_ctx_t *ctx = (ipc_edge_ctx_t *)arg;
    uint8_t sbuf[1024];
    uint8_t rbuf[256];
    for (int i = 0; i < 1024; i++) {
        sbuf[i] = (uint8_t)(i * 7u + 3u);
    }

    while (!__atomic_load_n(&ctx->srv_ready, __ATOMIC_ACQUIRE)) {
        (void)__sys0(SYS_SCHED_YIELD);
    }

    long r = SendMsg(ctx->connid, sbuf, sizeof(sbuf), rbuf, sizeof(rbuf));
    if (r != 128) {
        edge_fail(ctx, "SendMsg1", r, 128);
        goto done;
    }
    for (int i = 0; i < 128; i++) {
        if (rbuf[i] != (uint8_t)(i * 5u + 11u)) {
            edge_fail(ctx, "reply byte", rbuf[i],
                      (long)((i * 5u + 11u) & 0xFF));
            break;
        }
    }

    /* Round 2: reply into read-only client page must return -EFAULT. */
    r = SendMsg(ctx->connid, sbuf, 16, ctx->ro_page, 64);
    if (r != -EFAULT) {
        edge_fail(ctx, "RO reply EFAULT", r, -EFAULT);
    }

    /* Round 3: async pulse payload round-trip. */
    r = SendPulse(ctx->connid, 0x42, 7);
    if (r != 0) {
        edge_fail(ctx, "SendPulse", r, 0);
    }

    /* Round 4: invalid send buffer pointer must return -EFAULT. */
    r = SendMsg(ctx->connid, (const void *)(uintptr_t)0x8u, 32, rbuf, 64);
    if (r != -EFAULT) {
        edge_fail(ctx, "bad send ptr EFAULT", r, -EFAULT);
    }

done:
    __atomic_store_n(&ctx->cli_done, 1u, __ATOMIC_RELEASE);
    edge_thread_exit();
}

typedef struct {
    volatile uint32_t word;
    volatile uint32_t armed;
    volatile uint32_t waiter_done;
    volatile uint32_t waker_done;
    volatile uint32_t fail_count;
} futex_edge_ctx_t;

static void futex_edge_waiter(void *arg) {
    futex_edge_ctx_t *fc = (futex_edge_ctx_t *)arg;

    long r = __sys5(SYS_FUTEX, (long)(uintptr_t)&fc->word, FUTEX_WAIT,
                    (long)0xDEADBEEFu, 0, 0);
    if (r != -EAGAIN) {
        printf("[FAIL] ipccli futex mismatch got=%ld want=%d\n", r, -EAGAIN);
        __atomic_fetch_add(&fc->fail_count, 1u, __ATOMIC_ACQ_REL);
    }

    r = __sys5(SYS_FUTEX, (long)0x8u, FUTEX_WAIT, 1, 0, 0);
    if (r != -EFAULT) {
        printf("[FAIL] ipccli futex bad ptr got=%ld want=%d\n", r, -EFAULT);
        __atomic_fetch_add(&fc->fail_count, 1u, __ATOMIC_ACQ_REL);
    }

    __atomic_store_n(&fc->armed, 1u, __ATOMIC_RELEASE);
    while (__atomic_load_n(&fc->word, __ATOMIC_ACQUIRE) == 1u) {
        r = __sys5(SYS_FUTEX, (long)(uintptr_t)&fc->word, FUTEX_WAIT, 1, 0, 0);
        if (r != 0 && r != -EAGAIN) {
            printf("[FAIL] ipccli futex wait got=%ld want=0\n", r);
            __atomic_fetch_add(&fc->fail_count, 1u, __ATOMIC_ACQ_REL);
            break;
        }
    }
    __atomic_store_n(&fc->waiter_done, 1u, __ATOMIC_RELEASE);
    edge_thread_exit();
}

static void futex_edge_waker(void *arg) {
    futex_edge_ctx_t *fc = (futex_edge_ctx_t *)arg;
    while (!__atomic_load_n(&fc->armed, __ATOMIC_ACQUIRE)) {
        (void)__sys0(SYS_SCHED_YIELD);
    }
    /* Yield briefly so the waiter enters FUTEX_WAIT before we store and wake.
     */
    for (int i = 0; i < 8; i++) {
        (void)__sys0(SYS_SCHED_YIELD);
    }
    __atomic_store_n(&fc->word, 2u, __ATOMIC_RELEASE);
    for (int i = 0;
         i < 1000 && !__atomic_load_n(&fc->waiter_done, __ATOMIC_ACQUIRE);
         i++) {
        (void)__sys5(SYS_FUTEX, (long)(uintptr_t)&fc->word, FUTEX_WAKE, 1, 0,
                     0);
        (void)__sys0(SYS_SCHED_YIELD);
    }
    if (!__atomic_load_n(&fc->waiter_done, __ATOMIC_ACQUIRE)) {
        printf("[FAIL] ipccli futex waiter did not wake\n");
        __atomic_fetch_add(&fc->fail_count, 1u, __ATOMIC_ACQ_REL);
    }
    __atomic_store_n(&fc->waker_done, 1u, __ATOMIC_RELEASE);
    edge_thread_exit();
}

int test_ipc_edge_cases(void) {
    long ch = CreateChannel();
    if (ch <= 0) {
        printf("[FAIL] ipccli edge CreateChannel -> %ld\n", ch);
        return -1;
    }
    long conn = OpenConnection((uint32_t)getpid(), (uint32_t)ch);
    if (conn < 0) {
        printf("[FAIL] ipccli edge OpenConnection -> %ld\n", conn);
        (void)DestroyChannel((int)ch);
        return -1;
    }
    long ro = VMMap(0, 4096u, VM_PROT_READ, VM_MAP_PRIVATE | VM_MAP_ANON);
    if (ro < 0) {
        printf("[FAIL] ipccli edge RO VMMap -> %ld\n", ro);
        (void)CloseConnection((int)conn);
        (void)DestroyChannel((int)ch);
        return -1;
    }

    ipc_edge_ctx_t ctx = {
        .chanid = (int)ch,
        .connid = (int)conn,
        .ro_page = (void *)(uintptr_t)ro,
    };

    if (ThreadSpawn(ipc_edge_server, &ctx, 100) < 0) {
        printf("[FAIL] ipccli edge server ThreadSpawn failed\n");
        (void)VMUnmap((uintptr_t)ro, 4096u);
        (void)CloseConnection((int)conn);
        (void)DestroyChannel((int)ch);
        return -1;
    }
    if (ThreadSpawn(ipc_edge_client, &ctx, 200) < 0) {
        printf("[FAIL] ipccli edge client ThreadSpawn failed\n");
        (void)DestroyChannel((int)ch);
        while (!__atomic_load_n(&ctx.srv_done, __ATOMIC_ACQUIRE)) {
            (void)__sys0(SYS_SCHED_YIELD);
        }
        (void)VMUnmap((uintptr_t)ro, 4096u);
        (void)CloseConnection((int)conn);
        return -1;
    }

    int chan_destroyed = 0;
    while (!__atomic_load_n(&ctx.srv_done, __ATOMIC_ACQUIRE) ||
           !__atomic_load_n(&ctx.cli_done, __ATOMIC_ACQUIRE)) {
        if (!chan_destroyed &&
            __atomic_load_n(&ctx.fail_count, __ATOMIC_ACQUIRE) != 0u &&
            (__atomic_load_n(&ctx.srv_done, __ATOMIC_ACQUIRE) ||
             __atomic_load_n(&ctx.cli_done, __ATOMIC_ACQUIRE))) {
            (void)DestroyChannel((int)ch);
            chan_destroyed = 1;
        }
        (void)__sys0(SYS_SCHED_YIELD);
    }

    (void)VMUnmap((uintptr_t)ro, 4096u);
    (void)CloseConnection((int)conn);
    if (!chan_destroyed) {
        (void)DestroyChannel((int)ch);
    }

    futex_edge_ctx_t fc = {.word = 1u};
    if (ThreadSpawn(futex_edge_waiter, &fc, 100) < 0) {
        printf("[FAIL] ipccli futex waiter ThreadSpawn failed\n");
        return -1;
    }
    if (ThreadSpawn(futex_edge_waker, &fc, 100) < 0) {
        printf("[FAIL] ipccli futex waker ThreadSpawn failed\n");
        __atomic_store_n(&fc.word, 2u, __ATOMIC_RELEASE);
        while (!__atomic_load_n(&fc.waiter_done, __ATOMIC_ACQUIRE)) {
            (void)__sys5(SYS_FUTEX, (long)(uintptr_t)&fc.word, FUTEX_WAKE, 1, 0,
                         0);
            (void)__sys0(SYS_SCHED_YIELD);
        }
        return -1;
    }
    while (!__atomic_load_n(&fc.waiter_done, __ATOMIC_ACQUIRE) ||
           !__atomic_load_n(&fc.waker_done, __ATOMIC_ACQUIRE)) {
        (void)__sys0(SYS_SCHED_YIELD);
    }

    if (ctx.fail_count != 0u || fc.fail_count != 0u) {
        return -1;
    }

    printf("[OK] IPC PI boost/restore, EFAULT, pulse, and futex edge cases "
           "verified\n");
    return 0;
}
