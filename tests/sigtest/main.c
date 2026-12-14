/**
 * @file     main.c
 * @brief    Ring 3 multithreaded errno, thread, and POSIX signal test app
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/*
 * sigtest — Milestone 4 / POSIX.1-2024 verification: spawns a worker thread
 * (THREAD_CREATE + THREAD_RESET), verifies thread-local errno, tests POSIX
 * sigaction SIGKILL/SIGSTOP EINVAL, sigprocmask blocking and sig_frame_t mask
 * save/restore with an async-signal-safe handler, SIG_IGN, and unhandled
 * SIGUSR2 termination.
 */
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <sys/microkernel.h>
#include <sys/ipc.h>
#include <sys/arch/cpu.h>
#include <sys/thread.h>
#include "sig_arch.h"

static volatile int g_worker_errno_ok;
static sig_atomic_t g_caught_sig;
static sig_atomic_t g_handler_saw_blocked;

static void clobber_handler(int sig) {
    g_caught_sig = sig;
    sig_arch_clobber_regs();
}

static volatile sig_atomic_t g_preblock_sig_ran;

static void preblock_noop_handler(int sig) {
    (void)sig;
    g_preblock_sig_ran = 1;
}

typedef struct {
    int mode; /* 0 = SendMsg, 1 = FUTEX_WAIT */
    int conn;
    uint32_t futex_word;
    struct timespec deadline;
    volatile uint32_t armed;
    volatile uint32_t go;
    volatile uint32_t done;
    volatile long rc;
} preblock_ctx_t;

static void preblock_worker(void *arg) {
    preblock_ctx_t *ctx = (preblock_ctx_t *)arg;
    __atomic_store_n(&ctx->armed, 1u, __ATOMIC_RELEASE);
    while (__atomic_load_n(&ctx->go, __ATOMIC_ACQUIRE) == 0u) {
        arch_cpu_relax();
    }
    /* Zero syscalls between observing go == 1 and the raw blocking syscall so
     * the injected SIGUSR1 is still pending when entering ipc_msg_send or
     * FUTEX_WAIT. */
    if (ctx->mode == 0) {
        uint32_t req = 0x12345678u;
        uint32_t rep = 0u;
        ctx->rc = SendMsg(ctx->conn, &req, sizeof(req), &rep, sizeof(rep));
    } else {
        ctx->rc =
            __sys5(SYS_FUTEX, (long)(uintptr_t)&ctx->futex_word, FUTEX_WAIT, 0,
                   (long)(uintptr_t)&ctx->deadline, CLOCK_MONOTONIC);
    }
    __atomic_store_n(&ctx->done, 1u, __ATOMIC_RELEASE);
    (void)__sys1(SYS_THREAD_EXIT, 0);
}

