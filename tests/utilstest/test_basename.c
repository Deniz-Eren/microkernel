/**
 * @file     test_basename.c
 * @brief    QEMU test for the POSIX.1-2024 XCU basename utility
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include "test_utils.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

/* need:: VER_LIBC_0045 */

static int run_bn(char *const argv[], const char *input, struct util_run *res) {
    return util_run_capture("/bin/basename", argv, input, res);
}

static int expect_bn(char *const argv[], const char *want,
                     struct util_run *res) {
    if (run_bn(argv, NULL, res) != 0 || res->status != 0 ||
        strcmp(res->out, want) != 0 || res->err[0] != '\0') {
        printf("[FAIL] basename '%s' st=%d out='%s' want='%s' err='%s'\n",
               argv[1] ? argv[1] : "(none)", res->status, res->out, want,
               res->err);
        return -1;
    }
    return 0;
}

int test_basename_utility(void) {
    struct util_run r = {0};

    /* 1. The string operand yields the last pathname component. */
    char *a1[] = {"basename", "/usr/bin/tar", NULL};
    char *a2[] = {"basename", "archive", NULL};
    char *a3[] = {"basename", "/usr/lib///", NULL};
    char *a4[] = {"basename", "a/b/c/", NULL};
    if (expect_bn(a1, "tar\n", &r) != 0 ||
        expect_bn(a2, "archive\n", &r) != 0 ||
        expect_bn(a3, "lib\n", &r) != 0 || expect_bn(a4, "c\n", &r) != 0) {
        return -1;
    }

    /* 2. Slash-only strings give '/', and the null string is unspecified. */
    char *s1[] = {"basename", "/", NULL};
    char *s2[] = {"basename", "///", NULL};
    char *s3[] = {"basename", "", NULL};
    char *s4[] = {"basename", "//", NULL};
    if (expect_bn(s1, "/\n", &r) != 0 || expect_bn(s2, "/\n", &r) != 0) {
        return -1;
    }
    if (run_bn(s3, NULL, &r) != 0 || r.status != 0 ||
        (strcmp(r.out, "\n") != 0 && strcmp(r.out, ".\n") != 0)) {
        printf("[FAIL] basename null string st=%d out='%s'\n", r.status, r.out);
        return -1;
    }
    if (run_bn(s4, NULL, &r) != 0 || r.status != 0 ||
        (strcmp(r.out, "/\n") != 0 && strcmp(r.out, "//\n") != 0)) {
        printf("[FAIL] basename double slash st=%d out='%s'\n", r.status,
               r.out);
        return -1;
    }

    /* 3. A matching suffix operand is removed from the result. */
    char *f1[] = {"basename", "/tmp/archive.tar", ".tar", NULL};
    char *f2[] = {"basename", "/a/b.c", ".h", NULL};
    char *f3[] = {"basename", "ab", "b", NULL};
    char *f4[] = {"basename", "ab", "ab", NULL};
    char *f5[] = {"basename", "ab", "abc", NULL};
    char *f6[] = {"basename", "ab", "", NULL};
    char *f7[] = {"basename", "abcdef", "cde", NULL};
    if (expect_bn(f1, "archive\n", &r) != 0 ||
        expect_bn(f2, "b.c\n", &r) != 0 || expect_bn(f3, "a\n", &r) != 0 ||
        expect_bn(f4, "ab\n", &r) != 0 || expect_bn(f5, "ab\n", &r) != 0 ||
        expect_bn(f6, "ab\n", &r) != 0 || expect_bn(f7, "abcdef\n", &r) != 0) {
        return -1;
    }

    /* 4. '--' ends options and option-like words stay plain operands. */
    char *d1[] = {"basename", "--", "-weird", NULL};
    char *d2[] = {"basename", "--", "--", "x", NULL};
    char *d3[] = {"basename", "-weird", NULL};
    if (expect_bn(d1, "-weird\n", &r) != 0 || expect_bn(d2, "--\n", &r) != 0 ||
        expect_bn(d3, "-weird\n", &r) != 0) {
        return -1;
    }

    /* 5. Wrong operand counts write stderr and exit >0 without stdout. */
    char *e0[] = {"basename", NULL};
    char *e1[] = {"basename", "/a", "b", "c", NULL};
    char *e2[] = {"basename", "--", NULL};
    if (run_bn(e0, NULL, &r) != 0 || r.status <= 0 || r.out[0] != '\0' ||
        r.err[0] == '\0') {
        printf("[FAIL] basename no operands st=%d out='%s' err='%s'\n",
               r.status, r.out, r.err);
        return -1;
    }
    if (run_bn(e1, NULL, &r) != 0 || r.status <= 0 || r.out[0] != '\0' ||
        r.err[0] == '\0') {
        printf("[FAIL] basename three operands st=%d out='%s'\n", r.status,
               r.out);
        return -1;
    }
    if (run_bn(e2, NULL, &r) != 0 || r.status <= 0 || r.out[0] != '\0') {
        printf("[FAIL] basename bare '--' st=%d out='%s'\n", r.status, r.out);
        return -1;
    }

    /* 6. stdin is not used and the output stays operand driven. */
    if (run_bn(a1, "ignored-stdin\n", &r) != 0 || r.status != 0 ||
        strcmp(r.out, "tar\n") != 0) {
        printf("[FAIL] basename stdin ignore st=%d out='%s'\n", r.status,
               r.out);
        return -1;
    }

    printf("[OK] basename utility operands, suffix, slashes, and exit "
           "status verified\n");

    /* 7. V1_chap08 locale variables keep the output byte transparent. */
    char *u1[] = {"basename", "/tmp/caf\xC3\xA9.tar", ".tar", NULL};
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_ok = (run_bn(u1, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "caf\xC3\xA9\n") == 0);
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        printf("[FAIL] basename locale env st=%d out='%s'\n", r.status, r.out);
        return -1;
    }

    /* 8. NLSPATH with %N and %L resolves the usage message catalog. */
    if (util_write_text_file("/tmp/bn_loc.msg", "$set 1\n1 BNLOC usage\n") !=
        0) {
        printf("[FAIL] basename NLSPATH catalog source write failed\n");
        return -1;
    }
    char gencat_out[128] = {0};
    if (util_run_cmd_capture("/bin/gencat /tmp/basename.cat /tmp/bn_loc.msg",
                             gencat_out, sizeof(gencat_out)) != 0) {
        printf("[FAIL] basename gencat catalog build failed\n");
        (void)unlink("/tmp/bn_loc.msg");
        return -1;
    }
    if (mkdir("/tmp/bn_loc", 0755u) != 0 ||
        mkdir("/tmp/bn_loc/C.UTF-8", 0755u) != 0) {
        printf("[FAIL] basename NLSPATH locale dir mkdir failed\n");
        (void)unlink("/tmp/bn_loc.msg");
        (void)unlink("/tmp/basename.cat");
        (void)rmdir("/tmp/bn_loc/C.UTF-8");
        (void)rmdir("/tmp/bn_loc");
        return -1;
    }
    if (util_run_cmd_capture(
            "/bin/gencat /tmp/bn_loc/C.UTF-8/basename.cat /tmp/bn_loc.msg",
            gencat_out, sizeof(gencat_out)) != 0) {
        printf("[FAIL] basename gencat locale catalog build failed\n");
        (void)unlink("/tmp/bn_loc.msg");
        (void)unlink("/tmp/basename.cat");
        (void)rmdir("/tmp/bn_loc/C.UTF-8");
        (void)rmdir("/tmp/bn_loc");
        return -1;
    }

    (void)unsetenv("LC_ALL");
    (void)setenv("LANG", "C", 1);
    (void)setenv("LC_MESSAGES", "C.UTF-8", 1);
    (void)setenv("NLSPATH", "/tmp/%N.cat", 1);
    int nls_ok = (run_bn(e0, NULL, &r) == 0 && r.status > 0 &&
                  strcmp(r.err, "BNLOC usage\n") == 0);
    (void)setenv("NLSPATH", "/tmp/bn_loc/%L/%N.cat", 1);
    int nls_l_ok = (run_bn(e0, NULL, &r) == 0 && r.status > 0 &&
                    strcmp(r.err, "BNLOC usage\n") == 0);
    (void)unsetenv("LANG");
    (void)unsetenv("LC_MESSAGES");
    (void)unsetenv("NLSPATH");
    (void)unlink("/tmp/bn_loc.msg");
    (void)unlink("/tmp/basename.cat");
    (void)unlink("/tmp/bn_loc/C.UTF-8/basename.cat");
    (void)rmdir("/tmp/bn_loc/C.UTF-8");
    (void)rmdir("/tmp/bn_loc");
    if (!nls_ok || !nls_l_ok) {
        printf("[FAIL] basename NLSPATH catalog nls=%d nlsL=%d err='%s'\n",
               nls_ok, nls_l_ok, r.err);
        return -1;
    }

    /* 9. Closed stdout causes a write error and non-zero exit status. */
    pid_t wp = fork();
    if (wp < 0) {
        printf("[FAIL] basename write-error fork failed\n");
        return -1;
    }
    if (wp == 0) {
        (void)close(STDOUT_FILENO);
        (void)execv("/bin/basename", a1);
        _exit(127);
    }
    int wst = 0;
    if (waitpid(wp, &wst, 0) != wp || !WIFEXITED(wst) ||
        WEXITSTATUS(wst) == 0) {
        printf("[FAIL] basename closed-stdout status st=0x%x\n", wst);
        return -1;
    }

    /* 10. An inherited SIG_IGN disposition does not change basename runs. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] basename test SIGUSR1 ignore failed\n");
        return -1;
    }
    int sig_ok = (run_bn(a1, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "tar\n") == 0 && r.err[0] == '\0');
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        printf("[FAIL] basename under inherited SIG_IGN st=%d out='%s'\n",
               r.status, r.out);
        return -1;
    }

    printf("[OK] basename environment, streams, and signal defaults "
           "verified\n");
    return 0;
}
