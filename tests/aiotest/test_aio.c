/**
 * @file     test_aio.c
 * @brief    QEMU integration test for POSIX.1-2024 Base <aio.h> operations
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <aio.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

/* need:: VER_IPC_0004 VER_LIBC_0075 */

static volatile sig_atomic_t g_aio_sig_hits;

static void aio_sig_handler(int sig) {
    if (sig == SIGUSR1) {
        g_aio_sig_hits++;
    }
}

static int test_aio_read_write_and_sigev(void) {
    int pfd[2] = {-1, -1};
    if (pipe2(pfd, O_CLOEXEC) != 0) {
        printf("[FAIL] aiotest pipe2 failed (errno=%d)\n", errno);
        return 1;
    }

    struct sigaction sa = {0};
    sa.sa_handler = aio_sig_handler;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGUSR1, &sa, NULL) != 0) {
        printf("[FAIL] aiotest sigaction failed\n");
        return 1;
    }

    const char *msg = "posix2024-aio-ok";
    size_t mlen = strlen(msg);
    char rbuf[32];
    memset(rbuf, 0, sizeof(rbuf));

    struct aiocb wcb = {0};
    wcb.aio_fildes = pfd[1];
    wcb.aio_buf = (volatile void *)(uintptr_t)msg;
    wcb.aio_nbytes = mlen;
    wcb.aio_sigevent.sigev_notify = SIGEV_NONE;

    struct aiocb rcb = {0};
    rcb.aio_fildes = pfd[0];
    rcb.aio_buf = rbuf;
    rcb.aio_nbytes = mlen;
    rcb.aio_sigevent.sigev_notify = SIGEV_SIGNAL;
    rcb.aio_sigevent.sigev_signo = SIGUSR1;

    if (aio_write(&wcb) != 0 || aio_read(&rcb) != 0) {
        printf("[FAIL] aio_write/aio_read submit failed (errno=%d)\n", errno);
        return 1;
    }

    const struct aiocb *wlist[1] = {&wcb};
    const struct aiocb *rlist[1] = {&rcb};
    if (aio_suspend(wlist, 1, NULL) != 0 || aio_suspend(rlist, 1, NULL) != 0) {
        printf("[FAIL] aio_suspend failed (errno=%d)\n", errno);
        return 1;
    }

    if (aio_error(&wcb) != 0 || aio_return(&wcb) != (ssize_t)mlen) {
        printf("[FAIL] aio_write completion mismatch\n");
        return 1;
    }
    if (aio_error(&rcb) != 0 || aio_return(&rcb) != (ssize_t)mlen ||
        strcmp(rbuf, msg) != 0) {
        printf("[FAIL] aio_read completion mismatch: '%s'\n", rbuf);
        return 1;
    }

    /* Wait briefly if SIGUSR1 delivery is still pending. */
    struct timespec d = {.tv_sec = 0, .tv_nsec = 10000000L};
    for (int i = 0; i < 100 && g_aio_sig_hits == 0; i++) {
        clock_nanosleep(CLOCK_MONOTONIC, 0, &d, NULL);
    }
    if (g_aio_sig_hits < 1) {
        printf("[FAIL] aio_read SIGEV_SIGNAL did not fire SIGUSR1\n");
        return 1;
    }

    close(pfd[0]);
    close(pfd[1]);
    printf(
        "[OK] aio_read, aio_write, aio_suspend, and SIGEV_SIGNAL verified\n");
    return 0;
}

