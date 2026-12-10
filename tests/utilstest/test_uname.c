/**
 * @file     test_uname.c
 * @brief    QEMU test for the POSIX.1-2024 XCU uname utility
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
#include <sys/utsname.h>
#include <sys/wait.h>
#include <unistd.h>

/* need:: VER_LIBC_0063 */

static const char *k_usage = "uname: usage: uname [-amnrsv]\n";

/* Expected lines built from the live kernel fields of struct utsname. */
static char k_sys[128];
static char k_nod[128];
static char k_rel[128];
static char k_ver[128];
static char k_mach[128];

static int run_uname(char *const argv[], struct util_run *res) {
    return util_run_capture("/bin/uname", argv, NULL, res);
}

static int expect_run(char *const argv[], const char *want_out,
                      struct util_run *res, const char *what) {
    if (run_uname(argv, res) != 0 || res->status != 0 ||
        strcmp(res->out, want_out) != 0 || res->err[0] != '\0') {
        printf("[FAIL] uname %s st=%d out='%s' err='%s' want st=0 "
               "out='%s'\n",
               what, res->status, res->out, res->err, want_out);
        return -1;
    }
    return 0;
}

static int expect_usage(char *const argv[], struct util_run *res,
                        const char *what) {
    if (run_uname(argv, res) != 0 || res->status != 1 || res->out[0] != '\0' ||
        strcmp(res->err, k_usage) != 0) {
        printf("[FAIL] uname %s st=%d out='%s' err='%s'\n", what, res->status,
               res->out, res->err);
        return -1;
    }
    return 0;
}

