/**
 * @file     test_sleep.c
 * @brief    QEMU test for the POSIX.1-2024 XCU sleep utility
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include "test_utils.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* need:: VER_LIBC_0064 */

static long mono_ms(void) {
    struct timespec ts = {0};
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return -1;
    }
    return (long)ts.tv_sec * 1000L + (long)ts.tv_nsec / 1000000L;
}

/*
 * Run sleep with piped stdout and stderr. The caller owns the child pid and
 * both read ends, must close them, and must reap the child on every path.
 */
static int spawn_sleep(char *const argv[], pid_t *out_pid, int *out_r,
                       int *out_e) {
    int out_p[2] = {-1, -1};
    int err_p[2] = {-1, -1};
    if (pipe2(out_p, O_CLOEXEC) != 0 || pipe2(err_p, O_CLOEXEC) != 0) {
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        return -1;
    }
    pid_t pid = fork();
    if (pid < 0) {
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        return -1;
    }
    if (pid == 0) {
        (void)dup2(out_p[1], STDOUT_FILENO);
        (void)dup2(err_p[1], STDERR_FILENO);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        (void)execv("/bin/sleep", argv);
        _exit(127);
    }
    (void)close(out_p[1]);
    (void)close(err_p[1]);
    *out_pid = pid;
    *out_r = out_p[0];
    *out_e = err_p[0];
    return 0;
}

/* The child already exited, so one read shows any unexpected stream data. */
static int drain_empty(int fd, const char *what) {
    char buf[64];
    ssize_t got = read(fd, buf, sizeof(buf));
    while (got < 0 && errno == EINTR) {
        got = read(fd, buf, sizeof(buf));
    }
    if (got != 0) {
        printf("[FAIL] sleep %s wrote unexpected stream data\n", what);
        return -1;
    }
    return 0;
}

/* A success form must give status 0 with empty stdout and stderr. */
static int expect_ok(char *const argv[], const char *what) {
    struct util_run r = {0};
    if (util_run_capture("/bin/sleep", argv, NULL, &r) != 0 || r.status != 0 ||
        r.out[0] != '\0' || r.err[0] != '\0') {
        printf("[FAIL] sleep %s st=%d out='%s' err='%s'\n", what, r.status,
               r.out, r.err);
        return -1;
    }
    return 0;
}

/* An invalid form must give status 1, empty stdout, and a message. */
static int expect_error(char *const argv[], const char *what) {
    struct util_run r = {0};
    if (util_run_capture("/bin/sleep", argv, NULL, &r) != 0 || r.status != 1 ||
        r.out[0] != '\0' || r.err[0] == '\0') {
        printf("[FAIL] sleep %s st=%d out='%s' err='%s'\n", what, r.status,
               r.out, r.err);
        return -1;
    }
    return 0;
}

