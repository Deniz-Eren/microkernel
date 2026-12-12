/**
 * @file     test_readlink.c
 * @brief    QEMU test for the POSIX.1-2024 XCU readlink utility
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include "test_utils.h"

#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

/* need:: VER_LIBC_0068 */

#define RL_REAL "/tmp/rl1_real"
#define RL_ABS "/tmp/rl1_link"
#define RL_REL "/tmp/rl2_link"
#define RL_SUB "/tmp/rl3_link"
#define RL_C1 "/tmp/rl4_real"
#define RL_C2 "/tmp/rl4_link1"
#define RL_C3 "/tmp/rl4_link2"
#define RL_DANG "/tmp/rl5_link"
#define RL_DANG_T "/tmp/rl5_missing"
#define RL_DASH "/tmp/-link"
#define RL_DASH_T "/tmp/rl6_target"
#define RL_DIR "/tmp/rl7_dir"
#define RL_MISS "/tmp/rl8_missing"
#define RL_SLDIR "/tmp/rl9_link"
#define RL_LONG "/tmp/rl10_link"
#define RL_USAGE "readlink: usage: readlink [-n] file\n"

/* Create one symlink and report a clear failure on error. */
static int mk_link(const char *link, const char *target) {
    if (symlink(target, link) != 0) {
        printf("[FAIL] readlink test symlink %s failed\n", link);
        return -1;
    }
    return 0;
}

/* Run /bin/readlink with captured stdout and stderr pipes. */
static int run_rl(char *const argv[], int in_tmp, int close_stdout,
                  struct util_run *res) {
    int out_p[2] = {-1, -1};
    int err_p[2] = {-1, -1};
    if (pipe2(out_p, O_CLOEXEC) != 0 || pipe2(err_p, O_CLOEXEC) != 0) {
        if (out_p[0] >= 0) {
            (void)close(out_p[0]);
            (void)close(out_p[1]);
        }
        if (err_p[0] >= 0) {
            (void)close(err_p[0]);
            (void)close(err_p[1]);
        }
        return -1;
    }
    res->status = -1;
    res->out_len = 0u;
    res->out[0] = '\0';
    res->err[0] = '\0';
    pid_t pid = fork();
    if (pid < 0) {
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        return -1;
    }
    if (pid == 0) {
        if (in_tmp != 0) {
            (void)chdir("/tmp");
        }
        (void)close(STDIN_FILENO);
        if (close_stdout != 0) {
            (void)close(STDOUT_FILENO);
        } else {
            (void)dup2(out_p[1], STDOUT_FILENO);
        }
        (void)dup2(err_p[1], STDERR_FILENO);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        (void)execv("/bin/readlink", argv);
        _exit(127);
    }
    (void)close(out_p[1]);
    (void)close(err_p[1]);
    size_t n = 0;
    while (n < sizeof(res->out) - 1u) {
        ssize_t got = read(out_p[0], res->out + n, sizeof(res->out) - 1u - n);
        if (got <= 0) {
            break;
        }
        n += (size_t)got;
    }
    res->out_len = n;
    res->out[n] = '\0';
    size_t e = 0;
    while (e < sizeof(res->err) - 1u) {
        ssize_t got = read(err_p[0], res->err + e, sizeof(res->err) - 1u - e);
        if (got <= 0) {
            break;
        }
        e += (size_t)got;
    }
    res->err[e] = '\0';
    (void)close(out_p[0]);
    (void)close(err_p[0]);
    int st = 0;
    if (waitpid(pid, &st, 0) != pid) {
        return -1;
    }
    res->status = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
    return 0;
}