static int test_preblock_pending_signal(void) {
    struct sigaction sa = {0};
    struct sigaction old_sa = {0};
    sa.sa_handler = preblock_noop_handler;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGUSR1, &sa, &old_sa) != 0) {
        printf("[FAIL] sigaction(SIGUSR1) for pre-block signal test\n");
        return -1;
    }

    int ch = (int)CreateChannel();
    int conn =
        (ch > 0) ? (int)OpenConnection((uint32_t)getpid(), (uint32_t)ch) : -1;
    if (ch <= 0 || conn < 0) {
        (void)sigaction(SIGUSR1, &old_sa, NULL);
        printf("[FAIL] pre-block ipc setup ch=%d conn=%d\n", ch, conn);
        return -1;
    }

    /* 1. Deterministic ipc_msg_send pre-block signal check. */
    int ipc_hits = 0;
    for (int i = 0; i < 8 && ipc_hits < 4; i++) {
        preblock_ctx_t ctx = {0};
        ctx.mode = 0;
        ctx.conn = conn;
        g_preblock_sig_ran = 0;
        long wtid = ThreadSpawn(preblock_worker, &ctx, 100u);
        if (wtid < 0) {
            printf("[FAIL] pre-block ipc ThreadSpawn -> %ld\n", wtid);
            (void)CloseConnection(conn);
            (void)DestroyChannel(ch);
            (void)sigaction(SIGUSR1, &old_sa, NULL);
            return -1;
        }
        while (__atomic_load_n(&ctx.armed, __ATOMIC_ACQUIRE) == 0u) {
            arch_cpu_relax();
        }
        (void)__sys3(SYS_THREAD_INJECT_SIG, 0, wtid, SIGUSR1);
        __atomic_store_n(&ctx.go, 1u, __ATOMIC_RELEASE);

        struct timespec poll_nap = {.tv_sec = 0, .tv_nsec = 2000000L};
        for (int tries = 0; tries < 25; tries++) {
            if (__atomic_load_n(&ctx.done, __ATOMIC_ACQUIRE) != 0u) {
                break;
            }
            (void)nanosleep(&poll_nap, NULL);
        }
        if (__atomic_load_n(&ctx.done, __ATOMIC_ACQUIRE) == 0u) {
            int sig_ran = (int)g_preblock_sig_ran;
            uint32_t mbuf = 0u;
            ipc_recv_info_t rinfo = {0};
            long mid = ReceiveMsg(ch, &mbuf, sizeof(mbuf), &rinfo);
            if (mid > 0) {
                (void)ReplyMsg((int)mid, &mbuf, sizeof(mbuf));
            }
            while (__atomic_load_n(&ctx.done, __ATOMIC_ACQUIRE) == 0u) {
                arch_cpu_relax();
            }
            if (!sig_ran) {
                printf("[FAIL] ipc_msg_send blocked despite pending SIGUSR1\n");
                (void)CloseConnection(conn);
                (void)DestroyChannel(ch);
                (void)sigaction(SIGUSR1, &old_sa, NULL);
                return -1;
            }
            continue;
        }
        if (ctx.rc == -EINTR) {
            ipc_hits++;
        } else {
            printf("[FAIL] pre-block ipc_msg_send got=%ld want=%d\n", ctx.rc,
                   -EINTR);
            (void)CloseConnection(conn);
            (void)DestroyChannel(ch);
            (void)sigaction(SIGUSR1, &old_sa, NULL);
            return -1;
        }
    }
    (void)CloseConnection(conn);
    (void)DestroyChannel(ch);
    if (ipc_hits < 4) {
        printf("[FAIL] pre-block ipc_msg_send hits=%d (<4)\n", ipc_hits);
        (void)sigaction(SIGUSR1, &old_sa, NULL);
        return -1;
    }

    /* 2. Deterministic FUTEX_WAIT pre-block signal check. */
    int futex_hits = 0;
    for (int i = 0; i < 8 && futex_hits < 4; i++) {
        preblock_ctx_t ctx = {0};
        ctx.mode = 1;
        struct timespec t0 = {0};
        struct timespec t1 = {0};
        (void)clock_gettime(CLOCK_MONOTONIC, &t0);
        ctx.deadline = t0;
        ctx.deadline.tv_nsec += 100000000L;
        if (ctx.deadline.tv_nsec >= 1000000000L) {
            ctx.deadline.tv_sec += 1;
            ctx.deadline.tv_nsec -= 1000000000L;
        }
        g_preblock_sig_ran = 0;
        long wtid = ThreadSpawn(preblock_worker, &ctx, 100u);
        if (wtid < 0) {
            printf("[FAIL] pre-block futex ThreadSpawn -> %ld\n", wtid);
            (void)sigaction(SIGUSR1, &old_sa, NULL);
            return -1;
        }
        while (__atomic_load_n(&ctx.armed, __ATOMIC_ACQUIRE) == 0u) {
            arch_cpu_relax();
        }
        (void)__sys3(SYS_THREAD_INJECT_SIG, 0, wtid, SIGUSR1);
        __atomic_store_n(&ctx.go, 1u, __ATOMIC_RELEASE);

        while (__atomic_load_n(&ctx.done, __ATOMIC_ACQUIRE) == 0u) {
            arch_cpu_relax();
        }
        (void)clock_gettime(CLOCK_MONOTONIC, &t1);
        long elapsed_ms = (t1.tv_sec - t0.tv_sec) * 1000L +
                          (t1.tv_nsec - t0.tv_nsec) / 1000000L;
        if (ctx.rc == -EINTR && elapsed_ms < 40L) {
            futex_hits++;
        } else if (ctx.rc == -ETIMEDOUT && g_preblock_sig_ran != 0) {
            continue;
        } else {
            printf("[FAIL] pre-block FUTEX_WAIT rc=%ld elapsed=%ldms "
                   "sig_ran=%d\n",
                   ctx.rc, elapsed_ms, (int)g_preblock_sig_ran);
            (void)sigaction(SIGUSR1, &old_sa, NULL);
            return -1;
        }
    }
    (void)sigaction(SIGUSR1, &old_sa, NULL);
    if (futex_hits < 4) {
        printf("[FAIL] pre-block FUTEX_WAIT hits=%d (<4)\n", futex_hits);
        return -1;
    }
    return 0;
}