int test_sleep_utility(void) {
    /* 1. sleep 0 and sleep -- 0 return 0 quickly with empty streams. */
    char *z1[] = {"sleep", "0", NULL};
    char *z2[] = {"sleep", "--", "0", NULL};
    long t0 = mono_ms();
    if (expect_ok(z1, "0") != 0 || expect_ok(z2, "-- 0") != 0) {
        return -1;
    }
    if (mono_ms() - t0 >= 2000L) {
        printf("[FAIL] sleep 0 blocked too long\n");
        return -1;
    }

    /* 2. sleep 1 and sleep -- 1 each run for at least 900 ms. */
    char *o1[] = {"sleep", "1", NULL};
    char *o2[] = {"sleep", "--", "1", NULL};
    t0 = mono_ms();
    if (expect_ok(o1, "1") != 0) {
        return -1;
    }
    long elapsed = mono_ms() - t0;
    if (elapsed < 900L || elapsed > 15000L) {
        printf("[FAIL] sleep 1 elapsed %ld ms\n", elapsed);
        return -1;
    }
    t0 = mono_ms();
    if (expect_ok(o2, "-- 1") != 0) {
        return -1;
    }
    elapsed = mono_ms() - t0;
    if (elapsed < 900L || elapsed > 15000L) {
        printf("[FAIL] sleep -- 1 elapsed %ld ms\n", elapsed);
        return -1;
    }

    /* 3. A delivered SIGALRM ends sleep 30 early with status 0. */
    char *a[] = {"sleep", "30", NULL};
    pid_t pid = -1;
    int rfd = -1;
    int efd = -1;
    if (spawn_sleep(a, &pid, &rfd, &efd) != 0) {
        printf("[FAIL] sleep SIGALRM spawn failed\n");
        return -1;
    }
    /* Wait long enough for the child to exec and install the handler. */
    util_nap_ms(1000);
    if (kill(pid, SIGALRM) != 0) {
        printf("[FAIL] sleep SIGALRM kill failed\n");
        (void)close(rfd);
        (void)close(efd);
        (void)waitpid(pid, NULL, 0);
        return -1;
    }
    t0 = mono_ms();
    int st = 0;
    if (waitpid(pid, &st, 0) != pid || !WIFEXITED(st) || WEXITSTATUS(st) != 0) {
        printf("[FAIL] sleep SIGALRM st=0x%x\n", st);
        (void)close(rfd);
        (void)close(efd);
        return -1;
    }
    if (mono_ms() - t0 >= 15000L || drain_empty(rfd, "SIGALRM") != 0 ||
        drain_empty(efd, "SIGALRM err") != 0) {
        (void)close(rfd);
        (void)close(efd);
        return -1;
    }
    (void)close(rfd);
    (void)close(efd);

    /* 4. An inherited SIG_IGN keeps SIGALRM ignored and SIGTERM works. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    if (sigaction(SIGALRM, &ig, NULL) != 0) {
        printf("[FAIL] sleep test SIGALRM ignore failed\n");
        return -1;
    }
    char *i[] = {"sleep", "30", NULL};
    if (spawn_sleep(i, &pid, &rfd, &efd) != 0) {
        printf("[FAIL] sleep SIG_IGN spawn failed\n");
        (void)sigaction(SIGALRM, &dfl, NULL);
        return -1;
    }
    util_nap_ms(1000);
    (void)kill(pid, SIGALRM);
    util_nap_ms(300);
    int alive = waitpid(pid, &st, WNOHANG);
    int ign_ok = (alive == 0);
    if (kill(pid, SIGTERM) != 0) {
        printf("[FAIL] sleep SIG_IGN SIGTERM kill failed\n");
    }
    if (waitpid(pid, &st, 0) != pid || !WIFSIGNALED(st) ||
        WTERMSIG(st) != SIGTERM) {
        printf("[FAIL] sleep SIG_IGN st=0x%x\n", st);
        ign_ok = 0;
    }
    (void)close(rfd);
    (void)close(efd);
    (void)sigaction(SIGALRM, &dfl, NULL);
    if (!ign_ok) {
        return -1;
    }

    /* 5. Default SIGINT and SIGTERM dispositions end sleep by the signal. */
    static const int sigs[2] = {SIGINT, SIGTERM};
    for (int s = 0; s < 2; s++) {
        char *g[] = {"sleep", "30", NULL};
        if (spawn_sleep(g, &pid, &rfd, &efd) != 0) {
            printf("[FAIL] sleep signal spawn failed\n");
            return -1;
        }
        util_nap_ms(1000);
        if (kill(pid, sigs[s]) != 0) {
            printf("[FAIL] sleep signal %d kill failed\n", sigs[s]);
            (void)close(rfd);
            (void)close(efd);
            (void)waitpid(pid, NULL, 0);
            return -1;
        }
        if (waitpid(pid, &st, 0) != pid || !WIFSIGNALED(st) ||
            WTERMSIG(st) != sigs[s]) {
            printf("[FAIL] sleep signal %d st=0x%x\n", sigs[s], st);
            (void)close(rfd);
            (void)close(efd);
            return -1;
        }
        (void)close(rfd);
        (void)close(efd);
    }

    /* 6. Option, operand, and invalid time forms give status 1. */
    char *e_z[] = {"sleep", "-z", NULL};
    char *e_z0[] = {"sleep", "-z", "0", NULL};
    char *e_a1[] = {"sleep", "-a", "1", NULL};
    char *e_dash[] = {"sleep", "-", NULL};
    char *e_none[] = {"sleep", NULL};
    char *e_two[] = {"sleep", "1", "2", NULL};
    char *e_dd2[] = {"sleep", "--", "1", "2", NULL};
    char *e_empty[] = {"sleep", "", NULL};
    char *e_neg[] = {"sleep", "-1", NULL};
    char *e_ddneg[] = {"sleep", "--", "-1", NULL};
    char *e_plus[] = {"sleep", "+1", NULL};
    char *e_lead[] = {"sleep", " 1", NULL};
    char *e_trail[] = {"sleep", "1 ", NULL};
    char *e_frac[] = {"sleep", "0.5", NULL};
    char *e_suff[] = {"sleep", "1s", NULL};
    char *e_abc[] = {"sleep", "abc", NULL};
    char *e_big[] = {"sleep", "99999999999999999999999999", NULL};
    if (expect_error(e_z, "-z") != 0 || expect_error(e_z0, "-z 0") != 0 ||
        expect_error(e_a1, "-a 1") != 0 || expect_error(e_dash, "-") != 0 ||
        expect_error(e_none, "no operand") != 0 ||
        expect_error(e_two, "two operands") != 0 ||
        expect_error(e_dd2, "-- two operands") != 0 ||
        expect_error(e_empty, "empty time") != 0 ||
        expect_error(e_neg, "-1") != 0 || expect_error(e_ddneg, "-- -1") != 0 ||
        expect_error(e_plus, "+1") != 0 ||
        expect_error(e_lead, "leading space") != 0 ||
        expect_error(e_trail, "trailing space") != 0 ||
        expect_error(e_frac, "0.5") != 0 || expect_error(e_suff, "1s") != 0 ||
        expect_error(e_abc, "abc") != 0 ||
        expect_error(e_big, "overflow") != 0) {
        return -1;
    }

    printf(
        "[OK] sleep synopsis, timing, and invalid operand errors verified\n");

    /* 7. The V1_chap08 variables do not change a sleep 0 run. */
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_rc = expect_ok(z1, "env 0");
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (env_rc != 0) {
        return -1;
    }

    printf("[OK] sleep environment, streams, and signal defaults verified\n");
    return 0;
}
