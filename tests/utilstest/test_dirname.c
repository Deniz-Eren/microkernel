/**
 * @file     test_dirname.c
 * @brief    QEMU test for the POSIX.1-2024 XCU dirname utility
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

/* need:: VER_LIBC_0046 */

static int run_dn(char *const argv[], const char *input, struct util_run *res) {
    return util_run_capture("/bin/dirname", argv, input, res);
}

static int expect_dn(char *const argv[], const char *want,
                     struct util_run *res) {
    if (run_dn(argv, NULL, res) != 0 || res->status != 0 ||
        strcmp(res->out, want) != 0 || res->err[0] != '\0') {
        printf("[FAIL] dirname '%s' st=%d out='%s' want='%s' err='%s'\n",
               argv[1] ? argv[1] : "(none)", res->status, res->out, want,
               res->err);
        return -1;
    }
    return 0;
}

int test_dirname_utility(void) {
    struct util_run r = {0};

    /* 1. The string operand yields the directory portion. */
    char *a1[] = {"dirname", "/usr/lib///", NULL};
    char *a2[] = {"dirname", "/a/b/", NULL};
    char *a3[] = {"dirname", "/usr/", NULL};
    char *a4[] = {"dirname", "a/", NULL};
    char *a5[] = {"dirname", "../..", NULL};
    char *a6[] = {"dirname", "//a/b", NULL};
    char *a7[] = {"dirname", "//usr//lib//", NULL};
    char *a8[] = {"dirname", "/usr/local/.", NULL};
    if (expect_dn(a1, "/usr\n", &r) != 0 || expect_dn(a2, "/a\n", &r) != 0 ||
        expect_dn(a3, "/\n", &r) != 0 || expect_dn(a4, ".\n", &r) != 0 ||
        expect_dn(a5, "..\n", &r) != 0 || expect_dn(a6, "//a\n", &r) != 0 ||
        expect_dn(a7, "//usr\n", &r) != 0 ||
        expect_dn(a8, "/usr/local\n", &r) != 0) {
        return -1;
    }

    /* 2. Slash-only strings, '.', and the null string behave per XCU. */
    char *s1[] = {"dirname", "/", NULL};
    char *s2[] = {"dirname", "///", NULL};
    char *s3[] = {"dirname", "", NULL};
    char *s4[] = {"dirname", ".", NULL};
    char *s5[] = {"dirname", "//", NULL};
    if (expect_dn(s1, "/\n", &r) != 0 || expect_dn(s2, "/\n", &r) != 0 ||
        expect_dn(s3, ".\n", &r) != 0 || expect_dn(s4, ".\n", &r) != 0 ||
        expect_dn(s5, "/\n", &r) != 0) {
        return -1;
    }

    /* 3. '--' ends options and option-like words stay plain operands. */
    char *d1[] = {"dirname", "--", "/x/y", NULL};
    char *d2[] = {"dirname", "--", "a/b", NULL};
    char *d3[] = {"dirname", "-weird", NULL};
    if (expect_dn(d1, "/x\n", &r) != 0 || expect_dn(d2, "a\n", &r) != 0 ||
        expect_dn(d3, ".\n", &r) != 0) {
        return -1;
    }

    /* 4. Wrong operand counts write stderr and exit >0 without stdout. */
    char *e0[] = {"dirname", NULL};
    char *e1[] = {"dirname", "/a", "b", NULL};
    char *e2[] = {"dirname", "--", NULL};
    if (run_dn(e0, NULL, &r) != 0 || r.status <= 0 || r.out[0] != '\0' ||
        r.err[0] == '\0') {
        printf("[FAIL] dirname no operands st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        return -1;
    }
    if (run_dn(e1, NULL, &r) != 0 || r.status <= 0 || r.out[0] != '\0' ||
        r.err[0] == '\0') {
        printf("[FAIL] dirname two operands st=%d out='%s'\n", r.status, r.out);
        return -1;
    }
    if (run_dn(e2, NULL, &r) != 0 || r.status <= 0 || r.out[0] != '\0') {
        printf("[FAIL] dirname bare '--' st=%d out='%s'\n", r.status, r.out);
        return -1;
    }

    /* 5. stdin is not used and the output stays operand driven. */
    if (run_dn(a1, "ignored-stdin\n", &r) != 0 || r.status != 0 ||
        strcmp(r.out, "/usr\n") != 0) {
        printf("[FAIL] dirname stdin ignore st=%d out='%s'\n", r.status, r.out);
        return -1;
    }

    printf("[OK] dirname utility operands, slashes, and exit status "
           "verified\n");

    /* 6. V1_chap08 locale variables keep the output byte transparent. */
    char *u1[] = {"dirname", "/tmp/caf\xC3\xA9/z", NULL};
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_ok = (run_dn(u1, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "/tmp/caf\xC3\xA9\n") == 0);
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        printf("[FAIL] dirname locale env st=%d out='%s'\n", r.status, r.out);
        return -1;
    }

    /* 7. NLSPATH with %N and %L resolves the usage message catalog. */
    if (util_write_text_file("/tmp/dn_loc.msg", "$set 1\n1 DNLOC usage\n") !=
        0) {
        printf("[FAIL] dirname NLSPATH catalog source write failed\n");
        return -1;
    }
    char gencat_out[128] = {0};
    if (util_run_cmd_capture("/bin/gencat /tmp/dirname.cat /tmp/dn_loc.msg",
                             gencat_out, sizeof(gencat_out)) != 0) {
        printf("[FAIL] dirname gencat catalog build failed\n");
        (void)unlink("/tmp/dn_loc.msg");
        return -1;
    }
    if (mkdir("/tmp/dn_loc", 0755u) != 0 ||
        mkdir("/tmp/dn_loc/C.UTF-8", 0755u) != 0) {
        printf("[FAIL] dirname NLSPATH locale dir mkdir failed\n");
        (void)unlink("/tmp/dn_loc.msg");
        (void)unlink("/tmp/dirname.cat");
        (void)rmdir("/tmp/dn_loc/C.UTF-8");
        (void)rmdir("/tmp/dn_loc");
        return -1;
    }
    if (util_run_cmd_capture(
            "/bin/gencat /tmp/dn_loc/C.UTF-8/dirname.cat /tmp/dn_loc.msg",
            gencat_out, sizeof(gencat_out)) != 0) {
        printf("[FAIL] dirname gencat locale catalog build failed\n");
        (void)unlink("/tmp/dn_loc.msg");
        (void)unlink("/tmp/dirname.cat");
        (void)rmdir("/tmp/dn_loc/C.UTF-8");
        (void)rmdir("/tmp/dn_loc");
        return -1;
    }

    (void)unsetenv("LC_ALL");
    (void)setenv("LANG", "C", 1);
    (void)setenv("LC_MESSAGES", "C.UTF-8", 1);
    (void)setenv("NLSPATH", "/tmp/%N.cat", 1);
    int nls_ok = (run_dn(e0, NULL, &r) == 0 && r.status > 0 &&
                  strcmp(r.err, "DNLOC usage\n") == 0);
    (void)setenv("NLSPATH", "/tmp/dn_loc/%L/%N.cat", 1);
    int nls_l_ok = (run_dn(e0, NULL, &r) == 0 && r.status > 0 &&
                    strcmp(r.err, "DNLOC usage\n") == 0);
    (void)unsetenv("LANG");
    (void)unsetenv("LC_MESSAGES");
    (void)unsetenv("NLSPATH");
    (void)unlink("/tmp/dn_loc.msg");
    (void)unlink("/tmp/dirname.cat");
    (void)unlink("/tmp/dn_loc/C.UTF-8/dirname.cat");
    (void)rmdir("/tmp/dn_loc/C.UTF-8");
    (void)rmdir("/tmp/dn_loc");
    if (!nls_ok || !nls_l_ok) {
        printf("[FAIL] dirname NLSPATH catalog nls=%d nlsL=%d err='%s'\n",
               nls_ok, nls_l_ok, r.err);
        return -1;
    }

    /* 8. Closed stdout causes a write error and non-zero exit status. */
    pid_t wp = fork();
    if (wp < 0) {
        printf("[FAIL] dirname write-error fork failed\n");
        return -1;
    }
    if (wp == 0) {
        (void)close(STDOUT_FILENO);
        (void)execv("/bin/dirname", a1);
        _exit(127);
    }
    int wst = 0;
    if (waitpid(wp, &wst, 0) != wp || !WIFEXITED(wst) ||
        WEXITSTATUS(wst) == 0) {
        printf("[FAIL] dirname closed-stdout status st=0x%x\n", wst);
        return -1;
    }

    /* 9. An inherited SIG_IGN disposition does not change dirname runs. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] dirname test SIGUSR1 ignore failed\n");
        return -1;
    }
    int sig_ok = (run_dn(a1, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "/usr\n") == 0 && r.err[0] == '\0');
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        printf("[FAIL] dirname under inherited SIG_IGN st=%d out='%s'\n",
               r.status, r.out);
        return -1;
    }

    printf("[OK] dirname environment, streams, and signal defaults "
           "verified\n");
    return 0;
}