int test_uname_utility(void) {
    struct utsname u;
    struct util_run r = {0};

    if (uname(&u) != 0) {
        printf("[FAIL] uname test field query failed\n");
        return -1;
    }
    (void)snprintf(k_sys, sizeof(k_sys), "%s\n", u.sysname);
    (void)snprintf(k_nod, sizeof(k_nod), "%s\n", u.nodename);
    (void)snprintf(k_rel, sizeof(k_rel), "%s\n", u.release);
    (void)snprintf(k_ver, sizeof(k_ver), "%s\n", u.version);
    (void)snprintf(k_mach, sizeof(k_mach), "%s\n", u.machine);

    /* 1. The default form prints sysname like -s. */
    char *d1[] = {"uname", NULL};
    if (expect_run(d1, k_sys, &r, "default") != 0) {
        return -1;
    }

    /* 2. Each single option prints its exact field. */
    char *s1[] = {"uname", "-s", NULL};
    char *n1[] = {"uname", "-n", NULL};
    char *r1[] = {"uname", "-r", NULL};
    char *v1[] = {"uname", "-v", NULL};
    char *m1[] = {"uname", "-m", NULL};
    if (expect_run(s1, k_sys, &r, "-s") != 0 ||
        expect_run(n1, k_nod, &r, "-n") != 0 ||
        expect_run(r1, k_rel, &r, "-r") != 0 ||
        expect_run(v1, k_ver, &r, "-v") != 0 ||
        expect_run(m1, k_mach, &r, "-m") != 0) {
        return -1;
    }

    /* 3. The -a option prints all fields like -mnrsv. */
    char all[640];
    (void)snprintf(all, sizeof(all), "%s %s %s %s %s\n", u.sysname, u.nodename,
                   u.release, u.version, u.machine);
    char *a1[] = {"uname", "-a", NULL};
    char *a2[] = {"uname", "-m", "-n", "-r", "-s", "-v", NULL};
    if (expect_run(a1, all, &r, "-a") != 0 ||
        expect_run(a2, all, &r, "-mnrsv split") != 0) {
        return -1;
    }

    /* 4. Combined, grouped, and repeated options keep the canonical order. */
    char sr[256];
    (void)snprintf(sr, sizeof(sr), "%s %s\n", u.release, u.machine);
    char sm[192];
    (void)snprintf(sm, sizeof(sm), "%s %s\n", u.sysname, u.machine);
    char snvm[384];
    (void)snprintf(snvm, sizeof(snvm), "%s %s %s\n", u.nodename, u.version,
                   u.machine);
    char *c1[] = {"uname", "-mr", NULL};
    char *c2[] = {"uname", "-rm", NULL};
    char *c3[] = {"uname", "-ms", "-s", NULL};
    char *c4[] = {"uname", "-a", "-s", NULL};
    char *c5[] = {"uname", "-vnm", NULL};
    if (expect_run(c1, sr, &r, "-mr") != 0 ||
        expect_run(c2, sr, &r, "-rm order") != 0 ||
        expect_run(c3, sm, &r, "-ms -s repeat") != 0 ||
        expect_run(c4, all, &r, "-a -s no duplicate") != 0 ||
        expect_run(c5, snvm, &r, "-vnm canonical order") != 0) {
        return -1;
    }

    /* 5. -- ends option processing and zero operands stay valid. */
    char *e1[] = {"uname", "--", NULL};
    char *e2[] = {"uname", "-m", "--", NULL};
    if (expect_run(e1, k_sys, &r, "-- alone default") != 0 ||
        expect_run(e2, k_mach, &r, "-m -- machine") != 0) {
        return -1;
    }

    printf("[OK] uname utility options, operands, and exit status verified\n");

    /* 6. Option and operand errors write the usage and give status 1. */
    char *x1[] = {"uname", "-z", NULL};
    char *x2[] = {"uname", "extra", NULL};
    char *x3[] = {"uname", "--", "extra", NULL};
    if (expect_usage(x1, &r, "bad option") != 0 ||
        expect_usage(x2, &r, "positional operand") != 0 ||
        expect_usage(x3, &r, "operand after --") != 0) {
        return -1;
    }

    /* 7. The V1_chap08 variables do not change the output. */
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_ok =
        (run_uname(d1, &r) == 0 && r.status == 0 && strcmp(r.out, k_sys) == 0 &&
         r.err[0] == '\0' && run_uname(a1, &r) == 0 && r.status == 0 &&
         strcmp(r.out, all) == 0 && r.err[0] == '\0');
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        printf("[FAIL] uname locale env st=%d out='%s'\n", r.status, r.out);
        return -1;
    }

    /* 8. A closed stdout gives a write diagnostic and status 1. */
    int err_p[2] = {-1, -1};
    if (pipe2(err_p, O_CLOEXEC) != 0) {
        printf("[FAIL] uname write-error pipe failed\n");
        return -1;
    }
    pid_t wp = fork();
    if (wp < 0) {
        printf("[FAIL] uname write-error fork failed\n");
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        return -1;
    }
    if (wp == 0) {
        (void)dup2(err_p[1], STDERR_FILENO);
        (void)close(STDOUT_FILENO);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        (void)execv("/bin/uname", a1);
        _exit(127);
    }
    (void)close(err_p[1]);
    char ebuf[128] = {0};
    ssize_t en = read(err_p[0], ebuf, sizeof(ebuf) - 1u);
    while (en < 0 && errno == EINTR) {
        en = read(err_p[0], ebuf, sizeof(ebuf) - 1u);
    }
    (void)close(err_p[0]);
    int wst = 0;
    if (waitpid(wp, &wst, 0) != wp || !WIFEXITED(wst) ||
        WEXITSTATUS(wst) != 1 || en <= 0 || memcmp(ebuf, "stdout:", 7u) != 0) {
        printf("[FAIL] uname closed-stdout st=0x%x en=%ld err='%s'\n", wst,
               (long)en, ebuf);
        return -1;
    }

    /* 9. An inherited SIG_IGN disposition does not change uname runs. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] uname test SIGUSR1 ignore failed\n");
        return -1;
    }
    int sig_ok = (run_uname(a1, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, all) == 0 && r.err[0] == '\0');
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        printf("[FAIL] uname under inherited SIG_IGN st=%d out='%s'\n",
               r.status, r.out);
        return -1;
    }

    printf("[OK] uname environment, streams, and signal defaults verified\n");
    return 0;
}
