/**
 * @file     test_false.c
 * @brief    QEMU test for the POSIX.1-2024 XCU false utility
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

/* need:: VER_LIBC_0053 */

static int run_false(char *const argv[], const char *input,
                     struct util_run *res) {
    return util_run_capture("/bin/false", argv, input, res);
}

static int expect_quiet(char *const argv[], const char *input,
                        struct util_run *res, const char *what) {
    if (run_false(argv, input, res) != 0 || res->status != 1 ||
        res->out[0] != '\0' || res->err[0] != '\0') {
        printf("[FAIL] false %s st=%d out='%s' err='%s'\n", what, res->status,
               res->out, res->err);
        return -1;
    }
    return 0;
}

int test_false_utility(void) {
    struct util_run r = {0};

    /* 1. The bare synopsis and every operand give status 1 with no output. */
    char *s0[] = {"false", NULL};
    char *o1[] = {"false", "one", "two", NULL};
    char *o2[] = {"false", "--", "x", NULL};
    char *o3[] = {"false", "-n", "0", NULL};
    if (expect_quiet(s0, NULL, &r, "synopsis") != 0 ||
        expect_quiet(o1, "input text\n", &r, "operands") != 0 ||
        expect_quiet(o2, NULL, &r, "double dash") != 0 ||
        expect_quiet(o3, NULL, &r, "hyphen operand") != 0) {
        return -1;
    }

    printf("[OK] false utility synopsis, operands, and exit status verified\n");

    /* 2. The V1_chap08 variables do not change the exit status. */
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_COLLATE", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    (void)setenv("TZ", "UTC", 1);
    int env_ok = (run_false(s0, NULL, &r) == 0 && r.status == 1 &&
                  r.out[0] == '\0' && r.err[0] == '\0');
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_COLLATE");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    (void)unsetenv("TZ");
    if (!env_ok) {
        printf("[FAIL] false locale env st=%d out='%s'\n", r.status, r.out);
        return -1;
    }

    /* 3. false leaves its stdin data unread and writes no output file. */
    int in_p[2] = {-1, -1};
    if (pipe2(in_p, O_CLOEXEC) != 0) {
        printf("[FAIL] false stdin pipe2 failed\n");
        return -1;
    }
    const char *keep = "keep me\n";
    if (write(in_p[1], keep, strlen(keep)) != (ssize_t)strlen(keep)) {
        printf("[FAIL] false stdin seed write failed\n");
        close(in_p[0]);
        close(in_p[1]);
        return -1;
    }
    (void)unlink("/tmp/false_out.txt");
    int ofd = open("/tmp/false_out.txt",
                   O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644u);
    if (ofd < 0) {
        printf("[FAIL] false output file create failed\n");
        close(in_p[0]);
        close(in_p[1]);
        return -1;
    }
    pid_t pid = fork();
    if (pid < 0) {
        printf("[FAIL] false stdin fork failed\n");
        close(in_p[0]);
        close(in_p[1]);
        close(ofd);
        return -1;
    }
    if (pid == 0) {
        (void)dup2(in_p[0], STDIN_FILENO);
        (void)dup2(ofd, STDOUT_FILENO);
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        (void)close(ofd);
        (void)execv("/bin/false", s0);
        _exit(127);
    }
    close(in_p[1]);
    close(ofd);
    int st = 0;
    if (waitpid(pid, &st, 0) != pid || !WIFEXITED(st) || WEXITSTATUS(st) != 1) {
        printf("[FAIL] false redirected status st=0x%x\n", st);
        close(in_p[0]);
        (void)unlink("/tmp/false_out.txt");
        return -1;
    }
    char rest[32] = {0};
    ssize_t rn = read(in_p[0], rest, sizeof(rest) - 1u);
    close(in_p[0]);
    struct stat ost = {0};
    int out_ok = (stat("/tmp/false_out.txt", &ost) == 0 && ost.st_size == 0);
    (void)unlink("/tmp/false_out.txt");
    if (rn != (ssize_t)strlen(keep) || strcmp(rest, keep) != 0 || !out_ok) {
        printf("[FAIL] false stdin/output-file check rn=%ld size=%ld\n",
               (long)rn, (long)ost.st_size);
        return -1;
    }

    /* 4. Closed stdin and closed stdout still give exit status 1. */
    pid_t c1 = fork();
    if (c1 < 0) {
        printf("[FAIL] false closed-stdin fork failed\n");
        return -1;
    }
    if (c1 == 0) {
        (void)close(STDIN_FILENO);
        (void)execv("/bin/false", s0);
        _exit(127);
    }
    int s1 = 0;
    if (waitpid(c1, &s1, 0) != c1 || !WIFEXITED(s1) || WEXITSTATUS(s1) != 1) {
        printf("[FAIL] false closed-stdin status st=0x%x\n", s1);
        return -1;
    }
    pid_t c2 = fork();
    if (c2 < 0) {
        printf("[FAIL] false closed-stdout fork failed\n");
        return -1;
    }
    if (c2 == 0) {
        (void)close(STDOUT_FILENO);
        (void)close(STDERR_FILENO);
        (void)execv("/bin/false", s0);
        _exit(127);
    }
    int s2 = 0;
    if (waitpid(c2, &s2, 0) != c2 || !WIFEXITED(s2) || WEXITSTATUS(s2) != 1) {
        printf("[FAIL] false closed-stdout status st=0x%x\n", s2);
        return -1;
    }

    /* 5. An inherited SIG_IGN disposition does not change the status. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] false test SIGUSR1 ignore failed\n");
        return -1;
    }
    int sig_ok = (run_false(s0, NULL, &r) == 0 && r.status == 1 &&
                  r.out[0] == '\0' && r.err[0] == '\0');
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        printf("[FAIL] false under inherited SIG_IGN st=%d\n", r.status);
        return -1;
    }

    printf("[OK] false environment, streams, and signal defaults verified\n");
    return 0;
}