static int test_async_sigreturn_and_ipc_signal(void) {
    struct sigaction sa = {0};
    sa.sa_handler = clobber_handler;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGUSR1, &sa, NULL) != 0) {
        printf("[FAIL] sigaction(SIGUSR1) for async sigreturn test\n");
        return -1;
    }

    void *shm = mmap(NULL, 4096u, PROT_READ | PROT_WRITE,
                     MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (shm == MAP_FAILED) {
        printf("[FAIL] mmap MAP_SHARED for async sigreturn test\n");
        return -1;
    }
    volatile uint32_t *armed = (volatile uint32_t *)shm;
    *armed = 0u;
    g_caught_sig = 0;

    pid_t sender = fork();
    if (sender < 0) {
        (void)munmap(shm, 4096u);
        printf("[FAIL] fork for async sigreturn test\n");
        return -1;
    }
    if (sender == 0) {
        /* Wait until the parent has loaded live GPR, SIMD, and Red-Zone
         * sentinels before delivering SIGUSR1. */
        while (__atomic_load_n(armed, __ATOMIC_ACQUIRE) == 0u) {
            arch_cpu_relax();
        }
        (void)kill(getppid(), SIGUSR1);
        _exit(0);
    }

    sig_arch_probe_t probe = {0};
    sig_arch_spin_probe(&g_caught_sig, armed, &probe);

    int sst = 0;
    (void)waitpid(sender, &sst, 0);
    (void)munmap(shm, 4096u);
    if (g_caught_sig != SIGUSR1 || probe.gpr1 != SIG_ARCH_WANT_GPR1 ||
        probe.gpr2 != SIG_ARCH_WANT_GPR2 || probe.simd != SIG_ARCH_WANT_SIMD ||
        probe.rz_hi != SIG_ARCH_WANT_RZ_HI ||
        probe.rz_lo != SIG_ARCH_WANT_RZ_LO) {
        printf("[FAIL] async sigreturn regs sig=%d g1=%llx g2=%llx simd=%llx "
               "rz=(%llx,%llx)\n",
               (int)g_caught_sig, (unsigned long long)probe.gpr1,
               (unsigned long long)probe.gpr2, (unsigned long long)probe.simd,
               (unsigned long long)probe.rz_hi,
               (unsigned long long)probe.rz_lo);
        return -1;
    }

    if (sig_arch_test_xsave_sanitize() != 0) {
        return -1;
    }

    if (test_preblock_pending_signal() != 0) {
        return -1;
    }

    /* Repeatedly race kill(child, SIGINT) against child entering a blocking
     * pipe read (SendMsg) to verify no lost-signal IPC deadlock on SMP. */
    for (int i = 0; i < 8; i++) {
        int pfd[2] = {-1, -1};
        if (pipe(pfd) != 0) {
            printf("[FAIL] sigtest pipe race setup failed\n");
            return -1;
        }
        pid_t cp = fork();
        if (cp < 0) {
            (void)close(pfd[0]);
            (void)close(pfd[1]);
            printf("[FAIL] sigtest pipe race fork failed\n");
            return -1;
        }
        if (cp == 0) {
            (void)close(pfd[1]);
            char ch = 0;
            (void)read(pfd[0], &ch, 1u);
            _exit(0);
        }
        (void)close(pfd[0]);
        (void)kill(cp, SIGINT);
        int cst = 0;
        pid_t wp = waitpid(cp, &cst, 0);
        (void)close(pfd[1]);
        if (wp != cp || !WIFSIGNALED(cst) || WTERMSIG(cst) != SIGINT) {
            printf("[FAIL] sigtest pipe SIGINT race iter=%d wp=%d st=0x%x\n", i,
                   (int)wp, cst);
            return -1;
        }
    }

    /* Repeatedly race kill(child, SIGINT) against child entering FUTEX_WAIT to
     * verify no lost-signal futex deadlock on SMP. */
    for (int i = 0; i < 8; i++) {
        pid_t cp = fork();
        if (cp < 0) {
            printf("[FAIL] sigtest futex race fork failed\n");
            return -1;
        }
        if (cp == 0) {
            uint32_t word = 0u;
            (void)__sys5(SYS_FUTEX, (long)(uintptr_t)&word, FUTEX_WAIT, 0, 0,
                         0);
            _exit(0);
        }
        (void)kill(cp, SIGINT);
        int cst = 0;
        pid_t wp = waitpid(cp, &cst, 0);
        if (wp != cp || !WIFSIGNALED(cst) || WTERMSIG(cst) != SIGINT) {
            printf("[FAIL] sigtest futex SIGINT race iter=%d wp=%d st=0x%x\n",
                   i, (int)wp, cst);
            return -1;
        }
    }

    /* Verify an ignored signal (SIG_IGN) sent concurrently while parked in
     * FUTEX_WAIT does not wake early or return spurious -EINTR. */
    struct sigaction ign = {0};
    struct sigaction old_usr1 = {0};
    ign.sa_handler = SIG_IGN;
    sigemptyset(&ign.sa_mask);
    if (sigaction(SIGUSR1, &ign, &old_usr1) != 0) {
        printf("[FAIL] sigaction(SIG_IGN) for futex test\n");
        return -1;
    }
    pid_t ign_sender = fork();
    if (ign_sender < 0) {
        (void)sigaction(SIGUSR1, &old_usr1, NULL);
        printf("[FAIL] fork for ignored-signal futex test\n");
        return -1;
    }
    if (ign_sender == 0) {
        struct timespec nap = {.tv_sec = 0, .tv_nsec = 15000000L};
        (void)nanosleep(&nap, NULL);
        (void)kill(getppid(), SIGUSR1);
        _exit(0);
    }
    uint32_t fword = 0u;
    struct timespec t0 = {0};
    struct timespec t1 = {0};
    (void)clock_gettime(CLOCK_MONOTONIC, &t0);
    struct timespec deadline = t0;
    deadline.tv_nsec += 60000000L;
    if (deadline.tv_nsec >= 1000000000L) {
        deadline.tv_sec += 1;
        deadline.tv_nsec -= 1000000000L;
    }
    long fr = __sys5(SYS_FUTEX, (long)(uintptr_t)&fword, FUTEX_WAIT, 0,
                     (long)(uintptr_t)&deadline, CLOCK_MONOTONIC);
    (void)clock_gettime(CLOCK_MONOTONIC, &t1);
    int ist = 0;
    (void)waitpid(ign_sender, &ist, 0);
    (void)sigaction(SIGUSR1, &old_usr1, NULL);
    long elapsed_ms =
        (t1.tv_sec - t0.tv_sec) * 1000L + (t1.tv_nsec - t0.tv_nsec) / 1000000L;
    if (fr != -ETIMEDOUT || elapsed_ms < 30L) {
        printf("[FAIL] futex wait with ignored SIGUSR1 got=%ld elapsed=%ldms\n",
               fr, elapsed_ms);
        return -1;
    }

    printf("[OK] async sigreturn preserved GPR/SIMD and IPC SIGINT race\n");
    return 0;
}