static int test_aio_cancel_suspend_timeout_and_fsync(void) {
    int pfd[2] = {-1, -1};
    if (pipe2(pfd, O_CLOEXEC) != 0) {
        printf("[FAIL] aiotest pipe2(2) failed\n");
        return 1;
    }

    char b1[8] = {0};
    char b2[8] = {0};
    struct aiocb cb1 = {0};
    cb1.aio_fildes = pfd[0];
    cb1.aio_buf = b1;
    cb1.aio_nbytes = 4;
    cb1.aio_sigevent.sigev_notify = SIGEV_NONE;

    struct aiocb cb2 = {0};
    cb2.aio_fildes = pfd[0];
    cb2.aio_buf = b2;
    cb2.aio_nbytes = 4;
    cb2.aio_sigevent.sigev_notify = SIGEV_NONE;

    /* Submit cb1 (blocks worker on empty pipe), yield so worker claims cb1. */
    if (aio_read(&cb1) != 0) {
        printf("[FAIL] aio_read(cb1) failed\n");
        return 1;
    }
    struct timespec d = {.tv_sec = 0, .tv_nsec = 100000000L};
    clock_nanosleep(CLOCK_MONOTONIC, 0, &d, NULL);

    /* Queue cb2 behind busy worker, then cancel cb2 (queued) and cb1 (busy). */
    if (aio_read(&cb2) != 0) {
        printf("[FAIL] aio_read(cb2) failed\n");
        return 1;
    }
    int c2 = aio_cancel(pfd[0], &cb2);
    int c1 = aio_cancel(pfd[0], &cb1);
    if (c2 != AIO_CANCELED || aio_error(&cb2) != ECANCELED) {
        printf("[FAIL] aio_cancel(queued) c2=%d err=%d\n", c2, aio_error(&cb2));
        return 1;
    }
    errno = 0;
    if (aio_return(&cb2) != -1 || errno != ECANCELED) {
        printf("[FAIL] aio_return(canceled) errno=%d\n", errno);
        return 1;
    }
    if (c1 != AIO_NOTCANCELED) {
        printf("[FAIL] aio_cancel(running) expected AIO_NOTCANCELED, got %d\n",
               c1);
        return 1;
    }

    /* Finite aio_suspend timeout while cb1 is still blocked -> EAGAIN. */
    const struct aiocb *slist[1] = {&cb1};
    struct timespec ts = {.tv_sec = 0, .tv_nsec = 20000000L};
    errno = 0;
    if (aio_suspend(slist, 1, &ts) != -1 || errno != EAGAIN) {
        printf("[FAIL] aio_suspend timeout expected EAGAIN, got errno=%d\n",
               errno);
        return 1;
    }

    /* Unblock cb1 by writing 4 bytes, verify completion + AIO_ALLDONE. */
    if (write(pfd[1], "DONE", 4) != 4) {
        printf("[FAIL] pipe write to unblock cb1 failed\n");
        return 1;
    }
    if (aio_suspend(slist, 1, NULL) != 0 || aio_error(&cb1) != 0 ||
        aio_cancel(pfd[0], &cb1) != AIO_ALLDONE || aio_return(&cb1) != 4 ||
        memcmp(b1, "DONE", 4) != 0) {
        printf("[FAIL] cb1 completion / AIO_ALLDONE check failed\n");
        return 1;
    }

    /* Verify aio_fsync(O_SYNC / O_DSYNC) and invalid op -> EINVAL. */
    struct aiocb fcb = {0};
    fcb.aio_sigevent.sigev_notify = SIGEV_NONE;
    errno = 0;
    if (aio_fsync(0, &fcb) != -1 || errno != EINVAL) {
        printf("[FAIL] aio_fsync(0) did not yield EINVAL\n");
        return 1;
    }

    /* aio_fsync(O_SYNC and O_DSYNC) on a writable file flushes and succeeds,
     * ignoring aio_reqprio; an O_RDONLY descriptor must fail with EBADF. */
    int ffd = open("/tmp/aiofsync.bin", O_CREAT | O_RDWR | O_TRUNC, 0600u);
    if (ffd < 0 || write(ffd, "ABC", 3u) != 3) {
        if (ffd >= 0) {
            (void)close(ffd);
        }
        printf("[FAIL] aiotest fsync probe file prepare failed\n");
        return 1;
    }
    fcb.aio_fildes = ffd;
    fcb.aio_reqprio = -1; /* POSIX aio_fsync ignores aio_reqprio. */
    if (aio_fsync(O_SYNC, &fcb) != 0) {
        (void)close(ffd);
        (void)unlink("/tmp/aiofsync.bin");
        printf("[FAIL] aio_fsync(O_SYNC) failed\n");
        return 1;
    }
    const struct aiocb *flist[1] = {&fcb};
    if (aio_suspend(flist, 1, NULL) != 0 || aio_error(&fcb) != 0 ||
        aio_return(&fcb) != 0) {
        (void)close(ffd);
        (void)unlink("/tmp/aiofsync.bin");
        printf("[FAIL] aio_fsync(O_SYNC) completion check failed\n");
        return 1;
    }
    if (aio_fsync(O_DSYNC, &fcb) != 0 || aio_suspend(flist, 1, NULL) != 0 ||
        aio_error(&fcb) != 0 || aio_return(&fcb) != 0) {
        (void)close(ffd);
        (void)unlink("/tmp/aiofsync.bin");
        printf("[FAIL] aio_fsync(O_DSYNC) completion check failed\n");
        return 1;
    }
    (void)close(ffd);
    int rfd = open("/tmp/aiofsync.bin", O_RDONLY);
    if (rfd < 0) {
        (void)unlink("/tmp/aiofsync.bin");
        printf("[FAIL] aiotest open O_RDONLY failed\n");
        return 1;
    }
    struct aiocb rcb = {0};
    rcb.aio_fildes = rfd;
    rcb.aio_sigevent.sigev_notify = SIGEV_NONE;
    errno = 0;
    int rres = aio_fsync(O_SYNC, &rcb);
    int rerr = errno;
    (void)close(rfd);
    (void)unlink("/tmp/aiofsync.bin");
    if (rres != -1 || rerr != EBADF) {
        printf("[FAIL] aio_fsync(O_RDONLY) did not yield EBADF\n");
        return 1;
    }
    rcb.aio_fildes = -1;
    errno = 0;
    if (aio_fsync(O_SYNC, &rcb) != -1 || errno != EBADF) {
        printf("[FAIL] aio_fsync(-1) did not yield EBADF\n");
        return 1;
    }

    /* Slot-inversion FIFO test: ensure later writes/aio_fsync placed in a
     * lower-index freed slot never overtake earlier queued aio_write calls. */
    int pa[2] = {-1, -1};
    int pb[2] = {-1, -1};
    int ofd = open("/tmp/aiofifo.bin", O_CREAT | O_RDWR | O_TRUNC, 0600u);
    if (pipe2(pa, O_CLOEXEC) != 0 || pipe2(pb, O_CLOEXEC) != 0 || ofd < 0) {
        if (pa[0] >= 0) {
            (void)close(pa[0]);
            (void)close(pa[1]);
        }
        if (pb[0] >= 0) {
            (void)close(pb[0]);
            (void)close(pb[1]);
        }
        if (ofd >= 0) {
            (void)close(ofd);
        }
        (void)unlink("/tmp/aiofifo.bin");
        printf("[FAIL] aiotest FIFO setup failed\n");
        return 1;
    }
    char ba[4] = {0};
    char bb[4] = {0};
    char w1[2] = "1";
    char w2[2] = "2";
    struct aiocb cb_b0 = {0};
    struct aiocb cb_b1 = {0};
    struct aiocb cb_w1 = {0};
    struct aiocb cb_w2 = {0};
    struct aiocb cb_fs = {0};
    cb_b0.aio_fildes = pa[0];
    cb_b0.aio_buf = ba;
    cb_b0.aio_nbytes = 1u;
    cb_b0.aio_sigevent.sigev_notify = SIGEV_NONE;
    cb_b1.aio_fildes = pb[0];
    cb_b1.aio_buf = bb;
    cb_b1.aio_nbytes = 1u;
    cb_b1.aio_sigevent.sigev_notify = SIGEV_NONE;
    cb_w1.aio_fildes = ofd;
    cb_w1.aio_buf = w1;
    cb_w1.aio_nbytes = 1u;
    cb_w1.aio_sigevent.sigev_notify = SIGEV_NONE;
    cb_w2.aio_fildes = ofd;
    cb_w2.aio_buf = w2;
    cb_w2.aio_nbytes = 1u;
    cb_w2.aio_sigevent.sigev_notify = SIGEV_NONE;
    cb_fs.aio_fildes = ofd;
    cb_fs.aio_sigevent.sigev_notify = SIGEV_NONE;

    int fifo_ok = 0;
    if (aio_read(&cb_b0) == 0) {
        /* Wait briefly so the worker claims cb_b0 (freeing slot 0) and blocks
         * on pipe A, then queue cb_b1 (slot 0) and cb_w1 (slot 1). */
        struct timespec nap = {.tv_sec = 0, .tv_nsec = 100000000L};
        (void)clock_nanosleep(CLOCK_MONOTONIC, 0, &nap, NULL);
        if (aio_read(&cb_b1) == 0 && aio_write(&cb_w1) == 0 &&
            write(pa[1], "A", 1u) == 1) {
            const struct aiocb *l0[1] = {&cb_b0};
            if (aio_suspend(l0, 1, NULL) == 0 && aio_return(&cb_b0) == 1) {
                /* Worker now claims cb_b1 (slot 0) and blocks on pipe B while
                 * cb_w1 remains in slot 1. New cb_w2 takes freed slot 0. */
                (void)clock_nanosleep(CLOCK_MONOTONIC, 0, &nap, NULL);
                if (aio_write(&cb_w2) == 0 && aio_fsync(O_SYNC, &cb_fs) == 0 &&
                    write(pb[1], "B", 1u) == 1) {
                    const struct aiocb *lfs[1] = {&cb_fs};
                    if (aio_suspend(lfs, 1, NULL) == 0 &&
                        aio_error(&cb_fs) == 0 && aio_return(&cb_fs) == 0 &&
                        aio_error(&cb_b1) == 0 && aio_return(&cb_b1) == 1 &&
                        aio_error(&cb_w1) == 0 && aio_return(&cb_w1) == 1 &&
                        aio_error(&cb_w2) == 0 && aio_return(&cb_w2) == 1) {
                        char got[4] = {0};
                        if (lseek(ofd, 0, SEEK_SET) == 0 &&
                            read(ofd, got, 2u) == 2 &&
                            memcmp(got, "12", 2u) == 0) {
                            fifo_ok = 1;
                        }
                    }
                }
            }
        }
    }
    (void)close(pa[0]);
    (void)close(pa[1]);
    (void)close(pb[0]);
    (void)close(pb[1]);
    (void)close(ofd);
    (void)unlink("/tmp/aiofifo.bin");
    if (!fifo_ok) {
        printf("[FAIL] aio_fsync FIFO submission ordering check failed\n");
        return 1;
    }

    /* aio_fsync on a pipe reports the fsync EINVAL error asynchronously. */
    struct aiocb pcb = {0};
    pcb.aio_fildes = pfd[1];
    pcb.aio_sigevent.sigev_notify = SIGEV_NONE;
    if (aio_fsync(O_DSYNC, &pcb) != 0) {
        printf("[FAIL] aio_fsync(pipe) submit failed\n");
        return 1;
    }
    const struct aiocb *plist[1] = {&pcb};
    errno = 0;
    if (aio_suspend(plist, 1, NULL) != 0 || aio_error(&pcb) != EINVAL ||
        aio_return(&pcb) != -1 || errno != EINVAL) {
        printf("[FAIL] aio_fsync(pipe) did not yield EINVAL\n");
        return 1;
    }

    close(pfd[0]);
    close(pfd[1]);
    printf("[OK] aio_cancel, aio_suspend EAGAIN timeout, and aio_fsync "
           "verified\n");
    return 0;
}