/* Expect exit status 0, one exact stdout string, and empty stderr. */
static int expect_ok(char *const argv[], const char *want, const char *what,
                     struct util_run *r) {
    if (run_rl(argv, 0, 0, r) != 0 || r->status != 0 ||
        strcmp(r->out, want) != 0 || r->err[0] != '\0') {
        printf("[FAIL] readlink %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

/* Expect exit status 1 and empty stdout, with an optional exact stderr. */
static int expect_fail(char *const argv[], const char *want_err,
                       const char *what, struct util_run *r) {
    if (run_rl(argv, 0, 0, r) != 0 || r->status != 1 || r->out[0] != '\0' ||
        r->err[0] == '\0' ||
        (want_err != NULL && strcmp(r->err, want_err) != 0)) {
        printf("[FAIL] readlink %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

int test_readlink_utility(void) {
    struct util_run r = {0};
    int rc = -1;

    if (util_write_text_file(RL_REAL, "real\n") != 0 ||
        util_write_text_file(RL_C1, "chain\n") != 0 ||
        util_write_text_file(RL_DASH_T, "dash\n") != 0) {
        printf("[FAIL] readlink test seed file failed\n");
        goto cleanup;
    }
    if (mk_link(RL_ABS, RL_REAL) != 0 || mk_link(RL_REL, "../target") != 0 ||
        mk_link(RL_SUB, "sub/file") != 0 || mk_link(RL_C2, RL_C1) != 0 ||
        mk_link(RL_C3, RL_C2) != 0 || mk_link(RL_DANG, RL_DANG_T) != 0 ||
        mk_link(RL_DASH, RL_DASH_T) != 0 || mk_link(RL_SLDIR, "/tmp") != 0) {
        goto cleanup;
    }
    /* A 150-byte target exceeds the initial 64-byte buffer and forces the heap
     * buffer growth path. */
    char long_t[151];
    char long_want[160];
    (void)strncpy(long_t, "/tmp/rl10_", 11u);
    size_t llen = strlen(long_t);
    while (llen < 150u) {
        long_t[llen++] = 'x';
    }
    long_t[150] = '\0';
    (void)strcpy(long_want, long_t);
    (void)strcat(long_want, "\n");
    if (mk_link(RL_LONG, long_t) != 0) {
        goto cleanup;
    }
    if (mkdir(RL_DIR, 0755u) != 0) {
        printf("[FAIL] readlink test mkdir failed\n");
        goto cleanup;
    }

    /* 1. Absolute, relative, chained, and dangling links print the raw target
     *    with status 0 and empty stderr. */
    char *a0[] = {"readlink", RL_ABS, NULL};
    char *a1[] = {"readlink", RL_REL, NULL};
    char *a2[] = {"readlink", RL_SUB, NULL};
    char *a3[] = {"readlink", RL_C3, NULL};
    char *a4[] = {"readlink", RL_DANG, NULL};
    char *a5[] = {"readlink", RL_LONG, NULL};
    if (expect_ok(a0, RL_REAL "\n", "absolute link", &r) != 0 ||
        expect_ok(a1, "../target\n", "relative link", &r) != 0 ||
        expect_ok(a2, "sub/file\n", "sub path link", &r) != 0 ||
        expect_ok(a3, RL_C2 "\n", "chained link", &r) != 0 ||
        expect_ok(a4, RL_DANG_T "\n", "dangling link", &r) != 0 ||
        expect_ok(a5, long_want, "long link", &r) != 0) {
        goto cleanup;
    }

    /* 2. -n removes the trailing newline in every accepted spelling. */
    char *b0[] = {"readlink", "-n", RL_ABS, NULL};
    char *b1[] = {"readlink", "-n", "-n", RL_ABS, NULL};
    char *b2[] = {"readlink", "-nn", RL_ABS, NULL};
    if (run_rl(b0, 0, 0, &r) != 0 || r.status != 0 ||
        strcmp(r.out, RL_REAL) != 0 || r.err[0] != '\0') {
        printf("[FAIL] readlink -n st=%d out='%s' err='%s'\n", r.status, r.out,
               r.err);
        goto cleanup;
    }
    if (run_rl(b1, 0, 0, &r) != 0 || r.status != 0 ||
        strcmp(r.out, RL_REAL) != 0 || r.err[0] != '\0') {
        printf("[FAIL] readlink -n -n st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        goto cleanup;
    }
    if (run_rl(b2, 0, 0, &r) != 0 || r.status != 0 ||
        strcmp(r.out, RL_REAL) != 0 || r.err[0] != '\0') {
        printf("[FAIL] readlink -nn st=%d out='%s' err='%s'\n", r.status, r.out,
               r.err);
        goto cleanup;
    }

    /* 3. -- ends options, so a leading-hyphen link name stays an operand. */
    char *d0[] = {"readlink", "--", "-link", NULL};
    char *d1[] = {"readlink", "-n", "--", "-link", NULL};
    if (run_rl(d0, 1, 0, &r) != 0 || r.status != 0 ||
        strcmp(r.out, RL_DASH_T "\n") != 0 || r.err[0] != '\0') {
        printf("[FAIL] readlink -- -link st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        goto cleanup;
    }
    if (run_rl(d1, 1, 0, &r) != 0 || r.status != 0 ||
        strcmp(r.out, RL_DASH_T) != 0 || r.err[0] != '\0') {
        printf("[FAIL] readlink -n -- -link st=%d out='%s' err='%s'\n",
               r.status, r.out, r.err);
        goto cleanup;
    }

    printf("[OK] readlink utility targets, options, and exit status "
           "verified\n");

    /* 4. Unknown options, bad operand counts, and read errors give usage or a
     *    diagnostic, empty stdout, and exit status 1. */
    char *e0[] = {"readlink", "-z", NULL};
    char *e1[] = {"readlink", "-z", RL_ABS, NULL};
    char *e2[] = {"readlink", NULL};
    char *e3[] = {"readlink", RL_ABS, RL_ABS, NULL};
    if (expect_fail(e0, RL_USAGE, "unknown option", &r) != 0 ||
        expect_fail(e1, RL_USAGE, "unknown option with operand", &r) != 0 ||
        expect_fail(e2, RL_USAGE, "missing operand", &r) != 0 ||
        expect_fail(e3, RL_USAGE, "extra operand", &r) != 0) {
        goto cleanup;
    }
    char *f0[] = {"readlink", RL_REAL, NULL};
    char *f1[] = {"readlink", RL_DIR, NULL};
    char *f2[] = {"readlink", RL_MISS, NULL};
    char *f3[] = {"readlink", RL_SLDIR "/", NULL};
    char *f4[] = {"readlink", "", NULL};
    if (expect_fail(f0, NULL, "regular file", &r) != 0 ||
        expect_fail(f1, NULL, "directory", &r) != 0 ||
        expect_fail(f2, NULL, "missing path", &r) != 0 ||
        expect_fail(f3, NULL, "symlink dir with slash", &r) != 0 ||
        expect_fail(f4, NULL, "empty operand", &r) != 0) {
        goto cleanup;
    }
    /* readlink leaves stdin unread. */
    {
        static const char keep[] = "rl-unread\n";
        int in_p[2] = {-1, -1};
        if (pipe2(in_p, O_CLOEXEC) != 0) {
            printf("[FAIL] readlink stdin pipe2 failed\n");
            goto cleanup;
        }
        ssize_t wn = write(in_p[1], keep, sizeof(keep) - 1u);
        pid_t upid = fork();
        if (upid < 0) {
            (void)close(in_p[0]);
            (void)close(in_p[1]);
            printf("[FAIL] readlink stdin fork failed\n");
            goto cleanup;
        }
        if (upid == 0) {
            (void)dup2(in_p[0], STDIN_FILENO);
            (void)close(in_p[0]);
            (void)close(in_p[1]);
            int nfd = open("/dev/null", O_WRONLY | O_CLOEXEC);
            if (nfd >= 0) {
                (void)dup2(nfd, STDOUT_FILENO);
                (void)close(nfd);
            }
            (void)execv("/bin/readlink", a0);
            _exit(127);
        }
        (void)close(in_p[1]);
        int ust = 0;
        if (waitpid(upid, &ust, 0) != upid) {
            (void)close(in_p[0]);
            printf("[FAIL] readlink stdin waitpid failed\n");
            goto cleanup;
        }
        char rest[32] = {0};
        ssize_t rn = read(in_p[0], rest, sizeof(rest) - 1u);
        (void)close(in_p[0]);
        if (wn != (ssize_t)(sizeof(keep) - 1u) || !WIFEXITED(ust) ||
            WEXITSTATUS(ust) != 0 || rn != (ssize_t)(sizeof(keep) - 1u) ||
            strcmp(rest, keep) != 0) {
            printf("[FAIL] readlink unread stdin check failed\n");
            goto cleanup;
        }
    }
    char *g0[] = {"readlink", RL_ABS, NULL};
    if (run_rl(g0, 0, 1, &r) != 0 || r.status != 1 || r.out[0] != '\0' ||
        strncmp(r.err, "stdout:", 7u) != 0) {
        printf("[FAIL] readlink closed stdout st=%d err='%s'\n", r.status,
               r.err);
        goto cleanup;
    }

    /* 5. The V1_chap08 variables and an inherited SIG_IGN disposition do not
     *    change the output or the status. */
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_ok =
        (util_run_capture("/bin/readlink", a0, NULL, &r) == 0 &&
         r.status == 0 && strcmp(r.out, RL_REAL "\n") == 0 && r.err[0] == '\0');
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        printf("[FAIL] readlink locale env st=%d out='%s'\n", r.status, r.out);
        goto cleanup;
    }
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] readlink test SIGUSR1 ignore failed\n");
        goto cleanup;
    }
    int sig_ok =
        (util_run_capture("/bin/readlink", a0, NULL, &r) == 0 &&
         r.status == 0 && strcmp(r.out, RL_REAL "\n") == 0 && r.err[0] == '\0');
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        printf("[FAIL] readlink under inherited SIG_IGN st=%d\n", r.status);
        goto cleanup;
    }

    printf("[OK] readlink environment, streams, and signal defaults "
           "verified\n");
    rc = 0;

cleanup:
    (void)unlink(RL_REAL);
    (void)unlink(RL_ABS);
    (void)unlink(RL_REL);
    (void)unlink(RL_SUB);
    (void)unlink(RL_C1);
    (void)unlink(RL_C2);
    (void)unlink(RL_C3);
    (void)unlink(RL_DANG);
    (void)unlink(RL_DASH);
    (void)unlink(RL_DASH_T);
    (void)unlink(RL_SLDIR);
    (void)unlink(RL_LONG);
    (void)rmdir(RL_DIR);
    return rc;
}