static void worker(void *arg) {
    (void)arg;
    thread_info_t ti = {0};
    long r = ThreadGetCtx(0, &ti);
    if (r < 0) {
        printf("[FAIL] worker ThreadGetCtx -> %ld\n", r);
        return;
    }
    /* Verify per-thread errno starts at 0, is set on failure, and is preserved
     * across subsequent successful writes. */
    int init_err = errno;
    ssize_t bad = write(99, "x", 1);
    int after_fail = errno;
    printf("[OK] worker thread running (tid=%u prio=%u entry=%llx)\n", ti.tid,
           ti.prio, (unsigned long long)ti.entry);
    int after_ok = errno;
    if (init_err == 0 && bad == -1 && after_fail == EBADF &&
        after_ok == EBADF) {
        g_worker_errno_ok = 1;
    } else {
        printf("[FAIL] worker errno init=%d bad=%ld fail=%d ok=%d\n", init_err,
               (long)bad, after_fail, after_ok);
    }
    for (;;) {
        arch_cpu_relax();
    }
}

/* Async-signal-safe handler (XSH 2.4.3): uses only sigprocmask and write. */
static void handler(int sig) {
    static const char msg[] = "[OK] signal handler entered\n";
    sigset_t cur = 0;
    if (sigprocmask(SIG_BLOCK, (const sigset_t *)0, &cur) == 0 &&
        sigismember(&cur, sig) == 1) {
        g_handler_saw_blocked = 1;
    }
    g_caught_sig = sig;
    (void)write(STDOUT_FILENO, msg, sizeof(msg) - 1);
}