static int test_lio_listio(void) {
    int pfd[2] = {-1, -1};
    if (pipe2(pfd, O_CLOEXEC) != 0) {
        printf("[FAIL] aiotest pipe2(3) failed\n");
        return 1;
    }

    const char *payload = "lio-batch-123";
    size_t plen = strlen(payload);
    char out[32];
    memset(out, 0, sizeof(out));

    struct aiocb nop_cb = {0};
    nop_cb.aio_lio_opcode = LIO_NOP;

    struct aiocb wcb = {0};
    wcb.aio_fildes = pfd[1];
    wcb.aio_buf = (volatile void *)(uintptr_t)payload;
    wcb.aio_nbytes = plen;
    wcb.aio_lio_opcode = LIO_WRITE;
    wcb.aio_sigevent.sigev_notify = SIGEV_NONE;

    struct aiocb rcb = {0};
    rcb.aio_fildes = pfd[0];
    rcb.aio_buf = out;
    rcb.aio_nbytes = plen;
    rcb.aio_lio_opcode = LIO_READ;
    rcb.aio_sigevent.sigev_notify = SIGEV_NONE;

    struct aiocb *list[3] = {&nop_cb, &wcb, &rcb};
    if (lio_listio(LIO_WAIT, list, 3, NULL) != 0) {
        printf("[FAIL] lio_listio(LIO_WAIT) failed (errno=%d)\n", errno);
        return 1;
    }
    if (aio_return(&wcb) != (ssize_t)plen ||
        aio_return(&rcb) != (ssize_t)plen || strcmp(out, payload) != 0) {
        printf("[FAIL] lio_listio data mismatch: '%s'\n", out);
        return 1;
    }

    /* Test LIO_NOWAIT with batch SIGEV_SIGNAL completion. */
    sig_atomic_t before = g_aio_sig_hits;
    memset(out, 0, sizeof(out));
    struct sigevent sev = {0};
    sev.sigev_notify = SIGEV_SIGNAL;
    sev.sigev_signo = SIGUSR1;
    if (lio_listio(LIO_NOWAIT, list, 3, &sev) != 0) {
        printf("[FAIL] lio_listio(LIO_NOWAIT) failed\n");
        return 1;
    }
    const struct aiocb *rwait[1] = {&rcb};
    if (aio_suspend(rwait, 1, NULL) != 0 || aio_return(&wcb) != (ssize_t)plen ||
        aio_return(&rcb) != (ssize_t)plen || strcmp(out, payload) != 0) {
        printf("[FAIL] lio_listio(LIO_NOWAIT) result mismatch\n");
        return 1;
    }
    struct timespec d = {.tv_sec = 0, .tv_nsec = 10000000L};
    for (int i = 0; i < 100 && g_aio_sig_hits == before; i++) {
        clock_nanosleep(CLOCK_MONOTONIC, 0, &d, NULL);
    }
    if (g_aio_sig_hits <= before) {
        printf("[FAIL] lio_listio(LIO_NOWAIT) batch SIGUSR1 did not fire\n");
        return 1;
    }

    close(pfd[0]);
    close(pfd[1]);
    printf("[OK] lio_listio LIO_WAIT and LIO_NOWAIT batch verified\n");
    return 0;
}

int main(void) {
    if (test_aio_read_write_and_sigev() != 0) {
        return 1;
    }
    if (test_aio_cancel_suspend_timeout_and_fsync() != 0) {
        return 1;
    }
    if (test_lio_listio() != 0) {
        return 1;
    }
    return 0;
}
