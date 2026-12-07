/**
 * @file     test_env.c
 * @brief    QEMU test for the POSIX.1-2024 XCU env utility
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

/* need:: VER_LIBC_0051 */

static const char *k_usage =
    "env: usage: env [-i] [name=value ...] [utility [argument ...]]\n";

static int run_env(char *const argv[], const char *input,
                   struct util_run *res) {
    return util_run_capture("/bin/env", argv, input, res);
}

static int expect_run(char *const argv[], const char *input, int want_st,
                      const char *want_out, struct util_run *res,
                      const char *what) {
    if (run_env(argv, input, res) != 0 || res->status != want_st ||
        strcmp(res->out, want_out) != 0 || res->err[0] != '\0') {
        printf("[FAIL] env %s st=%d out='%s' err='%s' want st=%d out='%s'\n",
               what, res->status, res->out, res->err, want_st, want_out);
        return -1;
    }
    return 0;
}

/* expect_run_out_err() checks status, exact stdout, and a stderr prefix. */
static int expect_run_out_err(char *const argv[], int want_st,
                              const char *want_out, const char *err_prefix,
                              struct util_run *res, const char *what) {
    if (run_env(argv, NULL, res) != 0 || res->status != want_st ||
        strcmp(res->out, want_out) != 0 ||
        strncmp(res->err, err_prefix, strlen(err_prefix)) != 0) {
        printf("[FAIL] env %s st=%d out='%s' err='%s' want st=%d err~'%s'\n",
               what, res->status, res->out, res->err, want_st, err_prefix);
        return -1;
    }
    return 0;
}