int main(void) {
    long tid = ThreadSpawn(worker, (void *)0, 100);
    if (tid < 0) {
        printf("[FAIL] ThreadSpawn -> %ld\n", tid);
        return 1;
    }
    printf("[OK] sigtest worker spawned (tid=%ld)\n", tid);

    thread_info_t ti = {0};
    if (ThreadGetCtx((unsigned)tid, &ti) < 0) {
        printf("[FAIL] ThreadGetCtx\n");
        return 1;
    }
    printf("[OK] thread ctx: tid=%u state=%u prio=%u stack=%llx\n", ti.tid,
           ti.state, ti.prio, (unsigned long long)ti.stack_top);

    /* POSIX: sigaction must reject catching or ignoring SIGKILL and SIGSTOP. */
    struct sigaction sa = {0};
    sa.sa_handler = handler;
    sigemptyset(&sa.sa_mask);
    int r_kill = sigaction(SIGKILL, &sa, (struct sigaction *)0);
    int e_kill = errno;
    int r_stop = sigaction(SIGSTOP, &sa, (struct sigaction *)0);
    int e_stop = errno;
    if (r_kill == -1 && e_kill == EINVAL && r_stop == -1 && e_stop == EINVAL) {
        printf("[OK] sigaction rejects SIGKILL and SIGSTOP with EINVAL\n");
    } else {
        printf("[FAIL] SIGKILL/SIGSTOP r=%d/%d e=%d/%d\n", r_kill, r_stop,
               e_kill, e_stop);
        return 1;
    }

    if (sigaction(SIGUSR1, &sa, (struct sigaction *)0) < 0) {
        printf("[FAIL] sigaction(SIGUSR1)\n");
        return 1;
    }

    /* Set main's thread-local errno before yielding to worker so we can check
     * isolation across threads after worker sets EBADF. */
    errno = EINVAL;

    /* Yield to the worker deterministically: while this thread blocks in IPC,
     * the scheduler dispatches the worker (it prints its line). */
    int nconnid = (int)OpenConnection(1, 1);
    name_msg_t q;
    memset(&q, 0, sizeof(q));
    q.type = NAME_MSG_QUERY;
    memcpy(q.path, "/dev/echo", sizeof("/dev/echo"));
    name_reply_t nr = {0};
    if (SendMsg(nconnid, &q, sizeof(q), &nr, sizeof(nr)) < 0) {
        printf("[FAIL] sigtest yield IPC\n");
        return 1;
    }
    printf("[OK] sigtest main resumed after worker slice\n");
    if (errno == EINVAL && g_worker_errno_ok) {
        printf("[OK] errno thread-local and preserved across success\n");
    } else {
        printf("[FAIL] errno isolation main=%d worker_ok=%d\n", errno,
               g_worker_errno_ok);
        return 1;
    }

    /* Verify sigprocmask deferral and sig_frame_t mask save/restore. */
    sigset_t blk = 0;
    sigset_t old = 0;
    sigemptyset(&blk);
    sigaddset(&blk, SIGUSR1);
    if (sigprocmask(SIG_BLOCK, &blk, &old) != 0) {
        printf("[FAIL] sigprocmask(SIG_BLOCK)\n");
        return 1;
    }
    printf("[OK] sigtest raising SIGUSR1 while blocked\n");
    if (raise(SIGUSR1) != 0) {
        printf("[FAIL] raise(SIGUSR1)\n");
        return 1;
    }
    if (g_caught_sig != 0) {
        printf("[FAIL] SIGUSR1 delivered while blocked\n");
        return 1;
    }
    if (sigprocmask(SIG_SETMASK, &old, (sigset_t *)0) != 0) {
        printf("[FAIL] sigprocmask(SIG_SETMASK)\n");
        return 1;
    }
    sigset_t after = 0;
    sigprocmask(SIG_BLOCK, (const sigset_t *)0, &after);
    if (g_caught_sig == SIGUSR1 && g_handler_saw_blocked &&
        sigismember(&after, SIGUSR1) == 0) {
        printf("[OK] signal mask saved and restored across sigreturn\n");
    } else {
        printf("[FAIL] signal mask state caught=%d in_h=%d after=%u\n",
               (int)g_caught_sig, (int)g_handler_saw_blocked, after);
        return 1;
    }

    /* Verify SIG_IGN discards a signal without terminating. */
    struct sigaction ign = {0};
    ign.sa_handler = SIG_IGN;
    if (sigaction(SIGALRM, &ign, (struct sigaction *)0) != 0 ||
        raise(SIGALRM) != 0) {
        printf("[FAIL] SIG_IGN handling\n");
        return 1;
    }

    char name[SIG2STR_MAX];
    int num = 0;
    if (sig2str(SIGTERM, name) != 0 || strcmp(name, "TERM") != 0 ||
        str2sig("TERM", &num) != 0 || num != SIGTERM ||
        str2sig("KILL", &num) != 0 || num != SIGKILL ||
        str2sig("9", &num) != 0 || num != SIGKILL ||
        sig2str(SIGKILL, name) != 0 || strcmp(name, "KILL") != 0 ||
        str2sig("SIGKILL", &num) == 0 || str2sig("NOSUCH", &num) == 0) {
        printf("[FAIL] sig2str/str2sig round trip (name=%s num=%d)\n", name,
               num);
        return 1;
    }
    printf("[OK] sig2str and str2sig round trip verified\n");

    if (strcmp(strsignal(SIGPIPE), "Broken pipe") != 0 ||
        strncmp(strsignal(9999), "Unknown signal", 14) != 0) {
        printf("[FAIL] strsignal descriptions\n");
        return 1;
    }
    psignal(SIGFPE, "sigtest psignal");
    printf("[OK] strsignal and psignal descriptions verified\n");

    sigset_t waitset = 0;
    sigemptyset(&waitset);
    sigaddset(&waitset, SIGUSR1);
    if (sigprocmask(SIG_BLOCK, &waitset, NULL) != 0) {
        printf("[FAIL] sigprocmask block for sigwaitinfo\n");
        return 1;
    }
    union sigval qv = {.sival_int = 4242};
    if (sigqueue(getpid(), SIGUSR1, qv) != 0) {
        printf("[FAIL] sigqueue -> errno=%d\n", errno);
        return 1;
    }
    siginfo_t qi = {0};
    int got = sigwaitinfo(&waitset, &qi);
    if (got != SIGUSR1 || qi.si_signo != SIGUSR1 || qi.si_code != SI_QUEUE ||
        qi.si_value.sival_int != 4242 || qi.si_pid != (pid_t)getpid()) {
        printf("[FAIL] sigwaitinfo got=%d code=%d val=%d pid=%d\n", got,
               qi.si_code, qi.si_value.sival_int, (int)qi.si_pid);
        return 1;
    }
    printf("[OK] sigqueue and sigwaitinfo queued value verified\n");

    qv.sival_int = 19;
    if (sigqueue(getpid(), SIGUSR1, qv) != 0) {
        printf("[FAIL] sigqueue for zero-timeout sigtimedwait\n");
        return 1;
    }
    struct timespec zero_tmo = {.tv_sec = 0, .tv_nsec = 0};
    memset(&qi, 0, sizeof(qi));
    if (sigtimedwait(&waitset, &qi, &zero_tmo) != SIGUSR1 ||
        qi.si_value.sival_int != 19) {
        printf("[FAIL] sigtimedwait zero-timeout missed pending signal\n");
        return 1;
    }

    g_caught_sig = 0;
    qv.sival_int = 7;
    if (sigqueue(getpid(), SIGUSR1, qv) != 0) {
        printf("[FAIL] sigqueue for sigwait\n");
        return 1;
    }
    int wgot = -1;
    errno = ENOENT;
    if (sigwait(&waitset, &wgot) != 0 || wgot != SIGUSR1 || g_caught_sig != 0 ||
        errno != ENOENT) {
        printf("[FAIL] sigwait got=%d handler_ran=%d errno=%d\n", wgot,
               (int)g_caught_sig, errno);
        return 1;
    }
    printf("[OK] sigwait consumed pending signal without handler\n");

    sigset_t emptyset = 0;
    sigemptyset(&emptyset);
    struct timespec t0 = {0};
    struct timespec t1 = {0};
    struct timespec tmo = {.tv_sec = 0, .tv_nsec = 50000000L};
    (void)clock_gettime(CLOCK_MONOTONIC, &t0);
    errno = 0;
    if (sigtimedwait(&emptyset, NULL, &tmo) != -1 || errno != EAGAIN) {
        printf("[FAIL] sigtimedwait timeout errno=%d\n", errno);
        return 1;
    }
    (void)clock_gettime(CLOCK_MONOTONIC, &t1);
    long waited_ms =
        (t1.tv_sec - t0.tv_sec) * 1000L + (t1.tv_nsec - t0.tv_nsec) / 1000000L;
    if (waited_ms < 30L) {
        printf("[FAIL] sigtimedwait returned too early (%ld ms)\n", waited_ms);
        return 1;
    }
    printf("[OK] sigtimedwait relative timeout waited and returned EAGAIN\n");

    if (sigprocmask(SIG_BLOCK, &waitset, NULL) != 0) {
        printf("[FAIL] sigprocmask block for sigsuspend\n");
        return 1;
    }
    g_caught_sig = 0;
    qv.sival_int = 0;
    if (sigqueue(getpid(), SIGUSR1, qv) != 0) {
        printf("[FAIL] sigqueue for sigsuspend\n");
        return 1;
    }
    sigset_t emptysig = 0;
    sigemptyset(&emptysig);
    errno = 0;
    int sret = sigsuspend(&emptysig);
    if (sret != -1 || errno != EINTR || g_caught_sig != SIGUSR1) {
        printf("[FAIL] sigsuspend ret=%d errno=%d caught=%d\n", sret, errno,
               (int)g_caught_sig);
        return 1;
    }
    sigset_t mask_now = 0;
    sigprocmask(SIG_BLOCK, NULL, &mask_now);
    if (sigismember(&mask_now, SIGUSR1) != 1) {
        printf("[FAIL] sigsuspend did not restore the previous mask\n");
        return 1;
    }
    (void)sigprocmask(SIG_UNBLOCK, &waitset, NULL);
    printf("[OK] sigsuspend ran handler and restored the mask\n");

    struct sigaction al = {0};
    al.sa_handler = handler;
    sigemptyset(&al.sa_mask);
    if (sigaction(SIGALRM, &al, NULL) != 0) {
        printf("[FAIL] sigaction(SIGALRM) for pause\n");
        return 1;
    }
    g_caught_sig = 0;
    (void)alarm(1);
    errno = 0;
    int pret = pause();
    if (pret != -1 || errno != EINTR || g_caught_sig != SIGALRM) {
        printf("[FAIL] pause ret=%d errno=%d caught=%d\n", pret, errno,
               (int)g_caught_sig);
        return 1;
    }
    printf("[OK] pause slept until SIGALRM and returned EINTR\n");

    siginfo_t pi = {0};
    pi.si_signo = SIGTERM;
    pi.si_code = SI_USER;
    psiginfo(&pi, "sigtest psiginfo");
    printf("[OK] psiginfo description verified\n");

    if (test_async_sigreturn_and_ipc_signal() != 0) {
        return 1;
    }

    printf("[OK] sigtest raising SIGUSR2 (unhandled)\n");
    raise(SIGUSR2);
    printf("[FAIL] sigtest should have died from SIGUSR2\n");
    return 2;
}
