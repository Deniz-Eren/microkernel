/**
 * @file     test_tty.c
 * @brief    QEMU test for the POSIX.1-2024 XCU tty utility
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
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

/* need:: VER_LIBC_0067 */

/* Run /bin/tty with one stdin fd and captured stdout and stderr pipes. */
static int run_tty_fd(int in_fd, int close_stdout, char *const argv[],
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
        if (in_fd < 0) {
            (void)close(STDIN_FILENO);
        } else {
            (void)dup2(in_fd, STDIN_FILENO);
        }
        if (close_stdout != 0) {
            (void)close(STDOUT_FILENO);
        } else {
            (void)dup2(out_p[1], STDOUT_FILENO);
        }
        (void)dup2(err_p[1], STDERR_FILENO);
        if (in_fd >= 0 && in_fd != STDIN_FILENO) {
            (void)close(in_fd);
        }
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        (void)execv("/bin/tty", argv);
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

/* Open a PTY pair and store both fds and the /dev/pts slave path. */
static int open_pty_pair(int *master_fd, int *slave_fd, char *path,
                         size_t path_sz) {
    int master = posix_openpt(O_RDWR | O_NOCTTY | O_CLOEXEC);
    if (master < 0 || grantpt(master) != 0 || unlockpt(master) != 0) {
        if (master >= 0) {
            (void)close(master);
        }
        return -1;
    }
    if (ptsname_r(master, path, path_sz) != 0) {
        (void)close(master);
        return -1;
    }
    int slave = open(path, O_RDWR | O_CLOEXEC);
    if (slave < 0) {
        (void)close(master);
        return -1;
    }
    *master_fd = master;
    *slave_fd = slave;
    return 0;
}

static int expect_usage(char *const argv[], const char *what,
                        struct util_run *r) {
    if (util_run_capture("/bin/tty", argv, NULL, r) != 0 || r->status != 2 ||
        r->out[0] != '\0' || strcmp(r->err, "tty: usage: tty\n") != 0) {
        printf("[FAIL] tty %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

int test_tty_utility(void) {
    struct util_run r = {0};

    /* 1. A real PTY slave on stdin prints its exact pts path with status 0. */
    char pts_path[64] = {0};
    int master = -1;
    int slave = -1;
    if (open_pty_pair(&master, &slave, pts_path, sizeof(pts_path)) != 0) {
        printf("[FAIL] tty PTY setup failed\n");
        return -1;
    }
    char *s0[] = {"tty", NULL};
    char *s1[] = {"tty", "--", NULL};
    char want[80] = {0};
    (void)snprintf(want, sizeof(want), "%s\n", pts_path);
    if (run_tty_fd(slave, 0, s0, &r) != 0 || strcmp(r.out, want) != 0 ||
        r.err[0] != '\0' || r.status != 0) {
        printf("[FAIL] tty pty stdin st=%d err='%s' out='%s'\n", r.status,
               r.err, r.out);
        (void)close(slave);
        (void)close(master);
        return -1;
    }
    if (run_tty_fd(slave, 0, s1, &r) != 0 || strcmp(r.out, want) != 0 ||
        r.err[0] != '\0' || r.status != 0) {
        printf("[FAIL] tty -- pty stdin st=%d out='%s'\n", r.status, r.out);
        (void)close(slave);
        (void)close(master);
        return -1;
    }
    (void)close(slave);
    (void)close(master);

    /* 2. Pipe and /dev/null stdin give "not a tty" with status 1 and the piped
     *    stdin data stays unread. */
    int in_p[2] = {-1, -1};
    if (pipe2(in_p, O_CLOEXEC) != 0) {
        printf("[FAIL] tty stdin pipe2 failed\n");
        return -1;
    }
    const char *keep = "unread data\n";
    if (write(in_p[1], keep, strlen(keep)) != (ssize_t)strlen(keep)) {
        printf("[FAIL] tty stdin seed write failed\n");
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        return -1;
    }
    int not_tty_ok = (run_tty_fd(in_p[0], 0, s0, &r) == 0 &&
                      strcmp(r.out, "not a tty\n") == 0 && r.err[0] == '\0' &&
                      r.status == 1);
    char rest[32] = {0};
    ssize_t rn = read(in_p[0], rest, sizeof(rest) - 1u);
    (void)close(in_p[0]);
    (void)close(in_p[1]);
    if (!not_tty_ok || rn != (ssize_t)strlen(keep) || strcmp(rest, keep) != 0) {
        printf("[FAIL] tty pipe stdin st=%d out='%s' rn=%ld\n", r.status, r.out,
               (long)rn);
        return -1;
    }
    int null_fd = open("/dev/null", O_RDONLY | O_CLOEXEC);
    if (null_fd < 0) {
        printf("[FAIL] tty /dev/null open failed\n");
        return -1;
    }
    int null_ok = (run_tty_fd(null_fd, 0, s0, &r) == 0 &&
                   strcmp(r.out, "not a tty\n") == 0 && r.err[0] == '\0' &&
                   r.status == 1);
    (void)close(null_fd);
    if (!null_ok) {
        printf("[FAIL] tty /dev/null stdin st=%d out='%s'\n", r.status, r.out);
        return -1;
    }
    if (run_tty_fd(-1, 0, s0, &r) != 0 || strcmp(r.out, "not a tty\n") != 0 ||
        r.err[0] != '\0' || r.status != 1) {
        printf("[FAIL] tty closed stdin st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        return -1;
    }

    printf("[OK] tty utility PTY, options, operands, and exit status "
           "verified\n");

    /* 3. Every unknown option and operand gives usage, empty stdout, and exit
     *    status 2. */
    char *bad1[] = {"tty", "-z", NULL};
    char *bad2[] = {"tty", "-z", "extra", NULL};
    char *bad3[] = {"tty", "extra", NULL};
    char *bad4[] = {"tty", "--", "extra", NULL};
    if (expect_usage(bad1, "-z option", &r) != 0 ||
        expect_usage(bad2, "-z option with operand", &r) != 0 ||
        expect_usage(bad3, "positional operand", &r) != 0 ||
        expect_usage(bad4, "operand after --", &r) != 0) {
        return -1;
    }

    /* 4. Closed stdout gives a "stdout:" diagnostic and status 2 on the
     *    terminal and the non-terminal paths. */
    if (open_pty_pair(&master, &slave, pts_path, sizeof(pts_path)) != 0) {
        printf("[FAIL] tty closed-stdout PTY setup failed\n");
        return -1;
    }
    int pty_err_ok = (run_tty_fd(slave, 1, s0, &r) == 0 && r.status == 2 &&
                      strncmp(r.err, "stdout:", 7u) == 0);
    (void)close(slave);
    (void)close(master);
    if (!pty_err_ok) {
        printf("[FAIL] tty closed stdout pty st=%d err='%s'\n", r.status,
               r.err);
        return -1;
    }
    if (pipe2(in_p, O_CLOEXEC) != 0) {
        printf("[FAIL] tty closed-stdout pipe2 failed\n");
        return -1;
    }
    int pipe_err_ok = (run_tty_fd(in_p[0], 1, s0, &r) == 0 && r.status == 2 &&
                       strncmp(r.err, "stdout:", 7u) == 0);
    (void)close(in_p[0]);
    (void)close(in_p[1]);
    if (!pipe_err_ok) {
        printf("[FAIL] tty closed stdout pipe st=%d err='%s'\n", r.status,
               r.err);
        return -1;
    }

    /* 5. The V1_chap08 variables and an inherited SIG_IGN disposition do not
     *    change the output or the status. */
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_ok =
        (util_run_capture("/bin/tty", s0, NULL, &r) == 0 && r.status == 1 &&
         strcmp(r.out, "not a tty\n") == 0 && r.err[0] == '\0');
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        printf("[FAIL] tty locale env st=%d out='%s'\n", r.status, r.out);
        return -1;
    }
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] tty test SIGUSR1 ignore failed\n");
        return -1;
    }
    int sig_ok =
        (util_run_capture("/bin/tty", s0, NULL, &r) == 0 && r.status == 1 &&
         strcmp(r.out, "not a tty\n") == 0 && r.err[0] == '\0');
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        printf("[FAIL] tty under inherited SIG_IGN st=%d\n", r.status);
        return -1;
    }

    printf("[OK] tty environment, streams, and signal defaults verified\n");
    return 0;
}
