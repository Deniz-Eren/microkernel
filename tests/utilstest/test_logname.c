/**
 * @file     test_logname.c
 * @brief    QEMU test for the POSIX.1-2024 XCU logname utility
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
#include <sys/wait.h>
#include <unistd.h>

/* need:: VER_LIBC_0074 */

#define LN_USAGE "logname: usage: logname\n"

/* Expect exit status 0, empty stderr, and the exact login name line on
 * stdout. */
static int expect_login(char *const argv[], const char *what,
                        const char *expected, struct util_run *r) {
    if (util_run_capture("/bin/logname", argv, NULL, r) != 0 ||
        r->status != 0 || r->err[0] != '\0' || r->out_len != strlen(expected) ||
        strcmp(r->out, expected) != 0) {
        printf("[FAIL] logname %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

/* Expect the exact usage diagnostic on stderr, empty stdout, and status 1. */
static int expect_usage(char *const argv[], const char *what,
                        struct util_run *r) {
    if (util_run_capture("/bin/logname", argv, NULL, r) != 0 ||
        r->status != 1 || r->out[0] != '\0' || strcmp(r->err, LN_USAGE) != 0) {
        printf("[FAIL] logname %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

/* Run logname with stdout closed and capture the stderr diagnostic. */
static int test_closed_stdout(struct util_run *r) {
    int err_p[2] = {-1, -1};
    if (pipe2(err_p, O_CLOEXEC) != 0) {
        printf("[FAIL] logname closed-stdout pipe2 failed\n");
        return -1;
    }
    pid_t pid = fork();
    if (pid < 0) {
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        printf("[FAIL] logname closed-stdout fork failed\n");
        return -1;
    }
    if (pid == 0) {
        (void)dup2(err_p[1], STDERR_FILENO);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        (void)close(STDOUT_FILENO);
        char *const largv[] = {"logname", NULL};
        (void)execv("/bin/logname", largv);
        _exit(127);
    }
    (void)close(err_p[1]);
    char ebuf[256] = {0};
    size_t en = 0u;
    while (en < sizeof(ebuf) - 1u) {
        ssize_t got = read(err_p[0], ebuf + en, sizeof(ebuf) - 1u - en);
        if (got <= 0) {
            break;
        }
        en += (size_t)got;
    }
    ebuf[en] = '\0';
    (void)close(err_p[0]);
    int st = 0;
    if (waitpid(pid, &st, 0) != pid) {
        printf("[FAIL] logname closed-stdout waitpid failed\n");
        return -1;
    }
    if (!WIFEXITED(st) || WEXITSTATUS(st) != 1 || en == 0u ||
        strncmp(ebuf, "stdout:", 7u) != 0) {
        printf("[FAIL] logname closed stdout st=%d err='%s'\n",
               WIFEXITED(st) ? WEXITSTATUS(st) : -1, ebuf);
        return -1;
    }
    r->status = WEXITSTATUS(st);
    (void)strncpy(r->err, ebuf, sizeof(r->err) - 1u);
    return 0;
}

/* Run logname with data on stdin and verify the child leaves stdin unread. */
static int test_unread_stdin(const char *expected) {
    static const char payload[] = "unread-stdin-data";
    int in_p[2] = {-1, -1};
    int out_p[2] = {-1, -1};
    if (pipe2(in_p, O_CLOEXEC) != 0 || pipe2(out_p, O_CLOEXEC) != 0) {
        printf("[FAIL] logname unread-stdin pipe2 failed\n");
        if (in_p[0] >= 0) {
            (void)close(in_p[0]);
        }
        if (in_p[1] >= 0) {
            (void)close(in_p[1]);
        }
        if (out_p[0] >= 0) {
            (void)close(out_p[0]);
        }
        if (out_p[1] >= 0) {
            (void)close(out_p[1]);
        }
        return -1;
    }
    ssize_t w = write(in_p[1], payload, sizeof(payload) - 1u);
    pid_t pid = fork();
    if (pid < 0) {
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        printf("[FAIL] logname unread-stdin fork failed\n");
        return -1;
    }
    if (pid == 0) {
        (void)dup2(in_p[0], STDIN_FILENO);
        (void)dup2(out_p[1], STDOUT_FILENO);
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        char *const largv[] = {"logname", NULL};
        (void)execv("/bin/logname", largv);
        _exit(127);
    }
    (void)close(in_p[1]);
    (void)close(out_p[1]);
    char obuf[64] = {0};
    char rbuf[64] = {0};
    size_t on = 0u;
    while (on < sizeof(obuf) - 1u) {
        ssize_t got = read(out_p[0], obuf + on, sizeof(obuf) - 1u - on);
        if (got <= 0) {
            break;
        }
        on += (size_t)got;
    }
    (void)close(out_p[0]);
    int st = 0;
    if (waitpid(pid, &st, 0) != pid) {
        (void)close(in_p[0]);
        printf("[FAIL] logname unread-stdin waitpid failed\n");
        return -1;
    }
    /* The child has exited and must have left the stdin pipe untouched. */
    ssize_t rn = read(in_p[0], rbuf, sizeof(payload) - 1u);
    (void)close(in_p[0]);
    if (w != (ssize_t)(sizeof(payload) - 1u) || on != strlen(expected) ||
        strcmp(obuf, expected) != 0 || rn != (ssize_t)(sizeof(payload) - 1u) ||
        memcmp(rbuf, payload, sizeof(payload) - 1u) != 0 || !WIFEXITED(st) ||
        WEXITSTATUS(st) != 0) {
        printf("[FAIL] logname unread stdin st=%d on=%zu rn=%ld\n",
               WIFEXITED(st) ? WEXITSTATUS(st) : -1, on, (long)rn);
        return -1;
    }
    return 0;
}

int test_logname_utility(void) {
    struct util_run r = {0};
    char expected[64];
    char *live = getlogin();
    int rc = -1;

    if (!live || !live[0]) {
        printf("[FAIL] logname test getlogin failed\n");
        return -1;
    }
    (void)snprintf(expected, sizeof(expected), "%s\n", live);

    /* 1. Default form and the -- form give status 0, empty stderr, and the
     *    exact getlogin() line on stdout. */
    char *a0[] = {"logname", NULL};
    char *a1[] = {"logname", "--", NULL};
    if (expect_login(a0, "default", expected, &r) != 0 ||
        expect_login(a1, "-- form", expected, &r) != 0) {
        return -1;
    }

    /* 2. The LOGNAME variable must not override the getlogin() output. */
    (void)setenv("LOGNAME", "spoofed_user", 1);
    char *b0[] = {"logname", NULL};
    int spoof_ok = (expect_login(b0, "LOGNAME spoof", expected, &r) == 0);
    (void)unsetenv("LOGNAME");
    if (!spoof_ok) {
        return -1;
    }

    /* 3. Unknown options and operands write the exact usage diagnostic with
     *    empty stdout and status 1. */
    char *c0[] = {"logname", "-z", NULL};
    char *c1[] = {"logname", "-z", "extra", NULL};
    char *c2[] = {"logname", "extra", NULL};
    char *c3[] = {"logname", "--", "extra", NULL};
    if (expect_usage(c0, "unknown option", &r) != 0 ||
        expect_usage(c1, "unknown option with operand", &r) != 0 ||
        expect_usage(c2, "positional operand", &r) != 0 ||
        expect_usage(c3, "operand after --", &r) != 0) {
        return -1;
    }

    /* 3b. A non-root mapped UID prints its login name, and an unmapped UID
     *     fails with empty stdout, a stderr diagnostic, and status 1. */
    pid_t p_nobody = fork();
    if (p_nobody < 0) {
        printf("[FAIL] logname nobody fork failed\n");
        return -1;
    }
    if (p_nobody == 0) {
        if (setuid(65534u) != 0) {
            _exit(20);
        }
        struct util_run cr = {0};
        char *ca[] = {"logname", NULL};
        if (util_run_capture("/bin/logname", ca, NULL, &cr) != 0 ||
            cr.status != 0 || strcmp(cr.out, "nobody\n") != 0 ||
            cr.err[0] != '\0') {
            _exit(21);
        }
        _exit(0);
    }
    int nst = 0;
    if (waitpid(p_nobody, &nst, 0) != p_nobody || !WIFEXITED(nst) ||
        WEXITSTATUS(nst) != 0) {
        printf("[FAIL] logname non-root UID check failed st=%d\n",
               WIFEXITED(nst) ? WEXITSTATUS(nst) : -1);
        return -1;
    }
    pid_t p_unmap = fork();
    if (p_unmap < 0) {
        printf("[FAIL] logname unmapped fork failed\n");
        return -1;
    }
    if (p_unmap == 0) {
        if (setuid(12345u) != 0) {
            _exit(30);
        }
        struct util_run cr = {0};
        char *ca[] = {"logname", NULL};
        if (util_run_capture("/bin/logname", ca, NULL, &cr) != 0 ||
            cr.status != 1 || cr.out[0] != '\0' || cr.err[0] == '\0') {
            _exit(31);
        }
        _exit(0);
    }
    int ust = 0;
    if (waitpid(p_unmap, &ust, 0) != p_unmap || !WIFEXITED(ust) ||
        WEXITSTATUS(ust) != 0) {
        printf("[FAIL] logname unmapped UID error path failed st=%d\n",
               WIFEXITED(ust) ? WEXITSTATUS(ust) : -1);
        return -1;
    }

    printf("[OK] logname utility output, options, and error paths verified\n");

    /* 4. A closed stdout writes a stdout: diagnostic with status 1. */
    if (test_closed_stdout(&r) != 0) {
        return -1;
    }

    /* 5. stdin stays unread while the login name prints. */
    if (test_unread_stdin(expected) != 0) {
        return -1;
    }

    /* 6. The V1_chap08 variables and an inherited SIG_IGN disposition do not
     *    change the output or the status. */
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    char *d0[] = {"logname", NULL};
    int env_ok = (expect_login(d0, "locale env", expected, &r) == 0);
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        return -1;
    }
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] logname test SIGUSR1 ignore failed\n");
        return -1;
    }
    char *d1[] = {"logname", NULL};
    int sig_ok = (expect_login(d1, "inherited SIG_IGN", expected, &r) == 0);
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        return -1;
    }

    printf("[OK] logname environment, streams, and signal defaults "
           "verified\n");
    rc = 0;
    return rc;
}