int test_env_utility(void) {
    struct util_run r = {0};

    /* 1. The -i option clears an inherited variable and assignments print. */
    (void)setenv("ENVTEST_DROP", "dropv", 1);
    char *i1[] = {"env", "-i", NULL};
    char *i2[] = {"env", "-i", "FOO=bar", NULL};
    char *i3[] = {"env", "-i", "A=1", "B=2", NULL};
    char *i4[] = {"env", "-i", "A=b=c", NULL};
    char *i5[] = {"env", "-i", "A=", NULL};
    char *i6[] = {"env", "-i", "A=1", "A=2", NULL};
    int clr_ok =
        (expect_run(i1, NULL, 0, "", &r, "-i empty") == 0 &&
         expect_run(i2, NULL, 0, "FOO=bar\n", &r, "-i FOO=bar") == 0 &&
         expect_run(i3, NULL, 0, "A=1\nB=2\n", &r, "-i two assignments") == 0 &&
         expect_run(i4, NULL, 0, "A=b=c\n", &r, "-i value with '='") == 0 &&
         expect_run(i5, NULL, 0, "A=\n", &r, "-i empty value") == 0 &&
         expect_run(i6, NULL, 0, "A=2\n", &r, "-i last assignment wins") == 0);
    (void)unsetenv("ENVTEST_DROP");
    if (!clr_ok) {
        return -1;
    }

    /* 2. Operands modify and overwrite the inherited environment. */
    (void)setenv("ENVTEST_KEEPOLD", "keepv", 1);
    (void)setenv("ENVTEST_OVER", "first", 1);
    char *m1[] = {"env", "ENVTEST_NEWV=newval", NULL};
    int mod_ok = (run_env(m1, NULL, &r) == 0 && r.status == 0 &&
                  strstr(r.out, "ENVTEST_KEEPOLD=keepv\n") != NULL &&
                  strstr(r.out, "ENVTEST_NEWV=newval\n") != NULL);
    if (!mod_ok) {
        printf("[FAIL] env inherited modify st=%d out='%s'\n", r.status, r.out);
        (void)unsetenv("ENVTEST_KEEPOLD");
        (void)unsetenv("ENVTEST_OVER");
        return -1;
    }
    char *m2[] = {"env", "ENVTEST_OVER=second", NULL};
    int ov_ok = (run_env(m2, NULL, &r) == 0 && r.status == 0 &&
                 strstr(r.out, "ENVTEST_OVER=second\n") != NULL &&
                 strstr(r.out, "ENVTEST_OVER=first") == NULL);
    (void)unsetenv("ENVTEST_KEEPOLD");
    (void)unsetenv("ENVTEST_OVER");
    if (!ov_ok) {
        printf("[FAIL] env overwrite st=%d out='%s'\n", r.status, r.out);
        return -1;
    }

    /* 3. The utility runs with arguments and its status passes through. */
    char *u1[] = {"env", "-i", "/bin/true", NULL};
    char *u2[] = {"env", "-i", "/bin/false", NULL};
    char *u3[] = {"env", "-i", "/bin/echo", "a", "b", NULL};
    char *u4[] = {"env", "-i", "ENVTEST_RUN=hello", "/bin/env", NULL};
    char *u5[] = {"env", "-i", "/bin/head", "-n", "1", NULL};
    if (expect_run(u1, NULL, 0, "", &r, "utility true") != 0 ||
        expect_run(u2, NULL, 1, "", &r, "utility false status") != 0 ||
        expect_run(u3, NULL, 0, "a b\n", &r, "utility arguments") != 0 ||
        expect_run(u4, NULL, 0, "ENVTEST_RUN=hello\n", &r,
                   "modified environment reaches utility") != 0 ||
        expect_run(u5, "one\ntwo\n", 0, "one\n", &r,
                   "utility options preserved") != 0) {
        return -1;
    }

    /* 4. A PATH operand sets the search path for the utility. */
    (void)mkdir("/tmp/env_test_dir", 0755u);
    (void)unlink("/tmp/env_test_dir/truely");
    if (symlink("/bin/true", "/tmp/env_test_dir/truely") != 0) {
        printf("[FAIL] env test symlink failed\n");
        (void)rmdir("/tmp/env_test_dir");
        return -1;
    }
    char *p1[] = {"env", "-i", "PATH=/tmp/env_test_dir", "truely", NULL};
    char *p2[] = {"env", "-i", "truely", NULL};
    int path_ok =
        (expect_run(p1, NULL, 0, "", &r, "PATH operand search") == 0 &&
         expect_run_out_err(p2, 127, "", "truely: ", &r,
                            "utility outside default PATH") == 0);
    (void)unlink("/tmp/env_test_dir/truely");
    (void)rmdir("/tmp/env_test_dir");
    if (!path_ok) {
        return -1;
    }

    /* 5. -- ends option processing and '-' clears an inherited variable. */
    (void)setenv("ENVTEST_DROP", "dropv", 1);
    char *d1[] = {"env", "-i", "--", "A=1", NULL};
    char *d2[] = {"env", "-i", "--", "/bin/true", NULL};
    char *d3[] = {"env", "--", "-i", NULL};
    char *d4[] = {"env", "-", "A=1", NULL};
    char *d5[] = {"env", "--", "-", NULL};
    char *d6[] = {"env", "-z", NULL};
    char *d7[] = {"env", "=bad", NULL};
    int opt_ok =
        (expect_run(d1, NULL, 0, "A=1\n", &r, "-- assignment operand") == 0 &&
         expect_run(d2, NULL, 0, "", &r, "-- utility operand") == 0 &&
         expect_run_out_err(d3, 127, "", "-i: ", &r, "-- stops -i option") ==
             0 &&
         expect_run(d4, NULL, 0, "A=1\n", &r, "'-' empty environment") == 0 &&
         expect_run_out_err(d5, 127, "", "-: ", &r, "-- stops '-' option") ==
             0 &&
         expect_run_out_err(d6, 1, "", k_usage, &r, "bad option") == 0 &&
         expect_run_out_err(d7, 1, "", "=bad: ", &r, "empty var name") == 0);
    (void)unsetenv("ENVTEST_DROP");
    if (!opt_ok) {
        return -1;
    }

    printf("[OK] env utility options, operands, and exit status verified\n");

    /* 6. A found file that fails to load gives 126 and a missing one 127. */
    char *x1[] = {"env", "-i", "/usr/share/zoneinfo/UTC", NULL};
    char *x2[] = {"env", "-i", "env_missing_xyz", NULL};
    if (expect_run_out_err(x1, 126, "", "/usr/share/zoneinfo/UTC: ", &r,
                           "file that fails to load") != 0 ||
        expect_run_out_err(x2, 127, "", "env_missing_xyz: ", &r,
                           "missing utility") != 0) {
        return -1;
    }

    /* 7. The V1_chap08 variables pass through byte transparently. */
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    (void)setenv("NLSPATH", "/tmp/nl/%N", 1);
    char *e1[] = {"env", "LC_ALL=C.UTF-8", NULL};
    char *e2[] = {"env", "-i", "LC_CTYPE=UTF-8", NULL};
    int env_ok = (run_env(e1, NULL, &r) == 0 && r.status == 0 &&
                  strstr(r.out, "LC_ALL=C.UTF-8\n") != NULL) &&
                 (run_env(e2, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "LC_CTYPE=UTF-8\n") == 0);
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    (void)unsetenv("NLSPATH");
    if (!env_ok) {
        printf("[FAIL] env locale passthrough st=%d out='%s'\n", r.status,
               r.out);
        return -1;
    }

    /* 8. stdin stays unused while assignments print to stdout. */
    char *s1[] = {"env", "-i", "A=1", NULL};
    if (expect_run(s1, "ignored input data\n", 0, "A=1\n", &r,
                   "stdin unused") != 0) {
        return -1;
    }

    /* 9. A closed stdout gives status 1 on the write error. */
    pid_t wp = fork();
    if (wp < 0) {
        printf("[FAIL] env write-error fork failed\n");
        return -1;
    }
    if (wp == 0) {
        (void)close(STDOUT_FILENO);
        (void)execv("/bin/env", i2);
        _exit(127);
    }
    int wst = 0;
    if (waitpid(wp, &wst, 0) != wp || !WIFEXITED(wst) ||
        WEXITSTATUS(wst) != 1) {
        printf("[FAIL] env closed-stdout status st=0x%x\n", wst);
        return -1;
    }

    /* 10. An inherited SIG_IGN disposition does not change env runs. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] env test SIGUSR1 ignore failed\n");
        return -1;
    }
    int sig_ok = (run_env(i2, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "FOO=bar\n") == 0);
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        printf("[FAIL] env under inherited SIG_IGN st=%d out='%s'\n", r.status,
               r.out);
        return -1;
    }

    printf("[OK] env environment, streams, and signal defaults verified\n");
    return 0;
}
